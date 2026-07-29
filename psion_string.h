#ifndef PSION_STRING_H
#define PSION_STRING_H

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

/**
 * An owning, growable, mutable byte buffer.
 *
 * Unlike Psion_StringView, a Psion_String allocates and owns its own
 * memory, and must be released with Psion_StringDestroy when no longer
 * needed. Every operation that changes `length` maintains the invariant
 * that `data[length]` is always '\0'. `data` is therefore always safe
 * to pass to cstring-expecting APIs (printf "%s", strcmp, etc.), UNLESS
 * the string's content contains an embedded NUL byte (a valid byte value
 * this type otherwise fully supports), in which case such APIs will only
 * see up to the first embedded NUL. Use `.length`-based access if your
 * content may contain embedded NULs.
 *
 * `capacity` is the total number of bytes allocated for `data`
 * (including room for the terminator). It is always >= length + 1
 * whenever `data != NULL`. A freshly-created, never-appended string is
 * "lazy": `data == NULL`, `length == 0`, `capacity == 0`, with no heap
 * allocation at all.
 *
 * Any Psion_StringView constructed from this string's buffer (via
 * Psion_StringAsView) is invalidated by any subsequent call that may
 * reallocate the buffer (append, prepend, any growth operation). Using
 * an invalidated view is undefined behavior.
 *
 * Functions with an `Ex` suffix take an explicit `shrink` parameter,
 * matching the Win32 API convention: the plain name is the common-case
 * wrapper, `Ex` exposes the extra option. For these functions, the
 * returned bool ONLY reflects whether an explicitly-requested shrink
 * succeeded. The primary operation (mutation, zeroing stale memory,
 * re-terminating) has always already succeeded by the time shrink is
 * attempted. It is safe to ignore the return value if you don't care
 * whether memory was actually reclaimed.
 */
typedef struct {
  size_t length;
  size_t capacity;
  char* data;
} Psion_String;

/**
 * Constructs a String by copying the contents of a null-terminated
 * C string.
 *
 * If `cstr` is NULL or points to an empty string (""), returns a lazy,
 * unallocated empty String (data == NULL), matching the representation
 * Psion_StringFromView produces for an empty view, so all "empty"
 * strings are represented identically regardless of how they were built.
 *
 * On allocation failure, returns a lazy empty String (same as the NULL
 * case) rather than a partially-constructed one.
 */
static inline Psion_String Psion_StringCreate(const char* cstr) {
  Psion_String string = {
    .length = 0,
    .capacity = 0,
    .data = NULL
  };

  if (!cstr || cstr[0] == '\0') {
    return string;
  }

  string.length = strlen(cstr);
  string.capacity = string.length + 1;
  string.data = malloc(sizeof(char) * string.capacity);
  
  if (!string.data) {
    string.length = 0;
    string.capacity = 0;

    return string;
  }

  memcpy(string.data, cstr, string.length);

  string.data[string.length] = '\0';

  return string;
}

#ifdef PSION_USE_STRING_VIEW
#include "psion_string_view.h"

/**
 * Constructs a String by copying the contents of a StringView.
 *
 * Length-based, not null-terminator based. Safe for views over
 * non-null-terminated or embedded-NUL-containing data. Requires
 * psion_string_view.h to be present in the same directory as this file.
 * Opt-in: #define PSION_USE_STRING_VIEW before #include-ing this header
 * to enable this function (keeps psion_string.h dependency-free by
 * default).
 *
 * A zero-length or NULL-data view produces a lazy, unallocated empty
 * String, matching Psion_StringCreate's empty-input representation.
 */
static inline Psion_String Psion_StringFromView(Psion_StringView sv) {
  Psion_String string = {
    .length = 0,
    .capacity = 0,
    .data = NULL
  };

  if (!sv.length || !sv.data) {
    return string;
  }

  string.length = sv.length;
  string.capacity = string.length + 1;
  string.data = malloc(sizeof(char) * string.capacity);

  if (!string.data) {
    string.length = 0;
    string.capacity = 0;

    return string;
  }

  memcpy(string.data, sv.data, string.length);

  string.data[string.length] = '\0';

  return string;
}
#endif /* PSION_USE_STRING_VIEW */

