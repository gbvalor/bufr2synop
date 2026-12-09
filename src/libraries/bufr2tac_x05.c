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
 \file bufr2tac_x05.c
 \brief decodes the descriptors with X = 05 (Position-1)
 */
#include "bufr2tac_internal.h"

/*!
  \fn char * grad_to_D ( char *D, size_t lmax, double grad )
  \brief Converts true direction in degrees to D (code table 0700)
  \param [out] D Pointer to target buffer for the resulting code
  \param [in] lmax Maximum size of the target buffer
  \param [in] grad The true direction (degrees)
  \return Pointer to the resulting D string
*/
char* grad_to_D(char* D, size_t lmax, double grad)
{
    if (grad >= 22.5 && grad < 67.5) {
        strncpy_safe(D, "1", lmax);
    } else if (grad >= 67.5 && grad < 112.5) {
        strncpy_safe(D, "2", lmax);
    } else if (grad >= 112.5 && grad < 157.5) {
        strncpy_safe(D, "3", lmax);
    } else if (grad >= 157.5 && grad < 202.5) {
        strncpy_safe(D, "4", lmax);
    } else if (grad >= 202.5 && grad < 247.5) {
        strncpy_safe(D, "5", lmax);
    } else if (grad >= 247.5 && grad < 292.5) {
        strncpy_safe(D, "6", lmax);
    } else if (grad >= 292.5 && grad < 337.5) {
        strncpy_safe(D, "7", lmax);
    } else if ((grad >= 337.5 && grad <= 360.0) || (grad > 0.0 && grad < 22.5)) {
        strncpy_safe(D, "8", lmax);
    } else if (grad == 0.0) {
        strncpy_safe(D, "0", lmax);
    } else {
        strncpy_safe(D, "9", lmax);
    }
    return D;
}

