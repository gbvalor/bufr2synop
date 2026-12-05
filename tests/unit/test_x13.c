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

/*
 * R1R1R1R1 of CLIMAT, code table 3596: 0000 no precipitation, then whole mm up
 * to 8899 (8899 mm or more), and 9999 more than zero and less than 1 mm.
 * 0 13 060 = -0.1 kg m-2 is a trace.
 */
static void test_prec_to_RRRR(void)
{
  char b[8];

  CHECK_STR(prec_to_RRRR(b, sizeof(b), 0.0), "0000", "no precipitation");
  CHECK_STR(prec_to_RRRR(b, sizeof(b), -0.1), "9999", "trace");
  CHECK_STR(prec_to_RRRR(b, sizeof(b), 0.3), "9999", "0.3 mm, not 0000");
  CHECK_STR(prec_to_RRRR(b, sizeof(b), 0.9), "9999", "0.9 mm, less than 1 mm");
  CHECK_STR(prec_to_RRRR(b, sizeof(b), 1.0), "0001", "1 mm");
  CHECK_STR(prec_to_RRRR(b, sizeof(b), 123.4), "0123", "123.4 mm");
  CHECK_STR(prec_to_RRRR(b, sizeof(b), 9000.0), "8899", "8899 mm or more");
}

/*
 * yr of CLIMAT group 4RxRxRxRxyryr: day of the highest daily precipitation,
 * with 50 added when it occurred on more than one day (0 08 053 = 1).
 */
static void test_climat_yr_more_days(void)
{
  static struct climat_chunks c;
  static struct bufr2tac_subset_state st;
  static struct bufr_atom_data atom;

  memset(&c, 0, sizeof(c));
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  atom.desc.x = 13;
  atom.desc.y = 52; /* 0 13 052 highest daily amount of precipitation */
  atom.val = 25.0;
  st.a = &atom;
  st.val = 25.0;
  st.day = 12;

  st.more_days = 0;
  climat_parse_x13(&c, &st);
  CHECK_STR(c.s4.yr, "12", "on one day only");

  st.more_days = 1;
  climat_parse_x13(&c, &st);
  CHECK_STR(c.s4.yr, "62", "on more than one day, 50 added");

  st.more_days = -1; /* 0 08 053 missing */
  climat_parse_x13(&c, &st);
  CHECK_STR(c.s4.yr, "12", "qualifier missing, no 50 added");

  st.more_days = 0; /* day 0: no day, as in a month without rain */
  st.day = 0;
  atom.val = st.val = 0.0;
  climat_parse_x13(&c, &st);
  CHECK_STR(c.s4.yr, "//", "day 0, no day");
}

/* A precipitation is 0 or more, or a trace (-0.1, BUFR Table B, class 13, Note 1). */
static void test_precipitation_is_valid(void)
{
  CHECK(precipitation_is_valid(0.0) == 1, "0 mm");
  CHECK(precipitation_is_valid(12.3) == 1, "12.3 mm");
  CHECK(precipitation_is_valid(-0.1) == 1, "trace");
  CHECK(precipitation_is_valid(-0.2) == 0, "-0.2 not valid");
}

/* 0 13 023 = trace in Region II gives 7R24R24R24R24 = 79999. */
static void test_trace_24_hours(void)
{
  static struct synop_chunks syn;
  static struct bufr2tac_subset_state st;
  static struct bufr_atom_data atom;

  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  strcpy(syn.s0.A1, "2");
  strcpy(syn.e.HH, "00");
  strcpy(syn.e.mm, "00");
  atom.desc.x = 13;
  atom.desc.y = 23;
  atom.val = -0.1;
  st.a = &atom;
  st.val = -0.1;
  syn_parse_x13(&syn, &st);
  CHECK_STR(syn.s3.RRRR24, "9999", "trace in 24 hours");
}

/* hour_rounded() gives the same hour as GG of the report, also at xx:30. */
static void test_hour_rounded_as_GG(void)
{
  static struct synop_chunks syn;

  bufr2tac_clean_synop_chunks(&syn);
  strcpy(syn.e.YYYY, "2026");
  strcpy(syn.e.MM, "12");
  strcpy(syn.e.DD, "04");
  strcpy(syn.e.HH, "11");
  strcpy(syn.e.mm, "30");
  synop_YYYYMMDDHHmm_to_YYGG(&syn);
  CHECK_STR(syn.s0.GG, "11", "GG at 11:30");
  CHECK(hour_rounded(&syn) == 11, "hour_rounded at 11:30 as GG");
  strcpy(syn.e.mm, "31");
  synop_YYYYMMDDHHmm_to_YYGG(&syn);
  CHECK_STR(syn.s0.GG, "12", "GG at 11:31");
  CHECK(hour_rounded(&syn) == 12, "hour_rounded at 11:31 as GG");
}

int main(void)
{
  test_hour_rounded_as_GG();
  test_precipitation_is_valid();
  test_trace_24_hours();
  test_climat_yr_more_days();
  test_prec_to_RRRR();
  test_recent_snow_to_ss();
  return unit_result();
}
