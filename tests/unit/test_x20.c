/*
 * Unit tests for the cloud, visibility and weather descriptors (bufr2tac_x20.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

/*
 * hshs, code table 1677: 00-50 in steps of 30 m up to 1500 m, 51-55 not used,
 * 56-80 in steps of 300 m from 1800 to 9000 m, 81-88 in steps of 1500 m from
 * 10500 to 21000 m and 89 more than 21000 m. A value between two heights of
 * the table is coded with the lower one (Note to the table).
 */
static void test_m_to_hh(void)
{
  char b[8];

  CHECK_STR(m_to_hh(b, sizeof(b), 20.0), "00", "less than 30 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 600.0), "20", "600 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 1500.0), "50", "1500 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 1700.0), "50", "1700 m, not 51-55");
  CHECK_STR(m_to_hh(b, sizeof(b), 1800.0), "56", "1800 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 9000.0), "80", "9000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 10000.0), "80", "10000 m, lower height is 9000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 10500.0), "81", "10500 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 12000.0), "82", "12000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 13000.0), "82", "13000 m, lower height is 12000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 21000.0), "88", "21000 m");
  CHECK_STR(m_to_hh(b, sizeof(b), 22000.0), "89", "more than 21000 m");
}

/*
 * H'H' (section 4, N'C'H'H'Ct): altitude of the upper surface of clouds below
 * the station level in hundreds of meters, 99 = 9900 m or more. 0 20 014 is
 * already the altitude above mean sea level.
 */
static void test_m_to_H1H1(void)
{
  char b[8];

  CHECK_STR(m_to_H1H1(b, sizeof(b), 30.0), "00", "30 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 700.0), "07", "700 m, not 23 of code table 1677");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 740.0), "07", "740 m rounded to 700 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 750.0), "08", "750 m rounded to 800 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 2500.0), "25", "2500 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 9900.0), "99", "9900 m");
  CHECK_STR(m_to_H1H1(b, sizeof(b), 12000.0), "99", "more than 9900 m");
}

/* Feed syn_parse_x20() with 0 20 003 = ww for a station of type (0 02 001) type */
static void feed_ww(struct synop_chunks *syn, int type, int ww)
{
  static struct bufr2tac_subset_state st;
  static struct bufr_atom_data atom;

  bufr2tac_clean_synop_chunks(syn);
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  atom.desc.x = 20;
  atom.desc.y = 3;
  atom.val = ww;
  st.a = &atom;
  st.val = ww;
  st.ival = ww;
  st.type = type;
  st.mask = SUBSET_MASK_HAVE_TYPE_STATION;
  syn_parse_x20(syn, &st);
}

/*
 * 0 20 003 = 508 (no significant phenomenon) and 509 (no observation), both
 * with present and past weather omitted: ix = 2 and 3 in a manned station,
 * 5 and 6 in an automatic one (code table 1860).
 */
static void test_ix_weather_omitted(void)
{
  static struct synop_chunks syn;

  feed_ww(&syn, 1, 508);
  CHECK_STR(syn.s1.ix, "2", "manned, 508: ix = 2");
  feed_ww(&syn, 1, 509);
  CHECK_STR(syn.s1.ix, "3", "manned, 509: ix = 3");
  feed_ww(&syn, 0, 508);
  CHECK_STR(syn.s1.ix, "5", "automatic, 508: ix = 5");
  feed_ww(&syn, 0, 509);
  CHECK_STR(syn.s1.ix, "6", "automatic, 509: ix = 6");
}

/*
 * RR, code table 3570 (group 932RR, diameter of hailstones or deposit):
 * 00-55 = 0-55 mm, 56-90 = 60-400 mm in steps of 10 mm, 91-96 = 0.1-0.6 mm,
 * 98 = more than 400 mm.
 */
