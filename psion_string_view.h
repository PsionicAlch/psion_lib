#ifndef PSION_STRING_VIEW_H
#define PSION_STRING_VIEW_H

#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

/**
 * A non-owning view into a sequence of bytes.
 *
 * `data` is not guaranteed to be null-terminated. Always use `length`,
 * never strlen() or "%s" on `data` directly. The memory `data` points to
 * must outlive the StringView; this struct never allocates or frees
 * anything.
 */ 
typedef struct {
  size_t length;
  const char* data;
} Psion_StringView;

/**
 * Constructs a view over a null-terminated C string.
 *
 * Length is computed via strlen(), so `cstr` MUST be null-terminated.
 * The returned view does not own `cstr`, so `cstr` must outlive the view.
 * Passing NULL is undefined behavior (strlen(NULL) crashes).
 */
static inline Psion_StringView Psion_StringViewFromCStr(const char* cstr) {
  return (Psion_StringView) {
    .length = strlen(cstr),
    .data = cstr
  };
}

/**
 * Constructs a view over `length` bytes starting at `data`.
 *
 * `data` does NOT need to be null-terminated. `length` is trusted as-is
 * and no bytes beyond it are ever read. If `data` is NULL, returns an
 * empty view (length 0) regardless of `length`.
 */
static inline Psion_StringView Psion_StringViewFromParts(const char* data, size_t length) {
  Psion_StringView sv = {
    .length = 0,
    .data = data
  };

  if (data == NULL) return sv;

  sv.length = length;

  return sv;
}

/**
 * Returns true if `a` and `b` have equal length and identical bytes.
 *
 * Views of different lengths are never equal, even if one is a prefix
 * of the other.
 */
static inline bool Psion_StringViewEquals(Psion_StringView a, Psion_StringView b) {
  if (a.length != b.length) {
    return false;
  }

  for (size_t i = 0; i < a.length; i++) {
    if (a.data[i] != b.data[i]) return false;
  }

  return true;
}

/**
 * Returns a view into `sv` starting at `start` for up to `length` bytes.
 *
 * `start` is a zero-based byte offset from the beginning of `sv`
 * (same convention as array indexing / pointer arithmetic). To skip
 * the first N bytes, pass `start = N`.
 *
 * This function fails silently rather than erroring:
 *   - If `start >= sv.length`, returns an empty view (length 0).
 *   - If `start + length` would exceed `sv.length`, the result is
 *     silently CLAMPED. The returned view's length may be SHORTER
 *     than the `length` requested.
 * Callers that need to detect truncation MUST compare the returned
 * `.length` against the requested `length` themselves.
 */
static inline Psion_StringView Psion_StringViewSubstring(Psion_StringView sv, size_t start, size_t length) {
  if (start >= sv.length) {
    return (Psion_StringView) {
      .length = 0,
      .data = sv.data
    };
  }

  size_t remaining = sv.length - start;
  size_t actual = (length < remaining) ? length : remaining;

  return (Psion_StringView) {
    .length = actual,
    .data = sv.data + start
  };
}

/**
 * Returns true if `sv` begins with `prefix`.
 *
 * A prefix longer than `sv` always returns false. An empty `prefix`
 * always returns true (every view starts with the empty view).
 */
static inline bool Psion_StringViewStartsWith(Psion_StringView sv, Psion_StringView prefix) {
  if (sv.length < prefix.length) return false;

  for (size_t i = 0; i < prefix.length; i++) {
    if (sv.data[i] != prefix.data[i]) return false;
  }

  return true;
}

/**
 * Prints `sv` to stdout followed by a newline.
 *
 * Uses "%.*s" rather than "%s" since `sv.data` is not guaranteed to be
 * null-terminated. Behavior is undefined if `sv.length` exceeds INT_MAX,
 * since printf's precision argument is an int.
 */
static inline void Psion_StringViewPrint(Psion_StringView sv) {
  printf("%.*s\n", (int)sv.length, sv.data);
}

#endif /* PSION_STRING_VIEW_H */