/**
 * Releases the String's underlying buffer and resets it to the lazy
 * empty state (data = NULL, length = 0, capacity = 0).
 *
 * Takes a pointer, not a value: since every other function in this file
 * takes Psion_String by value, freeing `data` and then only nulling out
 * a *copy's* pointer field would leave the caller's actual variable
 * holding a dangling pointer into freed memory. Taking a pointer lets
 * this function reach back into the caller's real struct.
 *
 * Safe to call on an already-lazy (never allocated) String — free(NULL)
 * is a well-defined no-op.
 */
static inline void Psion_StringDestroy(Psion_String* s) {
  free(s->data);
  s->data = NULL;
  s->length = 0;
  s->capacity = 0;
}

/**
 * Ensures `s->capacity >= min_capacity`, growing the backing buffer if
 * necessary. Does nothing if capacity is already sufficient.
 *
 * Growth is geometric (doubling), not exact-fit, so repeated appends
 * amortize to O(n) total cost rather than O(n^2). Newly-exposed memory
 * beyond the string's current content is explicitly zero-filled as a
 * defense-in-depth measure against reading uninitialized heap data.
 *
 * Returns false if the underlying realloc fails, in which case `s` is
 * left completely unmodified (still valid, still owning its original
 * buffer). This function never leaks or corrupts state on failure.
 */
static inline bool Psion_StringReserve(Psion_String* s, size_t min_capacity) {
  if (s->capacity >= min_capacity) {
    return true;
  }

  size_t new_capacity = (s->capacity == 0) ? 1 : s->capacity;
  while (new_capacity < min_capacity) {
    new_capacity *= 2;
  }

  char* temp = realloc(s->data, new_capacity);
  if (!temp) {
    return false;
  }

  memset(temp+s->length+1, 0, new_capacity - (s->length+1));

  s->capacity = new_capacity;
  s->data = temp;

  return true;
}

/**
 * Reallocates the backing buffer down to exactly `length + 1` bytes,
 * releasing any unused capacity back to the allocator.
 *
 * Safe no-op if the String is lazy (data == NULL) or already tightly
 * sized. Returns false if realloc fails, in which case `s` is left
 * unmodified at its prior (larger) capacity. Content is never lost.
 */
static inline bool Psion_StringShrinkToFit(Psion_String* s) {
  if (!s->data || s->capacity == s->length+1) {
    return true;
  }

  char* temp = realloc(s->data, s->length+1);
  if (!temp) {
    return false;
  }

  s->capacity = s->length+1;
  s->data = temp;

  return true;
}

/**
 * Appends the contents of a null-terminated C string to `s`, growing
 * the buffer as needed.
 *
 * `cstr == NULL` is a safe no-op. Returns false only if growth was
 * needed and the underlying allocation failed, in which case `s` is
 * left unmodified.
 */
static inline bool Psion_StringAppendCStr(Psion_String* s, const char* cstr) {
  if (!cstr) {
    return true;
  }

  size_t len_cstr = strlen(cstr);

  bool success = Psion_StringReserve(s, s->length + len_cstr + 1);
  if (!success) {
    return false;
  }

  memcpy(s->data + s->length, cstr, len_cstr);

  s->length = s->length + len_cstr;
  s->data[s->length] = '\0';

  return true;
}

/**
 * Appends the contents of a StringView to `s`, growing the buffer as
 * needed. Length-based, not null-terminator based.
 *
 * A zero-length or NULL-data view is a safe no-op. Returns false only
 * if growth was needed and the underlying allocation failed.
 */
static inline bool Psion_StringAppendView(Psion_String* s, Psion_StringView sv) {
  if (!sv.length || !sv.data) {
    return true;
  }

  bool success = Psion_StringReserve(s, s->length + sv.length + 1);
  if (!success) {
    return false;
  }

  memcpy(s->data + s->length, sv.data, sv.length);
  s->length = s->length + sv.length;
  s->data[s->length] = '\0';

  return true;
}

/**
 * Appends a single byte to `s`, growing the buffer as needed.
 *
 * No byte value is special-cased. Appending '\0' is legal and simply
 * becomes part of the string's content (see the embedded-NUL note on
 * the Psion_String type itself). Returns false only if growth was
 * needed and the underlying allocation failed.
 */
