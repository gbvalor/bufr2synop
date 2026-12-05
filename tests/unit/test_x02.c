/*
 * Unit tests for the instrumentation descriptors (bufr2tac_x02.c).
 */
#include "bufr2tac.h"
#include "unit.h"

/*
 * rara, common code table C-2: the alphanumeric codes report the last 2
 * figures of the BUFR code table 0 02 011 (Note 3), and the figures "Not
 * available" for them are coded as //.
 */
static void test_radiosonde_to_rara(void)
{
  char b[4];

  CHECK_STR(radiosonde_to_rara(b, sizeof(b), 7), "07", "iMet-1-AB");
  CHECK_STR(radiosonde_to_rara(b, sizeof(b), 141), "41", "Vaisala RS41, 141 -> 41");
  CHECK_STR(radiosonde_to_rara(b, sizeof(b), 100), "//", "100, BUFR only");
  CHECK_STR(radiosonde_to_rara(b, sizeof(b), 104), "//", "104, BUFR only");
  CHECK_STR(radiosonde_to_rara(b, sizeof(b), 191), "//", "NCAR dropsonde NRD41, not available");
  CHECK_STR(radiosonde_to_rara(b, sizeof(b), 197), "97", "197 -> 97");
  CHECK_STR(radiosonde_to_rara(b, sizeof(b), 230), "//", "200-254, BUFR only");
}

/* Feed temp_parse_x02() with 0 02 003 = val and return a4 */
static const char *a4(int val)
{
  static struct temp_chunks t;
  static struct bufr2tac_subset_state st;
  static struct bufr_atom_data atom;

  memset(&t, 0, sizeof(t));
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  atom.desc.x = 2;
  atom.desc.y = 3;
  atom.val = val;
  st.a = &atom;
  st.val = val;
  st.ival = val;
  temp_parse_x02(&t, &st);
  return t.b.s1.a4;
}

/*
 * a4, code table 0265, from BUFR code table 0 02 003: 0-3 the same, 4-7 plus
 * one, 14 (pressure element failed during ascent) is 4, and RASS, sodar and
 * lidar (8-10) have no figure.
 */
static void test_a4(void)
{
  CHECK_STR(a4(3), "3", "radar");
  CHECK_STR(a4(7), "8", "satellite navigation");
  CHECK_STR(a4(14), "4", "pressure element failed, not 9 (reserved)");
  CHECK_STR(a4(9), "/", "sodar, no figure");
}

/*
 * iw, code table 1855, from 0 02 002: bit 1 (8) certified instruments, bit 2
 * (4) knots. 0 = estimated m/s, 1 = anemometer m/s, 3 = estimated knots, 4 =
 * anemometer knots. km/h (2) has no iw.
 */
static void test_wind_instrument_to_iw(void)
{
  char b[4];

  strcpy(b, "/");
  CHECK_STR(wind_instrument_to_iw(b, sizeof(b), 0), "0", "estimated, m/s");
  CHECK_STR(wind_instrument_to_iw(b, sizeof(b), 8), "1", "anemometer, m/s");
  CHECK_STR(wind_instrument_to_iw(b, sizeof(b), 4), "3", "estimated, knots, not 4");
  CHECK_STR(wind_instrument_to_iw(b, sizeof(b), 12), "4", "anemometer, knots");
  strcpy(b, "/");
  CHECK_STR(wind_instrument_to_iw(b, sizeof(b), 2), "/", "km/h, no iw");
}

int main(void)
{
  test_wind_instrument_to_iw();
  test_radiosonde_to_rara();
  test_a4();
  return unit_result();
}
