/***************************************************************************
 *   Copyright (C) 2013-2026 by Guillermo Ballester Valor                  *
 *   gbv@ogimet.com                                                        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/
/*!
 \file bufr2tac_inventory.c
 \brief List of the stations of a BUFR, with the subset, date and position of each one
*/
#include "bufr2tac_internal.h"
#include <strings.h>

/*!
  \def INVENTORY_STEP
  \brief The array of stations grows by this number of elements
*/
#define INVENTORY_STEP 64

/*!
  \struct station_scan
  \brief State while the data of a subset are read to find its stations
*/
struct station_scan {
    struct bufr2tac_inventory* v; /*!< The inventory being filled */
    int subset; /*!< Index of the subset */
    int started; /*!< If = 0 the subset has no element in the inventory yet */
    int region; /*!< 0 01 003, -1 if not known */
    int subarea; /*!< 0 01 004 or 0 01 020, -1 if not known */
    int block; /*!< 0 01 001, -1 if not known */
    int significance; /*!< 0 08 021, -1 if not known */
    int date[5]; /*!< Year, month, day, hour and minute of the current station, -1 if not known */
    int next[5]; /*!< Date being read, to know if it is of another observation of the same station */
    int hour_taken; /*!< If = 1 the last hour read is the one in date, so the minute that follows is good */
    struct wigos_id wid; /*!< WIGOS id read, waiting to know to which station it belongs */
};

/*!
  \fn static struct bufr2tac_station* new_station(struct station_scan* c)
  \brief Adds an empty station to the inventory
  \param [in,out] c State of the scan
  \return Pointer to the new element, or NULL if there is no memory
*/
static struct bufr2tac_station* new_station(struct station_scan* c)
{
    struct bufr2tac_inventory* v = c->v;
    struct bufr2tac_station* s;
    int i;

    if (v->n == v->dim) {
        s = (struct bufr2tac_station*)realloc(v->st, (v->dim + INVENTORY_STEP) * sizeof(struct bufr2tac_station));
        if (s == NULL)
            return NULL;
        v->st = s;
        v->dim += INVENTORY_STEP;
    }
    s = &v->st[v->n++];
    memset(s, 0, sizeof(struct bufr2tac_station));
    s->subset = c->subset;
    s->lat = MET_GEO_MISSING;
    s->lon = MET_GEO_MISSING;
    c->started = 1;
    c->hour_taken = 0;
    for (i = 0; i < 5; i++)
        c->date[i] = -1;
    return s;
}

/*!
  \fn static struct bufr2tac_station* target_station(struct station_scan* c, const char* index, const char* callsign)
  \brief Gives the station to which the data being read belong, a new one if the identifiers change
  \param [in,out] c State of the scan
  \param [in] index Index just read, NULL if it was other thing, or empty at the end of the subset
  \param [in] callsign Call sign just read, or NULL
  \return Pointer to the station, or NULL if there is no memory

  Some BUFR repeat the template for several stations in one subset. A new station begins when an
  identifier differs from the one already known. The WIGOS id comes before the others, so it waits in
  c->wid until the next index, date or position tells whether it belongs to a new station.
*/
static struct bufr2tac_station* target_station(struct station_scan* c, const char* index, const char* callsign)
{
    struct bufr2tac_station* s = NULL;
    int other = 0;

    if (c->started) {
        s = &c->v->st[c->v->n - 1];
        if (index && index[0] && s->index[0] && strcmp(index, s->index))
            other = 1;
        if (callsign && s->callsign[0] && strcmp(callsign, s->callsign))
            other = 1;
        if (c->wid.local_id[0]) {
            if (s->wid.local_id[0]) {
                if (c->wid.series != s->wid.series || c->wid.issuer != s->wid.issuer || c->wid.issue != s->wid.issue ||
                    strcmp(c->wid.local_id, s->wid.local_id))
                    other = 1;
            } else if (index == NULL && callsign == NULL && c->date[0] >= 0) {
                other = 1; // a date or a position after a WIGOS id, when this station has already its own
            }
        }
    }
    if (s == NULL || other) {
        if ((s = new_station(c)) == NULL)
            return NULL;
    }
    if (c->wid.local_id[0]) {
        s->wid = c->wid;
        c->wid.local_id[0] = '\0';
    }
    return s;
}

