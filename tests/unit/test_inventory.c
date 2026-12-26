/* Unit tests for bufr2tac_inventory.c: the stations of a subset and the search in the inventory. */
#include "bufr2tac_internal.h"
#include "unit.h"

static struct bufr_atom_data atoms[64];
static struct bufrdeco_subset_sequence_data sq;

static void start(void)
{
  memset(atoms, 0, sizeof(atoms));
  sq.sequence = atoms;
  sq.nd = 0;
}

static struct bufr_atom_data *num(int x, int y, double val)
{
  struct bufr_atom_data *a = &atoms[sq.nd++];
  a->desc.x = x;
  a->desc.y = y;
  a->val = val;
  return a;
}

static void missing(int x, int y)
{
  num(x, y, 0.0)->mask |= DESCRIPTOR_VALUE_MISSING;
}

static void text(int x, int y, const char *s)
{
  strcpy(num(x, y, 0.0)->cval, s);
}

static void wigos(int issuer, const char *local)
{
  num(1, 125, 0);
  num(1, 126, issuer);
  num(1, 127, 0);
  text(1, 128, local);
}

static void date(int day, int hour, int minute)
{
  num(4, 1, 2026);
  num(4, 2, 12);
  num(4, 3, day);
  num(4, 4, hour);
  num(4, 5, minute);
}

