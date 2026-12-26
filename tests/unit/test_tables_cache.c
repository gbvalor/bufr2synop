/*
 * Unit tests for the cache of tables (BUFRDECO_USE_TABLES_CACHE, bufrtotac -T) and for the size of the
 * tables: the biggest ones, version 46 with the local tables of Germany, have to be read complete.
 * It runs from any directory: the tables are the ones of share/ in the source tree.
 */
#include <stdlib.h>
#include "bufrdeco_internal.h"
#include "unit.h"

static struct bufrdeco b;

/* Reads the tables of a version, a centre and its local version */
static struct bufr_tables *tables(int version, int centre, int local)
{
  b.sec1.master_version = (uint8_t)version;
  b.sec1.centre = (uint32_t)centre;
  b.sec1.master_local = (uint8_t)local;
  return bufr_read_tables(&b) ? NULL : b.tables;
}

static int have_b(const char *key)
{
  buf_t i;
  return bufr_find_tableB_index(&i, &b.tables->b, key) == 0;
}

static int have_d(const char *key)
{
  buf_t i;
  for (i = 0; i < b.tables->d.nlines; i++)
    {
      if (strcmp(b.tables->d.item[i].key, key) == 0)
        return 1;
    }
  return 0;
}

int main(void)
{
  struct bufr_tables *t30, *t46, *local;
  char dir[BUFRDECO_PATH_LENGTH], *c;
  buf_t i;
  int v;

  snprintf(dir, sizeof(dir), "%s", __FILE__);
  if ((c = strstr(dir, "tests/unit/")) != NULL)
    *c = '\0';
  strncat(dir, "share/", sizeof(dir) - strlen(dir) - 1);

  // the tables are the last ones read, and without the cache they are read in the same place
  CHECK(bufrdeco_init(&b) == 0, "bufrdeco_init");
  bufrdeco_set_tables_dir(&b, dir);
  t46 = tables(46, 78, 0);
  CHECK(t46 != NULL && have_d("340028"), "the last sequence of version 46");
  b.mask |= BUFRDECO_LOCAL_TABLES;
  CHECK(tables(46, 78, 8) == t46, "without cache");
  CHECK(t46 && t46->b.nlines > 2048 && t46->b.nlines < BUFR_MAXLINES_TABLEB, "all the lines of table B");
  CHECK(have_b("001001") && have_b("040001") && have_b("042001"), "the last classes of table B");
  CHECK(t46 && t46->d.nlines < BUFR_MAXLINES_TABLED && have_d("340028"), "all the lines of table D");
  bufrdeco_close(&b);

  // with the cache
  CHECK(bufrdeco_init(&b) == 0, "bufrdeco_init");
  bufrdeco_set_tables_dir(&b, dir);
  b.mask |= BUFRDECO_USE_TABLES_CACHE | BUFRDECO_LOCAL_TABLES;
  t30 = tables(30, 7, 0);
  t46 = tables(46, 7, 0);
  CHECK(t30 && t46 && t30 != t46, "each version in its place");
  CHECK(tables(30, 7, 0) == t30, "a version already read");
  CHECK(tables(30, 74, 0) == t30, "other centre with the same tables");
  CHECK(tables(30, 7, 1) == t30, "a local version without local tables");
  local = tables(30, 78, 8);
  CHECK(local && local != t30 && local->b.local_path[0], "local tables, not mixed with the others");
  CHECK(tables(30, 7, 0) == t30 && t30->b.local_path[0] == '\0', "and the ones of WMO after them");
  CHECK(b.cache.nt == 3, "three tables in the cache");

  // a changed reference does not stay for the next BUFR
  if (bufr_find_tableB_index(&i, &t30->b, "012101") == 0)
    {
      t30->b.item[i].reference = 77;
      tables(46, 7, 0);
      tables(30, 7, 0);
      CHECK(t30->b.item[i].reference == t30->b.item[i].reference_ori, "original reference");
    }

  // more tables than the cache has: the oldest ones are replaced
  for (v = 20; v <= 45; v++)
    {
      struct bufr_tables *t = tables(v, 7, 0);
      char name[32];
      snprintf(name, sizeof(name), "BUFR_%d_", v);
      CHECK(t != NULL && strstr(t->d.path, name) != NULL && strcmp(t->d.path, t->d.old_path) == 0, name);
    }
  CHECK(b.cache.nt == BUFRDECO_TABLES_CACHE_SIZE, "a full cache");
  bufrdeco_close(&b);

  // the cache set and no BUFR read
  CHECK(bufrdeco_init(&b) == 0, "bufrdeco_init");
  b.mask |= BUFRDECO_USE_TABLES_CACHE;
  bufrdeco_close(&b);
  CHECK(b.tables == NULL, "nothing left");
  return unit_result();
}
