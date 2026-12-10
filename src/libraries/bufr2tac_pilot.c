/***************************************************************************
 *   Copyright (C) 2004-2026 by Guillermo Ballester Valor                  *
 *   gbv@ogimet.com                                                        *
 *                                                                         *
 *   This file is part of bufr2synop                                       *
 *                                                                         *
 *   Ogimet is free software; you can redistribute it and/or modify        *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   Ogimet is distributed in the hope that it will be useful,             *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, see <http://www.gnu.org/licenses/>.  *
 *                                                                         *
 ***************************************************************************/
/*!
 \file bufr2tac_pilot.c
 \brief file with the code to parse a sequence as a FM 32 PILOT, FM 33 PILOT SHIP or FM 34 PILOT MOBIL

 The BUFR templates of a PILOT (B/C 20) are 3 09 050, with pressure as the vertical coordinate, and
 3 09 051, with geopotential height. Both have the same descriptors as the TEMP templates but 0 07 009,
 so the first pass is the one of the TEMP, temp_parse_sequence(), which leaves the points of the sounding
 in a struct \ref temp_raw_data. Then parse_pilot_raw_data() selects and codes the levels of each part:

 - Standard isobaric surfaces (flag bit 2 of 0 08 042) go to section 2 of Parts A and C. In a BUFR by
   heights the levels have no pressure, so the first flagged level is matched with the nearest standard
   surface in the standard atmosphere, and the next ones with the next surfaces (B/C 20.7.2.1).
 - Maximum wind levels (bit 4) go to section 3 of Parts A and C, greatest speed first (32.2.3.2).
 - Surface, significant, maximum wind, top, regional and missing wind boundary levels go to section 4
   of Parts B and D, in units of 300 or 500 m (groups 9tnu1u2u3) or in pressure (21212 nnPPP).

 Parts A and B have the levels up to and including 100 hPa (32.1.2). In a BUFR by heights, the altitude
 of the 100 hPa standard level is the limit.
*/
#include "bufr2tac_internal.h"

// Standard isobaric surfaces of a PILOT, in hPa (Regulation 32.2.2.1). Part A has the first
// PILOT_STD_NA of them, Part C the others
static const int pilot_std_hpa[] = { 850, 700, 500, 400, 300, 250, 200, 150, 100, 70, 50, 30, 20, 10 };

// Their geopotential heights in the ICAO standard atmosphere (gpm). They are only used to know which
// standard surface is the first one flagged in a BUFR by heights
static const double pilot_std_isa_h[] = { 1457.0, 3012.0, 5574.0, 7185.0, 9164.0, 10363.0, 11784.0,
    13608.0, 16180.0, 18442.0, 20576.0, 23849.0, 26481.0, 31055.0 };

#define PILOT_NSTD (sizeof(pilot_std_hpa) / sizeof(pilot_std_hpa[0]))
#define PILOT_STD_NA (9) // 850 to 100 hPa
#define PILOT_STD_100HPA (8) // index of 100 hPa in pilot_std_hpa

// Bits of the arrays of a PILOT that got more levels than they can store
#define PILOT_LOST_MAXIMUM_WIND (1)
#define PILOT_LOST_SIGNIFICANT_WIND (2)

// Flags of 0 08 042 of the levels coded in section 4 of Parts B and D. A level with all flags at 0 is
// a level determined by national decision (B/C 20.10), and also goes there
#define PILOT_SEC4_FLAGS (TEMP_POINT_MASK_SURFACE | TEMP_POINT_MASK_MAXIMUM_WIND_LEVEL | TEMP_POINT_MASK_SIGNIFICANT_WIND_LEVEL \
    | TEMP_POINT_MASK_BEGINNING_OF_MISSING_WIND_DATA | TEMP_POINT_MASK_END_OF_MISSING_WIND_DATA                                 \
    | TEMP_POINT_MASK_TOP_OF_WIND_SOUNDING | TEMP_POINT_MASK_LEVEL_DETERMINED_BY_REGIONAL_DECISION)

/*!
  \struct pilot_sec4_aux
  \brief Bookkeeping of section 4 of a part B or D while it is filled. Index i is the one of wd[i]
*/
struct pilot_sec4_aux {
    int has_sfc; /*!< 1 if the first level is the surface (nn = 00, or u1 = /) */
    double v[PILOT_NMAX_POINTS]; /*!< Vertical coordinate of the level, gpm or Pa */
    int flags[PILOT_NMAX_POINTS]; /*!< Flags of 0 08 042 of the level */
    int key[PILOT_NMAX_POINTS]; /*!< Heights: indicator * 1000 + altitude in units, -1 for the surface */
    int prio[PILOT_NMAX_POINTS]; /*!< Heights: 2 regional fixed level, 1 maximum wind or top, 0 other */
    double dev[PILOT_NMAX_POINTS]; /*!< Heights: distance from the altitude of its units, gpm */
};