/*!
  \fn static int get_text(char* target, size_t dim, const struct bufr_atom_data* a)
  \brief Gets a text of the BUFR without blanks at the ends and in valid UTF-8
  \param [out] target String where to set the text
  \param [in] dim Size of target
  \param [in] a Data with the text
  \return 1 if there is a text, 0 if it is missing or blank
*/
static int get_text(char* target, size_t dim, const struct bufr_atom_data* a)
{
    char aux[BUFR_CVAL_LENGTH];

    snprintf(aux, sizeof(aux), "%s", a->cval);
    adjust_string(aux);
    if (aux[0] == '\0' || aux[0] == '\xff') // blank, or missing with all the bits set
        return 0;
    string_to_utf8(target, dim, aux);
    return target[0] != '\0';
}

/*!
  \fn static int scan_x01(struct station_scan* c, const struct bufr_atom_data* a)
  \brief Reads the identifiers and the name of a station, descriptors with X = 01
  \param [in,out] c State of the scan
  \param [in] a Data to read, not missing
  \return 0 on success, 1 if there is no memory
*/
static int scan_x01(struct station_scan* c, const struct bufr_atom_data* a)
{
    struct bufr2tac_station* s;
    char index[16], text[80];
    int ival = bufr2tac_value_to_int(a->val);

    index[0] = '\0';
    switch (a->desc.y) {
    case 1: // 0 01 001 . WMO block number
        c->block = ival;
        return 0;

    case 2: // 0 01 002 . WMO station number
        // 00000 is not a station: some centres write it when there is only a WIGOS id
        if (c->block >= 0 && c->block < 100 && ival >= 0 && ival < 1000 && (c->block || ival))
            snprintf(index, sizeof(index), "%02d%03d", c->block, ival);
        break;

    case 3: // 0 01 003 . WMO Region
        c->region = ival;
        return 0;

    case 4: // 0 01 004 . WMO Subarea
    case 20: // 0 01 020 . WMO region subarea
        c->subarea = ival;
        return 0;

    case 5: // 0 01 005 . Buoy or platform identifier: A1bwnbnbnb with the region and the subarea
        if (ival < 0 || ival > 99999)
            return 0;
        if (c->region >= 0 && c->region < 10 && c->subarea >= 0 && c->subarea < 10)
            snprintf(index, sizeof(index), ival < 1000 ? "%d%d%03d" : "%d%d%05d",
                c->region ? c->region : 7, c->subarea, ival); // region 0 is the Antarctic, 7 in A1
        else
            snprintf(index, sizeof(index), "%05d", ival);
        break;

    case 87: // 0 01 087 . WMO marine observing platform extended identifier, A1bwnnnnn
        if (ival < 0 || ival > 9999999)
            return 0;
        if (ival % 100000 < 1000) // it is the same as A1bwnnn
            snprintf(index, sizeof(index), "%02d%03d", ival / 100000, ival % 100000);
        else
            snprintf(index, sizeof(index), "%07d", ival);
        break;

    case 10: // 0 01 010 . Stationary buoy platform identifier
    case 11: // 0 01 011 . Ship or mobile land station identifier
        if (get_text(text, sizeof(s->callsign), a) == 0)
            return 0;
        if ((s = target_station(c, NULL, text)) == NULL)
            return 1;
        snprintf(s->callsign, sizeof(s->callsign), "%s", text);
        return 0;

    case 15: // 0 01 015 . Station or site name
    case 18: // 0 01 018 . Short station or site name
    case 19: // 0 01 019 . Long station or site name
        if (get_text(text, sizeof(text), a) == 0)
            return 0;
        if ((s = target_station(c, NULL, NULL)) == NULL)
            return 1;
        snprintf(s->name, sizeof(s->name), "%s", text); // the last one, as in the reports
        return 0;

    case 125: // 0 01 125 . WIGOS identifier series
        memset(&c->wid, 0, sizeof(c->wid));
        c->wid.series = (uint8_t)ival;
        return 0;

    case 126: // 0 01 126 . WIGOS issuer of identifier
        c->wid.issuer = (uint16_t)ival;
        return 0;

    case 127: // 0 01 127 . WIGOS issue number
        c->wid.issue = (uint16_t)ival;
        return 0;

    case 128: // 0 01 128 . WIGOS local identifier
        if (get_text(c->wid.local_id, sizeof(c->wid.local_id), a) == 0)
            c->wid.local_id[0] = '\0';
        return 0;

    default:
        return 0;
    }

    if (index[0]) {
        if ((s = target_station(c, index, NULL)) == NULL)
            return 1;
        snprintf(s->index, sizeof(s->index), "%s", index);
    }
    return 0;
}

