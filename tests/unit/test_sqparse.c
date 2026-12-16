/*
 * Unit tests for parse_subset_sequence() (bufr2tac_sqparse.c): a subset with the
 * data of several stations gives no report, because it would mix them.
 */
#include "bufr2tac_internal.h"
#include "unit.h"

static void add(struct bufr_subset_sequence_data *sq, int y, double val)
{
  struct bufr_atom_data *a = &sq->sequence[sq->nd++];

  a->desc.x = 1;
  a->desc.y = y;
  a->val = val;
}

/* Error of a subset with station 26422 and then a second block and station number */
static const char *parse(int block, int station)
{
  static struct metreport m;
  static struct bufr2tac_subset_state st;
  static struct bufr_atom_data atoms[4];
  static char err[ERR_SIZE];
  static const int templates[] = {307096, 307096};
  static const int ksec1[40];
  struct bufr_subset_sequence_data sq;

  memset(&m, 0, sizeof(m));
  memset(atoms, 0, sizeof(atoms));
  memset(&sq, 0, sizeof(sq));
  err[0] = 0;
  sq.sequence = atoms;
  add(&sq, 1, 26);
  add(&sq, 2, 422);
  add(&sq, 1, block);
  add(&sq, 2, station);
  parse_subset_sequence(&m, &sq, &st, templates, 2, ksec1, err);
  return err;
}

int main(void)
{
  CHECK_STR(parse(26, 229), "Several stations in one subset (26422, 26229...)", "two stations");
  CHECK_STR(parse(27, 422), "Several stations in one subset (26422, 27422...)", "two blocks");
  CHECK(strstr(parse(26, 422), "Several stations") == NULL, "the same station twice");
  return unit_result();
}
