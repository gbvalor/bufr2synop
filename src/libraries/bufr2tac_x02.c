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
 \file bufr2tac_x02.c
 \brief decodes the descriptors with X = 02 (intrumentation and station type)
 */
#include "bufr2tac_internal.h"

/*!
  \fn char * wind_instrument_to_iw ( char *iw, size_t lmax, int flags )
  \brief Sets iw (code table 1855) from the type of instrumentation for wind measurement (flag table 0 02 002)
  \param [in,out] iw Pointer to the iw string, left unchanged if there is no iw for flags
  \param [in] lmax Maximum size of the iw buffer
  \param [in] flags The value of 0 02 002
  \return Pointer to the iw string

  Bit 1 (value 8) is certified instruments (anemometer) and bit 2 (value 4) is originally measured in
  knots. So 0 is iw = 0, 8 is 1, 4 is 3 and 12 is 4. Speeds measured in km/h have no iw.
*/
char * wind_instrument_to_iw ( char *iw, size_t lmax, int flags )
{
  if ( flags == 0 )
    snprintf ( iw, lmax, "0" ); // estimated, m/s
  else if ( flags == 8 )
    snprintf ( iw, lmax, "1" ); // anemometer, m/s
  else if ( flags == 4 )
    snprintf ( iw, lmax, "3" ); // estimated, knots
  else if ( flags == 12 )
    snprintf ( iw, lmax, "4" ); // anemometer, knots
  return iw;
}

/*!
  \fn int sea_temperature_method_to_ss ( int sign, int method )
  \brief Returns ss (code table 3850) from the sign and the method of sea temperature measurement (0 02 038)
  \param [in] sign 0 if the temperature is positive or 0, 1 if negative
  \param [in] method The value of 0 02 038, or -1 if not known
  \return The figure of ss

  Intake (0), bucket (1) and hull contact sensor (2) have their own figures, the other methods are "other".
  If the method is not known, intake is assumed.
*/
int sea_temperature_method_to_ss ( int sign, int method )
{
  if ( method == 1 )
    return 2 + sign; // bucket
  if ( method == 2 )
    return 4 + sign; // hull contact sensor
  if ( method >= 3 && method <= 14 )
    return 6 + sign; // other
  return sign; // intake, or not known
}

/*!
  \fn int wet_bulb_method_to_sw ( int sign, int method )
  \brief Returns sw (code table 3855) from the sign and the method of wet-bulb temperature measurement (0 02 039)
  \param [in] sign 0 if the temperature is positive or 0, 1 if negative
  \param [in] method The value of 0 02 039, or -1 if not known
  \return The figure of sw

  If the method is not known, a measured wet-bulb temperature is assumed.
*/
int wet_bulb_method_to_sw ( int sign, int method )
{
  if ( method == 1 )
    return 2; // iced bulb, measured
  if ( method == 2 )
    return 5 + sign; // computed
  if ( method == 3 )
    return 7; // iced bulb, computed
  return sign; // measured, or not known
}

/*!
  \fn int syn_parse_x02 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 02 (Instrumentation and station type)
  \param [in,out] syn Pointer to a struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x02(struct synop_chunks* syn, struct bufr2tac_subset_state* s)
{

    switch (s->a->desc.y) {
    case 1: // 0 02 001 Type of station
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            strcpy(syn->s1.ix, "/");
            return 0;
        }
        s->type = s->ival;
        s->mask |= SUBSET_MASK_HAVE_TYPE_STATION;
        break;
    case 2: // 0 02 002 . Type of instrumentation for wind measurement
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
            return 0;
        wind_instrument_to_iw(syn->s0.iw, sizeof(syn->s0.iw), s->ival);

        /*
        if ( s->ival & 4 )
          strcpy ( syn->s0.iw, "4" );
        else
          strcpy ( syn->s0.iw, "1" );*/
        break;
    case 4: // 0 02 004 . Type of instrumentation for evaporation measurement or type of crop
        // iE of group 5EEEiE, code table 1806 has the same figures
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 && s->ival >= 0 && s->ival <= 9)
            snprintf(syn->s3.ie, sizeof(syn->s3.ie), "%d", s->ival);
        break;
    case 38: // 0 02 038 . Method of water temperature and/or salinity measurement
        // ss is set at the end, when the sign of the sea temperature is known. The first one is of the sea surface
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 && s->sst_method == 0)
            s->sst_method = s->ival + 1;
        break;
    case 39: // 0 02 039 . Method of wet-bulb temperature measurement
        // sw is set at the end, when the sign of the wet-bulb temperature is known
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 && s->wet_bulb_method == 0)
            s->wet_bulb_method = s->ival + 1;
        break;
    default:
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "syn_parse_x02()", "Descriptor not parsed");
        break;
    }
    return 0;
}

