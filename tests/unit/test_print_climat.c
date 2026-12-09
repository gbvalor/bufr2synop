/*
 * Unit tests for the CLIMAT printing functions (bufr2tac_print_climat.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

/* Not declared in bufr2tac.h, but exported by libbufr2tac. */
size_t print_climat_sec4(char **sec4, size_t lmax, struct climat_chunks *cl);

/*
 * Group 4RxRxRxRxyr: a missing day of occurrence yr is "//", so the group keeps
 * its 7 characters (WMO-No. 306, FM 71, section 4).
 */
static void test_sec4_group4_without_day(void)
{
  static struct climat_chunks cl;
  char buf[128];
  char *c = buf;

  bufr2tac_clean_climat_chunks(&cl);
  cl.mask = CLIMAT_SEC4;
  strcpy(cl.s4.RxRxRxRx, "0123");

  buf[0] = '\0';
  print_climat_sec4(&c, sizeof(buf), &cl);
  CHECK_STR(buf, " 444 40123//", "4RxRxRxRxyr without yr");
}

/*
 * Group 7iyGxGxGnGn: iy is one figure and GxGx and GnGn two (hours), so the
 * group has 6 characters; a missing iy is "/" whatever iw is
 * (WMO-No. 306, FM 71, section 4 and Regulation 71.6.2).
 */
static void test_sec4_group7_missing_items(void)
{
  static struct climat_chunks cl;
  char buf[128];
  char *c = buf;

  /* iy missing, with iw of group 5 present */
  bufr2tac_clean_climat_chunks(&cl);
  cl.mask = CLIMAT_SEC4;
  strcpy(cl.s4.iw, "1");
  strcpy(cl.s4.fxfxfx, "424");
  strcpy(cl.s4.yfx, "24");
  strcpy(cl.s4.GxGx, "21");
  strcpy(cl.s4.GnGn, "09");

  buf[0] = '\0';
  print_climat_sec4(&c, sizeof(buf), &cl);
  CHECK_STR(buf, " 444 5142424 7/2109", "7iyGxGxGnGn without iy");

  /* GxGx missing */
  bufr2tac_clean_climat_chunks(&cl);
  cl.mask = CLIMAT_SEC4;
  strcpy(cl.s4.iy, "1");
  strcpy(cl.s4.GnGn, "09");

  c = buf;
  buf[0] = '\0';
  print_climat_sec4(&c, sizeof(buf), &cl);
  CHECK_STR(buf, " 444 71//09", "7iyGxGxGnGn without GxGx");
}

int main(void)
{
  test_sec4_group4_without_day();
  test_sec4_group7_missing_items();
  return unit_result();
}
