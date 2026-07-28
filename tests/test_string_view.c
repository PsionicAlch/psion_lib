#include <string.h>

#include "test_harness.h"
#include "../psion_string_view.h"

TEST(Psion_StringViewFromCStr) {
  const char* cstr_1 = "Hello, World!";
  size_t cstr_1_len = strlen(cstr_1);
  Psion_StringView sv_1 = Psion_StringViewFromCStr(cstr_1);

  ASSERT_TRUE(sv_1.length == cstr_1_len);
  ASSERT_STR_EQUAL(cstr_1, sv_1.data, cstr_1_len);
}

TEST(Psion_StringViewFromParts) {
  const char* cstr_1 = "Goodbye, Mars!";
  size_t cstr_1_len = 7;
  Psion_StringView sv_1 = Psion_StringViewFromParts(cstr_1, cstr_1_len);

  ASSERT_TRUE(sv_1.length == cstr_1_len);
  ASSERT_STR_EQUAL(cstr_1, sv_1.data, cstr_1_len);

  const char* cstr_2 = NULL;
  size_t cstr_2_len = 13;
  Psion_StringView sv_2 = Psion_StringViewFromParts(cstr_2, cstr_2_len);

  ASSERT_TRUE(sv_2.length == 0);
}

TEST(Psion_StringViewEquals) {
  Psion_StringView sv_1 = Psion_StringViewFromCStr("Hello, World!");
  Psion_StringView sv_2 = Psion_StringViewFromCStr("Hello, World!");
  Psion_StringView sv_3 = Psion_StringViewFromCStr("Goodbye, Mars!");

  ASSERT_TRUE(Psion_StringViewEquals(sv_1, sv_2));
  ASSERT_FALSE(Psion_StringViewEquals(sv_1, sv_3));
}

TEST(Psion_StringViewSubstring) {
  Psion_StringView sv_1 = Psion_StringViewFromCStr("Hello, World!");
  Psion_StringView sv_2 = Psion_StringViewSubstring(sv_1, sv_1.length + 3, 3);
  Psion_StringView sv_3 = Psion_StringViewSubstring(sv_1, 7, sv_1.length);
  Psion_StringView sv_4 = Psion_StringViewSubstring(sv_1, 7, 6);

  ASSERT_TRUE(sv_2.length == 0);
  ASSERT_FALSE(sv_3.length == sv_1.length);
  ASSERT_TRUE(sv_3.length == 6);
  ASSERT_TRUE(sv_4.length == 6);
  ASSERT_STR_EQUAL("World!", sv_4.data, 6);
}

TEST(Psion_StringViewStartsWith) {
  Psion_StringView sv_1 = Psion_StringViewFromCStr("Hello, World!");
  Psion_StringView sv_2 = Psion_StringViewFromCStr("Goodbye, Mars!");
  Psion_StringView sv_3 = Psion_StringViewFromCStr("Hello");

  ASSERT_TRUE(Psion_StringViewStartsWith(sv_1, sv_3));
  ASSERT_FALSE(Psion_StringViewStartsWith(sv_2, sv_3));
}

int main(void) {
  RUN_TEST(Psion_StringViewFromCStr);
  RUN_TEST(Psion_StringViewFromParts);
  RUN_TEST(Psion_StringViewEquals);
  RUN_TEST(Psion_StringViewSubstring);
  RUN_TEST(Psion_StringViewStartsWith);

  PRINT_TEST_SUMMARY();

  return assertions_failed > 0 ? 1 : 0;
}
