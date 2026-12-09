/*
 * Unit tests for the SYNOP printing functions (bufr2tac_print_synop.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

/* Not declared in bufr2tac.h, but exported by libbufr2tac. */
size_t print_synop_sec1(char **sec1, size_t lmax, struct synop_chunks *syn);
size_t print_synop_sec3(char **sec3, size_t lmax, struct synop_chunks *syn);
size_t print_synop_sec4(char **sec4, size_t lmax, struct synop_chunks *syn);

/*
 * Groups 55407 and 55408 are followed by the supplementary group 4FFFF (hourly
 * values, kJ m-2); groups 55507 and 55508 by 5F24F24F24F24 (24-hour values,
 * J cm-2). WMO-No. 306, FM 12, Regulation 12.4.7.1.2 (e)-(h), in this order
 * (12.4.7.1.3).
 */
static void test_sec3_net_short_wave_and_direct_solar_radiation(void)
{
  static struct synop_chunks syn;
  char buf[128];
  char *c = buf;

  bufr2tac_clean_synop_chunks(&syn);
  syn.mask = SYNOP_SEC0 | SYNOP_SEC1 | SYNOP_SEC3;
  strcpy(syn.s3.FFFF407, "0123");
  strcpy(syn.s3.FFFF408, "0456");
  strcpy(syn.s3.FFFF507, "1234");
  strcpy(syn.s3.FFFF508, "2345");

  buf[0] = '\0';
  print_synop_sec3(&c, sizeof(buf), &syn);
  CHECK_STR(buf, " 333 55407 40123 55408 40456 55507 51234 55508 52345",
            "55407/55408 followed by 4FFFF, 55507/55508 by 5F24F24F24F24");
}

/*
 * Section 4 (444 N'C'H'H'Ct) must be printed whenever section 4 data are
 * present, independently of section 5 (WMO-No. 306, FM 12, section 4).
 */
static void test_sec4_printed_without_sec5(void)
{
  static struct synop_chunks syn;
  char buf[64];
  char *c = buf;

  bufr2tac_clean_synop_chunks(&syn);
  syn.mask = SYNOP_SEC0 | SYNOP_SEC1 | SYNOP_SEC4; /* no SYNOP_SEC5 */
  syn.s4.n = 1;
  strcpy(syn.s4.l[0].N1, "5");
  strcpy(syn.s4.l[0].C1, "8");
  strcpy(syn.s4.l[0].H1H1, "12");
  strcpy(syn.s4.l[0].Ct, "1");

  buf[0] = '\0';
  print_synop_sec4(&c, sizeof(buf), &syn);
  CHECK_STR(buf, " 444 58121", "444 group with section 4 data and no section 5");
}

/* Without section 4 data nothing is printed, even if section 5 is present. */
static void test_sec4_not_printed_without_data(void)
{
  static struct synop_chunks syn;
  char buf[64];
  char *c = buf;
  size_t used;

  bufr2tac_clean_synop_chunks(&syn);
  syn.mask = SYNOP_SEC0 | SYNOP_SEC1 | SYNOP_SEC5;

  buf[0] = '\0';
  used = print_synop_sec4(&c, sizeof(buf), &syn);
  CHECK(used == 0 && c == buf, "no 444 group without section 4 data");
}

/* Group 57CDaeC with C not known: C = /, and the group keeps its 5 figures. */
static void test_sec3_57_without_C(void)
{
  static struct synop_chunks syn;
  char buf[64];
  char *c = buf;

  bufr2tac_clean_synop_chunks(&syn);
  syn.mask = SYNOP_SEC0 | SYNOP_SEC1 | SYNOP_SEC3;
  strcpy(syn.s3.Da, "4");
  strcpy(syn.s3.ec, "2");

  buf[0] = '\0';
  print_synop_sec3(&c, sizeof(buf), &syn);
  CHECK_STR(buf, " 333 57/42", "57CDaeC with C = /");
}

/* Section 1 of a report with N, Nh and CL, ending with its group 8NhCLCMCH if printed */
static const char *sec1_group8(const char *MiMi, const char *N, const char *Nh)
{
  static struct synop_chunks syn;
  static char buf[256];
  char *c = buf;
  char *g;

  bufr2tac_clean_synop_chunks(&syn);
  syn.mask = SYNOP_SEC0 | SYNOP_SEC1;
  strcpy(syn.s0.MiMi, MiMi);
  strcpy(syn.s0.MjMj, "XX");
  strcpy(syn.s1.N, N);
  strcpy(syn.s1.Nh, Nh);
  strcpy(syn.s1.Cl, "5");
  buf[0] = '\0';
  print_synop_sec1(&c, sizeof(buf), &syn);
  g = strstr(buf, " 8");
  return g ? g + 1 : "";
}

/*
 * Group 8NhCLCMCH (Regulation 12.2.7.1): omitted in SYNOP when N = 0 or 9, never in SHIP.
 * With N = / it is kept when there is any cloud datum, as decided for bufr2synop.
 */
static void test_sec1_group8_omission(void)
{
  CHECK_STR(sec1_group8("AA", "9", "9"), "", "SYNOP, N = 9: omitted");
  CHECK_STR(sec1_group8("AA", "0", "1"), "", "SYNOP, N = 0: omitted");
  CHECK(strncmp(sec1_group8("AA", "/", "1"), "815//", 5) == 0, "SYNOP, N = /: kept with Nh");
  CHECK(strncmp(sec1_group8("AA", "6", "4"), "845//", 5) == 0, "SYNOP, N = 6: kept");
  CHECK(strncmp(sec1_group8("BB", "9", "9"), "895//", 5) == 0, "SHIP, N = 9: kept");
}

/*
 * Two cloud layers with base below station level give two groups N'C'H'H'Ct,
 * and Ct is 9 in the one with the smaller amount (Regulation 12.5.5).
 */
static void test_sec4_two_layers(void)
{
  static struct synop_chunks syn;
  char buf[64];
  char *c = buf;

  bufr2tac_clean_synop_chunks(&syn);
  syn.mask = SYNOP_SEC0 | SYNOP_SEC1 | SYNOP_SEC4;
  syn.s4.n = 2;
  strcpy(syn.s4.l[0].N1, "1");
  strcpy(syn.s4.l[0].C1, "6");
  strcpy(syn.s4.l[0].H1H1, "06");
  strcpy(syn.s4.l[0].Ct, "5");
  strcpy(syn.s4.l[1].N1, "2");
  strcpy(syn.s4.l[1].C1, "6");
  strcpy(syn.s4.l[1].H1H1, "18");
  strcpy(syn.s4.l[1].Ct, "5");

  buf[0] = '\0';
  print_synop_sec4(&c, sizeof(buf), &syn);
  CHECK_STR(buf, " 444 16069 26185", "one group per layer, Ct 9 in the smaller one");
}

int main(void)
{
  test_sec4_two_layers();
  test_sec1_group8_omission();
  test_sec3_57_without_C();
  test_sec4_printed_without_sec5();
  test_sec4_not_printed_without_data();
  test_sec3_net_short_wave_and_direct_solar_radiation();
  return unit_result();
}
