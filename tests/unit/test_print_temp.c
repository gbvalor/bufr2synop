/*
 * Unit tests for the TEMP functions (bufr2tac_temp.c, bufr2tac_print_temp.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

static struct temp_chunks t;

/* Set the standard level i of Part C (0 = 70 hPa ...) */
static void set_c_level(int i, const char *PnPn, const char *wind)
{
  strcpy(t.c.s2.std[i].PnPn, PnPn);
  strcpy(t.c.s2.std[i].hnhnhn, "999");
  strcpy(t.c.s2.std[i].TnTnTan, "555");
  strcpy(t.c.s2.std[i].DnDn, "//");
  strcpy(t.c.s2.std[i].dndnfnfnfn, wind);
}

static const char *c_sec2(void)
{
  static char buf[256];
  char *c = buf;
  buf[0] = '\0';
  print_temp_c_sec2(&c, sizeof(buf), &t);
  return buf;
}

/*
 * Code table 1734: Id is the first figure of the last standard isobaric surface
 * with a wind group. When Id is 1 because of 150 hPa, the 100 hPa wind group is
 * also included, and so is 200 hPa when Id is 2 because of 250 hPa.
 */
static void test_temp_std_levels_with_wind(void)
{
  struct temp_std_level_data a[11];
  const char *pn[] = {"00", "92", "85", "70", "50", "40", "30", "25", "20", "15", "10"};
  size_t i;

  memset(a, 0, sizeof(a));
  for (i = 0; i < 11; i++)
    strcpy(a[i].PnPn, pn[i]);

  CHECK(temp_std_levels_with_wind(a, 11, '/') == 0, "Id = /, no wind group");
  CHECK(temp_std_levels_with_wind(a, 11, '0') == 1, "Id = 0, only 1000 hPa");
  CHECK(temp_std_levels_with_wind(a, 11, '3') == 7, "Id = 3, up to 300 hPa");
  CHECK(temp_std_levels_with_wind(a, 11, '2') == 9, "Id = 2, up to 200 hPa after 250 hPa");
  CHECK(temp_std_levels_with_wind(a, 11, '1') == 11, "Id = 1, up to 100 hPa after 150 hPa");
  CHECK(temp_std_levels_with_wind(a, 8, '2') == 8, "Id = 2, 250 hPa the highest level reached");
}

/*
 * Regulation 35.2.2.3 (b): wind groups missing up to the end of the ascent are
 * omitted, and Id is reported accordingly. TTCC of 41256 (LCLK, 2026-12-04):
 * Id = 3 and no wind at 20 hPa.
 */
static void test_c_sec2_no_wind_group_above_id(void)
{
  memset(&t, 0, sizeof(t));
  set_c_level(0, "70", "27029");
  set_c_level(1, "50", "28525");
  set_c_level(2, "30", "25023");
  set_c_level(3, "20", "/////");
  t.c.s2.n = 4;
  t.c.s1.id[0] = '3';
  CHECK_STR(c_sec2(), " 70999 555// 27029 50999 555// 28525 30999 555// 25023 20999 555//",
            "no wind group at 20 hPa with Id = 3");

  /* With Id = / no standard level has a wind group */
  memset(&t, 0, sizeof(t));
  set_c_level(0, "70", "/////");
  set_c_level(1, "50", "/////");
  t.c.s2.n = 2;
  t.c.s1.id[0] = '/';
  CHECK_STR(c_sec2(), " 70999 555// 50999 555//", "no wind group with Id = /");

  /* A missing wind below the Id level is coded with solidi (35.2.2.3 (a)) */
  memset(&t, 0, sizeof(t));
  set_c_level(0, "70", "27029");
  set_c_level(1, "50", "/////");
  set_c_level(2, "30", "25023");
  t.c.s2.n = 3;
  t.c.s1.id[0] = '3';
  CHECK_STR(c_sec2(), " 70999 555// 27029 50999 555// ///// 30999 555// 25023",
            "///// for a missing wind below the Id level");
}

/*
 * Standard isobaric surfaces (Regulation 35.2.2.1). Some BUFR flag as standard
 * level the nearest point of the sounding (850.6 hPa, 10.9 hPa), others flag
 * levels that are not standard surfaces (900, 600, 40, 7 hPa).
 */
