/*
 * The file of bit offsets (bufrtotac -R) begins with the count of offsets. A wrong count was not
 * checked, and the offsets were written out of the array. A wrong file has to leave no offsets.
 */
#include "bufrdeco_internal.h"
#include "unit.h"

static int read_offsets(buf_t nr, buf_t written, struct bufrdeco_subset_bit_offsets *off)
{
  FILE *f = tmpfile();
  buf_t i, v;
  int res;

  if (f == NULL)
    return -1;
  fwrite(&nr, sizeof(nr), 1, f);
  for (i = 0; i < written; i++) {
    v = 100 + i;
    fwrite(&v, sizeof(v), 1, f);
  }
  rewind(f);
  res = bufr_read_subset_offset_bits(f, off);
  fclose(f);
  return res;
}

int main(void)
{
  /* the second one is to see what is written after the first one */
  static struct bufrdeco_subset_bit_offsets off[2];

  CHECK(read_offsets(3, 3, off) == 0 && off[0].nr == 3 && off[0].ofs[2] == 102, "a good file");
  CHECK(read_offsets(BUFR_MAX_SUBSETS, BUFR_MAX_SUBSETS, off) == 0, "a full array");
  CHECK(off[0].ofs[BUFR_MAX_SUBSETS - 1] == 99 + BUFR_MAX_SUBSETS, "the last offset");
  CHECK(read_offsets(BUFR_MAX_SUBSETS + 1, BUFR_MAX_SUBSETS + 1, off) == 1, "too many offsets");
  CHECK(off[0].nr == 0 && off[0].ofs[0] == 0, "no offsets from a wrong file");
  CHECK(off[1].nr == 0, "nothing is written after the array");
  CHECK(read_offsets(10, 4, off) == 1 && off[0].nr == 0 && off[0].ofs[0] == 0, "a cut file");
  return unit_result();
}
