#ifndef PSION_STRING_H
#define PSION_STRING_H

#include <string.h>
#include <stdlib.h>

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

  if (!cstr) {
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

#endif /* PSION_STRING_H */
