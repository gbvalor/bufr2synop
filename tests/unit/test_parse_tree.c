/*
 * Unit tests for the order of calls to libbufrdeco (the data of a subset can
 * only be decoded after bufrdeco_parse_tree()) and for the BUFR rejected because
 * they do not fit in the tree or Section 4 ends too soon.
 */
#include <libgen.h>
#include "bufrdeco.h"
#include "unit.h"

static char ROOT[BUFRDECO_PATH_LENGTH];

/*
 * Reads a BUFR of the repository, asks for its first subset without parsing
 * the tree and then after parsing it.
 */
static void check_file(const char *file, int compressed)
{
  static struct bufrdeco b;
  char path[BUFRDECO_PATH_LENGTH + 128], tables[BUFRDECO_PATH_LENGTH + 16];

  snprintf(path, sizeof(path), "%s/%s", ROOT, file);
  snprintf(tables, sizeof(tables), "%s/share/", ROOT);

  CHECK(bufrdeco_init(&b) == 0, "bufrdeco_init");
  bufrdeco_set_tables_dir(&b, tables);
  CHECK(bufrdeco_read_bufr(&b, path) == 0, file);
  CHECK((int)b.sec3.compressed == compressed, "kind of data of the file");

  // without the tree the error must say which call is missing
  CHECK(bufrdeco_get_target_subset_sequence_data(0, &b) == NULL, "no data without tree");
  CHECK(strstr(b.error, "call bufrdeco_parse_tree()") != NULL, "the error names bufrdeco_parse_tree()");
  CHECK(strstr(b.error, "compressed data without") == NULL, "the error does not talk of compressed data");

  // with the tree the same call works
  CHECK(bufrdeco_parse_tree(&b) == 0, "bufrdeco_parse_tree");
  CHECK(bufrdeco_get_target_subset_sequence_data(0, &b) != NULL, "data with tree");
  bufrdeco_close(&b);
}

static void read_file(struct bufrdeco *b, const char *file)
{
  char path[BUFRDECO_PATH_LENGTH + 128], tables[BUFRDECO_PATH_LENGTH + 16];

  snprintf(path, sizeof(path), "%s/%s", ROOT, file);
  snprintf(tables, sizeof(tables), "%s/share/", ROOT);
  CHECK(bufrdeco_init(b) == 0, "bufrdeco_init");
  bufrdeco_set_tables_dir(b, tables);
  b->mask |= BUFRDECO_LOCAL_TABLES; // the BUFR of UMRR says it uses a local table
  CHECK(bufrdeco_read_bufr(b, path) == 0, file);
}

static void check_rejected_tree(struct bufrdeco *b, const char *text)
{
  CHECK(bufrdeco_parse_tree(b) != 0, text);
  CHECK(strstr(b->error, text) != NULL, b->error);
  CHECK(bufrdeco_get_target_subset_sequence_data(0, b) == NULL, "no data from a rejected tree");
  bufrdeco_close(b);
}

/* The BUFR that do not fit in the tree are rejected, they do not write past its end */
static void check_limits(void)
{
  static struct bufrdeco b;
  buf_t i;

  /* 25 times 3 07 096 in Section 3, for 25 stations of Latvia in one subset */
  read_file(&b, "tests/regression/inputs/20210516001939_ISMD21_UMRR_160000.bufr");
  check_rejected_tree(&b, "needs more than 128 sequences");

  read_file(&b, "examples/20141018211119_ISIN03_EGRR_182100.bufr");
  for (i = b.sec3.ndesc; i <= NMAXSEQ_DESCRIPTORS; i++)
    b.sec3.unexpanded[i] = b.sec3.unexpanded[0];
  b.sec3.ndesc = NMAXSEQ_DESCRIPTORS + 1;
  check_rejected_tree(&b, "descriptors in Section 3");

  /* 1 05 002 as the last descriptor */
  read_file(&b, "examples/20141018211119_ISIN03_EGRR_182100.bufr");
  memset(&b.sec3.unexpanded[b.sec3.ndesc], 0, sizeof(b.sec3.unexpanded[0]));
  b.sec3.unexpanded[b.sec3.ndesc].f = 1;
  b.sec3.unexpanded[b.sec3.ndesc].x = 5;
  b.sec3.unexpanded[b.sec3.ndesc].y = 2;
  b.sec3.ndesc++;
  check_rejected_tree(&b, "past the end of its sequence");
}

/* Section 3 says one subset more than Section 4 has: it gives an error, not a subset of zeros */
static void check_end_of_section4(void)
{
  static struct bufrdeco b;
  buf_t n;

  read_file(&b, "examples/20141018211119_ISIN03_EGRR_182100.bufr");
  n = b.sec3.subsets++;
  CHECK(bufrdeco_parse_tree(&b) == 0, "bufrdeco_parse_tree");
  CHECK(bufrdeco_get_target_subset_sequence_data(n - 1, &b) != NULL, "the last subset with data");
  CHECK(bufrdeco_get_target_subset_sequence_data(n, &b) == NULL, "a subset without data");
  CHECK(strstr(b.error, "past the end of Section 4") != NULL, b.error);
  bufrdeco_close(&b);
}

/* A message cut in any place gives an error: no section is read past its end */
static void check_cut_message(void)
{
  static struct bufrdeco b;
  static uint8_t good[10000];
  char path[BUFRDECO_PATH_LENGTH + 128];
  size_t size, cut;
  FILE *f;

  snprintf(path, sizeof(path), "%s/examples/20141018211119_ISIN03_EGRR_182100.bufr", ROOT);
  f = fopen(path, "rb");
  CHECK(f != NULL, path);
  if (f == NULL)
    return;
  size = fread(good, 1, sizeof(good), f);
  fclose(f);
  CHECK(bufrdeco_init(&b) == 0, "bufrdeco_init");
  for (cut = 12; cut < size; cut++)
    {
      /* a block of the exact size, so the sanitizers see any read past its end */
      uint8_t *m = malloc(cut);

      memcpy(m, good, cut);
      memcpy(m + cut - 4, "7777", 4);
      m[4] = (uint8_t)(cut >> 16);
      m[5] = (uint8_t)(cut >> 8);
      m[6] = (uint8_t)cut;
      if (bufrdeco_read_buffer(&b, m, (buf_t)cut) == 0 || strstr(b.error, "does not fit") == NULL)
        {
          CHECK(0, "a cut message is rejected");
          cut = size;
        }
      free(m);
      bufrdeco_reset(&b);
    }
  bufrdeco_close(&b);
}

int main(void)
{
  char here[BUFRDECO_PATH_LENGTH];

  // the files are found from the path of this source: tests/unit/ of the repository
  snprintf(here, sizeof(here), "%s", __FILE__);
  snprintf(ROOT, sizeof(ROOT), "%s/../..", dirname(here));

  check_file("examples/20141018211119_ISIN03_EGRR_182100.bufr", 0);
  check_file("tests/regression/inputs/compressed_203.bufr", 1);
  check_limits();
  check_end_of_section4();
  check_cut_message();
  return unit_result();
}
