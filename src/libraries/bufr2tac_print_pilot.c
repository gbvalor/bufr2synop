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
 \file bufr2tac_print_pilot.c
 \brief file with the code to print the four parts of a FM 32 PILOT, FM 33 PILOT SHIP or FM 34 PILOT MOBIL

 The parts A, B, C and D are printed in m->alphanum, m->alphanum2, m->alphanum3 and m->alphanum4, as the
 ones of a TEMP, so all the output formats (plain, csv, json, xml) print them with no change. A part is
 printed only if it has wind data.
*/
#include "bufr2tac_internal.h"

/*!
  \fn static size_t print_pilot_sec1(char **sec1, size_t lmax, const struct pilot_chunks *p, const struct pilot_sec1 *s)
  \brief Prints section 1 of a part of a PILOT report: MiMiMjMj D....D YYGGa4 IIiii or 99LaLaLa QcLoLoLoLo MMMULaULo h0h0h0h0im
  \param [in,out] sec1 Pointer to the output buffer, advanced past what is written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in] p Pointer to the \ref pilot_chunks
  \param [in] s Pointer to the section 1 of the part
  \return Number of characters written to the buffer
*/
static size_t print_pilot_sec1(char** sec1, size_t lmax, const struct pilot_chunks* p, const struct pilot_sec1* s)
{
    size_t used = 0;
    char* c = *sec1;

    used += snprintf_append(c, used, lmax, "%s", p->t.datime);
    used += snprintf_append(c, used, lmax, " %s%s", s->MiMi, s->MjMj);

    // D....D only in FM 33 and FM 34
    if (s->D_D[0] && s->II[0] == 0) {
        used += snprintf_append(c, used, lmax, " %s", s->D_D);
    }

    used += snprintf_append(c, used, lmax, " %s%s", s->YYGG, s->a4[0] ? s->a4 : "/");

    if (s->II[0]) {
        used += snprintf_append(c, used, lmax, " %s%s", s->II, s->iii);
    } else {
        used += snprintf_append(c, used, lmax, " 99%s", s->LaLaLa[0] ? s->LaLaLa : "///");
        if (s->Qc[0] && s->LoLoLoLo[0]) {
            used += snprintf_append(c, used, lmax, " %s%s", s->Qc, s->LoLoLoLo);
        } else {
            used += snprintf_append(c, used, lmax, " /////");
        }
        if (s->MMM[0] && s->Ula[0] && s->Ulo[0]) {
            used += snprintf_append(c, used, lmax, " %s%s%s", s->MMM, s->Ula, s->Ulo);
        }
        // h0h0h0h0im only in FM 34 PILOT MOBIL
        if (strcmp(s->MiMi, "EE") == 0 && s->h0h0h0h0[0]) {
            used += snprintf_append(c, used, lmax, " %s%s", s->h0h0h0h0, s->im[0] ? s->im : "/");
        }
    }

    *sec1 = c + used;
    return used;
}

/*!
  \fn static size_t print_pilot_sec2(char **sec2, size_t lmax, const struct pilot_ac_sec2 *s2)
  \brief Prints section 2 of a Part A or C of a PILOT report: 44nP1P1 or 55nP1P1, followed by n ddfff
  \param [in,out] sec2 Pointer to the output buffer, advanced past what is written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in] s2 Pointer to the section 2
  \return Number of characters written to the buffer

  A group 44nP1P1 or 55nP1P1 is followed by up to three wind groups of consecutive standard surfaces,
  P1P1 being the first of them, and it is repeated as often as necessary (32.2.2.5). The indicator can
  change from 44 to 55 in the middle of the section (32.2.2.4), which also starts a new group.
*/
static size_t print_pilot_sec2(char** sec2, size_t lmax, const struct pilot_ac_sec2* s2)
{
    size_t i, j, n;
    size_t used = 0;
    char* c = *sec2;

    for (i = 0; i < s2->n; i += n) {
        for (n = 1; n < 3 && i + n < s2->n && strcmp(s2->std[i + n].ind, s2->std[i].ind) == 0; n++)
            ;
        used += snprintf_append(c, used, lmax, " %s%zu%s", s2->std[i].ind, n, s2->std[i].PnPn);
        for (j = i; j < i + n; j++) {
            used += snprintf_append(c, used, lmax, " %s", s2->std[j].dndnfnfnfn);
        }
    }

    *sec2 = c + used;
    return used;
}

