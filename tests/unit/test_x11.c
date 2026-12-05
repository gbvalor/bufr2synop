/*
 * Unit tests for the wind descriptors and code tables (bufr2tac_x11.c).
 */
#include "bufr2tac.h"
#include "unit.h"

/*
 * tt, code table 4077: 00-60 in steps of 6 minutes up to exactly 6 hours, then
 * 61 = 6 to 7 h, ..., 66 = 11 to 12 h, 67 = 12 to 18 h, 68 = more than 18 h.
 * As 60 is exactly 6 h and 68 is "more than 18 h", each range includes its
 * upper limit. The time period is given in seconds, negative before the
 * observation (0 04 024, 0 04 025).
 */
static void test_secs_to_tt(void)
{
  char b[8];

  CHECK_STR(secs_to_tt(b, sizeof(b), 0), "00", "at observation");
  CHECK_STR(secs_to_tt(b, sizeof(b), -600), "01", "10 minutes");
  CHECK_STR(secs_to_tt(b, sizeof(b), -3600), "10", "1 hour");
  CHECK_STR(secs_to_tt(b, sizeof(b), -10800), "30", "3 hours");
  CHECK_STR(secs_to_tt(b, sizeof(b), -21600), "60", "6 hours");
  CHECK_STR(secs_to_tt(b, sizeof(b), 21600), "60", "6 hours, positive displacement");
  CHECK_STR(secs_to_tt(b, sizeof(b), -23400), "61", "6 h 30 min");
  CHECK_STR(secs_to_tt(b, sizeof(b), -7 * 3600), "61", "7 hours");
  CHECK_STR(secs_to_tt(b, sizeof(b), -9 * 3600 - 1800), "64", "9 h 30 min");
  CHECK_STR(secs_to_tt(b, sizeof(b), -12 * 3600), "66", "12 hours");
  CHECK_STR(secs_to_tt(b, sizeof(b), -13 * 3600), "67", "13 hours");
  CHECK_STR(secs_to_tt(b, sizeof(b), -18 * 3600), "67", "18 hours");
  CHECK_STR(secs_to_tt(b, sizeof(b), -24 * 3600), "68", "24 hours");
}

int main(void)
{
  test_secs_to_tt();
  return unit_result();
}