/*!
  \fn static int scan_next_date(struct station_scan* c, int k, int ival)
  \brief Adds an element to the inventory if a subset has another observation of the same station
  \param [in,out] c State of the scan
  \param [in] k Element of the date just read, 0 for the year to 4 for the minute
  \param [in] ival Its value
  \return 0 on success, 1 if there is no memory

  Some centres (e.g. LOWM) send in a subset the observations of a station every 10 minutes, each one with
  its date. Only a complete date without time significance is taken as the one of an observation: the years
  of the normals of a CLIMAT, or the time of the last position of a buoy, are not.
*/
static int scan_next_date(struct station_scan* c, int k, int ival)
{
    struct bufr2tac_station s;
    size_t i;

    if (k == 0)
        c->next[1] = c->next[2] = c->next[3] = c->next[4] = -1;
    else if (c->next[k - 1] < 0)
        return 0; // it does not follow the other elements of a date
    c->next[k] = ival;
    if (k < 4)
        return 0;

    s = c->v->st[c->v->n - 1];
    if (c->significance >= 0 || c->date[4] < 0)
        return 0;
    snprintf(s.datime, sizeof(s.datime), "%04d%02d%02d%02d%02d", c->next[0] % 10000, c->next[1] % 100, c->next[2] % 100,
        c->next[3] % 100, c->next[4] % 100);
    for (i = c->v->n; i > 0 && c->v->st[i - 1].subset == c->subset; i--) {
        const struct bufr2tac_station* o = &c->v->st[i - 1];
        if (strcmp(o->datime, s.datime) == 0 && strcmp(o->index, s.index) == 0 && strcmp(o->callsign, s.callsign) == 0 &&
            strcmp(o->wid.local_id, s.wid.local_id) == 0)
            return 0; // already in the list
    }
    if (new_station(c) == NULL)
        return 1;
    c->v->st[c->v->n - 1] = s;
    memcpy(c->date, c->next, sizeof(c->date));
    return 0;
}

/*!
  \fn static int scan_x04(struct station_scan* c, const struct bufr_atom_data* a)
  \brief Reads the date and time of a station, descriptors 0 04 001 to 0 04 005
  \param [in,out] c State of the scan
  \param [in] a Data to read, not missing
  \return 0 on success, 1 if there is no memory

  As in the reports, the first date is taken, but the time of the last known position of a buoy
  (0 08 021 = 26) is not, and the nominal reporting time (0 08 021 = 25) replaces a former one. Another
  complete date is another observation, see scan_next_date().
*/
static int scan_x04(struct station_scan* c, const struct bufr_atom_data* a)
{
    static const int min[5] = { 1900, 1, 1, 0, 0 };
    static const int max[5] = { 2100, 12, 31, 23, 59 };
    struct bufr2tac_station* s;
    int k = (int)a->desc.y - 1, ival = bufr2tac_value_to_int(a->val);

    if (k < 0 || k > 4 || ival < min[k] || ival > max[k] || c->significance == 26)
        return 0;
    if ((s = target_station(c, NULL, NULL)) == NULL)
        return 1;

    if (k == 4) {
        // the minute goes with its hour, never with the one of another date
        if (c->hour_taken == 0 || (c->date[4] >= 0 && c->significance != 25))
            return scan_next_date(c, k, ival);
    } else {
        if (k == 3)
            c->hour_taken = 0;
        if (c->date[k] >= 0 && c->significance != 25)
            return scan_next_date(c, k, ival);
        if (k == 3) {
            c->hour_taken = 1;
            c->date[4] = -1;
        }
    }
    c->date[k] = ival;

    // a missing minute is taken as 00, as in the reports
    if (c->date[0] >= 0 && c->date[1] >= 0 && c->date[2] >= 0 && c->date[3] >= 0)
        snprintf(s->datime, sizeof(s->datime), "%04d%02d%02d%02d%02d", c->date[0] % 10000, c->date[1] % 100, c->date[2] % 100,
            c->date[3] % 100, c->date[4] < 0 ? 0 : c->date[4] % 100);
    return 0;
}