static inline bool Psion_StringAppendChar(Psion_String* s, char c) {
  bool success = Psion_StringReserve(s, s->length + 2);
  if (!success) {
    return false;
  }

  s->data[s->length] = c;
  s->length++;
  s->data[s->length] = '\0';

  return true;
}

/**
 * Inserts the contents of a null-terminated C string at the beginning
 * of `s`, growing the buffer as needed and shifting existing content
 * rightward.
 *
 * `cstr == NULL` is a safe no-op. Returns false only if growth was
 * needed and the underlying allocation failed, in which case `s` is
 * left unmodified.
 */
static inline bool Psion_StringPrependCStr(Psion_String* s, const char* cstr) {
  if (!cstr) {
    return true;
  }

  size_t len_cstr = strlen(cstr);

  bool success = Psion_StringReserve(s, s->length + len_cstr + 1);
  if (!success) {
    return false;
  }

  memmove(s->data + len_cstr, s->data, s->length);
  memcpy(s->data, cstr, len_cstr);
  s->length = s->length + len_cstr;
  s->data[s->length] = '\0';

  return true;
}

/**
 * Inserts the contents of a StringView at the beginning of `s`, growing
 * the buffer as needed and shifting existing content rightward.
 * Length-based, not null-terminator based.
 *
 * A zero-length or NULL-data view is a safe no-op. Returns false only
 * if growth was needed and the underlying allocation failed.
 */
static inline bool Psion_StringPrependView(Psion_String* s, Psion_StringView sv) {
  if (!sv.length || !sv.data) {
    return true;
  }

  bool success = Psion_StringReserve(s, s->length + sv.length + 1);
  if (!success) {
    return false;
  }

  memmove(s->data + sv.length, s->data, s->length);
  memcpy(s->data, sv.data, sv.length);
  s->length = s->length + sv.length;
  s->data[s->length] = '\0';

  return true;
}

/**
 * Inserts a single byte at the beginning of `s`, growing the buffer as
 * needed and shifting existing content rightward.
 *
 * No byte value is special-cased. Prepending '\0' is legal. Returns
 * false only if growth was needed and the underlying allocation failed.
 */
static inline bool Psion_StringPrependChar(Psion_String* s, char c) {
  bool success = Psion_StringReserve(s, s->length + 2);
  if (!success) {
    return false;
  }

  memmove(s->data + 1, s->data, s->length);
  s->data[0] = c;
  s->length++;
  s->data[s->length] = '\0';

  return true;
}

/**
 * Removes `length` bytes starting at byte offset `start` from `s`,
 * shifting any remaining trailing content left to close the gap.
 *
 * `start` is a zero-based byte offset (same convention as array
 * indexing). If `start >= s->length`, this is a safe no-op. If `length`
 * would overrun the end of the string, it is silently clamped and 
 * everything from `start` to the end is removed.
 *
 * If `shrink` is true, attempts to reclaim unused memory afterward via
 * Psion_StringShrinkToFit; if false (or if shrink fails), the vacated
 * region is explicitly zero-filled instead. The returned bool reflects
 * ONLY whether an explicitly-requested shrink succeeded. Removal
 * itself, zeroing, and re-termination have always already completed
 * successfully by the time shrink is attempted. Safe to ignore the
 * return value if you don't care whether memory was reclaimed.
 */
static inline bool Psion_StringRemoveEx(Psion_String* s, size_t start, size_t length, bool shrink) {
  if (start >= s->length) {
    return true;
  }

  size_t remaining = s->length - start;
  if (length < remaining) {
    // Remove middle.
    size_t data_to_cpy = s->length - start - length;
    memmove(s->data + start, s->data + start + length, data_to_cpy);
    s->length -= length;
  } else {
    // Remove end.
    s->length -= remaining;
  }

  bool shrunk = false;
  bool shrink_ok = true;

  if (shrink) {
    shrink_ok = Psion_StringShrinkToFit(s);
    shrunk = shrink_ok;
  }
  
  if (!shrunk) {
    memset(s->data + s->length + 1, 0, s->capacity - (s->length + 1));
  }

  s->data[s->length] = '\0';

  return shrink_ok;
}

