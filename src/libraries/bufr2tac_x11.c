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
 \file bufr2tac_x11.c
 \brief decodes the descriptors with X = 11 (wind)
 */
#include "bufr2tac.h"

/*!
  \fn int iw_is_knots ( const char *iw )
  \brief Check if the indicator iw (code table 1855) gives the wind speed in knots
  \param [in] iw The iw string
  \return 1 if iw = 3 or 4 (knots), 0 otherwise (0 or 1 m/s, or still not known)

  When iw is still not known the speed is left in m/s, because then iw is set to 1
  at the end of the parse (see parse_subset_as_synop() and parse_subset_as_buoy())
*/
int iw_is_knots ( const char *iw )
{
  return ( iw[0] == '3' || iw[0] == '4' ) ? 1 : 0;
}

/*!
  \fn char * ms_to_vs ( char *vs, size_t lmax, double ms, const char *iw )
  \brief Converts the speed of a ship in m/s to vs (code table 4451)
  \param [out] vs Pointer to target buffer for the resulting code
  \param [in] lmax Maximum size of the target buffer
  \param [in] ms The speed (m/s)
  \param [in] iw The wind speed indicator (code table 1855)
  \return Pointer to the resulting vs string

  Code table 4451 has a column in knots and another one in km/h. The knots are used when
  iw says that the wind speed is in knots, and the km/h otherwise.
*/
char * ms_to_vs ( char *vs, size_t lmax, double ms, const char *iw )
{
  // Upper limit of each figure 0-8 in km/h. Figure 9 is over 75 km/h
  static const int kmh_max[] = { 0, 10, 19, 28, 37, 47, 56, 65, 75 };
  int i, v;

  if ( iw_is_knots ( iw ) )
    {
      v = ( int ) ( ms * 1.94384449 + 0.5 );
      // 0 knot, then 1-5, 6-10, ..., 36-40 and over 40 knots
      i = ( v <= 0 ) ? 0 : ( v + 4 ) / 5;
      if ( i > 9 )
        i = 9;
    }
  else
    {
      v = ( int ) ( ms * 3.6 + 0.5 );
      for ( i = 0; i < 9 && v > kmh_max[i]; i++ )
        ;
    }
  snprintf ( vs, lmax, "%d", i );
  return vs;
}

/*!
  \fn char * secs_to_tt(char *tt, size_t lmax, int secs)
  \brief Get tt code (code table 4077) from seconds
  \param [out] tt Pointer to string with the resulting table code
  \param [in] lmax Maximum length of target buffer
  \param [in] secs Seconds value (time displacement, the sign is ignored)
  \return Pointer to tt string

  00-60 are steps of 6 minutes up to exactly 6 hours, then 61 = 6 to 7 h, ...,
  66 = 11 to 12 h, 67 = 12 to 18 h and 68 = more than 18 h. As 60 is exactly 6 h
  and 68 is "more than 18 h", each range includes its upper limit.
*/
char * secs_to_tt ( char *tt, size_t lmax, int secs )
{
  int t = abs ( secs );

  // The limits are compared in seconds. Before, the tenths of hour (t / 360) were compared
  // with 700, 800 ... so any period from 6 to 70 hours was coded as 61
  if ( t <= 6 * 3600 )
    {
      snprintf ( tt, lmax, "%02d", t / 360 );
    }
  else if ( t <= 12 * 3600 )
    {
      // 61 to 66, one hour ranges
      snprintf ( tt, lmax, "%02d", 60 + ( t - 6 * 3600 + 3599 ) / 3600 );
    }
  else if ( t <= 18 * 3600 )
    {
      snprintf ( tt, lmax, "67" );
    }
  else
    {
      snprintf ( tt, lmax, "68" );
    }
  return tt;
}

