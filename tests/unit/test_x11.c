/*
 * Unit tests for the wind descriptors and code tables (bufr2tac_x11.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

static struct synop_chunks syn;
static struct bufr2tac_subset_state st;
static struct bufr_atom_data atom;

/* Feed syn_parse_x11() with descriptor 0 11 yyy and value val, with indicator iw. */
static void feed_wind(const char *iw, int y, double val)
{
  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  strcpy(syn.s0.iw, iw);
  atom.desc.x = 11;
  atom.desc.y = y;
  atom.val = val;
  st.a = &atom;
  st.val = val;
  st.ival = (int)val;
  st.itval = -600; /* for gusts: 10 minutes before the observation, group 910ff */
  syn_parse_x11(&syn, &st);
}

/*
 * iw, code table 1855: 0 and 1 are m/s (estimated, anemometer), 3 and 4 knots
 * (estimated, anemometer). 0 11 002 is in m/s and 0 11 084 in knots, so the
 * speed must be converted when the units of iw are the other ones. When iw is
 * not known yet, the speed is kept in m/s, as iw is then set to 1.
 */
static void test_wind_speed_units(void)
{
  /* 0 11 002, 10 m/s = 19.4 kt */
  feed_wind("0", 2, 10.0);
  CHECK_STR(syn.s1.ff, "10", "11002 with iw=0 (m/s, estimated)");
  feed_wind("1", 2, 10.0);
  CHECK_STR(syn.s1.ff, "10", "11002 with iw=1 (m/s, anemometer)");
  feed_wind("3", 2, 10.0);
  CHECK_STR(syn.s1.ff, "19", "11002 with iw=3 (knots, estimated)");
  feed_wind("4", 2, 10.0);
  CHECK_STR(syn.s1.ff, "19", "11002 with iw=4 (knots, anemometer)");
  feed_wind("/", 2, 10.0);
  CHECK_STR(syn.s1.ff, "10", "11002 with iw not known");

  /* 0 11 084, 20 kt = 10.3 m/s */
  feed_wind("0", 84, 20.0);
  CHECK_STR(syn.s1.ff, "10", "11084 with iw=0 (m/s, estimated)");
  feed_wind("1", 84, 20.0);
  CHECK_STR(syn.s1.ff, "10", "11084 with iw=1 (m/s, anemometer)");
  feed_wind("3", 84, 20.0);
  CHECK_STR(syn.s1.ff, "20", "11084 with iw=3 (knots, estimated)");
  feed_wind("4", 84, 20.0);
  CHECK_STR(syn.s1.ff, "20", "11084 with iw=4 (knots, anemometer)");
  feed_wind("/", 84, 20.0);
  CHECK_STR(syn.s1.ff, "10", "11084 with iw not known");

  /* gusts, 910ff: 0 11 041 in m/s, 0 11 086 in knots */
  feed_wind("3", 41, 15.0);
  CHECK_STR(syn.s3.d9.misc[0].spsp, "29", "11041 gust 15 m/s with iw=3");
  feed_wind("0", 86, 30.0);
  CHECK_STR(syn.s3.d9.misc[0].spsp, "15", "11086 gust 30 kt with iw=0");
}

/*
 * Speeds in knots (0 11 084, 0 11 086) must be checked against the maximum
 * valid speed converted to knots (BUFR2TAC_MAX_WIND_SPEED is in m/s), not
 * divided by the conversion factor (which gave 77 kt for 150 m/s).
 */
static void test_wind_speed_limit_in_knots(void)
{
  feed_wind("4", 84, 100.0);
  CHECK_STR(syn.s1.ff, "99", "11084 100 kt accepted, ff = 99");
  CHECK_STR(syn.s1.fff, "100", "11084 100 kt accepted, 00fff");
  feed_wind("4", 86, 90.0);
  CHECK_STR(syn.s3.d9.misc[0].spsp, "90", "11086 gust 90 kt accepted");
}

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

/* Feed one more gust of 10 minutes (group 910ff), keeping syn and the state */
static void feed_gust10(int y, double val)
{
  memset(&atom, 0, sizeof(atom));
  atom.desc.x = 11;
  atom.desc.y = y;
  atom.val = val;
  st.a = &atom;
  st.val = val;
  st.ival = (int)val;
  st.itval = -600;
  syn_parse_x11(&syn, &st);
}

/*
 * Only one group 910ff, for the first gust of 10 minutes, whether it comes in
 * m/s (0 11 041) or in knots (0 11 086), and SnSn is set to 910.
 */
static void test_one_gust_10_minutes(void)
{
  feed_wind("4", 86, 30.0);
  CHECK(syn.s3.d9.n == 1, "0 11 086: one group");
  CHECK_STR(syn.s3.d9.misc[0].SpSp, "910", "0 11 086: 910");
  CHECK(st.SnSn == 910, "0 11 086: SnSn = 910");
  feed_gust10(86, 35.0);
  CHECK(syn.s3.d9.n == 1, "second 0 11 086 for 10 minutes: not added");
  feed_gust10(41, 20.0);
  CHECK(syn.s3.d9.n == 1, "0 11 041 after 0 11 086 for 10 minutes: not added");
  CHECK_STR(syn.s3.d9.misc[0].spsp, "30", "first gust kept");
}

int main(void)
{
  test_one_gust_10_minutes();
  test_secs_to_tt();
  test_wind_speed_units();
  test_wind_speed_limit_in_knots();
  return unit_result();
}