/*!
  \fn static size_t print_pilot_sec3(char **sec3, size_t lmax, const struct pilot_ac_sec3 *s3)
  \brief Prints section 3 of a Part A or C of a PILOT report: the maximum wind levels, or 77999 if there is none
  \param [in,out] sec3 Pointer to the output buffer, advanced past what is written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in] s3 Pointer to the section 3
  \return Number of characters written to the buffer
*/
static size_t print_pilot_sec3(char** sec3, size_t lmax, const struct pilot_ac_sec3* s3)
{
    size_t i;
    size_t used = 0;
    char* c = *sec3;

    if (s3->n == 0) {
        used += snprintf_append(c, used, lmax, " 77999");
    }
    for (i = 0; i < s3->n; i++) {
        const struct pilot_max_wind_data* x = &s3->windx[i];

        // 77PmPmPm or 66PmPmPm, 7HmHmHmHm or 6HmHmHmHm
        used += snprintf_append(c, used, lmax, " %s%s", x->ind, x->PmPmPm[0] ? x->PmPmPm : x->HmHmHmHm);
        used += snprintf_append(c, used, lmax, " %s", x->dmdmfmfmfm);
        if (x->vbvb[0] && x->vava[0]) {
            used += snprintf_append(c, used, lmax, " 4%s%s", x->vbvb, x->vava);
        }
    }

    *sec3 = c + used;
    return used;
}

/*!
  \fn static size_t print_pilot_sec4(char **sec4, size_t lmax, const struct pilot_bd_sec4 *s4)
  \brief Prints section 4 of a Part B or D of a PILOT report
  \param [in,out] sec4 Pointer to the output buffer, advanced past what is written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in] s4 Pointer to the section 4
  \return Number of characters written to the buffer

  With pressure as the vertical coordinate it is 21212 followed by the pairs nnPPP ddfff. With height,
  each group 9tnu1u2u3 (or 1, or 8) holds up to three consecutive levels with the same indicator and
  tens figure tn, each one followed by its ddfff, and the unused figures u are solidi. The station level,
  with u = /, can only be the first of its group (90/12 is the station, 300 m and 600 m).
*/
static size_t print_pilot_sec4(char** sec4, size_t lmax, const struct pilot_bd_sec4* s4)
{
    size_t i, j, n;
    size_t used = 0;
    char* c = *sec4;
    char u[4];

    if (s4->by_pressure) {
        if (s4->n) {
            used += snprintf_append(c, used, lmax, " 21212");
        }
        for (i = 0; i < s4->n; i++) {
            used += snprintf_append(c, used, lmax, " %s%s %s", s4->wd[i].nini, s4->wd[i].PnPnPn, s4->wd[i].dndnfnfnfn);
        }
    } else {
        for (i = 0; i < s4->n; i += n) {
            const struct pilot_wind_point* w = &s4->wd[i];

            strcpy(u, "///");
            u[0] = w->u[0];
            for (n = 1; n < 3 && i + n < s4->n && s4->wd[i + n].ind[0] == w->ind[0] && s4->wd[i + n].tn[0] == w->tn[0]
                 && s4->wd[i + n].u[0] != '/';
                 n++) {
                u[n] = s4->wd[i + n].u[0];
            }
            used += snprintf_append(c, used, lmax, " %s%s%s", w->ind, w->tn, u);
            for (j = i; j < i + n; j++) {
                used += snprintf_append(c, used, lmax, " %s", s4->wd[j].dndnfnfnfn);
            }
        }
    }

    *sec4 = c + used;
    return used;
}

