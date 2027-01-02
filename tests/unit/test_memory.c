/*
 * The arrays of decoded data are used again for each subset and BUFR, and grow with realloc(). A new
 * element has to begin clean: with data of another BUFR, or with what realloc() gives, bufrtotac -V
 * printed false notes as "IS BITMAPED BY".
 */
#include "bufrdeco_internal.h"
#include "unit.h"

static struct bufrdeco b;

static int is_clean(const void *p, size_t n)
{
  const unsigned char *c = p;
  size_t i;

  for (i = 0; i < n; i++)
    if (c[i])
      return 0;
  return 1;
}

static void test_subset_sequence_data(void)
{
  static struct bufrdeco_subset_sequence_data d;
  buf_t dim;

  CHECK(bufrdeco_init_subset_sequence_data(&d) == 0, "init");
  dim = d.dim;
  memset(d.sequence, 0xA5, dim * sizeof(struct bufr_atom_data)); /* data of another BUFR */
  bufrdeco_clean_subset_sequence_data(&d);
  CHECK(is_clean(&d.sequence[0], sizeof(d.sequence[0])), "the first element");
  CHECK(bufrdeco_increase_subset_sequence_data_count(&d, &b) == 0 && d.nd == 1, "count 1");
  CHECK(is_clean(&d.sequence[1], sizeof(d.sequence[1])), "the second element");
  CHECK(!is_clean(&d.sequence[2], sizeof(d.sequence[2])), "only the next one is cleaned");

  d.nd = dim - 1;
  CHECK(bufrdeco_increase_subset_sequence_data_count(&d, &b) == 0, "the array grows");
  CHECK(d.nd == dim && d.dim == 2 * dim, "twice the size");
  CHECK(is_clean(&d.sequence[dim], sizeof(d.sequence[dim])), "first element of the new half");
  bufrdeco_free_subset_sequence_data(&d);
}

static void test_compressed_references(void)
{
  static struct bufrdeco_compressed_data_references r;
  buf_t dim;

  CHECK(bufrdeco_init_compressed_data_references(&r) == 0, "init");
  dim = r.dim;
  memset(r.refs, 0xA5, dim * sizeof(struct bufrdeco_compressed_ref));
  bufrdeco_init_compressed_data_references(&r);
  CHECK(is_clean(&r.refs[0], sizeof(r.refs[0])), "the first reference");
  CHECK(bufrdeco_increase_compressed_data_references_count(&r, &b) == 0 && r.nd == 1, "count 1");
  CHECK(is_clean(&r.refs[1], sizeof(r.refs[1])), "the second reference");

  r.nd = dim - 1;
  CHECK(bufrdeco_increase_compressed_data_references_count(&r, &b) == 0, "the array grows");
  CHECK(r.nd == dim && r.dim == 2 * dim, "twice the size");
  CHECK(is_clean(&r.refs[dim], sizeof(r.refs[dim])), "first reference of the new half");
  bufrdeco_free_compressed_data_references(&r);
}

int main(void)
{
  test_subset_sequence_data();
  test_compressed_references();
  return unit_result();
}
