/*
 * Unit tests for the merge of table B of WMO with the local table of a centre
 * (bufr_read_tableB()): no line of any of them may be lost, and the local one wins
 * when both have the same descriptor.
 */
#include <stdlib.h>
#include <unistd.h>
#include "bufrdeco_internal.h"
#include "unit.h"

static struct bufrdeco b;

/* Writes a table to a temporary file and sets its path */
static void table(char *path, size_t dim, const char *lines)
{
  char tmp[] = "/tmp/tableB.XXXXXX";
  FILE *f = fdopen(mkstemp(tmp), "w");

  fprintf(f, "\"FXY\",\"ElementName_en\",\"Note_en\",\"BUFR_Unit\",\"BUFR_Scale\",\"BUFR_ReferenceValue\",\"BUFR_DataWidth_Bits\"\n%s", lines);
  fclose(f);
  snprintf(path, dim, "%s", tmp);
}

static const char *name(const char *key)
{
  buf_t i;

  if (bufr_find_tableB_index(&i, &b.tables->b, key))
    return "not found";
  return b.tables->b.item[i].name;
}

int main(void)
{
  struct bufr_tableB *tb;

  CHECK(bufrdeco_init(&b) == 0 && b.tables != NULL, "bufrdeco_init");
  tb = &b.tables->b;
  table(tb->path, sizeof(tb->path),
        "\"001001\",\"wmo 1\",,\"Numeric\",\"0\",\"0\",\"7\"\n"
        "\"002001\",\"wmo 2\",,\"Numeric\",\"1\",\"-5\",\"8\"\n"
        "\"002002\",\"wmo 3\",,\"Numeric\",\"0\",\"0\",\"9\"\n"
        "\"004001\",\"wmo 4\",,\"Numeric\",\"0\",\"0\",\"12\"\n");
  table(tb->local_path, sizeof(tb->local_path),
        "\"001192\",\"local 1\",,\"Numeric\",\"0\",\"0\",\"10\"\n"
        "\"002001\",\"local 2\",,\"Numeric\",\"2\",\"-7\",\"11\"\n"
        "\"004192\",\"local 3\",,\"Numeric\",\"0\",\"0\",\"13\"\n"
        "\"004193\",\"local 4\",,\"Numeric\",\"0\",\"0\",\"14\"\n");
  CHECK(bufr_read_tableB(&b) == 0, "bufr_read_tableB");

  CHECK(tb->nlines == 7, "a line for each descriptor");
  CHECK_STR(name("001001"), "wmo 1", "first line of the WMO table");
  CHECK_STR(name("001192"), "local 1", "first line of the local table");
  CHECK_STR(name("002001"), "local 2", "the local table wins");
  CHECK_STR(name("002002"), "wmo 3", "WMO line after one replaced");
  CHECK_STR(name("004001"), "wmo 4", "last line of the WMO table");
  CHECK_STR(name("004192"), "local 3", "local line");
  CHECK_STR(name("004193"), "local 4", "last line of the local table");
  CHECK_STR(name("004002"), "not found", "a descriptor in none of them");
  // the data of a line are all of the same line
  CHECK(tb->item[2].nbits == 11 && tb->item[2].scale == 2 && tb->item[2].reference == -7, "width, scale and reference");
  // each class is together and in order
  CHECK(tb->x_start[4] == 4 && tb->num[4] == 3, "class 4");

  unlink(tb->path);
  unlink(tb->local_path);
  bufrdeco_close(&b);
  return unit_result();
}
