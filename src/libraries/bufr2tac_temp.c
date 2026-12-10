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
 \file bufr2tac_temp.c
 \brief file with the code to parse a sequence as a FM-35 TEMP, FM-36 TEMP SHIP, FM-37 TEMP DROP, FM-38 TEMP MOBIL
 */
#include "bufr2tac_internal.h"

/*!
  \fn char *guess_WMO_region_temp(struct synop_chunks *syn)
  \brief Try to find WMO region if it is not already set and WMO Block and number index are known
  \param [in,out] syn Pointer to the struct \ref synop_chunks with all known data for a synop
  \return Pointer to the string with WMO region, or NULL if it cannot be determined
*/
char* guess_WMO_region_temp(struct temp_chunks* t)
{
    if (t->a.s1.A1[0]) {
        return t->a.s1.A1;
    }

    if (t->a.s1.II[0] == 0 || t->a.s1.iii[0] == 0) {
        return t->a.s1.A1;
    }

    if (guess_WMO_region(t->a.s1.A1, t->a.s1.Reg, t->a.s1.II, t->a.s1.iii) != NULL) {
        // copy the results in part A to parts A,B and C
        strcpy(t->b.s1.A1, t->a.s1.A1);
        strcpy(t->c.s1.A1, t->a.s1.A1);
        strcpy(t->d.s1.A1, t->a.s1.A1);
        strcpy(t->b.s1.Reg, t->a.s1.Reg);
        strcpy(t->c.s1.Reg, t->a.s1.Reg);
        strcpy(t->d.s1.Reg, t->a.s1.Reg);
        return t->a.s1.A1;
    } else {
        return NULL;
    }
}

/*!
  \fn int temp_parse_sequence(struct temp_chunks *t, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq)
  \brief First pass of a TEMP or a PILOT: parses every descriptor of the subset sequence in order
  \param [in,out] t Pointer to the struct \ref temp_chunks where to set the data of section 1 and 7
  \param [in,out] s Pointer to the struct \ref bufr2tac_subset_state. The caller allocates s->r and s->w,
  where the points of the sounding are set as they come in the BUFR
  \param [in] sq Pointer to the struct \ref bufr_subset_sequence_data with the decoded subset
  \return 0 if all is OK, 1 if a descriptor cannot be accepted

  PILOT templates (3 09 050 and 3 09 051) use the same descriptors as the TEMP ones, so parse_subset_as_pilot()
  also calls this function, with a scratch \ref temp_chunks, and then takes what it needs from it.
*/
int temp_parse_sequence(struct temp_chunks* t, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq)
{
    size_t is;

    for (is = 0; is < sq->nd; is++) {
        s->i = is;
        s->ival = bufr2tac_value_to_int(sq->sequence[is].val);
        s->val = sq->sequence[is].val;
        s->a = &sq->sequence[is];
        if (is > 0) {
            s->a1 = &sq->sequence[is - 1];
        }

        // check if is a significance qualifier
        if (sq->sequence[is].desc.x == 8) {
            temp_parse_x08(t, s);
        }

        switch (sq->sequence[is].desc.x) {
        case 1: // localization descriptors
            if (temp_parse_x01(t, s)) {
                return 1;
            }
            break;

        case 2: // Type of station descriptors
            if (temp_parse_x02(t, s)) {
                return 1;
            }
            break;

        case 4: // Date and time descriptors
            if (temp_parse_x04(t, s)) {
                return 1;
            }
            break;

        case 5: // Horizontal position. Latitude
            if (temp_parse_x05(t, s)) {
                return 1;
            }
            break;

        case 6: // Horizontal position. Longitude
            if (temp_parse_x06(t, s)) {
                return 1;
            }
            break;

        case 7: // Vertical position
            if (temp_parse_x07(t, s)) {
                return 1;
            }
            break;

        case 10: // Air Pressure descriptors
            if (temp_parse_x10(t, s)) {
                return 1;
            }
            break;

        case 11: // wind  data
            if (temp_parse_x11(t, s)) {
                return 1;
            }
            break;

        case 12: // Temperature descriptors
            if (temp_parse_x12(t, s)) {
                return 1;
            }
            break;

        case 20: // Cloud data
            if (temp_parse_x20(t, s)) {
                return 1;
            }
            break;

        case 22: // Oceanographic data
            if (temp_parse_x22(t, s)) {
                return 1;
            }
            break;

        case 31: // Replicators
            if (temp_parse_x31(t, s)) {
                return 1;
            }
            break;

        case 33: // Quality data
            if (temp_parse_x33(t, s)) {
                return 1;
            }
            break;

        default:
            break;
        }
    }
    return 0;
}