int main(void)
{
  struct bufr2tac_inventory v;

  memset(&v, 0, sizeof(v));

  /* one station: the WIGOS id comes before the index and is of the same station */
  start();
  wigos(20000, "08221");
  num(1, 1, 8);
  num(1, 2, 221);
  text(1, 15, "MADRID  ");
  date(4, 6, 0);
  num(5, 1, 40.45);
  num(6, 1, -3.55);
  num(4, 1, 1991); /* years of a CLIMAT normal: they are not another observation */
  num(4, 1, 2020);
  num(8, 21, 26); /* nor the time of the last known position */
  date(3, 6, 0);
  CHECK(bufr2tac_scan_subset(&v, &sq, 0) == 0 && v.n == 1, "one station");
  CHECK_STR(v.st[0].index, "08221", "index");
  CHECK_STR(v.st[0].wid.local_id, "08221", "local id");
  CHECK_STR(v.st[0].name, "MADRID", "name");
  CHECK_STR(v.st[0].datime, "202612040600", "date");
  CHECK(v.st[0].lat == 40.45 && v.st[0].lon == -3.55, "position");

  /* several stations in one subset, each with its WIGOS id before the index */
  start();
  wigos(428, "1");
  num(1, 1, 26);
  num(1, 2, 313);
  date(4, 6, 0);
  num(5, 1, 57.0);
  num(6, 1, 24.0);
  wigos(428, "2");
  num(1, 1, 26);
  num(1, 2, 314);
  date(4, 7, 0);
  CHECK(bufr2tac_scan_subset(&v, &sq, 1) == 0 && v.n == 3, "two stations in a subset");
  CHECK_STR(v.st[1].index, "26313", "first index");
  CHECK_STR(v.st[1].wid.local_id, "1", "first local id");
  CHECK_STR(v.st[1].datime, "202612040600", "first date");
  CHECK_STR(v.st[2].index, "26314", "second index");
  CHECK_STR(v.st[2].wid.local_id, "2", "second local id");
  CHECK_STR(v.st[2].datime, "202612040700", "second date");
  CHECK(v.st[2].subset == 1 && v.st[2].lat == MET_GEO_MISSING, "second station without position");

  /* two stations that have only WIGOS id */
  start();
  wigos(276, "A");
  missing(1, 1);
  missing(1, 2);
  date(4, 6, 0);
  wigos(276, "B");
  missing(1, 1);
  missing(1, 2);
  date(4, 6, 10);
  CHECK(bufr2tac_scan_subset(&v, &sq, 2) == 0 && v.n == 5, "two stations with only WIGOS id");
  CHECK_STR(v.st[3].wid.local_id, "A", "first of them");
  CHECK_STR(v.st[4].datime, "202612040610", "date of the second of them");

  /* a WIGOS id after all the other data is of the same station */
  start();
  num(1, 1, 8);
  num(1, 2, 222);
  date(4, 6, 0);
  wigos(20000, "08222");
  CHECK(bufr2tac_scan_subset(&v, &sq, 3) == 0 && v.n == 6, "WIGOS id at the end");
  CHECK_STR(v.st[5].wid.local_id, "08222", "local id at the end");

  /* buoy: the time of the last known position is not taken and the nominal one replaces the former */
  start();
  num(1, 87, 6202345);
  num(8, 21, 26);
  date(3, 1, 11);
  missing(8, 21);
  date(4, 5, 50);
  num(8, 21, 25);
  date(4, 6, 0);
  CHECK(bufr2tac_scan_subset(&v, &sq, 4) == 0 && v.n == 7, "buoy");
  CHECK_STR(v.st[6].index, "6202345", "buoy identifier");
  CHECK_STR(v.st[6].datime, "202612040600", "nominal time");

  /* the minute of another date does not complete an hour without minute */
  start();
  num(1, 87, 6200101);
  num(4, 1, 2026);
  num(4, 2, 12);
  num(4, 3, 4);
  num(4, 4, 6);
  missing(4, 5);
  num(4, 4, 9); /* another hour, with its minute */
  num(4, 5, 40);
  CHECK(bufr2tac_scan_subset(&v, &sq, 5) == 0 && v.n == 8, "missing minute");
  CHECK_STR(v.st[7].index, "62101", "buoy identifier of five figures");
  CHECK_STR(v.st[7].datime, "202612040600", "missing minute is 00");

  /* ship, and a subset with everything missing or out of range, which gives no element */
  start();
  text(1, 11, "eabc  ");
  date(4, 6, 0);
  CHECK(bufr2tac_scan_subset(&v, &sq, 6) == 0 && v.n == 9, "ship");
  CHECK_STR(v.st[8].callsign, "eabc", "call sign");
  start();
  missing(1, 1);
  missing(1, 2);
  text(1, 11, "        ");
  num(4, 2, 13);
  num(5, 1, 95.0);
  CHECK(bufr2tac_scan_subset(&v, &sq, 7) == 0 && v.n == 9, "empty subset");

  /* search */
  CHECK(bufr2tac_find_station(&v, "08221", "2026120406", 0) == 0, "find by index and hour");
  CHECK(bufr2tac_find_station(&v, "08221", "2026120407", 0) == -1, "not at that hour");
  CHECK(bufr2tac_find_station(&v, "8221", NULL, 0) == -1, "not a part of an index");
  CHECK(bufr2tac_find_station(&v, "0-428-0-2", "", 0) == 2, "find by WIGOS id");
  CHECK(bufr2tac_find_station(&v, "EABC", NULL, 0) == 8, "find by call sign, any case");
  CHECK(bufr2tac_find_station(&v, NULL, "2026120407", 0) == 2, "any station at that hour");
  CHECK(bufr2tac_find_station(&v, NULL, "2026120406", 1) == 1, "search from a position");
  CHECK(bufr2tac_find_station(&v, NULL, NULL, 9) == -1, "nothing after the last one");

  /* several observations of a station in one subset, each with its date */
  start();
  num(1, 1, 78);
  num(1, 2, 896);
  date(3, 20, 59);
  date(3, 21, 9);
  date(3, 21, 9); /* repeated: it is not another one */
  date(3, 21, 19);
  CHECK(bufr2tac_scan_subset(&v, &sq, 8) == 0 && v.n == 12, "three times in a subset");
  CHECK_STR(v.st[9].datime, "202612032059", "first time");
  CHECK_STR(v.st[11].datime, "202612032119", "last time");
  CHECK_STR(v.st[11].index, "78896", "index of the last time");
  CHECK(bufr2tac_find_station(&v, "78896", "202612032109", 0) == 10, "find one of the times");

  bufr2tac_free_inventory(&v);
  CHECK(v.st == NULL && v.n == 0, "free");
  return unit_result();
}
