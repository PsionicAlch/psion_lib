#ifndef PSION_STRING_H
#define PSION_STRING_H

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

typedef struct {
  size_t length;
  size_t capacity;
  char* data;
} Psion_String;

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

static inline void Psion_StringDestroy(Psion_String* s) {
  free(s->data);
  s->data = NULL;
  s->length = 0;
  s->capacity = 0;
}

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

static inline bool Psion_StringRemove(Psion_String* s, size_t start, size_t length) {
  return Psion_StringRemoveEx(s, start, length, true);
}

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

static inline bool Psion_StringTruncate(Psion_String* s, size_t new_length) {
  return Psion_StringTruncateEx(s, new_length, true);
}

static inline bool Psion_StringClearEx(Psion_String* s, bool shrink) {
  return true;
}

static inline bool Psion_StringClear(Psion_String* s) {
  return Psion_StringClearEx(s, true);
}

/* --- Read-only access / interop --- */
Psion_StringView Psion_StringAsView(Psion_String s);
const char* Psion_StringCStr(Psion_String s);
bool Psion_StringEquals(Psion_String a, Psion_String b);

#endif /* PSION_STRING_H */
