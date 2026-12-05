/*
 * Unit tests for the precipitation and snow descriptors (bufr2tac_x13.c).
 */
#include "bufr2tac.h"
#include "unit.h"

/*
 * ss, code table 3870: 91-96 = 1-6 mm, 01-55 = 10-550 mm in steps of 10 mm,
 * 56-90 = 600-4000 mm in steps of 100 mm, 97 = less than 1 mm, 98 = more than
 * 4000 mm. 0 13 118 is in m with a resolution of 1 mm; -0.001 m is a little
 * snow (less than 0.5 mm) and -0.002 m snow cover not continuous.
 */
static void test_recent_snow_to_ss(void)
{
  char b[8];

  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.0), "00", "0 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), -0.001), "97", "a little snow, less than 0.5 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), -0.002), "97", "snow cover not continuous");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.003), "93", "3 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.006), "96", "6 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.008), "01", "8 mm -> 10 mm, not 00");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.014), "01", "14 mm -> 10 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.016), "02", "16 mm -> 20 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.550), "55", "550 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.570), "55", "570 mm -> 550 mm, not 57 (700 mm)");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.580), "56", "580 mm -> 600 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 0.640), "56", "640 mm -> 600 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 4.000), "90", "4000 mm");
  CHECK_STR(recent_snow_to_ss(b, sizeof(b), 4.100), "98", "more than 4000 mm");
}

int main(void)
{
  test_recent_snow_to_ss();
  return unit_result();
}