/*!
  \fn int bufr2tac_scan_subset(struct bufr2tac_inventory* v, const struct bufrdeco_subset_sequence_data* sq, int subset)
  \brief Adds to the inventory the stations of a subset
  \param [in,out] v The inventory
  \param [in] sq Data of the subset
  \param [in] subset Index of the subset
  \return 0 on success, 1 if there is no memory
*/
int bufr2tac_scan_subset(struct bufr2tac_inventory* v, const struct bufrdeco_subset_sequence_data* sq, int subset)
{
    struct station_scan c;
    struct bufr2tac_station* s;
    size_t i;
    int k;

    memset(&c, 0, sizeof(c));
    c.v = v;
    c.subset = subset;
    c.region = c.subarea = c.block = c.significance = -1;
    for (k = 0; k < 5; k++)
        c.date[k] = c.next[k] = -1;

    for (i = 0; i < sq->nd; i++) {
        const struct bufr_atom_data* a = &sq->sequence[i];

        if (a->desc.f != 0 || a->associated_to)
            continue;
        if (a->mask & DESCRIPTOR_VALUE_MISSING) {
            // a missing value cancels the former one
            if (a->desc.x == 8 && a->desc.y == 21)
                c.significance = -1;
            else if (a->desc.x == 1 && a->desc.y == 1)
                c.block = -1;
            else if (a->desc.x == 4 && a->desc.y == 4)
                c.hour_taken = 0;
            continue;
        }

        switch (a->desc.x) {
        case 1:
            if (scan_x01(&c, a))
                return 1;
            break;

        case 4:
            if (scan_x04(&c, a))
                return 1;
            break;

        case 5: // 0 05 001 and 0 05 002 . Latitude
        case 6: // 0 06 001 and 0 06 002 . Longitude
            if ((a->desc.y != 1 && a->desc.y != 2) || fabs(a->val) > (a->desc.x == 5 ? 90.0 : 180.0))
                break;
            if ((s = target_station(&c, NULL, NULL)) == NULL)
                return 1;
            if (a->desc.x == 5 && s->lat == MET_GEO_MISSING)
                s->lat = a->val;
            else if (a->desc.x == 6 && s->lon == MET_GEO_MISSING)
                s->lon = a->val;
            break;

        case 8:
            if (a->desc.y == 21) // 0 08 021 . Time significance
                c.significance = bufr2tac_value_to_int(a->val);
            break;

        default:
            break;
        }
    }

    // a WIGOS id after all the other data
    if (c.wid.local_id[0] && target_station(&c, "", NULL) == NULL)
        return 1;
    return 0;
}

/*!
  \fn int bufr2tac_get_inventory(struct bufr2tac_inventory* v, struct bufrdeco* b, char* err)
  \brief Gets the list of stations of a BUFR, without making the reports
  \param [in,out] v Pointer to the inventory. Set it to zeros before the first call. It can be used again for
  other BUFR, and at the end it is freed with bufr2tac_free_inventory()
  \param [in,out] b Pointer to the struct \ref bufrdeco, after bufrdeco_read_bufr() and bufrdeco_parse_tree()
  \param [out] err String of at least ERR_SIZE chars where to write the error, if any
  \return 0 on success, 1 on error (err says why)

  There is an element for each subset that has some identifier, date or position, and more than one
  if the subset has the data of several stations, or of several times of the same station. If a subset cannot be decoded, the inventory has the
  subsets before it and v->complete is 0.

  It works for any BUFR, also for those that give no report. The date is the one of the BUFR: the exact
  launch time of a TEMP or PILOT, that the report rounds to the hour. The data have to be decoded, because in a
  BUFR that is not compressed the length of a subset is not known until it is read, so it only pays to
  get the inventory many times if the result is kept.
*/
int bufr2tac_get_inventory(struct bufr2tac_inventory* v, struct bufrdeco* b, char* err)
{
    struct bufrdeco_subset_sequence_data* sq;
    buf_t i;

    if (v == NULL || b == NULL || err == NULL)
        return 1;

    v->n = 0;
    v->complete = 0;
    for (i = 0; i < b->sec3.subsets; i++) {
        if ((sq = bufrdeco_get_target_subset_sequence_data(i, b)) == NULL) {
            snprintf(err, ERR_SIZE, "%s(): cannot decode the subset %u", __func__, (unsigned)i);
            return 1;
        }
        if (bufr2tac_scan_subset(v, sq, (int)i)) {
            snprintf(err, ERR_SIZE, "%s(): cannot alloc memory for the inventory", __func__);
            return 1;
        }
    }
    v->complete = 1;
    return 0;
}

