/*
 * Unit tests for the utility routines (bufr2tac_utils.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

/* Not declared in bufr2tac.h, but exported by libbufr2tac. */
size_t print_synop_sec1(char **sec1, size_t lmax, struct synop_chunks *syn);

/*
 * snprintf_append() never writes beyond lmax and returns the chars really
 * written, so used never reaches lmax and lmax - used never goes round.
 */
static void test_snprintf_append(void)
{
  char b[16];
  size_t used = 0;

  memset(b, 'X', sizeof(b));
  used += snprintf_append(b, used, 8, "%s", "12345");
  CHECK(used == 5, "5 chars written");
  used += snprintf_append(b, used, 8, "%s", "67890");
  CHECK(used == 7, "truncated: only 2 more chars, room for the final 0");
  CHECK_STR(b, "1234567", "buffer content");
  CHECK(snprintf_append(b, used, 8, "%s", "abc") == 0, "full buffer: nothing written");
  CHECK(b[8] == 'X', "nothing written beyond lmax");
}

/*
 * A section printed in a buffer too small for it must stop at the end of
 * the buffer, not write beyond it.
 */
static void test_section_in_small_buffer(void)
{
  static struct synop_chunks syn;
  char b[32];
  char *c = b;
  size_t used;

  bufr2tac_clean_synop_chunks(&syn);
  syn.mask = SYNOP_SEC0 | SYNOP_SEC1;
  strcpy(syn.s0.MiMi, "AA");
  strcpy(syn.s0.MjMj, "XX");
  strcpy(syn.s1.N, "8");
  strcpy(syn.s1.dd, "27");
  strcpy(syn.s1.ff, "05");
  strcpy(syn.s1.TTT, "123");
  strcpy(syn.s1.sn1, "0");
  strcpy(syn.s1.TdTdTd, "100");
  strcpy(syn.s1.sn2, "0");
  memset(b, 'X', sizeof(b));
  used = print_synop_sec1(&c, 10, &syn);
  CHECK(used < 10, "used below lmax");
  CHECK(b[10] == 'X', "nothing written beyond lmax");
}

/*
 * Station names from BUFR are copied as valid UTF-8: UTF-8 kept, a character cut at the end
 * removed, other bytes taken as ISO 8859-1 (C1 controls as '?'), controls as blanks, and only
 * whole characters when there is no room.
 */
static void test_string_to_utf8(void)
{
  char out[80];

  CHECK_STR(string_to_utf8(out, sizeof(out), "MONA"), "MONA", "ascii");
  CHECK_STR(string_to_utf8(out, sizeof(out), "Kolgrafarfjar\xc3\xb0" "arbr\xc3"),
            "Kolgrafarfjar\xc3\xb0" "arbr", "UTF-8 character cut at the end");
  CHECK_STR(string_to_utf8(out, sizeof(out), "\xd1" "A\xd1" "A"), "\xc3\x91" "A\xc3\x91" "A", "ISO 8859-1");
  CHECK_STR(string_to_utf8(out, sizeof(out), "A\x92" "B"), "A?B", "C1 control");
  CHECK_STR(string_to_utf8(out, sizeof(out), "A\tB"), "A B", "control character");
  CHECK_STR(string_to_utf8(out, 4, "\xc3\xb1\xc3\xb1"), "\xc3\xb1", "no room, whole characters");
  CHECK_STR(string_to_utf8(out, sizeof(out), "\xe2\x82\xac"), "\xe2\x82\xac", "3 bytes");
}

/*
 * met_geo_set_position() gives the position only when latitude and longitude
 * are both known and valid; otherwise MET_GEO_MISSING and no mask bit.
 */
static void test_met_geo_set_position(void)
{
  static struct bufr2tac_subset_state s;
  struct met_geo g;

  memset(&g, 0, sizeof(g));
  s.lat = 40.5;
  s.lon = -3.25;
  s.mask = SUBSET_MASK_HAVE_LATITUDE | SUBSET_MASK_HAVE_LONGITUDE;
  met_geo_set_position(&g, &s);
  CHECK(g.lat == 40.5 && g.lon == -3.25, "known position");
  CHECK(g.mask & MET_GEO_HAVE_POSITION, "known position: mask bit");

  s.mask = SUBSET_MASK_HAVE_LATITUDE;
  met_geo_set_position(&g, &s);
  CHECK(g.lat == MET_GEO_MISSING && g.lon == MET_GEO_MISSING, "no longitude: both missing");
  CHECK((g.mask & MET_GEO_HAVE_POSITION) == 0, "no longitude: no mask bit");

  s.mask = SUBSET_MASK_HAVE_LATITUDE | SUBSET_MASK_HAVE_LONGITUDE;
  s.lat = 91.0;
  met_geo_set_position(&g, &s);
  CHECK((g.mask & MET_GEO_HAVE_POSITION) == 0, "latitude out of range");
}

/* Values of 0 08 042, years, counts... and the missing value of libbufrdeco (1.7e38) */
static void test_value_to_int(void)
{
  CHECK(bufr2tac_value_to_int(0.0) == 0, "zero");
  CHECK(bufr2tac_value_to_int(2026.0) == 2026, "a year");
  CHECK(bufr2tac_value_to_int(-12.7) == -12, "truncated towards zero, as (int)");
  CHECK(bufr2tac_value_to_int(131072.0) == 131072, "flag table value");
  CHECK(bufr2tac_value_to_int(2147483647.0) == 2147483647, "largest int");
  CHECK(bufr2tac_value_to_int(-2147483648.0) == (-2147483647 - 1), "smallest int");
  CHECK(bufr2tac_value_to_int(MISSING_REAL) == MISSING_INTEGER, "missing value");
  CHECK(bufr2tac_value_to_int(1.0e10) == MISSING_INTEGER, "too large for int");
  CHECK(bufr2tac_value_to_int(-1.0e10) == MISSING_INTEGER, "too small for int");
  CHECK(bufr2tac_value_to_int(NAN) == MISSING_INTEGER, "not a number");
}

int main(void)
{
  test_value_to_int();
  test_string_to_utf8();
  test_met_geo_set_position();
  test_snprintf_append();
  test_section_in_small_buffer();
  return unit_result();
}