/*!
  \fn static void pilot_set_sec1(struct pilot_sec1 *d, const struct temp_chunks *t, const char *MiMi, const char *MjMj)
  \brief Sets section 1 of a part of a PILOT from the one parsed in the scratch TEMP
  \param [out] d Pointer to the section 1 to set
  \param [in] t Pointer to the scratch \ref temp_chunks of the first pass
  \param [in] MiMi PP, QQ or EE
  \param [in] MjMj AA, BB, CC or DD
*/
static void pilot_set_sec1(struct pilot_sec1* d, const struct temp_chunks* t, const char* MiMi, const char* MjMj)
{
    const struct temp_acd_sec1* a = &t->a.s1;

#define PILOT_COPY(dst, src) snprintf(dst, sizeof(dst), "%s", src)
    PILOT_COPY(d->MiMi, MiMi);
    PILOT_COPY(d->MjMj, MjMj);
    PILOT_COPY(d->A1, a->A1);
    PILOT_COPY(d->bw, a->bw);
    PILOT_COPY(d->D_D, a->D_D);
    PILOT_COPY(d->YYGG, a->YYGG);
    PILOT_COPY(d->a4, t->b.s1.a4); // temp_parse_x02() only sets a4 in Part B, the only TEMP part with it
    PILOT_COPY(d->II, a->II);
    PILOT_COPY(d->iii, a->iii);
    PILOT_COPY(d->Reg, a->Reg);
    PILOT_COPY(d->IIIII, a->IIIII);
    PILOT_COPY(d->LaLaLa, a->LaLaLa);
    PILOT_COPY(d->Qc, a->Qc);
    PILOT_COPY(d->LoLoLoLo, a->LoLoLoLo);
    PILOT_COPY(d->MMM, a->MMM);
    PILOT_COPY(d->Ula, a->Ula);
    PILOT_COPY(d->Ulo, a->Ulo);
    PILOT_COPY(d->h0h0h0h0, a->h0h0h0h0);
    PILOT_COPY(d->im, a->im);
#undef PILOT_COPY
}

