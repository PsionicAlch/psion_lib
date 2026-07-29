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

static inline void Psion_StringDestroy(Psion_String *s) {
  free(s->data);
  s->data = NULL;
  s->length = 0;
  s->capacity = 0;
}

static inline bool Psion_StringReserve(Psion_String *s, size_t min_capacity) {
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

static inline bool Psion_StringShrinkToFit(Psion_String *s) {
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

/* --- Append --- */
void Psion_StringAppendCStr(Psion_String *s, const char *cstr);
void Psion_StringAppendView(Psion_String *s, Psion_StringView sv);
void Psion_StringAppendChar(Psion_String *s, char c);

/* --- Prepend --- */
void Psion_StringPrependCStr(Psion_String *s, const char *cstr);
void Psion_StringPrependView(Psion_String *s, Psion_StringView sv);
void Psion_StringPrependChar(Psion_String *s, char c);

/* --- Removal --- */
void Psion_StringRemove(Psion_String *s, size_t start, size_t length);
void Psion_StringRemoveEx(Psion_String *s, size_t start, size_t length, bool shrink);

void Psion_StringTruncate(Psion_String *s, size_t new_length);
void Psion_StringTruncateEx(Psion_String *s, size_t new_length, bool shrink);

void Psion_StringClear(Psion_String *s);           // length = 0, keeps capacity
void Psion_StringClearEx(Psion_String *s, bool shrink);

/* --- Read-only access / interop --- */
Psion_StringView Psion_StringAsView(Psion_String s);
const char      *Psion_StringCStr(Psion_String s);
bool             Psion_StringEquals(Psion_String a, Psion_String b);

#endif /* PSION_STRING_H */
