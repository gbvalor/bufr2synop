/*
 * Minimal assertion helpers for the bufr2synop unit tests.
 *
 * Each test_*.c file is a standalone program: it includes this header, runs
 * its checks with the CHECK_* macros and returns unit_result() from main().
 * tests/unit/run.sh compiles and runs every test_*.c against the built
 * libraries.
 */
#ifndef BUFR2SYNOP_UNIT_H
#define BUFR2SYNOP_UNIT_H

#include <stdio.h>
#include <string.h>

static int unit_failures = 0;
static int unit_checks = 0;

/* Check that two C strings are equal. */
#define CHECK_STR(got, expected, what)                                              \
  do {                                                                              \
    const char *g_ = (got);                                                         \
    const char *e_ = (expected);                                                    \
    unit_checks++;                                                                  \
    if (g_ == NULL || strcmp(g_, e_) != 0) {                                        \
      unit_failures++;                                                              \
      fprintf(stderr, "%s:%d: FAIL %s: got \"%s\", expected \"%s\"\n", __FILE__,    \
              __LINE__, (what), g_ ? g_ : "(null)", e_);                            \
    }                                                                               \
  } while (0)

/* Check that a condition holds. */
#define CHECK(cond, what)                                                           \
  do {                                                                              \
    unit_checks++;                                                                  \
    if (!(cond)) {                                                                  \
      unit_failures++;                                                              \
      fprintf(stderr, "%s:%d: FAIL %s\n", __FILE__, __LINE__, (what));              \
    }                                                                               \
  } while (0)

static int unit_result(void)
{
  if (unit_failures) {
    fprintf(stderr, "%d of %d checks failed\n", unit_failures, unit_checks);
    return 1;
  }
  return 0;
}

#endif