/*!
  \fn int buoy_parse_x02 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 02 (Instrumentation and station type)
  \param [in,out] b Pointer to a struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x02(struct buoy_chunks* b, struct bufr2tac_subset_state* s)
{
    char caux[16];
    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    switch (s->a->desc.y) {
    case 1: // 0 02 001 . Type of station
        s->type = s->ival;
        s->mask |= SUBSET_MASK_HAVE_TYPE_STATION;
        break;

    case 2: // 0 02 002 . Type of instrumentation for wind measurement
        // As in SYNOP, from all the flags (certified, estimated, knots)
        wind_instrument_to_iw(b->s0.iw, sizeof(b->s0.iw), s->ival);
        break;

    case 34: // 0 02 034 . Drogue type
        // XtXt of group 5BtBtXtXt, code table 4780 has the same figures, 6-30 are reserved
        if (s->ival >= 0 && s->ival <= 5) {
            snprintf(b->s4.XtXt, sizeof(b->s4.XtXt), "%02d", s->ival);
            b->mask |= BUOY_SEC4; // the group is printed only with the type of drogue
        }
        break;

    case 149: // 0 02 149 . Type of data buoy
        // BtBt of group 5BtBtXtXt. The figures of BUFR without a figure in code table 0370 are not coded
        if ((s->ival >= 0 && s->ival <= 4) || (s->ival >= 8 && s->ival <= 12) || (s->ival >= 16 && s->ival <= 22)
            || (s->ival >= 24 && s->ival <= 26)) {
            snprintf(b->s4.BtBt, sizeof(b->s4.BtBt), "%02d", s->ival);
        }
        break;

    case 31: // 0 02 031 . Duration and time of current measurement
        if (b->s3.k3[0] == 0 && s->ival < 10) {
            snprintf(caux, sizeof(caux), "%d", s->ival);
            b->s3.k3[0] = caux[0];
            b->s3.k3[1] = 0;
        }
        b->mask |= BUOY_SEC3;
        break;

    case 33: // 0 02 033 . Method of salinity depth measure
        snprintf(caux, sizeof(caux), "%d", s->ival);
        b->s3.k2[0] = caux[0];
        b->s3.k2[1] = 0;
        b->mask |= BUOY_SEC3;
        break;

    case 40: // 0 02 040 .Method of removing velocity and motion of platform from current
        if (b->s3.k6[0] == 0) {
            snprintf(caux, sizeof(caux), "%d", s->ival);
            b->s3.k6[0] = caux[0];
            b->s3.k6[1] = 0;
        }
        b->mask |= BUOY_SEC3;
        break;

    default:
        bufr2tac_set_error(s, 0, "buoy_parse_x02()", "Descriptor not parsed");
        break;
    }
    return 0;
}

/*!
  \fn int climat_parse_x02 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 02 (Instrumentation and station type)
  \param [in,out] c Pointer to a struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x02(struct climat_chunks* c, struct bufr2tac_subset_state* s)
{
    if (s->a->mask & DESCRIPTOR_VALUE_MISSING)
        return 0;

    if (c == NULL)
        return 1;

    switch (s->a->desc.y) {
    case 1: // 0 02 001 . Type of station
        s->type = s->ival;
        s->mask |= SUBSET_MASK_HAVE_TYPE_STATION;
        break;

    case 2: // 0 02 002 . Type of instrumentation for wind measurement
        // As in SYNOP, from all the flags (certified, estimated, knots)
        wind_instrument_to_iw(c->s4.iw, sizeof(c->s4.iw), s->ival);
        break;

    case 51: // 0 02 051 . Observing method for extreme temperatures
        // code table 1857 has the same figures 1 to 3 as 0 02 051 (0 and 4 to 6 are reserved)
        if (s->ival >= 1 && s->ival <= 3)
            snprintf(c->s4.iy, sizeof(c->s4.iy), "%d", s->ival);
        break;
    default:
        bufr2tac_set_error(s, 0, "climat_parse_x02()", "Descriptor not parsed");
        break;
    }
    return 0;
}

/*!
  \fn char * radiosonde_to_rara ( char *rara, size_t lmax, int bufr )
  \brief Converts the radiosonde type of BUFR (code table 0 02 011) to rara (code table 3685)
  \param [out] rara Pointer to target buffer for the resulting code
  \param [in] lmax Maximum size of the target buffer
  \param [in] bufr The BUFR code figure
  \return Pointer to the resulting rara string

  Both are the common code table C-2. The alphanumeric codes report only the last 2 figures
  (Note 3), and some BUFR figures are not available for them, so they are coded as //.
*/
char * radiosonde_to_rara ( char *rara, size_t lmax, int bufr )
{
  // Not available in code table 3685: 100, 102-106, 108-109, 190-196, 200-254 and 255 (missing).
  // They are not coded as % 100, which is the figure of another radiosonde
  if ( bufr < 0 || bufr == 100 || ( bufr >= 102 && bufr <= 106 ) || bufr == 108 || bufr == 109 ||
       ( bufr >= 190 && bufr <= 196 ) || bufr >= 200 )
    {
      snprintf ( rara, lmax, "//" );
    }
  else
    {
      snprintf ( rara, lmax, "%02d", bufr % 100 );
    }
  return rara;
}