/**
 * Psion_StringRemoveEx(s, start, length, shrink = true).
 */
static inline bool Psion_StringRemove(Psion_String* s, size_t start, size_t length) {
  return Psion_StringRemoveEx(s, start, length, true);
}

/**
 * Cuts `s`'s content down to its first `new_length` bytes, discarding
 * everything after.
 *
 * If `new_length >= s->length`, this is a safe no-op. See
 * Psion_StringRemoveEx's doc comment for the `shrink` parameter and
 * return-value semantics, identical here.
 */
static inline bool Psion_StringTruncateEx(Psion_String* s, size_t new_length, bool shrink) {
  if (new_length >= s->length) {
    return true;
  }

  s->length = new_length;

  bool shrunk = false;
  bool shrink_ok = true;

  if (shrink) {
    shrink_ok = Psion_StringShrinkToFit(s);
    shrunk = shrink_ok;
  }
  
  if (!shrunk) {
    memset(s->data + s->length + 1, 0, s->capacity - (s->length + 1));
  }

  s->data[s->length] = '\0';

  return shrink_ok;
}

/**
 * Psion_StringTruncateEx(s, new_length, shrink = true).
 */
static inline bool Psion_StringTruncate(Psion_String* s, size_t new_length) {
  return Psion_StringTruncateEx(s, new_length, true);
}

/**
 * Empties `s` (sets length to 0), without releasing the buffer itself
 * unless `shrink` is requested.
 *
 * Safe no-op if `s` is lazy (data == NULL), even if `shrink` is true,
 * since there's no buffer to act on. Otherwise, `shrink` is always
 * honored, even if `s` was already empty. See Psion_StringRemoveEx's
 * doc comment for the general `shrink`/return-value semantics.
 */
static inline bool Psion_StringClearEx(Psion_String* s, bool shrink) {
  if (!s->data) {
    return true;
  }

  s->length = 0;

  bool shrunk = false;
  bool shrink_ok = true;

  if (shrink) {
    shrink_ok = Psion_StringShrinkToFit(s);
    shrunk = shrink_ok;
  }

  if (!shrunk) {
    memset(s->data + s->length + 1, 0, s->capacity - (s->length + 1));
  }

  s->data[s->length] = '\0';

  return shrink_ok;
}

/**
 * Psion_StringClearEx(s, shrink = true).
 */
static inline bool Psion_StringClear(Psion_String* s) {
  return Psion_StringClearEx(s, true);
}

#ifdef PSION_USE_STRING_VIEW
/**
 * Returns a StringView borrowing `s`'s current buffer.
 *
 * This view is invalidated by any subsequent call on `s` that may
 * reallocate its buffer (append, prepend, any growth operation). Using
 * an invalidated view is undefined behavior. Take this view only
 * after `s` has stopped changing, or copy the bytes you need instead.
 */
static inline Psion_StringView Psion_StringAsView(Psion_String s) {
  return Psion_StringViewFromParts(s.data, s.length);
}
#endif /* PSION_USE_STRING_VIEW */

/**
 * Returns `s`'s underlying buffer directly, for interop with
 * cstring-expecting APIs (printf "%s", strcmp, etc.).
 *
 * Returns NULL if `s` is lazy (has never had anything appended and was
 * created from an empty/NULL input). Callers must check for NULL
 * before use in that case. See the embedded-NUL caveat on the
 * Psion_String type itself.
 */
static inline const char* Psion_StringCStr(Psion_String s) {
  return s.data;
}

/**
 * Returns true if `a` and `b` have equal length and identical content.
 *
 * Two empty strings are always equal regardless of whether either is
 * lazy (data == NULL) or holds an allocated-but-empty buffer. This is
 * an internal representation detail, not part of either string's
 * logical content.
 */
static inline bool Psion_StringEquals(Psion_String a, Psion_String b) {
  if (a.length != b.length) {
    return false;
  }

  if (a.length == 0) {
    return true;
  }

  return memcmp(a.data, b.data, a.length) == 0;
}

#endif /* PSION_STRING_H */
