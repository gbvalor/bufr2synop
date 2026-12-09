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
 \file bufr2tac_x01.c
 \brief decodes the descriptors with X = 01 (station index, name and country)
*/
#include "bufr2tac_internal.h"
#include <ctype.h>

/*!
  \fn int check_wigos_local_id ( char *local_id )
  \brief Checks if a WIGOS local identifier string is valid
  \param [in] local_id Pointer to the string to check
  \return 0 if valid, 1 if invalid

  The first character must be alphanumeric, and the remaining characters
  can be alphanumeric or blank spaces.
*/
int check_wigos_local_id(char* local_id)
{
    char* c = local_id;

    // first char cannot be blank
    if (!(isalpha(*c)) && !(isdigit(*c)))
        return 1;
    c++;

    while (*c) {
        if (!(isalpha(*c)) && !(isdigit(*c)) && !(isblank(*c)))
            return 1;
        c++;
    }

    return 0;
}

/*!
  \fn int syn_parse_x01 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 01 (Station identification)
  \param [in,out] syn Pointer to a struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x01(struct synop_chunks* syn, struct bufr2tac_subset_state* s)
{
    char aux[80];

    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    switch (s->a->desc.y) {
    case 1: // 0 01 001 . WMO block number
        snprintf(syn->s0.II, sizeof(syn->s0.II), "%02d", s->ival);
        break;

    case 12: // 0 01 012 . Direction of motion of moving observing platform
        // Ds of group 222Dsvs, 0 = stationary and 509 = unknown (BUFR Table B, class 01, note 14)
        grad_to_D(syn->s2.Ds, sizeof(syn->s2.Ds), s->val);
        break;

    case 13: // 0 01 013 . Speed of motion of moving observing platform
        // vs of group 222Dsvs is set at the end, when the units of iw are known
        s->ship_speed = s->val;
        s->mask |= SUBSET_MASK_HAVE_SHIP_SPEED;
        break;

    case 2: // 0 01 002 . WMO station number
        snprintf(syn->s0.iii, sizeof(syn->s0.iii), "%03d", s->ival);
        s->mask |= SUBSET_MASK_HAVE_WMO_ID;
        break;

    case 3: // 0 01 003 . WMO Region
        snprintf(syn->s0.A1, sizeof(syn->s0.A1), "%d", s->ival);
        if (strcmp(syn->s0.A1, "1") == 0)
            strcpy(syn->s0.Reg, "I");
        else if (strcmp(syn->s0.A1, "2") == 0)
            strcpy(syn->s0.Reg, "II");
        else if (strcmp(syn->s0.A1, "3") == 0)
            strcpy(syn->s0.Reg, "III");
        else if (strcmp(syn->s0.A1, "4") == 0)
            strcpy(syn->s0.Reg, "IV");
        else if (strcmp(syn->s0.A1, "5") == 0)
            strcpy(syn->s0.Reg, "V");
        else if (strcmp(syn->s0.A1, "6") == 0)
            strcpy(syn->s0.Reg, "VI");
        break;

    case 4: // 0 01 004 . WMO Subarea
    case 20: // 0 01 020 . WMO region subarea
        snprintf(syn->s0.bw, sizeof(syn->s0.bw), "%d", s->ival);
        break;

    case 10: // 0 01 010. Stationary buoy platform identifier
        if (strlen(s->a->cval) < 16) {
            strcpy(aux, s->a->cval);
            adjust_string(aux);
            // missing (all bits set) or blank: some centres (e.g. WIIX) send the call sign as spaces
            if (aux[0] == '\xff' || aux[0] == '\0')
                break;
            if (strlen(aux) < 10) {
                strcpy(syn->s0.D_D, aux);
                s->mask |= SUBSET_MASK_HAVE_WMO_ID;
            } else
                bufr2tac_set_error(s, 1, "syn_parse_x01()", "Ship or mobile land station index length >= 10. Cannot set s0.D_D");
        } else {
            bufr2tac_set_error(s, 1, "syn_parse_x01()", "Ship or mobile land station index length >= 16");
        }
        break;

    case 11: // 0 01 011. Ship or mobile land station index
        if (strlen(s->a->cval) < 16) {
            strcpy(aux, s->a->cval);
            adjust_string(aux);
            // missing (all bits set) or blank: some centres (e.g. WIIX) send the call sign as spaces
            if (aux[0] == '\xff' || aux[0] == '\0')
                break;
            if (strlen(aux) < 10) {
                strcpy(syn->s0.D_D, aux);
                s->mask |= SUBSET_MASK_HAVE_WMO_ID;
            } else
                bufr2tac_set_error(s, 1, "syn_parse_x01()", "Ship or mobile land station index length >= 10. Cannot set s0.D_D");
        } else {
            bufr2tac_set_error(s, 1, "syn_parse_x01()", "Ship or mobile land station index length >= 16");
        }
        break;

    case 15: // 0 01 015 . Station or site name
    case 18: // 0 01 018 . Short station or site name
    case 19: // 0 01 019 . Long station or site name
        if (strlen(s->a->cval) < sizeof(aux)) {
            strcpy(aux, s->a->cval);
            adjust_string(aux);
            string_to_utf8(s->name, sizeof(s->name), aux); // names are not always ASCII, see string_to_utf8()
            s->mask |= SUBSET_MASK_HAVE_NAME;
        } else {
            bufr2tac_set_error(s, 1, "syn_parse_x01()", "Station or site name length >= 80. Cannot set s->name");
        }
        break;

    case 101: // 0 01 101 . State identifier
        if (strlen(s->a->ctable) <= 256) {
            strcpy(aux, s->a->ctable);
            adjust_string(aux);
            strcpy(s->country, aux);
            s->mask |= SUBSET_MASK_HAVE_COUNTRY;
        } else {
            bufr2tac_set_error(s, 1, "syn_parse_x01()", "State identifier length > 256. Cannot set s->country");
        }
        break;

    case 125: // 0 01 125 . WIGOS identifier series
        syn->wid.series = (uint8_t)s->ival;
        break;

    case 126: // 0 01 126 . WIGOS issuer of identifier
        syn->wid.issuer = (uint16_t)s->ival;
        break;

    case 127: // 0 01 127 , WIGOS issue number
        syn->wid.issue = (uint16_t)s->ival;
        break;

    case 128: // 0 01 128 . WIGOS local identifier (character)
        if (strlen(s->a->cval) <= 16) {
            adjust_string(s->a->cval);
            if (check_wigos_local_id(s->a->cval)) {
                bufr2tac_set_error(s, 1, "synop_parse_x01()", "Bad WIGOS Local identifier");
            }
            strcpy(syn->wid.local_id, s->a->cval);
            s->mask |= SUBSET_MASK_HAVE_WIGOS_ID;
        }
        break;

    default:
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "syn_parse_x01()", "Descriptor not parsed");
        break;
    }

    // set WMO region if we know II and iii and still no set A1
    if ((syn->s0.A1[0] == 0) && syn->s0.II[0] && syn->s0.iii[0]) {
        guess_WMO_region(syn->s0.A1, syn->s0.Reg, syn->s0.II, syn->s0.iii);
    }
    return 0;
}

/*!
  \fn int buoy_parse_x01 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 01 (Station identification)
  \param [in,out] b Pointer to a struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x01(struct buoy_chunks* b, struct bufr2tac_subset_state* s)
{
    char aux[80];

    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    switch (s->a->desc.y) {
    case 3: // 0 01 003
        if (s->ival > 0)
            snprintf(b->s0.A1, sizeof(b->s0.A1), "%d", s->ival % 10);
        else if (s->ival == 0)
            snprintf(b->s0.A1, sizeof(b->s0.A1), "7");
        break;

    case 4: // 0 01 004
    case 20: // 0 01 004
        snprintf(b->s0.bw, sizeof(b->s0.bw), "%d", s->ival);
        break;

    case 5: // 0 01 005
        if (s->ival < 1000)
            snprintf(b->s0.nbnbnb, sizeof(b->s0.nbnbnb), "%03d", s->ival % 1000);
        else
            snprintf(b->s0.nbnbnb, sizeof(b->s0.nbnbnb), "%05d", s->ival % 100000); // note this is a nnnnn extension
        s->mask |= SUBSET_MASK_HAVE_WMO_ID;
        break;

    case 15: // 0 01 015. Station or site name
        if (strlen(s->a->cval) < sizeof(aux)) {
            strcpy(aux, s->a->cval);
            adjust_string(aux);
            string_to_utf8(s->name, sizeof(s->name), aux); // names are not always ASCII, see string_to_utf8()
            s->mask |= SUBSET_MASK_HAVE_NAME;
        } else {
            bufr2tac_set_error(s, 1, "buoy_parse_x01()", "Station or site name length >= 80. Cannot set s->name");
        }
        break;

    // Drift of the buoy, for 7VBVBdBdB of Section 4 (Regulation 18.6.12): dBdB in tens of degrees, as in the
    // example of the Regulation (47 degrees is 04), and VBVB in cm/s, '//' when it does not fit in two figures
    case 12: // 0 01 012 . Direction of motion of moving observing platform
        if (s->a->val >= 0.0 && s->a->val <= 360.0)
            snprintf(b->s4.dBdB, sizeof(b->s4.dBdB), "%02d", (int)(s->a->val / 10.0));
        break;

    case 13: // 0 01 013 . Speed of motion of moving observing platform
    case 14: // 0 01 014 . Platform drift speed (high precision)
        if (s->a->val >= 0.0 && s->a->val * 100.0 + 0.5 < 100.0)
            snprintf(b->s4.VBVB, sizeof(b->s4.VBVB), "%02d", (int)(s->a->val * 100.0 + 0.5));
        else
            strcpy(b->s4.VBVB, "//");
        break;

    case 87: // 0 01 087. WMO marine observing platform extended identifier
        // See https://community.wmo.int/rules-allocating-wmo-numbers
        // A1bwnnn is equivalent to A1Bwnnnnn when nnnnn < 1000
        if (s->a->val < 100000000) {
            snprintf(aux, sizeof(aux), "%07.0lf", s->a->val);
            b->s0.A1[0] = aux[0];
            b->s0.A1[1] = 0;
            b->s0.bw[0] = aux[1];
            b->s0.bw[1] = 0;
            if (((int)(s->a->val) % 100000) < 1000)
                strcpy(b->s0.nbnbnb, &aux[4]);
            else
                strcpy(b->s0.nbnbnb, &aux[2]);
            s->mask |= SUBSET_MASK_HAVE_WMO_ID;
        } else {
            bufr2tac_set_error(s, 1, "buoy_parse_x01()", "WMO marine observing platform extended identifier >= 100000000. Cannot set s0.A1, s0.bw, s0.nbnbnb");
        }
        break;

    case 101: // 0 01 101 . State identifier
        if (strlen(s->a->ctable) <= 256) {
            strcpy(aux, s->a->ctable);
            adjust_string(aux);
            strcpy(s->country, aux);
            s->mask |= SUBSET_MASK_HAVE_COUNTRY;
        } else {
            bufr2tac_set_error(s, 1, "buoy_parse_x01()", "State identifier length > 256. Cannot set s->country");
        }
        break;

    case 125: // 0 01 125 . WIGOS identifier series
        b->wid.series = (uint8_t)s->ival;
        break;

    case 126: // 0 01 126 . WIGOS issuer of identifier
        b->wid.issuer = (uint16_t)s->ival;
        break;

    case 127: // 0 01 127 , WIGOS issue number
        b->wid.issue = (uint16_t)s->ival;
        break;

    case 128: // 0 01 128 . WIGOS local identifier (character)
        if (strlen(s->a->cval) <= 16) {
            adjust_string(s->a->cval);
            if (check_wigos_local_id(s->a->cval)) {
                bufr2tac_set_error(s, 1, "buoy_parse_x01()", "Bad WIGOS Local identifier");
            }
            strcpy(b->wid.local_id, s->a->cval);
            s->mask |= SUBSET_MASK_HAVE_WIGOS_ID;
        }
        break;

    default:
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "buoy_parse_x01()", "Descriptor not parsed");
        break;
    }
    return 0;
}

/*!
  \fn int climat_parse_x01 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 01 (Station identification)
  \param [in,out] c Pointer to a struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x01(struct climat_chunks* c, struct bufr2tac_subset_state* s)
{

    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    switch (s->a->desc.y) {

    case 1: // 0 01 001 . WMO block number
        snprintf(c->s0.II, sizeof(c->s0.II), "%02d", s->ival);
        break;

    case 2: // 0 01 002 . WMO station number
        snprintf(c->s0.iii, sizeof(c->s0.iii), "%03d", s->ival);
        s->mask |= SUBSET_MASK_HAVE_WMO_ID;
        break;

    case 3: // 0 01 003 . WMO Region
        if (s->ival == 1)
            strcpy(c->s0.Reg, "I");
        else if (s->ival == 2)
            strcpy(c->s0.Reg, "II");
        else if (s->ival == 3)
            strcpy(c->s0.Reg, "III");
        else if (s->ival == 4)
            strcpy(c->s0.Reg, "IV");
        else if (s->ival == 5)
            strcpy(c->s0.Reg, "V");
        else if (s->ival == 6)
            strcpy(c->s0.Reg, "VI");
        break;

    case 15: // 0 01 015 . Station or site name
    case 18: // 0 01 018 . Short station or site name
    case 19: // 0 01 019 . Long station or site name
        if (strlen(s->a->cval) < 80) {
            char aux[80];
            strcpy(aux, s->a->cval);
            adjust_string(aux);
            string_to_utf8(s->name, sizeof(s->name), aux); // names are not always ASCII, see string_to_utf8()
            s->mask |= SUBSET_MASK_HAVE_NAME;
        } else {
            bufr2tac_set_error(s, 1, "climat_parse_x01()", "Station or site name length >= 80. Cannot set s->name");
        }
        break;

    case 125: // 0 01 125 . WIGOS identifier series
        c->wid.series = (uint8_t)s->ival;
        break;

    case 126: // 0 01 126 . WIGOS issuer of identifier
        c->wid.issuer = (uint16_t)s->ival;
        break;

    case 127: // 0 01 127 , WIGOS issue number
        c->wid.issue = (uint16_t)s->ival;
        break;

    case 128: // 0 01 128 . WIGOS local identifier (character)
        if (strlen(s->a->cval) <= 16) {
            strcpy(c->wid.local_id, s->a->cval);
            if (check_wigos_local_id(s->a->cval)) {
                bufr2tac_set_error(s, 1, "climat_parse_x01()", "Bad WIGOS Local identifier");
            }
            s->mask |= SUBSET_MASK_HAVE_WIGOS_ID;
        }
        break;

    default:
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "climat_parse_x01()", "Descriptor not parsed");
        break;
    }
    return 0;
}

/*!
  \fn int temp_parse_x01 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 01 (Station identification)
  \param [in,out] t Pointer to a struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x01(struct temp_chunks* t, struct bufr2tac_subset_state* s)
{
    char aux[80];

    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    switch (s->a->desc.y) {
    case 1: // 0 01 001 . WMO block number
        snprintf(t->a.s1.II, sizeof(t->a.s1.II), "%02d", s->ival);
        snprintf(t->b.s1.II, sizeof(t->b.s1.II), "%02d", s->ival);
        snprintf(t->c.s1.II, sizeof(t->c.s1.II), "%02d", s->ival);
        snprintf(t->d.s1.II, sizeof(t->d.s1.II), "%02d", s->ival);
        break;

    case 2: // 0 01 002 . WMO station number
        snprintf(t->a.s1.iii, sizeof(t->a.s1.iii), "%03d", s->ival);
        snprintf(t->b.s1.iii, sizeof(t->b.s1.iii), "%03d", s->ival);
        snprintf(t->c.s1.iii, sizeof(t->c.s1.iii), "%03d", s->ival);
        snprintf(t->d.s1.iii, sizeof(t->d.s1.iii), "%03d", s->ival);
        s->mask |= SUBSET_MASK_HAVE_WMO_ID;
        break;

    case 3: // 0 01 003 . WMO Region
        snprintf(t->a.s1.A1, sizeof(t->a.s1.A1), "%d", s->ival);
        snprintf(t->b.s1.A1, sizeof(t->b.s1.A1), "%d", s->ival);
        snprintf(t->c.s1.A1, sizeof(t->c.s1.A1), "%d", s->ival);
        snprintf(t->d.s1.A1, sizeof(t->d.s1.A1), "%d", s->ival);
        if (strcmp(t->a.s1.A1, "1") == 0) {
            strcpy(t->a.s1.Reg, "I");
            strcpy(t->b.s1.Reg, "I");
            strcpy(t->c.s1.Reg, "I");
            strcpy(t->d.s1.Reg, "I");
        } else if (strcmp(t->a.s1.A1, "2") == 0) {
            strcpy(t->a.s1.Reg, "II");
            strcpy(t->b.s1.Reg, "II");
            strcpy(t->c.s1.Reg, "II");
            strcpy(t->d.s1.Reg, "II");
        } else if (strcmp(t->a.s1.A1, "3") == 0) {
            strcpy(t->a.s1.Reg, "III");
            strcpy(t->b.s1.Reg, "III");
            strcpy(t->c.s1.Reg, "III");
            strcpy(t->d.s1.Reg, "III");
        } else if (strcmp(t->a.s1.A1, "4") == 0) {
            strcpy(t->a.s1.Reg, "IV");
            strcpy(t->b.s1.Reg, "IV");
            strcpy(t->c.s1.Reg, "IV");
            strcpy(t->d.s1.Reg, "IV");
        } else if (strcmp(t->a.s1.A1, "5") == 0) {
            strcpy(t->a.s1.Reg, "V");
            strcpy(t->b.s1.Reg, "V");
            strcpy(t->c.s1.Reg, "V");
            strcpy(t->d.s1.Reg, "V");
        } else if (strcmp(t->a.s1.A1, "6") == 0) {
            strcpy(t->a.s1.Reg, "VI");
            strcpy(t->b.s1.Reg, "VI");
            strcpy(t->c.s1.Reg, "VI");
            strcpy(t->d.s1.Reg, "VI");
        }
        break;

    case 4: // 0 01 004 . WMO Subarea
    case 20: // 0 01 020 . WMO region subarea
        snprintf(t->a.s1.bw, sizeof(t->a.s1.bw), "%d", s->ival);
        snprintf(t->b.s1.bw, sizeof(t->b.s1.bw), "%d", s->ival);
        snprintf(t->c.s1.bw, sizeof(t->c.s1.bw), "%d", s->ival);
        snprintf(t->d.s1.bw, sizeof(t->d.s1.bw), "%d", s->ival);
        break;

    case 11: // 0 01 011. Ship or mobile land station index
        if (strlen(s->a->cval) < 16) {
            strcpy(aux, s->a->cval);
            adjust_string(aux);
            if (aux[0] == '\xff')
                break;

            if (strlen(aux) < 10) {
                strcpy(t->a.s1.D_D, aux);
                strcpy(t->b.s1.D_D, aux);
                strcpy(t->c.s1.D_D, aux);
                strcpy(t->d.s1.D_D, aux);
            }
        }
        s->mask |= SUBSET_MASK_HAVE_WMO_ID;
        break;

    case 15: // 0 01 015 . Station or site name
    case 18: // 0 01 018 . Short station or site name
    case 19: // 0 01 019 . Long station or site name
        if (strlen(s->a->cval) < sizeof(aux)) {
            strcpy(aux, s->a->cval);
            adjust_string(aux);
            string_to_utf8(s->name, sizeof(s->name), aux); // names are not always ASCII, see string_to_utf8()
            s->mask |= SUBSET_MASK_HAVE_NAME;
        } else {
            bufr2tac_set_error(s, 1, "temp_parse_x01()", "Station or site name length >= 80. Cannot set s->name");
        }
        break;

    case 101: // 0 01 101 . State identifier
        if (strlen(s->a->ctable) <= 256) {
            strcpy(aux, s->a->ctable);
            adjust_string(aux);
            strcpy(s->country, aux);
            s->mask |= SUBSET_MASK_HAVE_COUNTRY;
        } else {
            bufr2tac_set_error(s, 1, "temp_parse_x01()", "State identifier length > 256. Cannot set s->country");
        }
        break;

    case 125: // 0 01 125 . WIGOS identifier series
        t->wid.series = (uint8_t)s->ival;
        break;

    case 126: // 0 01 126 . WIGOS issuer of identifier
        t->wid.issuer = (uint16_t)s->ival;
        break;

    case 127: // 0 01 127 , WIGOS issue number
        t->wid.issue = (uint16_t)s->ival;
        break;

    case 128: // 0 01 128 . WIGOS local identifier (character)
        if (strlen(s->a->cval) <= 16) {
            strcpy(t->wid.local_id, s->a->cval);
            if (check_wigos_local_id(s->a->cval)) {
                bufr2tac_set_error(s, 1, "temp_parse_x01()", "Bad WIGOS Local identifier");
            }
            s->mask |= SUBSET_MASK_HAVE_WIGOS_ID;
        }
        break;

    default:
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "temp_parse_x01()", "Descriptor not parsed");
        break;
    }
    return 0;
}