static void test_temp_std_pressure(void)
{
  CHECK(temp_std_pressure(100000.0) == 1000, "1000 hPa");
  CHECK(temp_std_pressure(85060.0) == 850, "850.6 hPa is 850 hPa");
  CHECK(temp_std_pressure(9910.0) == 100, "99.1 hPa is 100 hPa, Part A");
  CHECK(temp_std_pressure(7090.0) == 70, "70.9 hPa is 70 hPa, not 71");
  CHECK(temp_std_pressure(1090.0) == 10, "10.9 hPa is 10 hPa");
  CHECK(temp_std_pressure(90000.0) == 0, "900 hPa is not a standard level");
  CHECK(temp_std_pressure(93735.0) == 0, "937.35 hPa is not a standard level");
  CHECK(temp_std_pressure(4000.0) == 0, "40 hPa is not a standard level");
  CHECK(temp_std_pressure(700.0) == 0, "7 hPa is not a standard level");
}

/*
 * parse_temp_raw_data() must check the size of its arrays before writing on
 * them, not write the point next to the last one that fits out of the array.
 * The levels that fit are coded and a warning is pushed.
 */
static void test_parse_temp_raw_data_array_limits(void)
{
  static struct temp_raw_data r;
  static struct bufr2tac_error_stack e;
  size_t i;

  /* 17 points flagged as standard level at 850 hPa: std[] of Part A has 16 */
  memset(&r, 0, sizeof(r));
  memset(&t, 0, sizeof(t));
  memset(&e, 0, sizeof(e));
  for (i = 0; i < TEMP_NSTAND_MAX + 1; i++) {
    r.raw[i].flags = TEMP_POINT_MASK_STANDARD_LEVEL;
    r.raw[i].p = 85000.0;
    r.raw[i].h = 1500.0;
    r.raw[i].T = r.raw[i].Td = r.raw[i].dd = r.raw[i].ff = MISSING_REAL;
  }
  r.n = TEMP_NSTAND_MAX + 1;
  CHECK(parse_temp_raw_data(&t, &r, &e) == 0, "too many standard levels is not an error");
  CHECK(t.a.s2.n == TEMP_NSTAND_MAX, "the standard levels that fit are coded");
  CHECK(t.a.s3.n == 0, "section 3 of Part A not overwritten");
  CHECK(e.ne == 1 && e.err[0].severity == 1, "one warning about the standard levels");
  CHECK(strstr(e.err[0].description, "standard levels") != NULL, "warning text");

  /* 257 significant temperature levels: th[] of Part B has 256 */
  memset(&r, 0, sizeof(r));
  memset(&t, 0, sizeof(t));
  memset(&e, 0, sizeof(e));
  for (i = 0; i < TEMP_NMAX_POINTS + 1; i++) {
    r.raw[i].flags = TEMP_POINT_MASK_SIGNIFICANT_TEMPERATURE_LEVEL;
    r.raw[i].p = 90000.0 - 100.0 * i;
    r.raw[i].T = 280.0;
    r.raw[i].Td = r.raw[i].dd = r.raw[i].ff = MISSING_REAL;
  }
  r.n = TEMP_NMAX_POINTS + 1;
  CHECK(parse_temp_raw_data(&t, &r, &e) == 0, "too many significant levels is not an error");
  CHECK(t.b.s5.n == TEMP_NMAX_POINTS, "the significant levels that fit are coded");
  CHECK(t.b.s6.n == 0, "section 6 of Part B not overwritten");
  CHECK(e.ne == 1 && e.err[0].severity == 1, "one warning about the significant levels");

  /* Without error stack there is no warning, but the levels are coded */
  memset(&t, 0, sizeof(t));
  CHECK(parse_temp_raw_data(&t, &r, NULL) == 0 && t.b.s5.n == TEMP_NMAX_POINTS, "NULL error stack");
}

/*
 * In Part B, nini = 00 is only for the surface level (Regulation 32.3.1);
 * the others are 11, 22 ... 99, 11 ..., also when there is no surface level.
 * A level whose pressure rounds to 0 is not coded, but the rest are.
 */