/*!
  \fn int parse_subset_as_temp(struct metreport *m, char *type, struct bufr_subset_sequence_data *sq, char *err)
  \brief parses a subset sequence as an Land fixed TEMP FM-35, TEMP SHIP FM-36, TEMP DROP FM-37 or TEMP MOBIL FM-38 report
  \param [in,out] m Pointer to a struct \ref metreport where set some results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state
  \param [in] sq Pointer to a struct \ref bufr_subset_sequence_data with the parsed sequence on input
  \param [out] err String with detected errors, if any
  \return 0 if all is OK, 1 otherwise (also fills the \a err string)
*/
int parse_subset_as_temp(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq, char* err)
{
    char aux[32];
    struct temp_chunks* t;
    struct met_datetime dtm;
    struct temp_raw_data* r;
    struct temp_raw_wind_shear_data* w;

    if (sq == NULL) {
        return 1;
    }

    t = &m->temp;

    // clean data
    bufr2tac_clean_temp_chunks(t);

    // allocate memory for array of points in raw form
    if ((r = (struct temp_raw_data*)calloc(1, sizeof(struct temp_raw_data))) == NULL) {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_subset_as_temp(): Cannot allocate memory for raw data");
        return 1;
    }

    if ((w = (struct temp_raw_wind_shear_data*)calloc(1, sizeof(struct temp_raw_wind_shear_data))) == NULL) {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_subset_as_temp(): Cannot allocate memory for raw data");
        free((void*)(r));
        return 1;
    }

    // set pointers
    s->r = r;
    s->w = w;

    // Set the part. We are sure of this
    strcpy(t->a.s1.MjMj, "AA");
    strcpy(t->b.s1.MjMj, "BB");
    strcpy(t->c.s1.MjMj, "CC");
    strcpy(t->d.s1.MjMj, "DD");

    /**** First pass, sequential analysis *****/
    if (temp_parse_sequence(t, s, sq)) {
        free((void*)(r));
        free((void*)(w));
        return 1;
    }

    if (BUFR2TAC_STRICT_MODE) {
        // Check for errors of severity 2 (errors)
        if (bufr2tac_error_severity_count(&s->e, 2) > 0) {
            if (BUFR2TAC_DEBUG_LEVEL > 0) {
                snprintf(err, ERR_SIZE, "bufr2tac: %s(): strict mode enabled and errors present", __func__);
            }
            free((void*)(r));
            free((void*)(w));
            return 1;
        }
    }

    /* Check about needed descriptors */
    if (((s->mask & SUBSET_MASK_HAVE_LATITUDE) == 0) || ((s->mask & SUBSET_MASK_HAVE_LONGITUDE) == 0) || ((s->mask & SUBSET_MASK_HAVE_YEAR) == 0) || ((s->mask & SUBSET_MASK_HAVE_MONTH) == 0) || ((s->mask & SUBSET_MASK_HAVE_DAY) == 0) || ((s->mask & SUBSET_MASK_HAVE_HOUR) == 0) || ((s->mask & SUBSET_MASK_HAVE_MINUTE) == 0)) {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_subset_as_temp(): lack of mandatory descriptor in sequence");
        free((void*)(r));
        free((void*)(w));
        return 1;
    }

    // copy WIGOS ID
    memcpy(&m->g.wid, &m->temp.wid, sizeof(struct wigos_id));

    /* Guess the type of TEMP report according with data parsed */
    if (t->a.s1.II[0]) {
        // it seems this is a TEMP report
        strcpy(t->a.s1.MiMi, "TT");
        strcpy(t->b.s1.MiMi, "TT");
        strcpy(t->c.s1.MiMi, "TT");
        strcpy(t->d.s1.MiMi, "TT");
    } else if (t->a.s1.h0h0h0h0[0]) {
        // it seems this is a TEMP MOBIL report
        strcpy(t->a.s1.MiMi, "II");
        strcpy(t->b.s1.MiMi, "II");
        strcpy(t->c.s1.MiMi, "II");
        strcpy(t->d.s1.MiMi, "II");
    } else if (t->a.s1.D_D[0]) {
        // it seems this is a TEMP SHIP report
        strcpy(t->a.s1.MiMi, "UU");
        strcpy(t->b.s1.MiMi, "UU");
        strcpy(t->c.s1.MiMi, "UU");
        strcpy(t->d.s1.MiMi, "UU");
    } else if (t->a.s1.Ula[0]) {
        // it seems this is a TEMP DROP report
        strcpy(t->a.s1.MiMi, "XX");
        strcpy(t->b.s1.MiMi, "XX");
        strcpy(t->c.s1.MiMi, "XX");
        strcpy(t->d.s1.MiMi, "XX");
    } else {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_subset_as_temp(): Unknown type TEMP report");
        free((void*)(r));
        free((void*)(w));
        return 1;
    }
    snprintf(m->type, sizeof(m->type), "%s%s", t->a.s1.MiMi, t->a.s1.MjMj);
    snprintf(m->type2, sizeof(m->type2), "%s%s", t->b.s1.MiMi, t->b.s1.MjMj);
    snprintf(m->type3, sizeof(m->type3), "%s%s", t->c.s1.MiMi, t->c.s1.MjMj);
    snprintf(m->type4, sizeof(m->type4), "%s%s", t->d.s1.MiMi, t->d.s1.MjMj);

    /****** Second pass. Global results and consistence analysis ************/
    snprintf(aux, sizeof(aux), "%s%s%s%s%s%s", t->a.e.YYYY, t->a.e.MM, t->a.e.DD, t->a.e.HH, t->a.e.mm, t->a.e.ss);
    YYYYMMDDHHmm_to_met_datetime(&dtm, aux);
    round_met_datetime_to_hour(&m->t, &dtm);
    memcpy(&m->temp.t, &m->t, sizeof(struct met_datetime));

    met_datetime_to_YYGG(t->a.s1.YYGG, sizeof(t->a.s1.YYGG), &dtm);
    strcpy(t->b.s1.YYGG, t->a.s1.YYGG);
    strcpy(t->c.s1.YYGG, t->a.s1.YYGG);
    strcpy(t->d.s1.YYGG, t->a.s1.YYGG);

    if (strlen(t->a.s1.II)) {
        strcpy(m->g.index, t->a.s1.II);
        strcat(m->g.index, t->a.s1.iii);
    } else if (strlen(t->a.s1.D_D)) {
        strcpy(m->g.index, t->a.s1.D_D);
    } else if (strlen(t->a.s1.IIIII)) {
        strcpy(m->g.index, t->a.s1.IIIII);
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

    // print_temp_raw_data ( r );
    // print_temp_raw_wind_shear_data ( w );

    // Finally parse raw data to fill all needed points for a TEMP
    if (parse_temp_raw_data(t, r, &s->e)) {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_temp_raw_data(): Cannot parse the sounding data");
        free((void*)(r));
        free((void*)(w));
        return 1;
    }
    parse_temp_raw_wind_shear_data(t, w);

    // Free memory
    free((void*)(r));
    free((void*)(w));
    return 0;
}

/*!
  \fn int temp_std_pressure ( double p )
  \brief Returns the standard isobaric surface of Parts A and C of a TEMP report for a pressure
  \param [in] p Pressure in Pa
  \return The pressure of the standard isobaric surface in hPa, or 0 if p is not a standard isobaric surface

  The standard isobaric surfaces are 1000, 925, 850, 700, 500, 400, 300, 250, 200, 150 and 100 hPa in
  Part A, and 70, 50, 30, 20 and 10 hPa in Part C (Regulation 35.2.2.1). Some high resolution BUFR flag
  as standard level the nearest point of the sounding, up to 0.9 hPa away (as 850.6 or 10.9 hPa), so a
  difference of less than 1 hPa is accepted. Other levels, as 40 or 7 hPa, are at 2.5 hPa or more.
*/
int temp_std_pressure(double p)
{
    static const int std_hpa[] = { 1000, 925, 850, 700, 500, 400, 300, 250, 200, 150, 100, 70, 50, 30, 20, 10 };
    size_t i;

    for (i = 0; i < sizeof(std_hpa) / sizeof(std_hpa[0]); i++) {
        if (fabs(p - std_hpa[i] * 100.0) < 100.0) {
            return std_hpa[i];
        }
    }
    return 0;
}

// Bits of the arrays of a TEMP that got more levels than they can store
#define TEMP_LOST_STANDARD (1)
#define TEMP_LOST_TROPOPAUSE (2)
#define TEMP_LOST_MAXIMUM_WIND (4)
#define TEMP_LOST_SIGNIFICANT_TH (8)
#define TEMP_LOST_SIGNIFICANT_WIND (16)

/*!
  \fn static int temp_level_fits ( int *lost, int bit, size_t n, size_t nmax )
  \brief Checks if one more level fits in an array of a TEMP
  \param [in,out] lost Bit mask of arrays that got more levels than they can store
  \param [in] bit The bit of this array in lost
  \param [in] n Current number of levels in the array
  \param [in] nmax Size of the array
  \return 1 if the level fits, 0 otherwise (and bit is set in lost)
*/
static int temp_level_fits(int* lost, int bit, size_t n, size_t nmax)
{
    if (n < nmax) {
        return 1;
    }
    *lost |= bit;
    return 0;
}

/*!
  \fn int parse_temp_raw_data ( struct temp_chunks *t, struct temp_raw_data *r, struct bufr2tac_error_stack *e )
  \brief parse a struct \ref temp_raw_data to fill chunks in a struct \ref temp_chunks
  \param [out] t Pointer to struct \ref temp_chunks where to set the results
  \param [in] r Pointer to struct \ref temp_raw_data with the sounding points
  \param [in,out] e Pointer to the error stack where to push the warnings. It can be NULL
  \return 0 if success, 1 if error

  The levels that do not fit in the arrays of \ref temp_chunks are not coded, and a warning is pushed in e
  for each array.
*/
int parse_temp_raw_data(struct temp_chunks* t, struct temp_raw_data* r, struct bufr2tac_error_stack* e)
{
    int ix, is_over_100, std_p, lost = 0;
    size_t i, j, isa = 0, isc = 0, ita = 0, itc = 0; // level counters
    size_t iwxa = 0, iwxc = 0, itb = 0, itd = 0;
    size_t iwd = 0, iwb = 0;
    int sflags; // flags of the point for the significant levels
    size_t sb5 = 0, sb6 = 0; // 1 if the surface level is in section 5 or 6 of part B
    size_t isav = 0, iscv = 0; // valid data counters for standard levels

    if (t == NULL || r == NULL) {
        return 1;
    }

    if (r->n == 0) {
        return 1;
    }

    // Some default
    t->a.s1.id[0] = '/';
    t->c.s1.id[0] = '/';
    for (i = 0; i < r->n; i++) {
        const struct temp_raw_point_data* d = &(r->raw[i]); // to make code easy

        if (d->p < 10000.0) // to select which part
        {
            is_over_100 = 1;
        } else {
            is_over_100 = 0;
        }

        // Surface data
        if (d->flags & TEMP_POINT_MASK_SURFACE) {
            pascal_to_pnpnpn(t->a.s2.lev0.PnPnPn, sizeof(t->a.s2.lev0.PnPnPn), d->p); // PoPoPo
            kelvin_to_TTTa(t->a.s2.lev0.TnTnTan, sizeof(t->a.s2.lev0.TnTnTan), d->T); // TnTnTan
            dewpoint_depression_to_DnDn(t->a.s2.lev0.DnDn, sizeof(t->a.s2.lev0.DnDn), d->T, d->Td); // DnDn
            wind_to_dndnfnfnfn(t->a.s2.lev0.dndnfnfnfn, sizeof(t->a.s2.lev0.dndnfnfnfn), d->dd, d->ff); // dndnfnfnfn
        }

        // standard level. Part C has only 70, 50, 30, 20 and 10 hPa (Regulation 35.2.2.1), but some
        // BUFR also flag 7, 5, 3, 2 and 1 hPa, or 40, 900 or 600 hPa, as standard levels. So only the
        // standard isobaric surfaces are accepted, and PnPn, the part and the units of hnhnhn are taken
        // from the standard pressure, not from the measured one (70.9 hPa is PnPn 70)
        // The array limits are checked before writing on them. The levels that do not fit are not coded
        // and a warning is set
        if ((d->flags & TEMP_POINT_MASK_STANDARD_LEVEL) && (std_p = temp_std_pressure(d->p)) > 0
            && temp_level_fits(&lost, TEMP_LOST_STANDARD, std_p < 100 ? isc : isa, TEMP_NSTAND_MAX)) {
            int is_std_c = (std_p < 100); // Part C
            ix = std_p; // hPa
            if (is_std_c) {
                // Part C levels (70, 50, 30, 20, 10 hPa) are coded in whole hPa, so its first figure is
                // also Id (code table 1734), not tens of hPa as in Part A
                snprintf(t->c.s2.std[isc].PnPn, sizeof(t->c.s2.std[isc].PnPn), "%02d", ix % 100); // PnPn
            } else {
                snprintf(t->a.s2.std[isa].PnPn, sizeof(t->a.s2.std[isa].PnPn), "%02d", (ix / 10) % 100); // PnPn, 1000 hPa = 00, 925 hPa = 92
            }

            ix = (int)(d->h + 0.5);
            if (std_p <= 500) {
                if (is_std_c) {
                    snprintf(t->c.s2.std[isc].hnhnhn, sizeof(t->c.s2.std[isc].hnhnhn), "%03d", ((ix + 5) / 10) % 1000);
                } else {
                    snprintf(t->a.s2.std[isa].hnhnhn, sizeof(t->a.s2.std[isa].hnhnhn), "%03d", ((ix + 5) / 10) % 1000);
                }
            } else {
                if (is_std_c) {
                    snprintf(t->c.s2.std[isc].hnhnhn, sizeof(t->c.s2.std[isc].hnhnhn), "%03d", ix % 1000);
                } else if (ix >= 0) {
                    snprintf(t->a.s2.std[isa].hnhnhn, sizeof(t->a.s2.std[isa].hnhnhn), "%03d", ix % 1000);
                } else {
                    snprintf(t->a.s2.std[isa].hnhnhn, sizeof(t->a.s2.std[isa].hnhnhn), "%03d", (-ix + 500) % 1000);
                }
            }
            if (is_std_c) {
                kelvin_to_TTTa(t->c.s2.std[isc].TnTnTan, sizeof(t->c.s2.std[isc].TnTnTan), d->T); // TnTnTan
                dewpoint_depression_to_DnDn(t->c.s2.std[isc].DnDn, sizeof(t->c.s2.std[isc].DnDn), d->T, d->Td); // DnDn
                wind_to_dndnfnfnfn(t->c.s2.std[isc].dndnfnfnfn, sizeof(t->c.s2.std[isc].dndnfnfnfn), d->dd, d->ff); // dndnfnfnfn
                // Now update Id
                if (d->ff != MISSING_REAL && d->dd != MISSING_REAL) {
                    t->c.s1.id[0] = t->c.s2.std[isc].PnPn[0];
                }
                isc += 1;
                t->c.s2.n = isc;

                if (d->T != MISSING_REAL || d->Td != MISSING_REAL || d->ff != MISSING_REAL || d->dd != MISSING_REAL) {
                    // data present
                    iscv += 1;
                }
            } else {
                kelvin_to_TTTa(t->a.s2.std[isa].TnTnTan, sizeof(t->a.s2.std[isa].TnTnTan), d->T); // TnTnTan
                dewpoint_depression_to_DnDn(t->a.s2.std[isa].DnDn, sizeof(t->a.s2.std[isa].DnDn), d->T, d->Td); // DnDn
                wind_to_dndnfnfnfn(t->a.s2.std[isa].dndnfnfnfn, sizeof(t->a.s2.std[isa].dndnfnfnfn), d->dd, d->ff); // dndnfnfnfn
                // Now update Id
                if (d->ff != MISSING_REAL && d->dd != MISSING_REAL) {
                    t->a.s1.id[0] = t->a.s2.std[isa].PnPn[0];
                }
                isa += 1;
                t->a.s2.n = isa;

                if (d->T != MISSING_REAL || d->Td != MISSING_REAL || d->ff != MISSING_REAL || d->dd != MISSING_REAL) {
                    // data present
                    isav += 1;
                }
            }
        }

        // Tropopause level
        if ((d->flags & TEMP_POINT_MASK_TROPOPAUSE_LEVEL)
            && temp_level_fits(&lost, TEMP_LOST_TROPOPAUSE, is_over_100 ? itc : ita, TEMP_NTROP_MAX)) {
            if (is_over_100) {
                ix = (int)(d->p * 0.1 + 0.5);
                if (ix == 1000)
                    ix = 999;
                snprintf(t->c.s3.trop[itc].PnPnPn, sizeof(t->c.s3.trop[itc].PnPnPn), "%03d", ix); // PnPnPn
                kelvin_to_TTTa(t->c.s3.trop[itc].TnTnTan, sizeof(t->c.s3.trop[itc].TnTnTan), d->T); // TnTnTan
                dewpoint_depression_to_DnDn(t->c.s3.trop[itc].DnDn, sizeof(t->c.s3.trop[itc].DnDn), d->T, d->Td); // DnDn
                wind_to_dndnfnfnfn(t->c.s3.trop[itc].dndnfnfnfn, sizeof(t->c.s3.trop[itc].dndnfnfnfn), d->dd, d->ff); // dndnfnfnfn
                if (ix) { // a pressure that rounds to 0 is not coded
                    itc += 1;
                    t->c.s3.n = itc;
                }
            } else {
                ix = (int)(d->p * 0.01 + 0.5);
                snprintf(t->a.s3.trop[ita].PnPnPn, sizeof(t->a.s3.trop[ita].PnPnPn), "%03d", ix % 1000); // PnPnPn.
                kelvin_to_TTTa(t->a.s3.trop[ita].TnTnTan, sizeof(t->a.s3.trop[ita].TnTnTan), d->T); // TnTnTan
                dewpoint_depression_to_DnDn(t->a.s3.trop[ita].DnDn, sizeof(t->a.s3.trop[ita].DnDn), d->T, d->Td); // DnDn
                wind_to_dndnfnfnfn(t->a.s3.trop[ita].dndnfnfnfn, sizeof(t->a.s3.trop[ita].dndnfnfnfn), d->dd, d->ff); // dndnfnfnfn
                if (ix) { // a pressure that rounds to 0 is not coded
                    ita += 1;
                    t->a.s3.n = ita;
                }
            }
        }

        // Max wind level
        if ((d->flags & TEMP_POINT_MASK_MAXIMUM_WIND_LEVEL)
            && temp_level_fits(&lost, TEMP_LOST_MAXIMUM_WIND, is_over_100 ? iwxc : iwxa, TEMP_NMAXWIND_MAX)) {
            if (is_over_100) {
                ix = (int)(d->p * 0.1 + 0.5);
                if (ix == 1000)
                    ix = 999;
                snprintf(t->c.s4.windx[iwxc].PmPmPm, sizeof(t->c.s4.windx[iwxc].PmPmPm), "%03d", ix); // PnPnPn
                wind_to_dndnfnfnfn(t->c.s4.windx[iwxc].dmdmfmfmfm, sizeof(t->c.s4.windx[iwxc].dmdmfmfmfm), d->dd, d->ff); // dndnfnfnfn
                // check if more wind data
                for (j = i + 1; j < r->n; j++) {
                    if (r->raw[j].ff != MISSING_REAL) {
                        t->c.s4.windx[iwxc].no_last_wind = 1;
                        break;
                    }
                }
                if (ix) { // a pressure that rounds to 0 is not coded
                    iwxc += 1;
                    t->c.s4.n = iwxc;
                }
            } else {
                ix = (int)(d->p * 0.01 + 0.5);
                snprintf(t->a.s4.windx[iwxa].PmPmPm, sizeof(t->a.s4.windx[iwxa].PmPmPm), "%03d", ix % 1000); // PnPnPn.
                wind_to_dndnfnfnfn(t->a.s4.windx[iwxa].dmdmfmfmfm, sizeof(t->a.s4.windx[iwxa].dmdmfmfmfm), d->dd, d->ff); // dndnfnfnfn
                for (j = i + 1; j < r->n; j++) {
                    if (r->raw[j].ff != MISSING_REAL) {
                        t->a.s4.windx[iwxa].no_last_wind = 1;
                        break;
                    }
                }
                if (ix) { // a pressure that rounds to 0 is not coded
                    iwxa += 1;
                    t->a.s4.n = iwxa;
                }
            }
        }

        // The surface level is a mandatory significant level of Part B (Regulation 35.3.1.2 (a)), also when
        // the BUFR only flags it as surface
        sflags = d->flags;
        if ((sflags & TEMP_POINT_MASK_SURFACE) && is_over_100 == 0) {
            if (d->T != MISSING_REAL) {
                sflags |= TEMP_POINT_MASK_SIGNIFICANT_TEMPERATURE_LEVEL;
            }
            if (d->dd != MISSING_REAL && d->ff != MISSING_REAL) {
                sflags |= TEMP_POINT_MASK_SIGNIFICANT_WIND_LEVEL;
            }
        }

        // Significant TH points
        if ((sflags & (TEMP_POINT_MASK_SIGNIFICANT_TEMPERATURE_LEVEL | TEMP_POINT_MASK_SIGNIFICANT_HUMIDITY_LEVEL))
            && temp_level_fits(&lost, TEMP_LOST_SIGNIFICANT_TH, is_over_100 ? itd : itb, TEMP_NMAX_POINTS)) {
            if (is_over_100) {
                snprintf(t->d.s5.th[itd].nini, sizeof(t->d.s5.th[itd].nini), "%d%d", ((int)itd) % 9 + 1, ((int)itd) % 9 + 1);
                ix = (int)(d->p * 0.1 + 0.5);
                if (ix == 1000)
                    ix = 999;
                snprintf(t->d.s5.th[itd].PnPnPn, sizeof(t->d.s5.th[itd].PnPnPn), "%03d", ix); // PnPnPn
                kelvin_to_TTTa(t->d.s5.th[itd].TnTnTan, sizeof(t->d.s5.th[itd].TnTnTan), d->T); // TnTnTan
                dewpoint_depression_to_DnDn(t->d.s5.th[itd].DnDn, sizeof(t->d.s5.th[itd].DnDn), d->T, d->Td); // DnDn
                if (ix) { // a pressure that rounds to 0 is not coded
                    itd += 1;
                    t->d.s5.n = itd;
                }
            } else {
                if (d->flags & TEMP_POINT_MASK_SURFACE) {
                    strcpy(t->b.s5.th[itb].nini, "00"); // case of surface level
                } else {
                    snprintf(t->b.s5.th[itb].nini, sizeof(t->b.s5.th[itb].nini), "%d%d", ((int)(itb - sb5)) % 9 + 1, ((int)(itb - sb5)) % 9 + 1);
                }
                ix = (int)(d->p * 0.01 + 0.5);
                snprintf(t->b.s5.th[itb].PnPnPn, sizeof(t->b.s5.th[itb].PnPnPn), "%03d", ix % 1000); // PnPnPn.
                kelvin_to_TTTa(t->b.s5.th[itb].TnTnTan, sizeof(t->b.s5.th[itb].TnTnTan), d->T); // TnTnTan
                dewpoint_depression_to_DnDn(t->b.s5.th[itb].DnDn, sizeof(t->b.s5.th[itb].DnDn), d->T, d->Td); // DnDn
                if (ix) { // a pressure that rounds to 0 is not coded
                    if (d->flags & TEMP_POINT_MASK_SURFACE) {
                        sb5 = 1;
                    }
                    itb += 1;
                    t->b.s5.n = itb;
                }
            }
        }

        // Significant wind points
        if ((sflags & TEMP_POINT_MASK_SIGNIFICANT_WIND_LEVEL)
            && temp_level_fits(&lost, TEMP_LOST_SIGNIFICANT_WIND, is_over_100 ? iwd : iwb, TEMP_NMAX_POINTS)) {
            if (is_over_100) {
                snprintf(t->d.s6.wd[iwd].nini, sizeof(t->d.s6.wd[iwd].nini), "%d%d", ((int)iwd) % 9 + 1, ((int)iwd) % 9 + 1);
                ix = (int)(d->p * 0.1 + 0.5);
                if (ix == 1000)
                    ix = 999;
                snprintf(t->d.s6.wd[iwd].PnPnPn, sizeof(t->d.s6.wd[iwd].PnPnPn), "%03d", ix); // PnPnPn
                wind_to_dndnfnfnfn(t->d.s6.wd[iwd].dndnfnfnfn, sizeof(t->d.s6.wd[iwd].dndnfnfnfn), d->dd, d->ff); // dndnfnfnfn
                if (ix) { // a pressure that rounds to 0 is not coded
                    iwd += 1;
                    t->d.s6.n = iwd;
                }

            } else {
                if (d->flags & TEMP_POINT_MASK_SURFACE) {
                    strcpy(t->b.s6.wd[iwb].nini, "00"); // case of surface level
                } else {
                    snprintf(t->b.s6.wd[iwb].nini, sizeof(t->b.s6.wd[iwb].nini), "%d%d", ((int)(iwb - sb6)) % 9 + 1, ((int)(iwb - sb6)) % 9 + 1);
                }
                ix = (int)(d->p * 0.01 + 0.5);
                snprintf(t->b.s6.wd[iwb].PnPnPn, sizeof(t->b.s6.wd[iwb].PnPnPn), "%03d", ix % 1000); // PnPnPn.
                wind_to_dndnfnfnfn(t->b.s6.wd[iwb].dndnfnfnfn, sizeof(t->b.s6.wd[iwb].dndnfnfnfn), d->dd, d->ff); // dndnfnfnfn
                if (ix) { // a pressure that rounds to 0 is not coded
                    if (d->flags & TEMP_POINT_MASK_SURFACE) {
                        sb6 = 1;
                    }
                    iwb += 1;
                    t->b.s6.n = iwb;
                }
            }
        }
    }

    // Now we set some bit masks
    if (isav) {
        t->a.mask |= TEMP_SEC_2;
    }
    if (iscv) {
        t->c.mask |= TEMP_SEC_2;
    }
    if (ita) {
        t->a.mask |= TEMP_SEC_3;
    }
    if (itc) {
        t->c.mask |= TEMP_SEC_3;
    }
    if (iwxa) {
        t->a.mask |= TEMP_SEC_4;
    }
    if (iwxc) {
        t->c.mask |= TEMP_SEC_4;
    }
    if (itb) {
        t->b.mask |= TEMP_SEC_5;
    }
    if (itd) {
        t->d.mask |= TEMP_SEC_5;
    }
    if (iwb) {
        t->b.mask |= TEMP_SEC_6;
    }
    if (iwd) {
        t->d.mask |= TEMP_SEC_6;
    }

    if (lost) {
        static const struct {
            int bit;
            const char* name;
            int nmax;
        } arr[] = {
            { TEMP_LOST_STANDARD, "standard", TEMP_NSTAND_MAX },
            { TEMP_LOST_TROPOPAUSE, "tropopause", TEMP_NTROP_MAX },
            { TEMP_LOST_MAXIMUM_WIND, "maximum wind", TEMP_NMAXWIND_MAX },
            { TEMP_LOST_SIGNIFICANT_TH, "significant temperature", TEMP_NMAX_POINTS },
            { TEMP_LOST_SIGNIFICANT_WIND, "significant wind", TEMP_NMAX_POINTS },
        };
        char msg[128];

        for (i = 0; i < sizeof(arr) / sizeof(arr[0]); i++) {
            if (lost & arr[i].bit) {
                snprintf(msg, sizeof(msg), "parse_temp_raw_data(): Too many %s levels, only the first %d of each part are coded",
                    arr[i].name, arr[i].nmax);
                bufr2tac_push_error(e, 1, msg);
            }
        }
    }

    return 0;
}

/*!
  \fn int parse_temp_raw_wind_shear_data (struct temp_chunks *t, struct temp_raw_wind_shear_data *w )

*/
int parse_temp_raw_wind_shear_data(struct temp_chunks* t, struct temp_raw_wind_shear_data* w)
{
    size_t i, j;
    int ix, is_over_100;
    char aux[16];

    if (t == NULL || w == NULL) {
        return 1;
    }

    if (w->n == 0) {
        return 1;
    }

    for (i = 0; i < w->n; i++) {
        const struct temp_raw_wind_shear_point* d = &(w->raw[i]); // to make code easy

        if (d->p < 10000.0) // to select which part
        {
            is_over_100 = 1;
        } else {
            is_over_100 = 0;
        }

        // set pnpnpn on aux
        if (is_over_100) {
            if (t->c.s4.n == 0) {
                continue;
            }

            ix = (int)(d->p * 0.1 + 0.5);
            snprintf(aux, sizeof(aux), "%03d", ix % 1000); // PnPnPn

            // checks for a significant wind level in section 4 with same pnpnpn
            for (j = 0; j < t->c.s4.n; j++) {
                if (strcmp(t->c.s4.windx[j].PmPmPm, aux) == 0) {
                    if (d->ws_blw != MISSING_REAL) {
                        snprintf(t->c.s4.windx[j].vbvb, sizeof(t->c.s4.windx[j].vbvb), "%02.0lf", d->ws_blw);
                    }
                    if (d->ws_abv != MISSING_REAL) {
                        snprintf(t->c.s4.windx[j].vava, sizeof(t->c.s4.windx[j].vava), "%02.0lf", d->ws_abv);
                    }
                    break;
                }
            }
        } else {
            if (t->a.s4.n == 0) {
                continue;
            }
            ix = (int)(d->p * 0.01 + 0.5);
            snprintf(aux, sizeof(aux), "%03d", ix % 1000); // PnPnPn.
            // checks for a significant wind level in section 4 with same pnpnpn
            for (j = 0; j < t->a.s4.n; j++) {
                if (strcmp(t->a.s4.windx[j].PmPmPm, aux) == 0) {
                    // printf("%s %s\n", aux, t->a.s4.windx[j].PmPmPm);
                    // printf("%.1lf %.1lf\n", d->ws_blw, d->ws_abv);
                    if (d->ws_blw != MISSING_REAL) {
                        snprintf(t->a.s4.windx[j].vbvb, sizeof(t->a.s4.windx[j].vbvb), "%02.0lf", d->ws_blw);
                    }
                    if (d->ws_abv != MISSING_REAL) {
                        snprintf(t->a.s4.windx[j].vava, sizeof(t->a.s4.windx[j].vava), "%02.0lf", d->ws_abv);
                    }
                    break;
                }
            }
        }
    }

    return 0;
}