/*!
  \fn static int print_pilot_part(struct metreport *m, char *target, size_t lmax, char part)
  \brief Prints a part of a PILOT report into a string
  \param [in,out] m Pointer to struct \ref metreport with the parsed PILOT
  \param [out] target Buffer where to print the part
  \param [in] lmax Size of target
  \param [in] part 'A', 'B', 'C' or 'D'
  \return 0 if successful, 1 otherwise
*/
static int print_pilot_part(struct metreport* m, char* target, size_t lmax, char part)
{
    char* c = target;
    size_t used = 0;
    const struct pilot_chunks* p = &m->pilot;
    const struct report_date_ext* e;

    switch (part) {
    case 'A':
        e = &p->a.e;
        break;
    case 'B':
        e = &p->b.e;
        break;
    case 'C':
        e = &p->c.e;
        break;
    default:
        e = &p->d.e;
        break;
    }

    // Needs time extension
    if (e->YYYY[0] == 0 || e->YYYY[0] == '0') {
        return 1;
    }

    if (m->print_mask & PRINT_BITMASK_WIGOS) {
        used += print_wigos_id(&c, lmax, m);
    }

    if (m->print_mask & PRINT_BITMASK_GEO) {
        used += print_geo(&c, lmax, m);
    }

    // a NIL report has only section 1, see parse_subset_as_pilot()
    if (p->mask & PILOT_NIL) {
        used += print_pilot_sec1(&c, lmax - used, p, part == 'A' ? &p->a.s1 : &p->b.s1);
        snprintf(c, lmax - used, " NIL=");
        return 0;
    }

    switch (part) {
    case 'A':
        used += print_pilot_sec1(&c, lmax - used, p, &p->a.s1);
        used += print_pilot_sec2(&c, lmax - used, &p->a.s2);
        used += print_pilot_sec3(&c, lmax - used, &p->a.s3);
        break;
    case 'B':
        used += print_pilot_sec1(&c, lmax - used, p, &p->b.s1);
        used += print_pilot_sec4(&c, lmax - used, &p->b.s4);
        break;
    case 'C':
        used += print_pilot_sec1(&c, lmax - used, p, &p->c.s1);
        used += print_pilot_sec2(&c, lmax - used, &p->c.s2);
        used += print_pilot_sec3(&c, lmax - used, &p->c.s3);
        break;
    default:
        used += print_pilot_sec1(&c, lmax - used, p, &p->d.s1);
        used += print_pilot_sec4(&c, lmax - used, &p->d.s4);
        break;
    }
    snprintf(c, lmax - used, "=");
    return 0;
}

/*!
  \fn int print_pilot_report(struct metreport *m)
  \brief Prints the parts of a PILOT report with wind data, or parts A and B as NIL
  \param [in,out] m Pointer to struct \ref metreport with the parsed PILOT. The parts are printed in
  m->alphanum (A), m->alphanum2 (B), m->alphanum3 (C) and m->alphanum4 (D)
  \return 0 if successful, 1 otherwise
*/
int print_pilot_report(struct metreport* m)
{
    if (m == NULL) {
        return 1;
    }

    if (m->pilot.mask & PILOT_PART_A) {
        print_pilot_part(m, m->alphanum, sizeof(m->alphanum), 'A');
    }
    if (m->pilot.mask & PILOT_PART_B) {
        print_pilot_part(m, m->alphanum2, sizeof(m->alphanum2), 'B');
    }
    if (m->pilot.mask & PILOT_PART_C) {
        print_pilot_part(m, m->alphanum3, sizeof(m->alphanum3), 'C');
    }
    if (m->pilot.mask & PILOT_PART_D) {
        print_pilot_part(m, m->alphanum4, sizeof(m->alphanum4), 'D');
    }
    return 0;
}
