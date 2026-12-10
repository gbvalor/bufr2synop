/*
 * Unit tests for the order of calls to libbufrdeco: the data of a subset can
 * only be decoded after bufrdeco_parse_tree().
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

int main(void)
{
  char here[BUFRDECO_PATH_LENGTH];

  // the files are found from the path of this source: tests/unit/ of the repository
  snprintf(here, sizeof(here), "%s", __FILE__);
  snprintf(ROOT, sizeof(ROOT), "%s/../..", dirname(here));

  check_file("examples/20141018211119_ISIN03_EGRR_182100.bufr", 0);
  check_file("tests/regression/inputs/compressed_203.bufr", 1);
  return unit_result();
}
