/*
 * CLIMAT and time displacements with values that only a wrong BUFR has. They were found with the
 * fuzz test (tests/fuzz): a NULL pointer, a write out of a string and casts out of the range of int.
 */
#include "bufr2tac_internal.h"
#include "unit.h"

static struct climat_chunks c;
static struct bufr2tac_subset_state st;
static struct bufr_atom_data atom, before;

/* Sets the descriptor 0 xx yyy as the first one of the subset: there is no descriptor before it */
static void first_descriptor(int x, int y, double val)
{
  memset(&c, 0, sizeof(c));
  memset(&st, 0, sizeof(st));
  memset(&atom, 0, sizeof(atom));
  atom.desc.x = x;
  atom.desc.y = y;
  atom.val = val;
  st.a = &atom;
  st.val = val;
  st.ival = bufr2tac_value_to_int(val);
}

static void test_no_descriptor_before(void)
{
  first_descriptor(4, 3, 12.0);
  CHECK(climat_parse_x04(&c, &st) == 0, "0 04 003 the first one");
  CHECK(st.more_days == 0, "not on more than one day");
  first_descriptor(12, 152, 290.0);
  CHECK(climat_parse_x12(&c, &st) == 0, "0 12 152 the first one");
  CHECK_STR(c.s4.Txd, "", "no day before, not taken");
  first_descriptor(12, 153, 290.0);
  CHECK(climat_parse_x12(&c, &st) == 0, "0 12 153 the first one");
  CHECK_STR(c.s4.Tnd, "", "no day before, not taken");
}

/* ststst has three digits. A longer one was written over sx and TxTxTx, the next members */
static void test_standard_deviation(void)
{
  first_descriptor(12, 151, 2.34);
  climat_parse_x12(&c, &st);
  CHECK_STR(c.s1.ststst, "023", "2.3 degrees");
  first_descriptor(12, 151, 99.9);
  climat_parse_x12(&c, &st);
  CHECK_STR(c.s1.ststst, "999", "99.9 degrees, the largest one");
  first_descriptor(12, 151, 123456.7);
  climat_parse_x12(&c, &st);
  CHECK_STR(c.s1.ststst, "", "too large, not taken");
  CHECK_STR(c.s1.sx, "", "next member not written");
  CHECK_STR(c.s1.TxTxTx, "", "nor the one after it");
  first_descriptor(12, 151, 123456.7);
  st.is_normal = 1;
  climat_parse_x12(&c, &st);
  CHECK_STR(c.s2.ststst, "", "too large in section 2, not taken");
  CHECK((c.mask & CLIMAT_SEC2) == 0, "no section 2");
}

static void test_class_13(void)
{
  first_descriptor(13, 4, 1230.0);
  climat_parse_x13(&c, &st);
  CHECK_STR(c.s1.eee, "123", "12.3 hPa");
  first_descriptor(13, 4, 3.0e10);
  climat_parse_x13(&c, &st);
  CHECK_STR(c.s1.eee, "", "vapour pressure too large, not taken");
  first_descriptor(13, 52, 999.9);
  climat_parse_x13(&c, &st);
  CHECK_STR(c.s4.RxRxRxRx, "9999", "999.9 mm, the largest one");
  first_descriptor(13, 52, 4.0e10);
  climat_parse_x13(&c, &st);
  CHECK_STR(c.s4.RxRxRxRx, "", "precipitation too large, not taken");
}

/* YbYb comes from the year before, that may be missing */
static void test_normal_period(void)
{
  first_descriptor(4, 1, 2020.0);
  strcpy(c.e.YYYY, "2026");
  memset(&before, 0, sizeof(before));
  before.desc.x = 4;
  before.desc.y = 1;
  before.val = 1991.0;
  st.i = 1;
  st.a1 = &before;
  climat_parse_x04(&c, &st);
  CHECK_STR(c.s2.YbYb, "91", "first year of the period");
  CHECK_STR(c.s2.YcYc, "20", "last year of the period");
  before.val = MISSING_REAL;
  before.mask = DESCRIPTOR_VALUE_MISSING;
  c.s2.YbYb[0] = '\0';
  climat_parse_x04(&c, &st);
  CHECK_STR(c.s2.YbYb, "", "first year missing, printed as //");
}

static void test_time_displacement(void)
{
  static struct synop_chunks syn;

  first_descriptor(4, 24, -12.0);
  syn_parse_x04(&syn, &st);
  CHECK(st.itval == -43200, "12 hours before");
  CHECK((st.itmask & DESCRIPTOR_VALUE_MISSING) == 0, "not missing");
  first_descriptor(4, 25, 2147483647.0);
  syn_parse_x04(&syn, &st);
  CHECK(st.itval == 0, "it does not fit in an int in seconds");
  CHECK((st.itmask & DESCRIPTOR_VALUE_MISSING) != 0, "taken as missing");
}

int main(void)
{
  test_no_descriptor_before();
  test_standard_deviation();
  test_class_13();
  test_normal_period();
  test_time_displacement();
  return unit_result();
}
