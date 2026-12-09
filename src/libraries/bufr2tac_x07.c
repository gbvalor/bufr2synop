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
 \file bufr2tac_x07.c
 \brief decodes the descriptors with X = 07 (Vertical Position)
 */
#include "bufr2tac_internal.h"

/*!
  \fn char * grad_to_ec ( char *target, size_t lmax, double grad )
  \brief Converts elevation angle in degrees to ec (code table 1004)
  \param [out] target Pointer to buffer for the resulting code
  \param [in] lmax Maximum size of the target buffer
  \param [in] grad The elevation angle (degrees)
  \return Pointer to the resulting ec string
*/
char* grad_to_ec(char* target, size_t lmax, double grad)
{
    if (grad < 5.0) {
        strncpy_safe(target, "9", lmax);
    } else if (grad < 6.5) {
        strncpy_safe(target, "8", lmax);
    } else if (grad < 8.0) {
        strncpy_safe(target, "7", lmax);
    } else if (grad < 10.5) {
        strncpy_safe(target, "6", lmax);
    } else if (grad < 13.5) {
        strncpy_safe(target, "5", lmax);
    } else if (grad < 17.5) {
        strncpy_safe(target, "4", lmax);
    } else if (grad < 25.0) {
        strncpy_safe(target, "3", lmax);
    } else if (grad < 37.5) {
        // Limits are halfway between the angles of code table 1004, as the others
        strncpy_safe(target, "2", lmax);
    } else {
        strncpy_safe(target, "1", lmax);
    }
    return target;
}