/*!
  \fn int parse_subset_as_pilot(struct metreport *m, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq, char *err)
  \brief parses a subset sequence as a FM 32 PILOT, FM 33 PILOT SHIP or FM 34 PILOT MOBIL report
  \param [in,out] m Pointer to a struct \ref metreport where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state
  \param [in] sq Pointer to a struct \ref bufr_subset_sequence_data with the parsed sequence on input
  \param [out] err String with detected errors, if any
  \return 0 if all is OK, 1 otherwise (also fills the \a err string)
*/
int parse_subset_as_pilot(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq, char* err)
{
    size_t is;
    int res = 1;
    char aux[32];
    const char* MiMi;
    struct pilot_chunks* p;
    struct met_datetime dtm;
    struct temp_chunks* t = NULL; // scratch for the first pass, m->temp is left clean
    struct temp_raw_data* r = NULL;
    struct temp_raw_wind_shear_data* w = NULL;

    if (sq == NULL) {
        return 1;
    }

    p = &m->pilot;
    bufr2tac_clean_pilot_chunks(p);

    if ((t = (struct temp_chunks*)calloc(1, sizeof(struct temp_chunks))) == NULL
        || (r = (struct temp_raw_data*)calloc(1, sizeof(struct temp_raw_data))) == NULL
        || (w = (struct temp_raw_wind_shear_data*)calloc(1, sizeof(struct temp_raw_wind_shear_data))) == NULL) {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_subset_as_pilot(): Cannot allocate memory for raw data");
        goto end;
    }
    s->r = r;
    s->w = w;

    /**** First pass, sequential analysis, as a TEMP *****/
    if (temp_parse_sequence(t, s, sq)) {
        goto end;
    }

    if (BUFR2TAC_STRICT_MODE) {
        // Check for errors of severity 2 (errors)
        if (bufr2tac_error_severity_count(&s->e, 2) > 0) {
            if (BUFR2TAC_DEBUG_LEVEL > 0) {
                snprintf(err, ERR_SIZE, "bufr2tac: %s(): strict mode enabled and errors present", __func__);
            }
            goto end;
        }
    }

    /* Check about needed descriptors */
    if (((s->mask & SUBSET_MASK_HAVE_LATITUDE) == 0) || ((s->mask & SUBSET_MASK_HAVE_LONGITUDE) == 0) || ((s->mask & SUBSET_MASK_HAVE_YEAR) == 0) || ((s->mask & SUBSET_MASK_HAVE_MONTH) == 0) || ((s->mask & SUBSET_MASK_HAVE_DAY) == 0) || ((s->mask & SUBSET_MASK_HAVE_HOUR) == 0) || ((s->mask & SUBSET_MASK_HAVE_MINUTE) == 0)) {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_subset_as_pilot(): lack of mandatory descriptor in sequence");
        goto end;
    }

    // copy WIGOS ID
    memcpy(&p->wid, &t->wid, sizeof(struct wigos_id));
    memcpy(&m->g.wid, &t->wid, sizeof(struct wigos_id));

    guess_WMO_region_temp(t);

    /* Type of PILOT report. B/C 20.2.1 and 20.4: a fixed land station has WMO block and station number,
       and a mobile land station is the only one with a station elevation quality mark (0 33 024), so im */
    if (t->a.s1.II[0]) {
        MiMi = "PP";
    } else if (t->a.s1.im[0] && t->a.s1.im[0] != '/') {
        MiMi = "EE";
    } else if (t->a.s1.D_D[0]) {
        MiMi = "QQ";
    } else {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_subset_as_pilot(): Unknown type of PILOT report");
        goto end;
    }

    // The vertical coordinate: geopotential height (0 07 009) in 3 09 051, pressure in 3 09 050
    for (is = 0; is < sq->nd; is++) {
        if (sq->sequence[is].desc.f == 0 && sq->sequence[is].desc.x == 7 && sq->sequence[is].desc.y == 9) {
            p->by_height = 1;
            break;
        }
    }

    /****** Second pass. Global results and consistence analysis ************/
    snprintf(aux, sizeof(aux), "%s%s%s%s%s%s", t->a.e.YYYY, t->a.e.MM, t->a.e.DD, t->a.e.HH, t->a.e.mm, t->a.e.ss);
    YYYYMMDDHHmm_to_met_datetime(&dtm, aux);
    round_met_datetime_to_hour(&m->t, &dtm);
    memcpy(&p->t, &m->t, sizeof(struct met_datetime));
    met_datetime_to_YYGG(t->a.s1.YYGG, sizeof(t->a.s1.YYGG), &dtm);

    memcpy(&p->a.e, &t->a.e, sizeof(struct report_date_ext));
    memcpy(&p->b.e, &t->a.e, sizeof(struct report_date_ext));
    memcpy(&p->c.e, &t->a.e, sizeof(struct report_date_ext));
    memcpy(&p->d.e, &t->a.e, sizeof(struct report_date_ext));
    pilot_set_sec1(&p->a.s1, t, MiMi, "AA");
    pilot_set_sec1(&p->b.s1, t, MiMi, "BB");
    pilot_set_sec1(&p->c.s1, t, MiMi, "CC");
    pilot_set_sec1(&p->d.s1, t, MiMi, "DD");

    snprintf(m->type, sizeof(m->type), "%s%s", p->a.s1.MiMi, p->a.s1.MjMj);
    snprintf(m->type2, sizeof(m->type2), "%s%s", p->b.s1.MiMi, p->b.s1.MjMj);
    snprintf(m->type3, sizeof(m->type3), "%s%s", p->c.s1.MiMi, p->c.s1.MjMj);
    snprintf(m->type4, sizeof(m->type4), "%s%s", p->d.s1.MiMi, p->d.s1.MjMj);

    if (strlen(p->a.s1.II)) {
        strcpy(m->g.index, p->a.s1.II);
        strcat(m->g.index, p->a.s1.iii);
    } else if (strlen(p->a.s1.D_D)) {
        strcpy(m->g.index, p->a.s1.D_D);
    } else if (strlen(p->a.s1.IIIII)) {
        strcpy(m->g.index, p->a.s1.IIIII);
    }

    met_geo_set_position(&m->g, s);
    if (s->mask & SUBSET_MASK_HAVE_ALTITUDE) {
        m->g.alt = s->alt;
    }
    if (s->mask & SUBSET_MASK_HAVE_NAME) {
        strcpy(m->g.name, s->name);
    }
    if (s->mask & SUBSET_MASK_HAVE_COUNTRY) {
        strcpy(m->g.country, s->country);
    }

    // Finally parse raw data to fill all the levels of the four parts. A NIL report has no levels, or
    // levels without any wind: it is printed as PPAA ... NIL= and PPBB ... NIL=, as the stations send it
    // in TAC. Parts C and D are left out, because nothing tells whether the sounding would have reached
    // 100 hPa. The date and time are the ones of the BUFR, already checked above
    if (r->n == 0 || (parse_pilot_raw_data(p, r, &s->e) == 0 && p->mask == 0)) {
        p->mask = PILOT_NIL | PILOT_PART_A | PILOT_PART_B;
        res = 0;
        goto end;
    }
    if (p->mask == 0) {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_pilot_raw_data(): Cannot parse the sounding data");
        goto end;
    }
    parse_pilot_raw_wind_shear_data(p, w);
    res = 0;

end:
    // the raw arrays are only valid while parsing
    s->r = NULL;
    s->w = NULL;
    free((void*)t);
    free((void*)r);
    free((void*)w);
    return res;
}

/*!
  \fn static int pilot_is_upper(const struct pilot_chunks *p, const struct temp_raw_point_data *d, double h100)
  \brief Checks if a level of the sounding goes to Part C or D, i.e. it is above 100 hPa (32.1.3)
  \param [in] p Pointer to the \ref pilot_chunks, to know the vertical coordinate
  \param [in] d Pointer to the level
  \param [in] h100 Geopotential height of the 100 hPa level, for a PILOT by heights
  \return 1 if the level is above 100 hPa, 0 otherwise
*/
static int pilot_is_upper(const struct pilot_chunks* p, const struct temp_raw_point_data* d, double h100)
{
    if (p->by_height) {
        return d->h > h100;
    }
    return d->p < 10000.0;
}

