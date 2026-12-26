/*
 * Unit tests for the temperature descriptors and code tables (bufr2tac_x12.c).
 */
#include "bufr2tac_internal.h"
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
  CHECK_STR(dewpoint_depression_to_DnDn((char[8]){0}, 8, 254.15, 254.45), "00", "Td 0.3 K above T: saturation");
  CHECK_STR(dewpoint_depression_to_DnDn((char[8]){0}, 8, 254.15, 256.15), "//", "Td 2 K above T: not valid");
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

/* Feed 0 12 112 = 268.15 K (-5.0 C) after two 0 04 024 = jt, it hours, in region A1 at HH:00 */
static const char *tn(const char *A1, const char *HH, int jt, int it)
{
  static struct synop_chunks syn;
  static struct bufr2tac_subset_state st;
  static struct bufr_atom_data atom;

  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  strcpy(syn.s0.A1, A1);
  strcpy(syn.e.YYYY, "2026");
  strcpy(syn.e.MM, "12");
  strcpy(syn.e.DD, "04");
  strcpy(syn.e.HH, HH);
  strcpy(syn.e.mm, "00");
  st.jtval = jt * 3600;
  st.k_jtval = 1;
  st.itval = it * 3600;
  st.k_itval = 2;
  atom.desc.x = 12;
  atom.desc.y = 112;
  atom.val = 268.15;
  st.a = &atom;
  st.val = atom.val;
  syn_parse_x12(&syn, &st);
  return syn.s3.TnTnTn;
}

/*
 * 2snTnTnTn: periods of 12 and 24 hours, and in Region IV of 18 hours at
 * 0000 UTC (WMO-No. 306, Vol. II, 4/12.6).
 */
static void test_tn_periods(void)
{
  CHECK_STR(tn("6", "06", -12, 0), "050", "Region VI, 12 hours");
  CHECK_STR(tn("4", "00", -18, 0), "050", "Region IV at 00 UTC, 18 hours");
  CHECK_STR(tn("4", "12", -18, 0), "", "Region IV at 12 UTC, 18 hours: no");
  CHECK_STR(tn("6", "00", -18, 0), "", "Region VI, 18 hours: no");
}

/*
 * snTTT in tenths of degree Celsius. A temperature in tenths of kelvin (303.2 K for 30.0 C) must give
 * 30.0 and not 30.1, and a value out of the limits, such as 30 sent in degrees Celsius, gives nothing.
 */
static void test_kelvin_to_snTTT(void)
{
  char b[16];

  CHECK_STR(kelvin_to_snTTT(b, sizeof(b), 289.15), "0160", "16.0 C");
  CHECK_STR(kelvin_to_snTTT(b, sizeof(b), 303.2), "0300", "303.2 K is 30.0 C");
  CHECK_STR(kelvin_to_snTTT(b, sizeof(b), 263.2), "1100", "263.2 K is -10.0 C");
  CHECK(kelvin_to_snTTT(b, sizeof(b), 30.0) == NULL, "30 (degrees Celsius) rejected, not taken as 300 K");
  CHECK_STR(kelvin_to_snTTT(b, sizeof(b), 183.95), "1892", "-89.2 C, the lowest measured");
  CHECK(kelvin_to_snTTT(b, sizeof(b), 175.05) == NULL, "-98.1 C, sent by some stations when there is no data");
  CHECK_STR(dewpoint_to_snTdTdTd(b, sizeof(b), 180.15), "1930", "a dew point of -93.0 C is possible");
  CHECK(dewpoint_to_snTdTdTd(b, sizeof(b), 172.15) == NULL, "a dew point of -101 C");
}

/*
 * dT, code table 0822: 5-9 C are 5-9, 10-13 C are 0-3, 14 C or more is 4.
 * A change of less than 5 C is not reported (Regulation 12.4.7.3).
 */
static void test_temperature_change_to_dT(void)
{
  char dt[4];
  CHECK(temperature_change_to_dT(dt, sizeof(dt), 4.4) == NULL, "4.4 C is not reported");
  CHECK_STR(temperature_change_to_dT(dt, sizeof(dt), -5.0), "5", "-5 C");
  CHECK_STR(temperature_change_to_dT(dt, sizeof(dt), 9.4), "9", "9.4 C");
  CHECK_STR(temperature_change_to_dT(dt, sizeof(dt), 12.0), "2", "12 C");
  CHECK_STR(temperature_change_to_dT(dt, sizeof(dt), -20.0), "4", "14 C or more");
}

int main(void)
{
  test_temperature_change_to_dT();
  test_kelvin_to_snTTT();
  test_tn_periods();
  test_region_ii_ground_temperature();
  test_dewpoint_depression_to_DnDn();
  return unit_result();
}