/*!
  \fn void direction_to_0877 ( char *dd, size_t lmax, uint32_t ival );
  \brief Encode dd from ival according to WMO code table 0877
  \param [out] dd Pointer to target string according to WMO 306 Vol I.1 (TAC), I.2 (BUFR)
  \param [in] lmax Maximum length of target buffer
  \param [in] ival Wind direction (value range: 0 .. 511)

TAC
===
FM 12 SYNOP, FM 13 SHIP, FM 14 SYNOP MOBIL,
FM 18 BUOY,
FM 35 TEMP, FM 36 TEMP SHIP, FM 37 TEMP DROP, FM 38 TEMP MOBIL

dd
    True direction, in tens of degrees, from which wind is blowing (or will
    blow).
    (Code table 0877; stations within 1° of the North Pole use Code table 0878)
    (FM 12, FM 13, FM 14, FM 18, ...
    (1)
        When encoding wind direction that has been rounded off to the nearest
        5°, the hundreds and tens figures of this rounded direction shall be
        reported by dd and the units figure shall be added to the hundreds
        figure of the wind speed.
    (2)
        Stations within 1° of the South Pole shall use Code table 0877 for
        reporting wind direction.
        These stations shall orient their azimuth rings so that the ring's zero
        coincides with the Greenwich meridian, e.g. wind from 0° longitude is
        coded 36, from 90°E longitude is coded 09, from 180° longitude is coded
        18, and from 90°W longitude is coded 27, etc.

dBdB
    Drift direction of the buoy, expressed in tens of degrees, at the last
    known position of the buoy given in the groups YYMMJ GGgg/.
    (FM 18)

dtdt
    True direction (rounded off to the nearest 5°), in tens of degrees, from
    which wind is blowing at the tropopause level.
    (FM 35, FM 36, FM 37, FM 38)
    (1)
        See Note (1) under dd.

dw1dw1
dw2dw2
    True direction, in tens of degrees, from which swell waves are coming.
    (Code table 0877)
    (FM 12, FM 13, FM 14)

d0d0
...
dndn
    True direction, in tens of degrees, towards which sea current at selected
    and/or significant depths starting with the sea surface is moving.
    (Code table 0877)
    (FM 18, FM 64)

Code table 0877: Direction in two figures
    00 Calm
    01 5° – 14°
    ..
    36 355° – 4°

BUFR
====

    0 11 001 Wind direction
    0 11 011 Wind direction at 10 m
    0 22 001 Direction of waves
    0 22 002 Direction of wind waves
    0 22 003 Direction of swell waves
    0 22 004 Direction towards which current is flowing
    0 22 005 Direction of sea-surface current
UNIT: degree true, SCALE: 0, REFERENCE VALUE: 0, DATA WIDTH (Bits): 9

Wind and wind waves reporting standards:
    Calm: speed: 0, direction: 0°
    Normal observation: speed >0, direction 1° - 360°
*/
void direction_to_0877 ( char *dd, size_t lmax, uint32_t ival )
{
  uint32_t ix;

  if ( ival == 0 ) {
      strcpy ( dd, "00" );
  } else {
      ix = (( ival + 5 ) / 10 ) % 36;
      snprintf ( dd, lmax, "%02u", ix == 0u ? 36u : ix );
  }
}


/*!
  \fn char * wind_to_dndnfnfnfn( char target, double dd, double ff)
  \brief Sets dndnfnfnfn item in a temp report
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] dd Wind direction (degrees)
  \param [in] ff Wind speed
  \return Pointer to target string
*/
char * wind_to_dndnfnfnfn ( char * target, size_t lmax, double dd, double ff )
{
  int ix;

  if ( dd == MISSING_REAL || ff == MISSING_REAL )
    {
      strcpy ( target, "/////" );
      return target;
    }

  ix = ( int ) ( ( dd + 2.5 ) / 5 ) * 5 * 100 + ( int ) ( ff + 0.5 );
  snprintf ( target, lmax, "%05d", ix );
  return target;
}