static void test_m_to_RR(void)
{
  char b[8];

  CHECK_STR(m_to_RR(b, sizeof(b), 0.0), "00", "0 mm");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.0003), "93", "0.3 mm, not 03 (3 mm)");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.0006), "96", "0.6 mm");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.001), "01", "1 mm");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.055), "55", "55 mm");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.057), "55", "57 mm -> 55 mm");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.059), "56", "59 mm -> 60 mm, not 55");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.124), "62", "124 mm -> 120 mm");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.400), "90", "400 mm");
  CHECK_STR(m_to_RR(b, sizeof(b), 0.500), "98", "more than 400 mm, not 99");
}

/*
 * Region IV, group 0CsDLDMDH: 0 20 055 (state of sky in tropics) gives Cs and
 * the directions of cloud drift DL, DM, DH already decoded go to their places.
 */
static void test_region_iv_0CsDLDMDH(void)
{
  static struct synop_chunks syn;
  static struct bufr2tac_subset_state st;
  static struct bufr_atom_data atom;

  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  strcpy(syn.s0.A1, "4");
  strcpy(syn.s3.Dl, "2");
  strcpy(syn.s3.Dm, "4");
  strcpy(syn.s3.Dh, "6");
  atom.desc.x = 20;
  atom.desc.y = 55;
  atom.val = 3;
  st.a = &atom;
  st.val = 3;
  st.ival = 3;
  syn_parse_x20(&syn, &st);
  CHECK_STR(syn.s3.XoXoXoXo, "3246", "Cs DL DM DH in their places");
}

#define MISSING20 (-999.0)

/* Feed syn_parse_x20() with 0 20 y = val, keeping syn and the state; val < -900 means missing */
static void feed20(struct synop_chunks *syn, struct bufr2tac_subset_state *st, int y, double val)
{
  static struct bufr_atom_data atom;

  memset(&atom, 0, sizeof(atom));
  atom.desc.x = 20;
  atom.desc.y = y;
  if (val < -900.0)
    atom.mask |= DESCRIPTOR_VALUE_MISSING;
  atom.val = val;
  st->a = &atom;
  st->val = val;
  st->ival = (int)val;
  syn_parse_x20(syn, st);
}

/* Number of valid groups 9SpSpspsp of section 3, the last one in g */
static size_t valid_d9(const struct synop_chunks *syn, char *g)
{
  size_t i, n = 0;

  g[0] = '\0';
  for (i = 0; i < syn->s3.d9.n; i++)
    if (syn->s3.d9.misc[i].SpSp[0] && syn->s3.d9.misc[i].spsp[0]) {
      sprintf(g, "%s%s", syn->s3.d9.misc[i].SpSp, syn->s3.d9.misc[i].spsp);
      n++;
    }
  return n;
}

/*
 * Region VI, sequence 3 02 066 (B/C1.9.6.1.4 and B/C1.9.6.1.5): hailstones
 * <0 20 066, 0 20 027> give 932RR and the frozen deposit <0 20 021, 0 20 067,
 * 0 20 027> gives 934RR-937RR, only when 0 20 027 says that it was observed
 * (bit 1, at the time of observation, or bit 3, in the period of past weather).
 */
static void test_dangerous_phenomena(void)
{
  static struct synop_chunks syn;
  static struct bufr2tac_subset_state st;
  char g[16];

  /* Glaze of 4 mm at the time of observation, no hail */
  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  strcpy(syn.s0.A1, "6");
  feed20(&syn, &st, 66, 0.0);
  feed20(&syn, &st, 27, 0.0);          /* hail did not occur */
  feed20(&syn, &st, 21, 1 << (30 - 15)); /* glaze */
  feed20(&syn, &st, 67, 0.004);
  feed20(&syn, &st, 27, 1 << (9 - 1));
  CHECK(valid_d9(&syn, g) == 1, "Region VI: only one group");
  CHECK_STR(g, "93404", "Region VI: glaze of 4 mm");

  /* Hail of 12 mm in the period of past weather, no deposit */
  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  strcpy(syn.s0.A1, "6");
  feed20(&syn, &st, 66, 0.012);
  feed20(&syn, &st, 27, 1 << (9 - 3));
  feed20(&syn, &st, 21, MISSING20);
  feed20(&syn, &st, 67, MISSING20);
  feed20(&syn, &st, 27, MISSING20);
  CHECK(valid_d9(&syn, g) == 1, "Region VI: hail kept after a missing deposit");
  CHECK_STR(g, "93212", "Region VI: hail of 12 mm");

  /* Region I: 0 20 066 = 0 and 0 20 067 = 0, both not observed */
  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  strcpy(syn.s0.A1, "1");
  feed20(&syn, &st, 66, 0.0);
  feed20(&syn, &st, 27, 0.0);
  feed20(&syn, &st, 21, MISSING20);
  feed20(&syn, &st, 67, 0.0);
  feed20(&syn, &st, 27, 0.0);
  CHECK(valid_d9(&syn, g) == 0, "Region I: no 93200 when hail did not occur");
}

