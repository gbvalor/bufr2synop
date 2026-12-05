/*
 * Unit tests for the temperature descriptors and code tables (bufr2tac_x12.c).
 */
#include "bufr2tac.h"
#include "unit.h"

/* DnDn of a dew-point depression dpd (Celsius) at T = 15 C. */
static const char *dndn(double dpd)
{
  static char b[8];
  char *r = dewpoint_depression_to_DnDn(b, sizeof(b), 288.15, 288.15 - dpd);
  return r ? r : "NULL";
}

/*
 * DnDn, code table 0777: 00-50 in tenths of degree up to 5.0 C, 51-55 not used,
 * 56-99 in whole degrees from 6 to 49 C. Values are rounded to the nearest
 * figure of the table, so 5.1-5.4 C is 50 and 5.5-5.9 C is 56.
 */
static void test_dewpoint_depression_to_DnDn(void)
{
  CHECK_STR(dndn(0.0), "00", "0.0 C");
  CHECK_STR(dndn(0.3), "03", "0.3 C, not truncated to 02");
  CHECK_STR(dndn(2.96), "30", "2.96 C rounded to 3.0");
  CHECK_STR(dndn(5.0), "50", "5.0 C");
  CHECK_STR(dndn(5.3), "50", "5.3 C, not the unused 53");
  CHECK_STR(dndn(5.4), "50", "5.4 C, not the unused 54");
  CHECK_STR(dndn(5.6), "56", "5.6 C rounded to 6");
  CHECK_STR(dndn(6.4), "56", "6.4 C");
  CHECK_STR(dndn(12.5), "63", "12.5 C rounded to 13");
  CHECK_STR(dndn(49.0), "99", "49 C");
  CHECK_STR(dndn(49.7), "99", "49.7 C, not the three figures 100");
  CHECK_STR(dndn(60.0), "//", "over 50 C");
  CHECK_STR(dewpoint_depression_to_DnDn((char[8]){0}, 8, 288.15, MISSING_REAL), "//", "Td missing");
}

/*
 * Region II, group 0EsnTgTg: the ground temperature (0 12 120) must give the
 * group even if the state of the ground E (0 20 062) is not known, with E = /.
 */
static void test_region_ii_ground_temperature(void)
{
  static struct synop_chunks syn;
  static struct bufr2tac_subset_state st;
  static struct bufr_atom_data atom;

  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  strcpy(syn.s0.A1, "2");
  atom.desc.x = 12;
  atom.desc.y = 120;
  atom.val = 268.15; /* -5.0 C */
  st.a = &atom;
  st.val = atom.val;
  syn_parse_x12(&syn, &st);
  CHECK_STR(syn.s3.XoXoXoXo, "/105", "E unknown, sn = 1, TgTg = 05");
  CHECK((syn.mask & SYNOP_SEC3) != 0, "section 3 set");
}

int main(void)
{
  test_region_ii_ground_temperature();
  test_dewpoint_depression_to_DnDn();
  return unit_result();
}