/*!
  \fn static int pilot_has_wind(const struct temp_raw_point_data *d)
  \brief Checks if a level of the sounding has wind direction and speed
  \param [in] d Pointer to the level
  \return 1 if it has both, 0 otherwise
*/
static int pilot_has_wind(const struct temp_raw_point_data* d)
{
    return d->dd != MISSING_REAL && d->ff != MISSING_REAL;
}

/*!
  \fn static void pilot_set_std_levels(struct pilot_chunks *p, const struct temp_raw_data *r, const int *std_i)
  \brief Fills section 2 of Parts A and C with the standard isobaric surfaces
  \param [in,out] p Pointer to the \ref pilot_chunks
  \param [in] r Pointer to the sounding levels
  \param [in] std_i For each level, its index in pilot_std_hpa[], or -1 if it is not a standard surface

  All the standard surfaces between the lowest and the highest one found are coded, with ///// if the
  BUFR lacks one (32.2.2.3). The indicator is 44 while the surfaces are located by pressure, and 55
  from the first one located by an altitude: always in a BUFR by heights, and from the first level with
  flag bit 17 of 0 08 042 (pressure element failed) in a BUFR by pressure (32.2.2.4, B/C 20.7.2.4).

  Many stations without pressure equipment (theodolite, radar or satellite navigation) also code their
  winds at the standard surfaces in template 3 09 050, by pressure, and send 55 in their TAC. So 44 is
  only used when a4 is 0 (pressure instrument associated with wind-measuring equipment, code table 0265)
  or not known.
*/
static void pilot_set_std_levels(struct pilot_chunks* p, const struct temp_raw_data* r, const int* std_i)
{
    const struct temp_raw_point_data* sp[PILOT_NSTD] = { NULL }; // the first level at each standard surface
    const char* ind = "44";
    size_t i;
    int no_pressure = (p->a.s1.a4[0] >= '1' && p->a.s1.a4[0] <= '9'); // a4 says the winds are not located by pressure
    int k, kmin = -1, kmax = -1;

    for (i = 0; i < r->n; i++) {
        if (std_i[i] >= 0 && sp[std_i[i]] == NULL) {
            sp[std_i[i]] = &r->raw[i];
        }
    }
    for (k = 0; k < (int)PILOT_NSTD; k++) {
        if (sp[k] != NULL) {
            if (kmin < 0) {
                kmin = k;
            }
            kmax = k;
        }
    }
    if (kmin < 0) {
        return;
    }

    for (k = kmin; k <= kmax; k++) {
        int is_c = (k >= PILOT_STD_NA);
        struct pilot_ac_sec2* s2 = is_c ? &p->c.s2 : &p->a.s2;
        struct pilot_std_level_data* l = &s2->std[s2->n];

        // PnPn: tens of hPa in Part A (100 hPa is 10), whole hPa in Part C
        snprintf(l->PnPn, sizeof(l->PnPn), "%02d", is_c ? pilot_std_hpa[k] % 100 : (pilot_std_hpa[k] / 10) % 100);
        if (sp[k] != NULL) {
            if (p->by_height || no_pressure || (sp[k]->flags & TEMP_POINT_MASK_PRESSURE_LEVEL_VERTICAL_COORDINATE)) {
                ind = "55";
            }
            wind_to_dndnfnfnfn(l->dndnfnfnfn, sizeof(l->dndnfnfnfn), sp[k]->dd, sp[k]->ff);
            if (pilot_has_wind(sp[k])) {
                if (is_c) {
                    p->c.mask |= PILOT_SEC_2;
                } else {
                    p->a.mask |= PILOT_SEC_2;
                }
            }
        } else {
            strcpy(l->dndnfnfnfn, "/////");
        }
        strcpy(l->ind, ind);
        s2->n += 1;
    }
}

