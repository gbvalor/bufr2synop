/*
 * Unit tests for the pressure descriptors (bufr2tac_x10.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

/*
 * PPPP and ppp are in tenths of hectopascal. A pressure given with more
 * resolution than 10 Pa (operator 2 07 YYY) is rounded, not truncated.
 */
static void test_pressure_rounding(void)
{
  char b[16];

  CHECK_STR(pascal_to_PPPP(b, sizeof(b), 101320.0), "0132", "1013.2 hPa");
  CHECK_STR(pascal_to_PPPP(b, sizeof(b), 101327.0), "0133", "1013.27 hPa rounded to 1013.3");
  CHECK_STR(pascal_to_PPPP(b, sizeof(b), 99960.0), "9996", "999.6 hPa");
  CHECK_STR(pascal_to_ppp(b, sizeof(b), 150.0), "015", "1.5 hPa");
  CHECK_STR(pascal_to_ppp(b, sizeof(b), -156.0), "016", "-1.56 hPa rounded to 1.6");
}

int main(void)
{
  test_pressure_rounding();
  return unit_result();
}
