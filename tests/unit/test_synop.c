/*
 * Unit tests for the SYNOP consistency functions (bufr2tac_synop.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

static struct synop_chunks syn;

static int omit(const char *ix, const char *ww, const char *W1, const char *W2)
{
  bufr2tac_clean_synop_chunks(&syn);
  strcpy(syn.s1.ix, ix);
  strcpy(syn.s1.ww, ww);
  strcpy(syn.s1.W1, W1);
  strcpy(syn.s1.W2, W2);
  return synop_omit_7wwW1W2(&syn);
}

/*
 * Regulation 12.2.6.2: ww 00-03 and W1, W2 0-2 have no significance, and the
 * group 7wwW1W2 is then omitted with ix = 2 (manned) or 5 (automatic), code
 * table 1860.
 */
static void test_omit_7wwW1W2(void)
{
  CHECK(omit("1", "02", "1", "0") == 1, "manned, ww 02 W1W2 10: omitted");
  CHECK_STR(syn.s1.ix, "2", "manned, ix 1 -> 2");
  CHECK(syn.s1.ww[0] == 0 && syn.s1.W1[0] == 0 && syn.s1.W2[0] == 0, "ww W1 W2 cleared");

  CHECK(omit("1", "10", "1", "0") == 0, "manned, ww 10 (mist): included");
  CHECK_STR(syn.s1.ix, "1", "manned, ix kept");
  CHECK(omit("1", "02", "3", "0") == 0, "manned, W1 3: included");

  CHECK(omit("4", "01", "2", "2") == 1, "automatic with manned tables: omitted");
  CHECK_STR(syn.s1.ix, "5", "automatic, ix 4 -> 5");

  CHECK(omit("7", "00", "0", "0") == 1, "automatic, wawa 00 Wa1Wa2 00: omitted");
  CHECK_STR(syn.s1.ix, "5", "automatic, ix 7 -> 5");
}

/*
 * Code table 4531: Wa1, Wa2 = 1 (reduced visibility) and 2 (blowing phenomena)
 * are phenomena, not states of the sky as W1, W2 = 1 and 2 of code table 4561.
 */
static void test_wa_1_and_2_are_significant(void)
{
  CHECK(omit("7", "00", "1", "0") == 0, "automatic, Wa1 1 (reduced visibility): included");
  CHECK_STR(syn.s1.ix, "7", "automatic, ix 7 kept");
  CHECK(omit("7", "02", "0", "2") == 0, "automatic, Wa2 2 (blowing phenomena): included");
}

int main(void)
{
  test_omit_7wwW1W2();
  test_wa_1_and_2_are_significant();
  return unit_result();
}