/*!
  \fn void bufr2tac_free_inventory(struct bufr2tac_inventory* v)
  \brief Frees the memory of an inventory and leaves it empty, ready to be used again
  \param [in,out] v Pointer to the inventory
*/
void bufr2tac_free_inventory(struct bufr2tac_inventory* v)
{
    if (v == NULL)
        return;
    free(v->st);
    memset(v, 0, sizeof(struct bufr2tac_inventory));
}

/*!
  \fn static char* print_wigos(char* target, size_t dim, const struct bufr2tac_station* s)
  \brief Writes the WIGOS id of a station as series-issuer-issue-local
  \param [out] target String where to write it, empty if the station has no WIGOS id
  \param [in] dim Size of target
  \param [in] s Pointer to the station
  \return target
*/
static char* print_wigos(char* target, size_t dim, const struct bufr2tac_station* s)
{
    target[0] = '\0';
    if (s->wid.local_id[0])
        snprintf(target, dim, "%u-%u-%u-%s", (unsigned)s->wid.series, (unsigned)s->wid.issuer, (unsigned)s->wid.issue,
            s->wid.local_id);
    return target;
}

/*!
  \fn int bufr2tac_find_station(const struct bufr2tac_inventory* v, const char* id, const char* datime, int first)
  \brief Finds a station and time in an inventory
  \param [in] v Pointer to the inventory
  \param [in] id Index, call sign or WIGOS id (series-issuer-issue-local) of the station, in upper or lower
  case. NULL or empty for any station
  \param [in] datime Date and time as YYYYMMDDHHmm, or only its beginning: 2014101821 is any minute of that
  hour and 20141018 any time of that day. NULL or empty for any time
  \param [in] first Element of the inventory where to start, 0 for the first search
  \return Position in v->st of the first station found, or -1 if there is no more

  A BUFR can have the same station several times. To get all, call again with the last result plus 1.
*/
int bufr2tac_find_station(const struct bufr2tac_inventory* v, const char* id, const char* datime, int first)
{
    size_t i;
    char wigos[64];

    if (v == NULL || first < 0)
        return -1;
    for (i = (size_t)first; i < v->n; i++) {
        const struct bufr2tac_station* s = &v->st[i];

        if (datime && datime[0] && strncmp(s->datime, datime, strlen(datime)))
            continue;
        if (id && id[0] && strcasecmp(id, s->index) && strcasecmp(id, s->callsign) &&
            strcasecmp(id, print_wigos(wigos, sizeof(wigos), s)))
            continue;
        return (int)i;
    }
    return -1;
}

/*!
  \fn static char* descriptor_name(char* target, size_t dim, const struct bufrdeco* b, const struct bufr_descriptor* d)
  \brief Gets the name of an element (table B) or a sequence (table D) from the tables of the BUFR
  \param [out] target String where to set the name, empty if the tables do not give it
  \param [in] dim Size of target
  \param [in] b Pointer to the struct \ref bufrdeco with the tables already read
  \param [in] d The descriptor
  \return target
*/
static char* descriptor_name(char* target, size_t dim, const struct bufrdeco* b, const struct bufr_descriptor* d)
{
    buf_t i, end;
    size_t n;

    target[0] = '\0';
    if (b->tables == NULL || d->x > 63)
        return target;
    if (d->f == 0) {
        // with local tables the elements of a class are not always together, y_ref gives the position
        i = b->tables->b.x_start[d->x] + b->tables->b.y_ref[d->x][d->y];
        if (i < BUFR_MAXLINES_TABLEB && b->tables->b.item[i].x == d->x && b->tables->b.item[i].y == d->y)
            snprintf(target, dim, "%s", b->tables->b.item[i].name);
    } else if (d->f == 3) {
        end = b->tables->d.x_start[d->x] + b->tables->d.num[d->x];
        for (i = b->tables->d.x_start[d->x]; i < end && i < BUFR_MAXLINES_TABLED; i++) {
            if (strcmp(b->tables->d.item[i].key, d->c) == 0) {
                // the WMO tables write the title of a sequence between parentheses
                n = strlen(b->tables->d.item[i].description);
                if (n > 2 && b->tables->d.item[i].description[0] == '(' && b->tables->d.item[i].description[n - 1] == ')')
                    snprintf(target, dim, "%.*s", (int)(n - 2), b->tables->d.item[i].description + 1);
                else
                    snprintf(target, dim, "%s", b->tables->d.item[i].description);
                break;
            }
        }
    }
    adjust_string(target);
    return target;
}

