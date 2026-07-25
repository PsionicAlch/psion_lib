#ifndef PSION_LIB_STRING_VIEW
#define PSION_LIB_STRING_VIEW

#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

typedef struct {
  const char* data;
  size_t length;
} psion_StringView;

static inline psion_StringView sv_from_cstr(const char* cstr) {
  return (psion_StringView) {
    .data = cstr,
    .length = strlen(cstr)
  };
}

static inline psion_StringView sv_from_parts(const char* data, size_t length) {
  psion_StringView sv = {
    .data = data,
    .length = 0
  };

  if (data == NULL) return sv;

  sv.length = length;

  return sv;
}

static inline bool sv_equals(psion_StringView a, psion_StringView b) {
  if (a.length != b.length) {
    return false;
  }

  for (size_t i = 0; i < a.length; i++) {
    if (a.data[i] != b.data[i]) return false;
  }

  return true;
}

static inline psion_StringView sv_substring(psion_StringView sv, size_t start, size_t length) {
  if (start >= sv.length) {
    return (psion_StringView) {
      .data = sv.data + sv.length,
      .length = 0
    };
  }

  size_t remaining - sv.length - start;
  size_t actual = (length < remaining) ? length : remaining;

  return (psion_StringView) {
    .data = sv.data + start,
    .length = actual
  };
}

static inline bool sv_starts_with(psion_StringView sv, psion_StringView prefix) {
  if (sv.length < prefix.length) return false;

  for (size_t i = 0; i < prefix.length; i++) {
    if (sv.data[i] != prefix.data[i]) return false;
  }

  return true;
}

static inline void sv_print(psion_StringView sv) {
  printf("%.*s\n", (int)sv.length, sv.data);
}