/*!
  \fn int temp_parse_x02 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 02 (Instrumentation and station type)
  \param [in,out] t Pointer to a struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x02(struct temp_chunks* t, struct bufr2tac_subset_state* s)
{
    if (t == NULL)
        return 1;

    switch (s->a->desc.y) {
    case 3: // 0 02 003 . Type of measuring equipment used
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            snprintf(t->b.s1.a4, sizeof(t->b.s1.a4), "/");
            return 0;
        }
        switch (s->ival) {
        case 0:
        case 1:
        case 2:
        case 3:
            snprintf(t->b.s1.a4, sizeof(t->b.s1.a4), "%d", s->ival);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            snprintf(t->b.s1.a4, sizeof(t->b.s1.a4), "%d", s->ival + 1);
            break;
        case 14: // pressure element failed during ascent
            // a4 = 4 (code table 0265)
            strcpy(t->b.s1.a4, "4");
            break;
        default:
            // RASS, sodar, lidar and reserved have no figure in code table 0265
            strcpy(t->b.s1.a4, "/");
            break;
        }
        break;

    case 11: // 0 02 011 . Radiosonde type
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            snprintf(t->a.s7.rara, sizeof(t->a.s7.rara), "//");
            snprintf(t->b.s7.rara, sizeof(t->b.s7.rara), "//");
            snprintf(t->c.s7.rara, sizeof(t->c.s7.rara), "//");
            snprintf(t->d.s7.rara, sizeof(t->d.s7.rara), "//");
            return 0;
        }
        if (s->ival >= 0) {
            radiosonde_to_rara(t->a.s7.rara, sizeof(t->a.s7.rara), s->ival);
            strcpy(t->b.s7.rara, t->a.s7.rara);
            strcpy(t->c.s7.rara, t->a.s7.rara);
            strcpy(t->d.s7.rara, t->a.s7.rara);
        }
        break;

    case 13: // 0 02 013 . Solar and infrared radiation correction
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            strcpy(t->a.s7.sr, "/");
            strcpy(t->b.s7.sr, "/");
            strcpy(t->c.s7.sr, "/");
            strcpy(t->d.s7.sr, "/");
            return 0;
        }
        if (s->ival >= 0 && s->ival <= 7) {
            snprintf(t->a.s7.sr, sizeof(t->a.s7.sr), "%d", s->ival);
            snprintf(t->b.s7.sr, sizeof(t->b.s7.sr), "%d", s->ival);
            snprintf(t->c.s7.sr, sizeof(t->c.s7.sr), "%d", s->ival);
            snprintf(t->d.s7.sr, sizeof(t->d.s7.sr), "%d", s->ival);
        } else {
            // case of missing data
            strcpy(t->a.s7.sr, "/");
            strcpy(t->b.s7.sr, "/");
            strcpy(t->c.s7.sr, "/");
            strcpy(t->d.s7.sr, "/");
        }
        break;

    case 14: // 0 02 014 . Tracking technique/status of system used
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            strcpy(t->a.s7.sasa, "//");
            strcpy(t->b.s7.sasa, "//");
            strcpy(t->c.s7.sasa, "//");
            strcpy(t->d.s7.sasa, "//");
            return 0;
        }
        if (s->ival >= 0 && s->ival < 100) {
            snprintf(t->a.s7.sasa, sizeof(t->a.s7.sasa), "%02d", s->ival);
            snprintf(t->b.s7.sasa, sizeof(t->b.s7.sasa), "%02d", s->ival);
            snprintf(t->c.s7.sasa, sizeof(t->c.s7.sasa), "%02d", s->ival);
            snprintf(t->d.s7.sasa, sizeof(t->d.s7.sasa), "%02d", s->ival);
        } else {
            strcpy(t->a.s7.sasa, "//");
            strcpy(t->b.s7.sasa, "//");
            strcpy(t->c.s7.sasa, "//");
            strcpy(t->d.s7.sasa, "//");
        }
        break;

    default:
        bufr2tac_set_error(s, 0, "temp_parse_x02()", "Descriptor not parsed");
        break;
    }
    return 0;
}