/*!
  \fn int syn_parse_x11 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 11 (wind)
  \param [in,out] syn Pointer to struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x11 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
{

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 1: // 0 11 001 . Wind direction
    case 11: // 0 11 011 . Wind direction at 10 meters
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 360 ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x11()", "Bad wind direction");
          return 1;
      }
#endif
      direction_to_0877 ( syn->s1.dd, sizeof(syn->s1.dd), s->ival );
      syn->mask |= SYNOP_SEC1;
      break;

    case 2: // 0 11 002 . Wind speed
    case 12: // 0 11 012 . Wind speed at 10 meters
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->val < 0.0 || s->val > BUFR2TAC_MAX_WIND_SPEED ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x11()", "Bad wind speed");
          return 1;
      }
#endif
      // iw = 3 (estimated) is in knots too, not only iw = 4. Before only 4 was converted
      if ( iw_is_knots ( syn->s0.iw ) )
        {
          s->val *= 1.94384449;
        }
      if ( s->val < 100.0 )
        {
          snprintf ( syn->s1.ff, sizeof(syn->s1.ff), "%02d", ( int ) ( s->val + 0.5 ) );
        }
      else
        {
          snprintf ( syn->s1.ff, sizeof(syn->s1.ff), "99" );
          snprintf ( syn->s1.fff, sizeof(syn->s1.fff), "%03d", ( int ) ( s->val + 0.5 ) );
        }
      syn->mask |= SYNOP_SEC1;
      if (strcmp ( syn->s1.dd, "00" ) == 0 && strcmp ( syn->s1.ff, "00" ) != 0 )
        {
          strcpy ( syn->s1.dd, "99" );
        }
      break;

    case 41: // 0 11 041 . Max wind gust speed
      // Up to 3 groups (907tt, 911ff and 00fff) are added, in section 3 or 5. Before, only one place in
      // section 3 was checked
      if ( ( syn->s3.d9.n + 3 ) > SYNOP_NMISC || ( syn->s5.d9.n + 3 ) > SYNOP_NMISC )
        {
          return 0; // No more groups space
        }
        
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->val < 0.0 || s->val > BUFR2TAC_MAX_WIND_SPEED ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x11()", "Bad max wind gust speed");
          return 1;
      }
#endif
      if ( s->itval == -600 )
        {
          // SUBSET_MASK_* are flags of s->mask. Before, they were set and checked in syn->mask
          if ( s->mask & SUBSET_MASK_HAVE_GUST10 )
            {
              break; // Already have gust for 10 minutes
            }
          snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "910" );
          s->SnSn = 910;
          if ( iw_is_knots ( syn->s0.iw ) )
            {
              s->val *= 1.94384449; // original value was in m/s. So it change to knots
            }
          if ( s->val < 100.0 )
            {
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", ( int ) ( s->val + 0.5 ) );
            }
          else
            {
              // Case more than 99 knots
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "99" );
              syn->s3.d9.n++;
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "00" );
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%03d", ( int ) ( s->val + 0.5 ) );
            }
          syn->s3.d9.n++;
          s->mask |= SUBSET_MASK_HAVE_GUST10;
          syn->mask |= SYNOP_SEC3;
        }
      else if ( s->itval )
        {
          if ( s->mask & SUBSET_MASK_HAVE_GUST )
            {
              snprintf ( syn->s5.d9.misc[syn->s5.d9.n].SpSp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].SpSp), "907" );
              secs_to_tt ( syn->s5.d9.misc[syn->s5.d9.n].spsp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].spsp), s->itval );
              syn->s5.d9.n++;
              snprintf ( syn->s5.d9.misc[syn->s5.d9.n].SpSp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].SpSp), "911" );
              s->SnSn = 911;
              if ( iw_is_knots ( syn->s0.iw ) )
                {
                  s->val *= 1.94384449;
                }
              if ( s->val < 100.0 )
                {
                  snprintf ( syn->s5.d9.misc[syn->s5.d9.n].spsp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].spsp), "%02d", ( int ) ( s->val + 0.5 ) );
                }
              else
                {
                  snprintf ( syn->s5.d9.misc[syn->s5.d9.n].spsp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].spsp), "99" );
                  syn->s5.d9.n++;
                  snprintf ( syn->s5.d9.misc[syn->s5.d9.n].SpSp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].SpSp), "00" );
                  snprintf ( syn->s5.d9.misc[syn->s5.d9.n].spsp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].spsp), "%03d", ( int ) ( s->val + 0.5 ) );
                }
              syn->s5.d9.n++;
              syn->mask |= SYNOP_SEC5;
            }
          else
            {
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "907" );
              secs_to_tt ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), s->itval );
              syn->s3.d9.n++;
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "911" );
              s->SnSn = 911;
              if ( iw_is_knots ( syn->s0.iw ) )
                {
                  s->val *= 1.94384449;
                }
              if ( s->val < 100.0 )
                {
                  snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", ( int ) ( s->val + 0.5 ) );
                }
              else
                {
                  snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "99" );
                  syn->s3.d9.n++;
                  snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "00" );
                  snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%03d", ( int ) ( s->val + 0.5 ) );
                }
              syn->s3.d9.n++;
              syn->mask |= SYNOP_SEC3;
              s->mask |= SUBSET_MASK_HAVE_GUST;
            }
        }
      break;

    case 42: // 0 11 042 . Max wind speed (10-minutes mean)
      // Up to 3 groups (907tt, 912ff and 00fff). Before, only one place was checked
      if ( ( syn->s3.d9.n + 3 ) > SYNOP_NMISC )
        {
          return 0;
        }
      snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "907" );
      secs_to_tt ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), s->itval );
      syn->s3.d9.n++;
      snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "912" );
      s->SnSn = 912;
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->val < 0.0 || s->val > BUFR2TAC_MAX_WIND_SPEED ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x11()", "Bad max wind speed");
          return 1;
      }
#endif
      if ( iw_is_knots ( syn->s0.iw ) )
        {
          s->val *= 1.94384449;
        }
      if ( s->val < 100.0 )
        {
          snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", ( int ) ( s->val + 0.5 ) );
        }
      else
        {
          snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "99" );
          syn->s3.d9.n++;
          snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "00" );
          snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%03d", ( int ) ( s->val + 0.5 ) );
        }
      syn->s3.d9.n++;
      syn->mask |= SYNOP_SEC3;
      break;

    case 43: // 0 11 043 . Max wind gust direction
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "syn_parse_x11()", "Descriptor not parsed" );
      break;

    case 84: // 0 11 084 . Wind speed in knots
#ifdef BUFR2TAC_CHECK_LIMITS
      // the limit is in m/s, so to knots it is multiplied. Before it was divided (77 kt for 150 m/s)
      if ( s->val < 0.0 || s->val > (BUFR2TAC_MAX_WIND_SPEED * 1.94384449) ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x11()", "Bad wind speed in knots");
          return 1;
      }
#endif
      // iw = 0 (estimated) or not known is in m/s too, not only iw = 1. Before only 1 was converted
      if ( iw_is_knots ( syn->s0.iw ) == 0 )
        {
          s->val /= 1.94384449; // original values in knots. passed to m/s
        }
      if ( s->val < 100.0 )
        {
          snprintf ( syn->s1.ff, sizeof(syn->s1.ff), "%02d", ( int ) ( s->val + 0.5 ) );
        }
      else
        {
          snprintf ( syn->s1.ff, sizeof(syn->s1.ff), "99" );
          snprintf ( syn->s1.fff, sizeof(syn->s1.fff), "%03d", ( int ) ( s->val + 0.5 ) );
        }
      syn->mask |= SYNOP_SEC1;
      break;

    case 86: // 0 11 086 . Max wind speed in knots
      // Up to 3 groups (907tt, 911ff and 00fff), in section 3 or 5. Before, only one place in section 3 was checked
      if ( ( syn->s3.d9.n + 3 ) > SYNOP_NMISC || ( syn->s5.d9.n + 3 ) > SYNOP_NMISC )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->val < 0.0 || s->val > (BUFR2TAC_MAX_WIND_SPEED * 1.94384449) ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x11()", "Bad max wind speed in knots");
          return 1;
      }
#endif
      if ( s->itval == -600 )
        {
          // As 0 11 041. Before, a second gust for 10 minutes was added and SnSn was not set
          if ( s->mask & SUBSET_MASK_HAVE_GUST10 )
            {
              break; // Already have gust for 10 minutes
            }
          snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "910" );
          s->SnSn = 910;
          if ( iw_is_knots ( syn->s0.iw ) == 0 )
            {
              s->val /= 1.94384449; // original values in knots. passed to m/s
            }
          if ( s->val < 100.0 )
            {
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", ( int ) ( s->val + 0.5 ) );
            }
          else
            {
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "99" );
              syn->s3.d9.n++;
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "00" );
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%03d", ( int ) ( s->val + 0.5 ) );
            }
          syn->mask |= SYNOP_SEC3;
          syn->s3.d9.n++;
          s->mask |= SUBSET_MASK_HAVE_GUST10;
        }
      else if ( s->itval )
        {
          if ( s->mask & SUBSET_MASK_HAVE_GUST )
            {
              snprintf ( syn->s5.d9.misc[syn->s5.d9.n].SpSp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].SpSp), "907" );
              secs_to_tt ( syn->s5.d9.misc[syn->s5.d9.n].spsp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].spsp), s->itval );
              syn->s5.d9.n++;
              snprintf ( syn->s5.d9.misc[syn->s5.d9.n].SpSp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].SpSp), "911" );
              s->SnSn = 911;
              if ( iw_is_knots ( syn->s0.iw ) == 0 )
                {
                  s->val /= 1.94384449;
                }
              if ( s->val < 100.0 )
                {
                  snprintf ( syn->s5.d9.misc[syn->s5.d9.n].spsp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].spsp), "%02d", ( int ) ( s->val + 0.5 ) );
                }
              else
                {
                  snprintf ( syn->s5.d9.misc[syn->s5.d9.n].spsp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].spsp), "99" );
                  syn->s5.d9.n++;
                  snprintf ( syn->s5.d9.misc[syn->s5.d9.n].SpSp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].SpSp), "00" );
                  snprintf ( syn->s5.d9.misc[syn->s5.d9.n].spsp, sizeof(syn->s5.d9.misc[syn->s5.d9.n].spsp), "%03d", ( int ) ( s->val + 0.5 ) );
                }
              syn->s5.d9.n++;
              syn->mask |= SYNOP_SEC5;
            }
          else
            {
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "907" );
              secs_to_tt ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), s->itval );
              syn->s3.d9.n++;
              snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "911" );
              s->SnSn = 911;
              if ( iw_is_knots ( syn->s0.iw ) == 0 )
                {
                  s->val /= 1.94384449;
                }
              if ( s->val < 100.0 )
                {
                  snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", ( int ) ( s->val + 0.5 ) );
                }
              else
                {
                  snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "99" );
                  syn->s3.d9.n++;
                  snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "00" );
                  snprintf ( syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%03d", ( int ) ( s->val + 0.5 ) );
                }
              syn->s3.d9.n++;
              syn->mask |= SYNOP_SEC3;
              s->mask |= SUBSET_MASK_HAVE_GUST;
            }
        }
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "syn_parse_x11()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int buoy_parse_x11 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 11 (wind)
  \param [in,out] b Pointer to struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x11 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
{

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 1: // 0 11 001 . Wind direction
    case 11: // 0 11 011 . Wind direction at 10m
      direction_to_0877 ( b->s1.dd, sizeof(b->s1.dd), s->ival );
      b->mask |= BUOY_SEC1;
      break;
    
    case 2: // 0 11 002 . Wind speed
    case 12: // 0 11 012 . Wind speed at 10 meters
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->val < 0.0 || s->val > BUFR2TAC_MAX_WIND_SPEED ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "buoy_parse_x11()", "Bad wind speed");
          return 1;
      }
#endif
      if ( iw_is_knots ( b->s0.iw ) )
        {
          s->val *= 1.94384449; // convert from m/s to knots
        }
      if ( s->val < 100.0 )
        {
          snprintf ( b->s1.ff, sizeof(b->s1.ff), "%02d", ( int ) ( s->val + 0.5 ) );
        }
      else
        {
          snprintf ( b->s1.ff, sizeof(b->s1.ff), "99" );
          snprintf ( b->s1.fff, sizeof(b->s1.fff), "%03d", ( int ) ( s->val + 0.5 ) );
        }
      b->mask |= BUOY_SEC1;
      if (strcmp ( b->s1.dd, "00" ) == 0 && strcmp ( b->s1.ff, "00" ) != 0 )
        {
          strcpy ( b->s1.dd, "99" );
        }
      break;

    case 84: // 0 11 084  (wind in knots)
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->val < 0.0 || s->val > (BUFR2TAC_MAX_WIND_SPEED * 1.94384449) ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "buoy_parse_x11()", "Bad wind speed in knots");
          return 1;
      }
#endif
      if ( iw_is_knots ( b->s0.iw ) == 0 )
        {
          s->val /= 1.94384449;
        }
      if ( s->val < 100.0 )
        {
          snprintf ( b->s1.ff, sizeof(b->s1.ff), "%02d", ( int ) ( s->val + 0.5 ) );
        }
      else
        {
          snprintf ( b->s1.ff, sizeof(b->s1.ff), "99" );
          snprintf ( b->s1.fff, sizeof(b->s1.fff), "%03d", ( int ) ( s->val + 0.5 ) );
        }
      b->mask |= BUOY_SEC1;
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "buoy_parse_x11()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int climat_parse_x11 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 11 (wind)
  \param [in,out] c Pointer to struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x11 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
{

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 46: // 0 11 046 . Maximum wind speed
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->val < 0.0 || s->val > BUFR2TAC_MAX_WIND_SPEED ) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "climat_parse_x11()", "Bad wind speed");
          return 1;
      }
#endif
      if ( iw_is_knots ( c->s4.iw ) )
        {
          snprintf ( c->s4.fxfxfx, sizeof(c->s4.fxfxfx), "%03d", ( int ) ( s->val * 10.0 * 1.94384449 + 0.5 ) );
        }
      else
        {
          snprintf ( c->s4.fxfxfx, sizeof(c->s4.fxfxfx), "%03d", ( int ) ( s->val * 10.0 + 0.5 ) );
        }
      // Before, it used isq_val, which other qualifiers also set, and added 50 when 0 08 053 was missing
      climat_day_of_occurrence ( c->s4.yfx, sizeof(c->s4.yfx), s );
      c->mask |= CLIMAT_SEC4;
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "climat_parse_x11()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int temp_parse_x11 ( const struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 11 (wind)
  \param [in] t Pointer to struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x11 ( const struct temp_chunks *t, struct bufr2tac_subset_state *s )
{

  if ( t == NULL )
    {
      return 1;
    }

  switch ( s->a->desc.y )
    {
    case 1: // 0 11 001. Wind direction
      if ( s->rep > 0 && s->r->n > 0 )
        {
          if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
            {
              s->r->raw[s->r->n - 1].dd = MISSING_REAL;
            }
          else
            {
#ifdef BUFR2TAC_CHECK_LIMITS
              if ( s->val < 0.0 || s->val > 360.0 ) {
                  if (BUFR2TAC_DEBUG_LEVEL > 0)
                      bufr2tac_set_error(s, 2, "temp_parse_x11()", "Bad wind direction");
                  return 1;
              }
#endif
              s->r->raw[s->r->n - 1].dd = s->val;
            }
        }
      break;

    case 2: // 0 11 002. Wind speed
      if ( s->rep > 0 && s->r->n > 0 )
        {
          if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
            {
              s->r->raw[s->r->n - 1].ff = MISSING_REAL;
            }
          else
            {
#ifdef BUFR2TAC_CHECK_LIMITS
              if ( s->val < 0.0 || s->val > BUFR2TAC_MAX_WIND_SPEED ) {
                  if (BUFR2TAC_DEBUG_LEVEL > 0)
                      bufr2tac_set_error(s, 2, "temp_parse_x11()", "Bad wind speed");
                  return 1;
              }
#endif
              s->r->raw[s->r->n - 1].ff = s->val;
            }
        }
      break;

    case 61: // 0 11 061. Absolute wind shear in 1 km layer below
      if ( s->w->n > 0 )
        {
          if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
            {
              s->w->raw[s->w->n - 1].ws_blw = MISSING_REAL;
            }
          else
            {
              s->w->raw[s->w->n - 1].ws_blw = s->val;
            }
        }
      break;

    case 62: // 0 11 062. Absolute wind shear in 1 km layer above
      if ( s->w->n > 0 )
        {
          if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
            {
              s->w->raw[s->w->n - 1].ws_abv = MISSING_REAL;
            }
          else
            {
              s->w->raw[s->w->n - 1].ws_abv = s->val;
            }
        }
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "temp_parse_x11()", "Descriptor not parsed" );
      break;
    }
  return 0;
}
