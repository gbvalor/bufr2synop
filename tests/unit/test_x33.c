/*
 * Unit tests for the BUOY quality descriptors (bufr2tac_x33.c).
 *
 * Ql, Qt and Qd of FM 18 follow code table 3334 (0 not checked, 1 good,
 * 2 inconsistent, 3 doubtful, 4 wrong, 5 changed) and QA follows code table
 * 3302 (0 to 3). The BUFR code tables use other figures, so they must be
 * translated (WMO-No. 306, Vol. I.1, Regulation 18.2.5). Also im of TEMP
 * MOBIL (0 33 024, code table 1845).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

static struct buoy_chunks b;
static struct bufr2tac_subset_state st;
static struct bufr_atom_data atom;

/* Feed buoy_parse_x33() with descriptor 0 33 yyy; val < 0 means missing. */
static void feed(int y, int val)
{
  memset(&atom, 0, sizeof(atom));
  atom.desc.f = 0;
  atom.desc.x = 33;
  atom.desc.y = y;
  if (val < 0)
    atom.mask |= DESCRIPTOR_VALUE_MISSING;
  atom.val = val;
  st.a = &atom;
  st.val = val;
  st.ival = val;
  buoy_parse_x33(&b, &st);
}

static void reset(void)
{
  bufr2tac_clean_buoy_chunks(&b);
  memset(&st, 0, sizeof(st));
}

/* 0 33 027: 0 to 3 as they are; 4 (radius =< 100 m) is also radius < 250 m, QA = 3. */
static void test_QA(void)
{
  reset();
  feed(27, 2);
  CHECK_STR(b.s0.QA, "2", "0 33 027 = 2");
  CHECK_STR(b.s4.QA, "2", "0 33 027 = 2 in 2QNQLQAQz");

  reset();
  feed(27, 4);
  CHECK_STR(b.s0.QA, "3", "0 33 027 = 4 (=< 100 m) -> QA 3");
  CHECK_STR(b.s4.QA, "3", "0 33 027 = 4 -> QA 3 in 2QNQLQAQz");

  reset();
  feed(27, 5);
  CHECK_STR(b.s0.QA, "", "0 33 027 = 5 is reserved");

  reset();
  feed(27, -1);
  CHECK_STR(b.s0.QA, "", "0 33 027 missing");
}

/* 0 33 023 (0 reliable, 1 latest known, 2 dubious) to Ql of code table 3334; QL keeps the figure. */
static void test_Ql(void)
{
  reset();
  feed(23, 0);
  CHECK_STR(b.s0.Ql, "1", "reliable -> data good");
  CHECK_STR(b.s4.QL, "0", "QL of code table 3311 is the same figure");

  reset();
  feed(23, 1);
  CHECK_STR(b.s0.Ql, "3", "latest known -> data doubtful");
  CHECK_STR(b.s4.QL, "1", "QL latest known");

  reset();
  feed(23, 2);
  CHECK_STR(b.s0.Ql, "3", "dubious -> data doubtful");
  CHECK_STR(b.s4.QL, "/", "QL 2 needs a second solution that BUFR does not give");

  reset();
  feed(23, -1);
  CHECK_STR(b.s0.Ql, "", "0 33 023 missing");
}

/* 0 33 022 (0 good, 1 dubious) to Qt and Qd of code table 3334. */
static void test_Qt_from_022(void)
{
  reset();
  feed(22, 0);
  CHECK_STR(b.s0.Qt, "1", "good transmission -> data good");
  CHECK_STR(b.s1.Qd, "1", "Qd of section 1");
  CHECK_STR(b.s2.Qd, "1", "Qd of section 2");

  reset();
  feed(22, 1);
  CHECK_STR(b.s0.Qt, "3", "dubious transmission -> data doubtful");
  CHECK_STR(b.s1.Qd, "3", "Qd of section 1");
  CHECK_STR(b.s4.QN, "1", "QN of code table 3313 is the same figure");

  reset();
  feed(22, 2);
  CHECK_STR(b.s0.Qt, "", "0 33 022 = 2 is reserved");
}

/* 0 33 020 (0 good, 1 inconsistent, 2 doubtful, 3 wrong, 4 not checked, 5 changed, 6 estimated). */
static void test_Qt_from_020(void)
{
  static const char *expected[] = { "1", "2", "3", "4", "0", "5" };
  int i;
  for (i = 0; i <= 5; i++) {
    reset();
    feed(20, i);
    CHECK_STR(b.s0.Qt, expected[i], "0 33 020 to code table 3334");
  }
  reset();
  feed(20, 6);
  CHECK_STR(b.s0.Qt, "", "0 33 020 = 6 (estimated) has no figure in code table 3334");
}

/* 0 33 021 (quality of following value) is not QP: no BUOY sequence has it and it need not go before pressure. */
static void test_021_not_Qp(void)
{
  reset();
  feed(21, 1);
  CHECK_STR(b.s4.Qp, "", "0 33 021 does not set QP");
  CHECK(b.mask == 0, "0 33 021 does not mark any section");
}

/* 0 33 024 to im of the four parts of TEMP MOBIL; code table 1845 has 1 to 8. */
static struct temp_chunks t;

static void feed_temp(int y, int val)
{
  memset(&atom, 0, sizeof(atom));
  atom.desc.x = 33;
  atom.desc.y = y;
  if (val < 0)
    atom.mask |= DESCRIPTOR_VALUE_MISSING;
  atom.val = val;
  st.a = &atom;
  st.val = val;
  st.ival = val;
  temp_parse_x33(&t, &st);
}

static void test_temp_im(void)
{
  memset(&t, 0, sizeof(t));
  feed_temp(24, 2);
  CHECK_STR(t.a.s1.im, "2", "im of part A");
  CHECK_STR(t.b.s1.im, "2", "im of part B");
  CHECK_STR(t.c.s1.im, "2", "im of part C");
  CHECK_STR(t.d.s1.im, "2", "im of part D");

  memset(&t, 0, sizeof(t));
  feed_temp(24, 0);
  CHECK_STR(t.a.s1.im, "/", "0 33 024 = 0 is reserved");
  CHECK_STR(t.d.s1.im, "/", "0 33 024 = 0 is reserved in part D");

  memset(&t, 0, sizeof(t));
  feed_temp(24, -1);
  CHECK_STR(t.b.s1.im, "/", "0 33 024 missing");
}

int main(void)
{
  test_021_not_Qp();
  test_temp_im();
  test_QA();
  test_Ql();
  test_Qt_from_022();
  test_Qt_from_020();
  return unit_result();
}