/*!
  \fn static void pilot_set_max_wind(struct pilot_ac_sec3 *s3, const struct pilot_chunks *p, const struct temp_raw_data *r, size_t *idx, size_t n, int is_c)
  \brief Fills section 3 of a Part A or C with its maximum wind levels
  \param [out] s3 Pointer to the section 3 to fill
  \param [in] p Pointer to the \ref pilot_chunks, to know the vertical coordinate
  \param [in] r Pointer to the sounding levels
  \param [in,out] idx Indexes in r of the maximum wind levels of the part, in ascending order of altitude.
  They are sorted here
  \param [in] n Number of indexes in idx
  \param [in] is_c 1 for Part C, 0 for Part A

  The level of greatest speed goes first, then the others in descending order of speed, and the levels
  with the same speed beginning with the lowest one (32.2.3.2). The first group is 66PmPmPm or 6HmHmHmHm
  when the greatest wind of the sounding is at its top, 77PmPmPm or 7HmHmHmHm otherwise (32.2.3.4).
*/
static void pilot_set_max_wind(struct pilot_ac_sec3* s3, const struct pilot_chunks* p, const struct temp_raw_data* r,
    size_t* idx, size_t n, int is_c)
{
    size_t i, j, k;
    int ix, top;

    // insertion sort by descending speed. It is stable, so levels with the same speed keep the ascending order
    for (i = 1; i < n; i++) {
        k = idx[i];
        for (j = i; j > 0 && r->raw[idx[j - 1]].ff < r->raw[k].ff; j--) {
            idx[j] = idx[j - 1];
        }
        idx[j] = k;
    }

    for (i = 0; i < n; i++) {
        const struct temp_raw_point_data* d = &r->raw[idx[i]];
        struct pilot_max_wind_data* x = &s3->windx[s3->n];

        // the top of the sounding: flagged as so, or no wind above it
        top = (d->flags & TEMP_POINT_MASK_TOP_OF_WIND_SOUNDING) ? 1 : 0;
        if (top == 0) {
            top = 1;
            for (j = idx[i] + 1; j < r->n; j++) {
                if (pilot_has_wind(&r->raw[j])) {
                    top = 0;
                    break;
                }
            }
        }

        if (p->by_height) {
            ix = (int)(d->h * 0.1 + 0.5); // tens of gpm
            if (ix <= 0 || ix > 9999) {
                continue;
            }
            snprintf(x->HmHmHmHm, sizeof(x->HmHmHmHm), "%04d", ix);
            strcpy(x->ind, top ? "6" : "7");
        } else {
            if (is_c) {
                ix = (int)(d->p * 0.1 + 0.5); // tenths of hPa
                if (ix == 1000) {
                    ix = 999;
                }
            } else {
                ix = (int)(d->p * 0.01 + 0.5) % 1000; // whole hPa, omitting thousands
            }
            if (ix <= 0) { // a pressure that rounds to 0 is not coded
                continue;
            }
            snprintf(x->PmPmPm, sizeof(x->PmPmPm), "%03d", ix);
            strcpy(x->ind, top ? "66" : "77");
        }
        wind_to_dndnfnfnfn(x->dmdmfmfmfm, sizeof(x->dmdmfmfmfm), d->dd, d->ff);
        s3->n += 1;
    }
}

/*!
  \fn static int pilot_add_pressure_level(struct pilot_bd_sec4 *s4, struct pilot_sec4_aux *aux, const struct temp_raw_point_data *d, int is_d, int missing)
  \brief Adds a level nnPPP ddfff to section 4 of a Part B or D, with pressure as the vertical coordinate
  \param [in,out] s4 Pointer to the section 4
  \param [in,out] aux Pointer to the bookkeeping of the section
  \param [in] d Pointer to the level
  \param [in] is_d 1 for Part D, 0 for Part B
  \param [in] missing 1 to add the level of solidi nn/// ///// of a layer with missing wind (32.3.1.5.2)
  \return 1 if the level is added, 0 if not

  The surface is nn = 00 and the other levels 11, 22, ... 99, 11 ..., as in a TEMP.
*/
static int pilot_add_pressure_level(struct pilot_bd_sec4* s4, struct pilot_sec4_aux* aux, const struct temp_raw_point_data* d,
    int is_d, int missing)
{
    struct pilot_wind_point* l = &s4->wd[s4->n];
    int ix, nn;

    if (missing) {
        strcpy(l->PnPnPn, "///");
        strcpy(l->dndnfnfnfn, "/////");
    } else {
        if (is_d) {
            ix = (int)(d->p * 0.1 + 0.5);
            if (ix == 1000) {
                ix = 999;
            }
        } else {
            ix = (int)(d->p * 0.01 + 0.5);
        }
        if (ix == 0) { // a pressure that rounds to 0 is not coded
            return 0;
        }
        snprintf(l->PnPnPn, sizeof(l->PnPnPn), "%03d", ix % 1000);
        wind_to_dndnfnfnfn(l->dndnfnfnfn, sizeof(l->dndnfnfnfn), d->dd, d->ff);
    }

    if (missing == 0 && is_d == 0 && s4->n == 0 && (d->flags & TEMP_POINT_MASK_SURFACE)) {
        strcpy(l->nini, "00");
        aux->has_sfc = 1;
    } else {
        nn = (int)(s4->n - aux->has_sfc) % 9 + 1;
        snprintf(l->nini, sizeof(l->nini), "%d%d", nn, nn);
    }
    aux->v[s4->n] = missing ? MISSING_REAL : d->p;
    aux->flags[s4->n] = missing ? 0 : d->flags;
    s4->n += 1;
    return 1;
}