/*!
  \fn int syn_parse_x05 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 05 (Latitude and bearings)
  \param [in,out] syn Pointer to a struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x05(struct synop_chunks* syn, struct bufr2tac_subset_state* s)
{
    int ia;

    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    switch (s->a->desc.y) {
    case 1: // 0 05 001 . Latitude (High accuracy)
    case 2: // 0 05 002 . Latitude (Coarse accuracy)
#ifdef BUFR2TAC_CHECK_LIMITS
        if (fabs(s->val) > 90.0) {
            bufr2tac_set_error(s, 2, "syn_parse_x05()", "Bad latitude");
            return 1;
        }
#endif
        if (s->val < 0.0)
            s->mask |= SUBSET_MASK_LATITUDE_SOUTH; // Sign for latitude
        s->mask |= SUBSET_MASK_HAVE_LATITUDE;
        ia = (int)(fabs(s->val) * 10.0 + 0.5);
        if (ia > 999 || ia < 0)
            return 1;
        snprintf(syn->s0.LaLaLa, sizeof(syn->s0.LaLaLa), "%03d", ia);
        syn->s0.Ula[0] = syn->s0.LaLaLa[1];
        s->lat = s->val;
        break;

    case 21: // 0 05 021 . Bearing or azimut
#ifdef BUFR2TAC_CHECK_LIMITS
        if (s->val < 0.0 || s->val > 360.0) {
            bufr2tac_set_error(s, 2, "syn_parse_x05()", "Bad bearing");
            return 1;
        }
#endif
        grad_to_D(syn->s3.Da, sizeof(syn->s3.Da), s->val);
        syn->mask |= SYNOP_SEC3;
        break;
    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "syn_parse_x05()", "Descriptor not parsed");
        break;
    }

    // check if set both LaLaLa and LoLoLoLo to set Qc
    if ((syn->s0.Qc[0] == 0) && syn->s0.LaLaLa[0] && syn->s0.LoLoLoLo[0]) {
        if (s->mask & SUBSET_MASK_LATITUDE_SOUTH) {
            if (s->mask & SUBSET_MASK_LONGITUDE_WEST)
                syn->s0.Qc[0] = '5';
            else
                syn->s0.Qc[0] = '3';
        } else {
            if (s->mask & SUBSET_MASK_LONGITUDE_WEST)
                syn->s0.Qc[0] = '7';
            else
                syn->s0.Qc[0] = '1';
        }
    }

    // check about Mardsen square
    if ((syn->s0.MMM[0] == 0) && syn->s0.LaLaLa[0] && syn->s0.LoLoLoLo[0]) {
        latlon_to_MMM(syn->s0.MMM, sizeof(syn->s0.MMM), s->lat, s->lon); // compute it
    }

    return 0;
}

/*!
  \fn int buoy_parse_x05 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 05 (Latitude and bearings)
  \param [in,out] b Pointer to a struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x05(struct buoy_chunks* b, struct bufr2tac_subset_state* s)
{
    int ia;

    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    switch (s->a->desc.y) {
    case 1: // 0 05 001 . Latitude (High accuracy)
    case 2: // 0 05 002 . Latitude (Coarse accuracy)
#ifdef BUFR2TAC_CHECK_LIMITS
        if (fabs(s->val) > 90.0) {
            bufr2tac_set_error(s, 2, "buoy_parse_x05()", "Bad latitude");
            return 1;
        }
#endif
        if (s->val < 0.0)
            s->mask |= SUBSET_MASK_LATITUDE_SOUTH; // Sign for latitude
        s->mask |= SUBSET_MASK_HAVE_LATITUDE;
        ia = (int)(fabs(s->val) * 1000.0 + 0.5);
        snprintf(b->s0.LaLaLaLaLa, sizeof(b->s0.LaLaLaLaLa), "%05d", ia);
        s->lat = s->val;
        break;

    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "buoy_parse_x05()", "Descriptor not parsed");
        break;
    }

    return 0;
}

/*!
  \fn int climat_parse_x05 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 05 (Latitude and bearings)
  \param [in] c Pointer to a struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x05(const struct climat_chunks* c, struct bufr2tac_subset_state* s)
{
    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    // this is to avoid warning
    if (c == NULL)
        return 1;

    switch (s->a->desc.y) {
    case 1: // 0 05 001 . Latitude (High accuracy)
    case 2: // 0 05 002 . Latitude (Coarse accuracy)
#ifdef BUFR2TAC_CHECK_LIMITS
        if (fabs(s->val) > 90.0) {
            bufr2tac_set_error(s, 2, "climat_parse_x05()", "Bad latitude");
            return 1;
        }
#endif
        if (s->val < 0.0)
            s->mask |= SUBSET_MASK_LATITUDE_SOUTH; // Sign for latitude
        s->mask |= SUBSET_MASK_HAVE_LATITUDE;
        s->lat = s->val;
        break;
    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "climat_parse_x05()", "Descriptor not parsed");
        break;
    }
    return 0;
}

/*!
  \fn int temp_parse_x05 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 05 (Latitude and bearings)
  \param [in,out] t Pointer to a struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x05(struct temp_chunks* t, struct bufr2tac_subset_state* s)
{
    int ia;

    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    // this is to avoid warning
    if (t == NULL)
        return 1;

    switch (s->a->desc.y) {
    case 1: // 0 05 001 . Latitude (High accuracy)
    case 2: // 0 05 002 . Latitude (Coarse accuracy)
#ifdef BUFR2TAC_CHECK_LIMITS
        if (fabs(s->val) > 90.0) {
            bufr2tac_set_error(s, 2, "temp_parse_x05()", "Bad latitude");
            return 1;
        }
#endif
        if (s->val < 0.0)
            s->mask |= SUBSET_MASK_LATITUDE_SOUTH; // Sign for latitude
        s->mask |= SUBSET_MASK_HAVE_LATITUDE;
        s->lat = s->val;
        ia = (int)(fabs(s->val) * 10.0 + 0.5);
        snprintf(t->a.s1.LaLaLa, sizeof(t->a.s1.LaLaLa), "%03d", ia);
        snprintf(t->b.s1.LaLaLa, sizeof(t->b.s1.LaLaLa), "%03d", ia);
        snprintf(t->c.s1.LaLaLa, sizeof(t->c.s1.LaLaLa), "%03d", ia);
        snprintf(t->d.s1.LaLaLa, sizeof(t->d.s1.LaLaLa), "%03d", ia);
        t->a.s1.Ula[0] = t->a.s1.LaLaLa[1];
        t->b.s1.Ula[0] = t->b.s1.LaLaLa[1];
        t->c.s1.Ula[0] = t->c.s1.LaLaLa[1];
        t->d.s1.Ula[0] = t->d.s1.LaLaLa[1];

        // check if set both LaLaLa and LoLoLoLo to set Qc
        if ((t->a.s1.Qc[0] == 0) && t->a.s1.LaLaLa[0] && t->a.s1.LoLoLoLo[0]) {
            if (s->mask & SUBSET_MASK_LATITUDE_SOUTH) {
                if (s->mask & SUBSET_MASK_LONGITUDE_WEST)
                    t->a.s1.Qc[0] = '5';
                else
                    t->a.s1.Qc[0] = '3';
            } else {
                if (s->mask & SUBSET_MASK_LONGITUDE_WEST)
                    t->a.s1.Qc[0] = '7';
                else
                    t->a.s1.Qc[0] = '1';
            }
            t->b.s1.Qc[0] = t->a.s1.Qc[0];
            t->c.s1.Qc[0] = t->a.s1.Qc[0];
            t->d.s1.Qc[0] = t->a.s1.Qc[0];
        }

        // check if about MMM
        if ((t->a.s1.MMM[0] == 0) && t->a.s1.LaLaLa[0] && t->a.s1.LoLoLoLo[0]) {
            latlon_to_MMM(t->a.s1.MMM, sizeof(t->a.s1.MMM), s->lat, s->lon);
            memcpy (t->b.s1.MMM, t->a.s1.MMM, sizeof(t->a.s1.MMM));
            memcpy (t->c.s1.MMM, t->a.s1.MMM, sizeof(t->a.s1.MMM));
            memcpy (t->d.s1.MMM, t->a.s1.MMM, sizeof(t->a.s1.MMM));
        }
        break;

    case 15: // 0 05 015. Latitude displacement since launch site (high accuracy)
        if (s->rep > 0 && s->r->n > 0) {
            s->r->raw[s->r->n - 1].dlat = s->val;
        } else if (s->w->n > 0) {
            s->w->raw[s->w->n - 1].dlat = s->val;
        }
        break;

    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "temp_parse_x05()", "Descriptor not parsed");
        break;
    }

    return 0;
}
