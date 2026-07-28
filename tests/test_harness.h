#ifndef PSION_TEST_HARNESS_H
#define PSION_TEST_HARNESS_H

#include <stdint.h>
#include <stdio.h>

static uint16_t assertions_ran = 0;
static uint16_t assertions_failed = 0;

#define TEST(name) static void Test_##name(void)

#define ASSERT_TRUE(cond) do {                                                              \
                            assertions_ran++;                                               \
                            if (!(cond)) {                                                  \
                              assertions_failed++;                                          \
                              printf("NOT FALSE: %s\t%s:%d\n", #cond, __FILE__, __LINE__);  \
                            }                                                               \
                          } while(0)                                                      

#define RUN_TEST(name) Test_##name()

#define PRINT_TEST_SUMMARY() printf("%u of %u assertions failed.\n", (unsigned)assertions_failed, (unsigned)assertions_ran)

#endif /* PSION_TEST_HARNESS_H */