/*!
  \fn static int pilot_add_height_level(struct pilot_bd_sec4 *s4, struct pilot_sec4_aux *aux, const struct temp_raw_point_data *d, double h, int is_d, int units500, int missing, int is_sfc)
  \brief Adds a level to section 4 of a Part B or D, with geopotential height as the vertical coordinate
  \param [in,out] s4 Pointer to the section 4
  \param [in,out] aux Pointer to the bookkeeping of the section
  \param [in] d Pointer to the level
  \param [in] h Geopotential height of the level (gpm)
  \param [in] is_d 1 for Part D, 0 for Part B
  \param [in] units500 1 if the altitudes from 30 000 m are given in units of 500 m (Regions I, III and IV)
  \param [in] missing 1 to add the fictitious level with ///// of a layer with missing wind (32.3.1.5.1)
  \param [in] is_sfc 1 if the level is the station level, even if 0 08 042 does not flag it as surface
  \return 1 if the level is added or replaces the previous one, 0 if not

  The altitude is given in units of 300 m with indicator 9 up to 29 700 m, and of 300 m over 30 000 m
  with indicator 1 above it (32.3.1.3.1), or in units of 500 m with indicator 8 (32.3.1.3.2), as the
  Regional practices 1/32.4.2, 3/32.4.2 and 4/32.4.2 ask from 30 000 m. The surface is u1 = /.

  Two levels with the same altitude in units cannot be told apart, so only one is kept: the regional
  fixed level, else a maximum wind or the top, else the one nearer the altitude of the units.
*/
static int pilot_add_height_level(struct pilot_bd_sec4* s4, struct pilot_sec4_aux* aux, const struct temp_raw_point_data* d,
    double h, int is_d, int units500, int missing, int is_sfc)
{
    struct pilot_wind_point* l;
    int units, key, prio = 0;
    char ind;
    double dev;
    size_t i = s4->n;

    if (missing == 0 && is_d == 0 && s4->n == 0 && ((d->flags & TEMP_POINT_MASK_SURFACE) || is_sfc)) {
        // station level, its tn is set when the next level is known
        l = &s4->wd[0];
        strcpy(l->ind, "9");
        strcpy(l->tn, "0");
        strcpy(l->u, "/");
        wind_to_dndnfnfnfn(l->dndnfnfnfn, sizeof(l->dndnfnfnfn), d->dd, d->ff);
        aux->has_sfc = 1;
        aux->key[0] = -1;
        aux->v[0] = h;
        aux->flags[0] = d->flags;
        s4->n = 1;
        return 1;
    }

    if ((units = (int)(h / 300.0 + 0.5)) <= 99) {
        ind = '9';
        dev = fabs(h - units * 300.0);
    } else if (units500) {
        ind = '8';
        units = (int)(h / 500.0 + 0.5);
        dev = fabs(h - units * 500.0);
    } else {
        ind = '1';
        units = (int)((h - 30000.0) / 300.0 + 0.5);
        if (units < 0) {
            units = 0;
        }
        dev = fabs(h - 30000.0 - units * 300.0);
    }
    if (units < 0 || units > 99) {
        return 0;
    }
    key = (ind - '0') * 1000 + units;
    if (missing == 0) {
        if (d->flags & TEMP_POINT_MASK_LEVEL_DETERMINED_BY_REGIONAL_DECISION) {
            prio = 2;
        } else if (d->flags & (TEMP_POINT_MASK_MAXIMUM_WIND_LEVEL | TEMP_POINT_MASK_TOP_OF_WIND_SOUNDING)) {
            prio = 1;
        }
    }

    // the same altitude in units as the previous level: keep only one of them
    if (s4->n > (size_t)aux->has_sfc && aux->key[s4->n - 1] == key) {
        if (prio < aux->prio[s4->n - 1] || (prio == aux->prio[s4->n - 1] && dev >= aux->dev[s4->n - 1])) {
            return 0;
        }
        i = s4->n - 1; // replaces the previous one
    }

    l = &s4->wd[i];
    l->ind[0] = ind;
    l->ind[1] = '\0';
    snprintf(l->tn, sizeof(l->tn), "%d", units / 10);
    snprintf(l->u, sizeof(l->u), "%d", units % 10);
    if (missing) {
        strcpy(l->dndnfnfnfn, "/////");
    } else {
        wind_to_dndnfnfnfn(l->dndnfnfnfn, sizeof(l->dndnfnfnfn), d->dd, d->ff);
    }
    aux->key[i] = key;
    aux->prio[i] = prio;
    aux->dev[i] = dev;
    aux->v[i] = h;
    aux->flags[i] = missing ? 0 : d->flags;
    if (i == s4->n) {
        s4->n += 1;
    }
    return 1;
}

