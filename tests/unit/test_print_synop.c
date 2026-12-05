/*
 * Unit tests for the SYNOP printing functions (bufr2tac_print_synop.c).
 */
#include "bufr2tac.h"
#include "unit.h"

/* Not declared in bufr2tac.h, but exported by libbufr2tac. */
size_t print_synop_sec4(char **sec4, size_t lmax, struct synop_chunks *syn);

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
  strcpy(syn.s4.N1, "5");
  strcpy(syn.s4.C1, "8");
  strcpy(syn.s4.H1H1, "12");
  strcpy(syn.s4.Ct, "1");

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

int main(void)
{
  test_sec4_printed_without_sec5();
  test_sec4_not_printed_without_data();
  return unit_result();
}
