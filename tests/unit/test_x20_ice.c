/*
 * Unit tests for icing and ice of SHIP <3 02 055> (bufr2tac_x20.c): groups 6IsEsEsRs and
 * ICE ciSibiDizi of section 2 (WMO-No. 306, Regulations 12.3.5 and 12.3.7, code tables
 * 0439, 0639, 0739, 1751, 3551, 3739 and 5239).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

static struct synop_chunks syn;
static struct bufr2tac_subset_state st;
static struct bufr_atom_data atom;

#define MISSING (-999.0)

/* Feed syn_parse_x20() with descriptor 0 20 yyy; val < -900 means missing. */
static void feed(int y, double val)
{
  memset(&atom, 0, sizeof(atom));
  atom.desc.f = 0;
  atom.desc.x = 20;
  atom.desc.y = y;
  if (val < -900.0)
    atom.mask |= DESCRIPTOR_VALUE_MISSING;
  atom.val = val;
  st.a = &atom;
  st.val = val;
  st.ival = (int)val;
  syn_parse_x20(&syn, &st);
}

static void reset(const char *type)
{
  bufr2tac_clean_synop_chunks(&syn);
  memset(&st, 0, sizeof(st));
  strcpy(st.type_report, type);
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

/* <3 02 055> in order: 0 20 031, 0 20 032, 0 20 033, 0 20 034, 0 20 035, 0 20 036, 0 20 037, 0 20 038 */
static void feed_302055(double es, double rs, double is, double ci, double bi, double zi, double si, double di)
{
  feed(31, es);
  feed(32, rs);
  feed(33, is);
  feed(34, ci);
  feed(35, bi);
  feed(36, zi);
  feed(37, si);
  feed(38, di);
}

/* What the sample brings: no ice in sight, nothing to report (Regulation 12.3.7.2). */
static void test_no_ice(void)
{
  reset("BBXX");
  feed_302055(MISSING, 0.0, MISSING, 0.0, 14.0, 30.0, 30.0, MISSING);
  CHECK_STR(sec2(), "", "no icing, no ice in sight: no section 2");
  reset("BBXX");
  feed_302055(0.0, MISSING, MISSING, 0.0, 0.0, MISSING, MISSING, MISSING);
  CHECK_STR(sec2(), "", "ice deposit 0 and ci = bi = 0: no section 2");
}

/* Ice accretion: 5 cm building up slowly from ocean spray -> 61051. */
static void test_icing(void)
{
  reset("BBXX");
  feed_302055(0.05, 1.0, 8.0, MISSING, MISSING, MISSING, MISSING, MISSING);
  CHECK_STR(sec2(), " 222// 61051", "6IsEsEsRs");
  reset("BBXX");
  feed_302055(0.12, 4.0, 10.0, MISSING, MISSING, MISSING, MISSING, MISSING);
  CHECK_STR(sec2(), " 222// 65124", "spray and rain, melting rapidly");
  reset("BBXX");
  feed_302055(1.5, MISSING, 12.0, MISSING, MISSING, MISSING, MISSING, MISSING);
  CHECK_STR(sec2(), " 222// 6399/", "spray and fog, EsEs clamped to 99");
}

/* Sea ice: ci = 5, Si = 2, bi = 0, ice edge towards E (90 deg), zi = 3 -> ICE 52023. */
static void test_sea_ice(void)
{
  reset("BBXX");
  feed_302055(MISSING, MISSING, MISSING, 5.0, 0.0, 3.0, 2.0, 90.0);
  CHECK_STR(sec2(), " 222// ICE 52023", "ciSibiDizi");
}

/* Ice of land origin only, Regulation 12.3.7.6: 0/bi/0. */
static void test_land_ice_only(void)
{
  reset("BBXX");
  feed_302055(MISSING, MISSING, MISSING, 0.0, 2.0, 0.0, 30.0, MISSING);
  CHECK_STR(sec2(), " 222// ICE 0/2/0", "6-10 icebergs, no sea ice");
}

/* Bearing 0 is 'ship in shore or flaw lead' (BUFR Table B note 135, Di = 0); ci = 1 open lead. */
static void test_flaw_lead(void)
{
  reset("BBXX");
  feed_302055(MISSING, MISSING, MISSING, 1.0, MISSING, MISSING, MISSING, 0.0);
  CHECK_STR(sec2(), " 222// ICE 1//0/", "ci = 1 and Di = 0");
}

/* Both groups: 6IsEsEsRs goes after group 5 and ICE is the last data of section 2. */
static void test_both_groups(void)
{
  reset("BBXX");
  feed_302055(0.02, 0.0, 4.0, 4.0, 1.0, 5.0, 3.0, 315.0);
  CHECK_STR(sec2(), " 222// 62020 ICE 43175", "6IsEsEsRs and ICE ciSibiDizi");
}

/* Land templates (3 07 091) also carry 0 20 031 and 0 20 032: they are not icing on ships. */
static void test_land_station(void)
{
  reset("AAXX");
  feed_302055(0.1, 2.0, 8.0, 5.0, MISSING, MISSING, MISSING, MISSING);
  CHECK_STR(sec2(), "", "AAXX: no icing or ice groups");
}

int main(void)
{
  test_no_ice();
  test_icing();
  test_sea_ice();
  test_land_ice_only();
  test_flaw_lead();
  test_both_groups();
  test_land_station();
  return unit_result();
}