/*!
  \fn int parse_pilot_raw_data(struct pilot_chunks *p, const struct temp_raw_data *r, struct bufr2tac_error_stack *e)
  \brief Parses the sounding levels of a struct \ref temp_raw_data to fill the four parts of a PILOT
  \param [in,out] p Pointer to the \ref pilot_chunks, with section 1 and by_height already set
  \param [in] r Pointer to the struct \ref temp_raw_data with the sounding levels
  \param [in,out] e Pointer to the error stack where to push the warnings. It can be NULL
  \return 0 if success, 1 if error

  The levels that do not fit in the arrays of \ref pilot_chunks are not coded, and a warning is pushed in e.
*/
int parse_pilot_raw_data(struct pilot_chunks* p, const struct temp_raw_data* r, struct bufr2tac_error_stack* e)
{
    int std_i[RAW_TEMP_NMAX_POINTS]; // index in pilot_std_hpa[] of each level, -1 if it is not a standard surface
    size_t xa[PILOT_NMAXWIND_MAX], xc[PILOT_NMAXWIND_MAX]; // maximum wind levels of Parts A and C
    size_t i, nxa = 0, nxc = 0;
    int k, next = -1, lost = 0, units500;
    // Without a 100 hPa standard level in the BUFR, the altitude approximating it in the Regional practices
    // 1/32.1 and 2/32.1 (16 500 and 16 600 m) is used
    double h100 = 16600.0;
    struct pilot_sec4_aux* aux[2];

    if (p == NULL || r == NULL || r->n == 0) {
        return 1;
    }

    /**** Standard isobaric surfaces ****/
    for (i = 0; i < r->n; i++) {
        const struct temp_raw_point_data* d = &r->raw[i];

        std_i[i] = -1;
        if ((d->flags & TEMP_POINT_MASK_STANDARD_LEVEL) == 0 || (p->by_height && d->h == MISSING_REAL)) {
            continue;
        }
        if (p->by_height) {
            // No pressure: the first one is the nearest surface in the standard atmosphere, and then the
            // next ones in order (B/C 20.7.2.1)
            if (next < 0) {
                next = 0;
                for (k = 1; k < (int)PILOT_NSTD; k++) {
                    if (fabs(d->h - pilot_std_isa_h[k]) < fabs(d->h - pilot_std_isa_h[next])) {
                        next = k;
                    }
                }
            }
            if (next < (int)PILOT_NSTD) {
                std_i[i] = next++;
                if (std_i[i] == PILOT_STD_100HPA) {
                    h100 = d->h; // the limit between Parts A, B and Parts C, D
                }
            }
        } else {
            // 1000 and 925 hPa are not standard surfaces of a PILOT
            int hpa = temp_std_pressure(d->p);
            for (k = 0; k < (int)PILOT_NSTD; k++) {
                if (pilot_std_hpa[k] == hpa) {
                    std_i[i] = k;
                    break;
                }
            }
        }
    }
    pilot_set_std_levels(p, r, std_i);

    /**** Maximum wind levels ****/
    for (i = 0; i < r->n; i++) {
        const struct temp_raw_point_data* d = &r->raw[i];

        if ((d->flags & TEMP_POINT_MASK_MAXIMUM_WIND_LEVEL) == 0 || pilot_has_wind(d) == 0
            || (p->by_height && d->h == MISSING_REAL)) {
            continue;
        }
        if (pilot_is_upper(p, d, h100)) {
            if (nxc < PILOT_NMAXWIND_MAX) {
                xc[nxc++] = i;
            } else {
                lost |= PILOT_LOST_MAXIMUM_WIND;
            }
        } else {
            if (nxa < PILOT_NMAXWIND_MAX) {
                xa[nxa++] = i;
            } else {
                lost |= PILOT_LOST_MAXIMUM_WIND;
            }
        }
    }
    pilot_set_max_wind(&p->a.s3, p, r, xa, nxa, 0);
    pilot_set_max_wind(&p->c.s3, p, r, xc, nxc, 1);
    if (p->a.s3.n) {
        p->a.mask |= PILOT_SEC_3;
    }
    if (p->c.s3.n) {
        p->c.mask |= PILOT_SEC_3;
    }

    /**** Fixed regional and significant levels ****/
    if ((aux[0] = (struct pilot_sec4_aux*)calloc(2, sizeof(struct pilot_sec4_aux))) == NULL) {
        return 1;
    }
    aux[1] = aux[0] + 1;
    p->b.s4.by_pressure = p->by_height ? 0 : 1;
    p->d.s4.by_pressure = p->b.s4.by_pressure;
    units500 = (p->a.s1.A1[0] == '1' || p->a.s1.A1[0] == '3' || p->a.s1.A1[0] == '4');

    for (i = 0; i < r->n; i++) {
        const struct temp_raw_point_data* d = &r->raw[i];
        int is_d;
        struct pilot_bd_sec4* s4;
        struct pilot_sec4_aux* a;

        if ((d->flags & PILOT_SEC4_FLAGS) == 0 && d->flags != 0) {
            continue; // only a standard surface, which is in Part A or C
        }
        // A level of section 4 without wind or altitude tells nothing. The layers without wind are
        // marked from their boundary levels, which have wind
        if (pilot_has_wind(d) == 0 || (p->by_height && d->h == MISSING_REAL)) {
            continue;
        }
        is_d = pilot_is_upper(p, d, h100);
        s4 = is_d ? &p->d.s4 : &p->b.s4;
        a = aux[is_d];
        if (s4->n + 2 > PILOT_NMAX_POINTS) { // room for this level and a level of missing data
            lost |= PILOT_LOST_SIGNIFICANT_WIND;
            continue;
        }

        // A layer without wind between the previous level and this one is marked by a level of solidi
        // if it is at least 1 500 gpm or 50 hPa thick (32.3.1.5)
        if (s4->n && (d->flags & TEMP_POINT_MASK_END_OF_MISSING_WIND_DATA)
            && (a->flags[s4->n - 1] & TEMP_POINT_MASK_BEGINNING_OF_MISSING_WIND_DATA)) {
            if (p->by_height && d->h - a->v[s4->n - 1] >= 1500.0) {
                pilot_add_height_level(s4, a, d, 0.5 * (d->h + a->v[s4->n - 1]), is_d, units500, 1, 0);
            } else if (p->by_height == 0 && a->v[s4->n - 1] - d->p >= 5000.0) {
                pilot_add_pressure_level(s4, a, d, is_d, 1);
            }
        }

        if (p->by_height) {
            // Some centres flag the station level only as a significant level. The first level of
            // Part B at the elevation of the station is taken as it
            int is_sfc = (is_d == 0 && s4->n == 0 && p->b.s1.h0h0h0h0[0] && fabs(d->h - atof(p->b.s1.h0h0h0h0)) <= 30.0);
            pilot_add_height_level(s4, a, d, d->h, is_d, units500, 0, is_sfc);
        } else {
            pilot_add_pressure_level(s4, a, d, is_d, 0);
        }
    }

    // The station level shares its group with the next levels of the same tens figure (90/12)
    if (p->by_height && aux[0]->has_sfc && p->b.s4.n > 1 && p->b.s4.wd[1].ind[0] == '9') {
        strcpy(p->b.s4.wd[0].tn, p->b.s4.wd[1].tn);
    }
    free((void*)aux[0]);

    if (p->b.s4.n) {
        p->b.mask |= PILOT_SEC_4;
    }
    if (p->d.s4.n) {
        p->d.mask |= PILOT_SEC_4;
    }

    // Parts with data
    if (p->a.mask & (PILOT_SEC_2 | PILOT_SEC_3)) {
        p->mask |= PILOT_PART_A;
    }
    if (p->b.mask & PILOT_SEC_4) {
        p->mask |= PILOT_PART_B;
    }
    if (p->c.mask & (PILOT_SEC_2 | PILOT_SEC_3)) {
        p->mask |= PILOT_PART_C;
    }
    if (p->d.mask & PILOT_SEC_4) {
        p->mask |= PILOT_PART_D;
    }

    if (lost & PILOT_LOST_MAXIMUM_WIND) {
        char msg[128];
        snprintf(msg, sizeof(msg), "parse_pilot_raw_data(): Too many maximum wind levels, only the first %d of each part are coded",
            PILOT_NMAXWIND_MAX);
        bufr2tac_push_error(e, 1, msg);
    }
    if (lost & PILOT_LOST_SIGNIFICANT_WIND) {
        char msg[128];
        snprintf(msg, sizeof(msg), "parse_pilot_raw_data(): Too many significant wind levels, only the first ones of each part are coded");
        bufr2tac_push_error(e, 1, msg);
    }
    return 0;
}

