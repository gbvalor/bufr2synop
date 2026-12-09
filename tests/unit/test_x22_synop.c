/*
 * Unit tests for the SHIP/SYNOP oceanographic descriptors (bufr2tac_x22.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

static struct synop_chunks syn;
static struct bufr2tac_subset_state st;
static struct bufr_atom_data atom;

/* Feed syn_parse_x22() with descriptor 0 22 yyy; val < -900 means missing. */
static void feed(int y, double val)
{
  memset(&atom, 0, sizeof(atom));
  atom.desc.f = 0;
  atom.desc.x = 22;
  atom.desc.y = y;
  if (val < -900.0)
    atom.mask |= DESCRIPTOR_VALUE_MISSING;
  atom.val = val;
  st.a = &atom;
  st.val = val;
  st.ival = (int)val;
  syn_parse_x22(&syn, &st);
}

static void reset(void)
{
  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  syn.mask = SYNOP_SEC0;
}

static const char *sec2(void)
{
  static char buf[256];
  char *c = buf;
  buf[0] = '\0';
  print_synop_sec2(&c, sizeof(buf), &syn);
  return buf;
}

#define MISSING (-999.0)

/* Wave heights in units of 0.5 m, rounded to the nearest unit. */
static void test_m_to_HwHw(void)
{
  char b[8];
  CHECK_STR(m_to_HwHw(b, sizeof(b), 0.0), "00", "calm");
  CHECK_STR(m_to_HwHw(b, sizeof(b), 1.2), "02", "1.2 m -> 1.0 m");
  CHECK_STR(m_to_HwHw(b, sizeof(b), 1.3), "03", "1.3 m -> 1.5 m");
  CHECK_STR(m_to_HwHw(b, sizeof(b), 3.0), "06", "3.0 m");
  CHECK_STR(m_to_HwHw(b, sizeof(b), 60.0), "99", "clamped to two figures");
}

/*
 * Instrumental waves <3 02 021> go to 1PwaPwaHwaHwa and 70HwaHwaHwa
 * (B/C10.6.2, Regulations 12.3.3.2 and 12.3.3.5). Data of the ENMI SHIP of the
 * regression suite: 0 22 011 = 4 s, 0 22 021 = 3.0 m, all the rest missing.
 */
static void test_instrumental_waves(void)
{
  reset();
  feed(1, MISSING);  /* 0 22 001 direction of waves */
  feed(11, 4.0);     /* 0 22 011 period of waves */
  feed(21, 3.0);     /* 0 22 021 height of waves */
  feed(2, MISSING);  /* 0 22 002 direction of wind waves */
  feed(12, MISSING); /* 0 22 012 period of wind waves */
  feed(22, MISSING); /* 0 22 022 height of wind waves */
  CHECK_STR(sec2(), " 222// 10406 70030", "instrumental waves in groups 1 and 70");
}

/* Wind waves <0 22 002, 0 22 012, 0 22 022> go to 2PwPwHwHw (B/C10.6.3, 12.3.3.3). */
static void test_wind_waves(void)
{
  reset();
  feed(1, MISSING);
  feed(11, MISSING);
  feed(21, MISSING);
  feed(2, 270.0);
  feed(12, 5.0);
  feed(22, 1.3);
  CHECK_STR(sec2(), " 222// 20503", "wind waves in group 2, 1.3 m rounded to 03");
}

/*
 * The direction of the instrumental waves (0 22 001) has no TAC group: it must
 * not take the place of the first swell (Regulations 12.3.4.2 and 12.3.4.3).
 */
static void test_swell_not_displaced_by_wave_direction(void)
{
  reset();
  feed(1, 200.0);    /* direction of waves: no TAC group */
  feed(11, 6.0);
  feed(21, 1.0);
  feed(3, 300.0);    /* first swell */
  feed(13, 9.0);
  feed(23, 2.0);
  feed(3, 180.0);    /* second swell */
  feed(13, 12.0);
  feed(23, 1.5);
  /* 70HwaHwaHwa goes after 5Pw2Pw2Hw2Hw2 in the FM 13 symbolic form */
  CHECK_STR(sec2(), " 222// 10602 33018 40904 51203 70010",
            "swells in dw1dw1 and dw2dw2, not displaced by 0 22 001");
}

/* With a calm sea (1PwaPwaHwaHwa = 10000) there is no 70HwaHwaHwa (12.3.3.5 (a)). */
static void test_calm_sea_no_group_70(void)
{
  reset();
  feed(11, 0.0);
  feed(21, 0.0);
  CHECK_STR(sec2(), " 222// 10000", "no 70HwaHwaHwa with a calm sea");
}

/*
 * vs, code table 4451: ship's speed in knots (0, 1-5, 6-10, ..., 36-40, over 40)
 * or in km/h (0, 1-10, 11-19, 20-28, 29-37, 38-47, 48-56, 57-65, 66-75, over 75).
 */
static void test_ms_to_vs(void)
{
  char b[4];
  CHECK_STR(ms_to_vs(b, sizeof(b), 0.0, "4"), "0", "stationary");
  CHECK_STR(ms_to_vs(b, sizeof(b), 2.0, "4"), "1", "2 m/s = 4 knots");
  CHECK_STR(ms_to_vs(b, sizeof(b), 7.0, "4"), "3", "7 m/s = 14 knots");
  CHECK_STR(ms_to_vs(b, sizeof(b), 20.0, "3"), "8", "20 m/s = 39 knots");
  CHECK_STR(ms_to_vs(b, sizeof(b), 25.0, "4"), "9", "25 m/s = 49 knots, over 40");
  CHECK_STR(ms_to_vs(b, sizeof(b), 7.0, "1"), "3", "7 m/s = 25 km/h");
  CHECK_STR(ms_to_vs(b, sizeof(b), 3.0, "1"), "2", "3 m/s = 11 km/h");
  CHECK_STR(ms_to_vs(b, sizeof(b), 25.0, "1"), "9", "25 m/s = 90 km/h, over 75");
}

/* Ds, code table 0700: 0 01 012 = 0 is stationary and 509 is unknown (Ds = 9). */
static void test_Ds(void)
{
  char b[4];
  CHECK_STR(grad_to_D(b, sizeof(b), 0.0), "0", "stationary");
  CHECK_STR(grad_to_D(b, sizeof(b), 135.0), "3", "SE");
  CHECK_STR(grad_to_D(b, sizeof(b), 360.0), "8", "N");
  CHECK_STR(grad_to_D(b, sizeof(b), 509.0), "9", "unknown");
}

int main(void)
{
  test_ms_to_vs();
  test_Ds();
  test_m_to_HwHw();
  test_instrumental_waves();
  test_wind_waves();
  test_swell_not_displaced_by_wave_direction();
  test_calm_sea_no_group_70();
  return unit_result();
}
