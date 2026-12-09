/*
 * Unit tests for the location descriptors (bufr2tac_x07.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

/*
 * eC, code table 1004: 1 = 45 degrees or more, 2 = about 30, 3 = about 20,
 * ..., 8 = about 6 and 9 = less than 5. An angle is coded with the nearest one.
 */
static void test_grad_to_ec(void)
{
  char b[4];

  CHECK_STR(grad_to_ec(b, sizeof(b), 4.0), "9", "less than 5");
  CHECK_STR(grad_to_ec(b, sizeof(b), 20.0), "3", "about 20");
  CHECK_STR(grad_to_ec(b, sizeof(b), 30.0), "2", "about 30");
  CHECK_STR(grad_to_ec(b, sizeof(b), 37.0), "2", "37, nearer to 30");
  CHECK_STR(grad_to_ec(b, sizeof(b), 42.0), "1", "42, nearer to 45, not 0 (tops not visible)");
  CHECK_STR(grad_to_ec(b, sizeof(b), 60.0), "1", "45 or more");
}

int main(void)
{
  test_grad_to_ec();
  return unit_result();
}