/*
 * Nh comes only from the first 0 20 011, the one of sequence 3 02 004 (B/C1.4.4.3). Later layers coded
 * with 0 08 002 = 7 or 8, or missing, must not change it, and a missing Nh stays unknown.
 */
static void test_nh_first_only(void)
{
  static struct synop_chunks syn;
  static struct bufr2tac_subset_state st;

  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  st.clayer = 7;
  feed20(&syn, &st, 11, 5.0);
  st.clayer = 8;
  feed20(&syn, &st, 11, 2.0);
  CHECK_STR(syn.s1.Nh, "5", "Nh of 3 02 004 kept after a middle layer");

  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  feed20(&syn, &st, 11, MISSING20);
  feed20(&syn, &st, 11, 8.0);
  CHECK_STR(syn.s1.Nh, "/", "missing Nh of 3 02 004 not filled by a later layer");
}

/*
 * 0 20 011 = 9 is the sky obscured (9 of code table 2700). 10 (sky partially obscured), 11-13
 * (scattered, broken, few) and 14 (reserved) have no figure in code table 2700, so they are /.
 */
static void test_cloud_amount_without_figure(void)
{
  static struct synop_chunks syn;
  static struct bufr2tac_subset_state st;
  static const int v[] = {10, 11, 12, 13, 14};
  size_t i;

  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  feed20(&syn, &st, 11, 9.0);
  CHECK_STR(syn.s1.Nh, "9", "9: sky obscured");
  for (i = 0; i < sizeof(v) / sizeof(v[0]); i++) {
    bufr2tac_clean_synop_chunks(&syn);
    memset(&st, 0, sizeof(st));
    feed20(&syn, &st, 11, v[i]);
    CHECK_STR(syn.s1.Nh, "/", "10-14: Nh = /");
    st.clayer = 1;
    feed20(&syn, &st, 11, v[i]);
    CHECK_STR(syn.s3.nub[0].Ns, "/", "10-14: Ns = /");
  }
}

/*
 * VV at sea, decile 90-99 of code table 4377 (Regulation 12.2.1.3.2). A
 * visibility between two distances is coded with the lower one.
 */
static void test_vism_to_VV_sea(void)
{
  char vv[4];
  CHECK_STR(vism_to_VV_sea(vv, sizeof(vv), 30.0), "90", "less than 50 m");
  CHECK_STR(vism_to_VV_sea(vv, sizeof(vv), 50.0), "91", "50 m");
  CHECK_STR(vism_to_VV_sea(vv, sizeof(vv), 1500.0), "94", "1.5 km is 1 km");
  CHECK_STR(vism_to_VV_sea(vv, sizeof(vv), 10000.0), "97", "10 km");
  CHECK_STR(vism_to_VV_sea(vv, sizeof(vv), 49000.0), "98", "49 km is 20 km");
  CHECK_STR(vism_to_VV_sea(vv, sizeof(vv), 60000.0), "99", "50 km or more");
}

int main(void)
{
  test_vism_to_VV_sea();
  test_cloud_amount_without_figure();
  test_nh_first_only();
  test_dangerous_phenomena();
  test_region_iv_0CsDLDMDH();
  test_m_to_RR();
  test_ix_weather_omitted();
  test_m_to_hh();
  test_m_to_H1H1();
  return unit_result();
}