static void test_parse_temp_raw_data_part_b_nini(void)
{
  static struct temp_raw_data r;
  size_t i;

  memset(&r, 0, sizeof(r));
  for (i = 0; i < 3; i++) {
    r.raw[i].flags = TEMP_POINT_MASK_SIGNIFICANT_TEMPERATURE_LEVEL;
    r.raw[i].p = 90000.0 - 10000.0 * i;
    r.raw[i].T = 280.0;
    r.raw[i].Td = r.raw[i].dd = r.raw[i].ff = MISSING_REAL;
  }
  r.n = 3;
  memset(&t, 0, sizeof(t));
  CHECK(parse_temp_raw_data(&t, &r, NULL) == 0 && t.b.s5.n == 3, "three levels without surface");
  CHECK_STR(t.b.s5.th[0].nini, "11", "first level without surface is 11, not 00");
  CHECK_STR(t.b.s5.th[2].nini, "33", "third level is 33");

  r.raw[0].flags |= TEMP_POINT_MASK_SURFACE;
  memset(&t, 0, sizeof(t));
  CHECK(parse_temp_raw_data(&t, &r, NULL) == 0 && t.b.s5.n == 3, "three levels with surface");
  CHECK_STR(t.b.s5.th[0].nini, "00", "surface level is 00");
  CHECK_STR(t.b.s5.th[1].nini, "11", "next level is 11");

  /* a significant wind level at 0.3 hPa, which rounds to PnPnPn 000 in Part D */
  r.raw[3].flags = TEMP_POINT_MASK_SIGNIFICANT_WIND_LEVEL;
  r.raw[3].p = 3.0;
  r.raw[3].T = r.raw[3].Td = MISSING_REAL;
  r.raw[3].dd = 270.0;
  r.raw[3].ff = 10.0;
  r.n = 4;
  memset(&t, 0, sizeof(t));
  CHECK(parse_temp_raw_data(&t, &r, NULL) == 0, "a level at 0 hPa does not reject the sounding");
  CHECK(t.b.s5.n == 3 && t.d.s6.n == 0, "the other levels are coded, not that one");
}

/*
 * The surface level is a mandatory significant level of Part B (Regulation
 * 35.3.1.2 (a)), also when the BUFR flags it only as surface.
 */
static void test_parse_temp_raw_data_surface_in_part_b(void)
{
  static struct temp_raw_data r;

  memset(&r, 0, sizeof(r));
  r.raw[0].flags = TEMP_POINT_MASK_SURFACE;
  r.raw[0].p = 96300.0;
  r.raw[0].T = 261.45;
  r.raw[0].Td = 260.15;
  r.raw[0].dd = 125.0;
  r.raw[0].ff = 0.5;
  r.raw[1].flags = TEMP_POINT_MASK_SIGNIFICANT_TEMPERATURE_LEVEL;
  r.raw[1].p = 95700.0;
  r.raw[1].T = 262.45;
  r.raw[1].Td = 259.75;
  r.raw[1].dd = r.raw[1].ff = MISSING_REAL;
  r.n = 2;
  memset(&t, 0, sizeof(t));
  CHECK(parse_temp_raw_data(&t, &r, NULL) == 0, "parsed");
  CHECK(t.b.s5.n == 2, "surface and the significant level in section 5");
  CHECK_STR(t.b.s5.th[0].nini, "00", "surface is 00");
  CHECK_STR(t.b.s5.th[0].PnPnPn, "963", "at 963 hPa");
  CHECK_STR(t.b.s5.th[1].nini, "11", "next level is 11");
  CHECK(t.b.s6.n == 1, "surface with wind in section 6");
  CHECK_STR(t.b.s6.wd[0].nini, "00", "surface wind is 00");
}

/*
 * Without surface level the groups 99PoPoPo ToToTaoDoDo dodofofofo are kept
 * with solidi, not printed empty.
 */
static void test_a_sec2_without_surface(void)
{
  static char buf[256];
  char *c = buf;

  memset(&t, 0, sizeof(t));
  buf[0] = '\0';
  print_temp_a_sec2(&c, sizeof(buf), &t);
  CHECK(strncmp(buf, " 99/// ///// /////", 18) == 0, "99/// ///// /////");
}

int main(void)
{
  test_parse_temp_raw_data_surface_in_part_b();
  test_a_sec2_without_surface();
  test_parse_temp_raw_data_part_b_nini();
  test_parse_temp_raw_data_array_limits();
  test_temp_std_pressure();
  test_temp_std_levels_with_wind();
  test_c_sec2_no_wind_group_above_id();
  return unit_result();
}