/*!
  \fn int print_json_inventory(FILE* f, const struct bufr2tac_inventory* v, const struct bufrdeco* b, const char* id, const char* datime)
  \brief Prints an inventory in json format
  \param [in] f Pointer to a file already open by caller routine
  \param [in] v Pointer to the inventory
  \param [in] b Pointer to the struct \ref bufrdeco from which the inventory was got
  \param [in] id Print only this station, see bufr2tac_find_station(). NULL for all
  \param [in] datime Print only this time, see bufr2tac_find_station(). NULL for all
  \return 0 on success

  The descriptors are the ones of Section 3, not expanded, with their name when the tables have it: they
  say which kind of data the BUFR has. The object is always printed, with an empty list if nothing is found. The unknown data are left out.
*/
int print_json_inventory(FILE* f, const struct bufr2tac_inventory* v, const struct bufrdeco* b, const char* id, const char* datime)
{
    char wigos[64], name[BUFR_EXPLAINED_LENGTH];
    buf_t k;
    int i, n = 0;

    fprintf(f, "{\"inventory\": {\n  \"bufrfile\": \"");
    print_json_string(f, b->header.filename);
    fprintf(f, "\",\n");
    if (b->header.bname[0])
        fprintf(f, "  \"gts_header\": \"%s %s %s %s\",\n", b->header.bname, b->header.center, b->header.dtrel, b->header.order);
    fprintf(f, "  \"category\": %u,\n  \"subsets\": %u,\n  \"complete\": %s,\n  \"descriptors\": [", (unsigned)b->sec1.category,
        (unsigned)b->sec3.subsets, v->complete ? "true" : "false");
    for (k = 0; k < b->sec3.ndesc; k++) {
        fprintf(f, "%s\n    {\"descriptor\": \"%s\"", k ? "," : "", b->sec3.unexpanded[k].c);
        if (descriptor_name(name, sizeof(name), b, &b->sec3.unexpanded[k])[0]) {
            fprintf(f, ", \"name\": \"");
            print_json_string(f, name);
            fprintf(f, "\"");
        }
        fprintf(f, "}");
    }
    fprintf(f, "%s],\n  \"stations\": [", k ? "\n  " : "");

    for (i = bufr2tac_find_station(v, id, datime, 0); i >= 0; i = bufr2tac_find_station(v, id, datime, i + 1)) {
        const struct bufr2tac_station* s = &v->st[i];

        fprintf(f, "%s\n    {\"subset\": %d", n++ ? "," : "", s->subset);
        if (s->index[0])
            fprintf(f, ", \"index\": \"%s\"", s->index);
        if (s->callsign[0]) {
            fprintf(f, ", \"callsign\": \"");
            print_json_string(f, s->callsign);
            fprintf(f, "\"");
        }
        if (s->wid.local_id[0]) {
            fprintf(f, ", \"wigos\": \"");
            print_json_string(f, print_wigos(wigos, sizeof(wigos), s));
            fprintf(f, "\"");
        }
        if (s->name[0]) {
            fprintf(f, ", \"name\": \"");
            print_json_string(f, s->name);
            fprintf(f, "\"");
        }
        if (s->datime[0])
            fprintf(f, ", \"datetime\": \"%s\"", s->datime);
        if (s->lat != MET_GEO_MISSING && s->lon != MET_GEO_MISSING)
            fprintf(f, ", \"latitude\": %.6lf, \"longitude\": %.6lf", s->lat, s->lon);
        fprintf(f, "}");
    }
    fprintf(f, "%s]\n}}\n", n ? "\n  " : "");
    return 0;
}