/*!
  \fn int parse_pilot_raw_wind_shear_data(struct pilot_chunks *p, const struct temp_raw_wind_shear_data *w)
  \brief Sets the vertical wind shear (4vbvbvava) of the maximum wind levels of a PILOT
  \param [in,out] p Pointer to the \ref pilot_chunks, with section 3 of Parts A and C already set
  \param [in] w Pointer to the wind shear data of the BUFR (3 03 051 or 3 03 053)
  \return 0 if success, 1 if there are no data

  A wind shear level is matched with a maximum wind level of the same PmPmPm or HmHmHmHm.
*/
int parse_pilot_raw_wind_shear_data(struct pilot_chunks* p, const struct temp_raw_wind_shear_data* w)
{
    size_t i, j, k;
    int ix;
    char key[16];
    struct pilot_ac_sec3* s3[2];

    if (p == NULL || w == NULL || w->n == 0) {
        return 1;
    }
    s3[0] = &p->a.s3;
    s3[1] = &p->c.s3;

    for (i = 0; i < w->n; i++) {
        const struct temp_raw_wind_shear_point* d = &w->raw[i];

        if (p->by_height ? (d->h == MISSING_REAL) : (d->p <= 0.0)) {
            continue; // a level without vertical coordinate cannot be matched
        }
        for (k = 0; k < 2; k++) {
            if (p->by_height) {
                snprintf(key, sizeof(key), "%04d", (int)(d->h * 0.1 + 0.5));
            } else if (k == 1) {
                if (d->p >= 10000.0) {
                    continue;
                }
                ix = (int)(d->p * 0.1 + 0.5);
                snprintf(key, sizeof(key), "%03d", ix == 1000 ? 999 : ix);
            } else {
                if (d->p < 10000.0) {
                    continue;
                }
                snprintf(key, sizeof(key), "%03d", (int)(d->p * 0.01 + 0.5) % 1000);
            }
            for (j = 0; j < s3[k]->n; j++) {
                struct pilot_max_wind_data* x = &s3[k]->windx[j];
                if (strcmp(p->by_height ? x->HmHmHmHm : x->PmPmPm, key) == 0) {
                    if (d->ws_blw != MISSING_REAL) {
                        snprintf(x->vbvb, sizeof(x->vbvb), "%02d", d->ws_blw > 99.0 ? 99 : (int)(d->ws_blw + 0.5));
                    }
                    if (d->ws_abv != MISSING_REAL) {
                        snprintf(x->vava, sizeof(x->vava), "%02d", d->ws_abv > 99.0 ? 99 : (int)(d->ws_abv + 0.5));
                    }
                    break;
                }
            }
        }
    }
    return 0;
}