/*!
  \fn int syn_parse_x07 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 07 (Vertical position/heights)
  \param [in,out] syn Pointer to a struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x07(struct synop_chunks* syn, struct bufr2tac_subset_state* s)
{
    // this is to avoid warning
    if (syn == NULL) {
        return 1;
    }

    switch (s->a->desc.y) {
    case 1: // 0 07 001 . Heigh of station
    case 30: // 0 07 030 . Height of station ground above msl
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (syn->s0.h0h0h0h0[0] == 0) {
#ifdef BUFR2TAC_CHECK_LIMITS
            if (s->ival > BUFR2TAC_MAX_ALTITUDE || s->ival < BUFR2TAC_MIN_ALTITUDE) {
                bufr2tac_set_error(s, 2, "syn_parse_x07()", "Bad height");
                return 1;
            }
#endif
            snprintf(syn->s0.h0h0h0h0, sizeof(syn->s0.h0h0h0h0), "%04d", s->ival);
            syn->s0.im[0] = '1'; // set unit as m
            s->mask |= SUBSET_MASK_HAVE_ALTITUDE;
            s->alt = s->val;
        }
        break;
    case 31: // 0 07 031 . Height of barometer above msl
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        s->altb = s->val;
        break;
    case 4: // 0 07 004 . Pressure at standard level
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (s->ival == 100000) {
            syn->s1.a3[0] = '1';
        } else if (s->ival == 92500) {
            syn->s1.a3[0] = '2';
        } else if (s->ival == 85000) {
            syn->s1.a3[0] = '8';
        } else if (s->ival == 70000) {
            syn->s1.a3[0] = '7';
        } else if (s->ival == 50000) {
            syn->s1.a3[0] = '5';
        }
        break;

    case 21: // 0 07 021 . Elevation angle
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        grad_to_ec(syn->s3.ec, sizeof(syn->s3.ec), s->val);
        syn->mask |= SYNOP_SEC3;
        break;

    case 32: // 0 07 032 Height of sensor above local ground
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            s->hsensor = -999.9; // clean value
            return 0;
        }
        s->hsensor = s->val;
        break;

    case 33: // 0 07 033 Height of sensor above water surface
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            s->hwsensor = -999.9; // clean value
            return 0;
        }
        s->hwsensor = s->val;
        break;

    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "syn_parse_x07()", "Descriptor not parsed");
        break;
    }

    return 0;
}

/*!
  \fn int buoy_parse_x07 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 07 (Vertical position/depths)
  \param [in,out] b Pointer to a struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x07(struct buoy_chunks* b, struct bufr2tac_subset_state* s)
{

    if (b == NULL) {
        return 1;
    }

    // a missing depth opens a level without a known depth (s->deep = -1), whose data are not coded
    if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) && s->a->desc.y != 62 && s->a->desc.y != 63) {
        return 0;
    }

    switch (s->a->desc.y) {
    case 62: // 0 07 062 Depth below sea/water surface
    case 63: // 0 07 063 Profundity below sea/water level
        if (s->k_rep == (s->i - 1)) // Case of first layer after a replicator
        {
            s->layer = 0;
        } else {
            (s->layer)++;
        }
        s->deep = (s->a->mask & DESCRIPTOR_VALUE_MISSING) ? -1 : (int)(s->val + 0.5);
        break;

    case 70: // 0 07 070 Drogue depth
        // ZdZdZd of group 9/ZdZdZd, length of the cable at which the drogue is attached, in metres.
        // 0 m is not a drogue (ice drifters without drogue give it), see note 4 of FM 18
        if (s->val >= 0.5 && s->val < 999.5) {
            snprintf(b->s4.ZdZdZd, sizeof(b->s4.ZdZdZd), "%03d", (int)(s->val + 0.5));
            b->mask |= BUOY_SEC4;
        }
        break;

    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "buoy_parse_x07()", "Descriptor not parsed");
        break;
    }
    return 0;
}

/*!
  \fn int climat_parse_x07 ( const struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 07 (Vertical position/heights)
  \param [in] c Pointer to a struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x07(const struct climat_chunks* c, struct bufr2tac_subset_state* s)
{
    if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
        return 0;
    }

    // this is to avoid warning
    if (c == NULL) {
        return 1;
    }

    switch (s->a->desc.y) {
    case 1: // 0 07 001 . Heigh of station
    case 30: // 0 07 030 . Height of station ground above msl
    case 31: // 0 07 031 . Height of barometer above msl
        s->alt = s->val;
        break;

    case 32: // 0 07 032 . Pressure of standard level
        // Not a useful value for alphanumeric climat
        bufr2tac_set_error(s, 0, "climat_parse_x07()", "Descriptor not parsed");
        break;

    case 4: // Pressure of standard level
        // Not a useful value for alphanumeric climat
        bufr2tac_set_error(s, 0, "climat_parse_x07()", "Descriptor not parsed");
        break;

    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "climat_parse_x07()", "Descriptor not parsed");
        break;
    }

    return 0;
}

/*!
  \fn int temp_parse_x07 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 07 (Vertical position/pressure/heights)
  \param [in,out] t Pointer to a struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x07(struct temp_chunks* t, struct bufr2tac_subset_state* s)
{
    // 0 07 009 is the vertical coordinate of a PILOT by heights. A missing one is kept as MISSING_REAL, so the
    // level is not taken at the height of the level before it
    if (s->a->desc.y == 9) {
        double h = (s->a->mask & DESCRIPTOR_VALUE_MISSING) ? MISSING_REAL : s->val;
        if (s->rep > 0 && s->r->n > 0) {
            s->r->raw[s->r->n - 1].h = h;
        } else if (s->w->n > 0) {
            s->w->raw[s->w->n - 1].h = h;
        }
        return 0;
    }

    if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
        return 0;
    }

    // this is to avoid warning
    if (t == NULL) {
        return 1;
    }

    switch (s->a->desc.y) {
    case 4: // 0 07 004 . Pressure
        if (s->rep > 0 && s->r->n > 0) {
            s->r->raw[s->r->n - 1].p = s->val;
        } else if (s->w->n > 0) {
            s->w->raw[s->w->n - 1].p = s->val;
        }
        break;

    case 30: // 0 07 030 . Height of station ground above msl
        snprintf(t->a.s1.h0h0h0h0, sizeof(t->a.s1.h0h0h0h0), "%04.0lf", s->val);
        snprintf(t->b.s1.h0h0h0h0, sizeof(t->b.s1.h0h0h0h0), "%04.0lf", s->val);
        snprintf(t->c.s1.h0h0h0h0, sizeof(t->c.s1.h0h0h0h0), "%04.0lf", s->val);
        snprintf(t->d.s1.h0h0h0h0, sizeof(t->d.s1.h0h0h0h0), "%04.0lf", s->val);
        // the altitude of the station, as in a SYNOP
        s->alt = s->val;
        s->mask |= SUBSET_MASK_HAVE_ALTITUDE;
        break;

    case 31: // 0 07 031 . Height of barometer above msl
        // only when the height of the station ground is not known
        if ((s->mask & SUBSET_MASK_HAVE_ALTITUDE) == 0) {
            s->alt = s->val;
            s->mask |= SUBSET_MASK_HAVE_ALTITUDE;
        }
        break;

    default:
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "temp_parse_x07()", "Descriptor not parsed");
        break;
    }

    return 0;
}
