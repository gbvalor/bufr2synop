/*
 * Unit tests for the identification descriptors (bufr2tac_x01.c).
 */
#include "bufr2tac_internal.h"
#include "unit.h"

/*
 * 0 01 101, state identifier: the text of the code table is copied into a field of 80 bytes
 * (s->country). A longer text, as the 109 characters of a BUFR of UMRR (Latvia) of 2021-06-02,
 * is cut to 79 characters and must not write past the end of the field.
 * kind: 0 synop, 1 buoy, 2 temp
 */
static void feed_state(int kind, const char *text, struct bufr2tac_subset_state *st)
{
  static struct synop_chunks syn;
  static struct buoy_chunks buoy;
  static struct temp_chunks temp;
  static struct bufr_atom_data atom;

  memset(&syn, 0, sizeof(syn));
  memset(&buoy, 0, sizeof(buoy));
  memset(&temp, 0, sizeof(temp));
  memset(&atom, 0, sizeof(atom));
  memset(st, 0, sizeof(*st));
  atom.desc.x = 1;
  atom.desc.y = 101;
  snprintf(atom.ctable, sizeof(atom.ctable), "%s", text);
  st->a = &atom;
  if (kind == 0)
    syn_parse_x01(&syn, st);
  else if (kind == 1)
    buoy_parse_x01(&buoy, st);
  else
    temp_parse_x01(&temp, st);
}

static void test_state_identifier(void)
{
  static const char *kinds[] = {"synop", "buoy", "temp"};
  char text[130], what[64];
  struct bufr2tac_subset_state *st;
  int k;

  memset(text, 0x41, 109); /* 109 times the letter A */
  text[109] = 0;
  st = calloc(1, sizeof(*st));
  CHECK(st != NULL, "memory");
  if (st == NULL)
    return;
  for (k = 0; k < 3; k++) {
    snprintf(what, sizeof(what), "%s: short state identifier", kinds[k]);
    feed_state(k, "Spain", st);
    CHECK_STR(st->country, "Spain", what);
    CHECK((st->mask & SUBSET_MASK_HAVE_COUNTRY) != 0, "the country is marked as known");

    snprintf(what, sizeof(what), "%s: state identifier of 109 characters is cut to 79", kinds[k]);
    feed_state(k, text, st);
    CHECK(strlen(st->country) == sizeof(st->country) - 1, what);
  }
  free(st);
}

int main(void)
{
  test_state_identifier();
  return unit_result();
}
