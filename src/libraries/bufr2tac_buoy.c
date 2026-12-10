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
 \file bufr2tac_buoy.c
 \brief file with the code to parse buoy FM-18 sequences
 */
#include "bufr2tac_internal.h"

/*!
  \fn int buoy_YYYYMMDDHHmm_to_JMMYYGGgg(struct buoy_chunks *b)
  \brief Sets YYGG from YYYYMMDDHHmm extended group
  \param [in,out] b Pointer to the target struct \ref buoy_chunks
  \return 0 on success, 1 on error
*/
int buoy_YYYYMMDDHHmm_to_JMMYYGGgg ( struct buoy_chunks *b )
{
  char aux[20];
  time_t t;
  struct tm tim;

  aux[0] = '\0';
  if ( strlen ( b->e.YYYY ) &&
       strlen ( b->e.MM ) &&
       strlen ( b->e.DD ) &&
       strlen ( b->e.HH ) &&
       strlen ( b->e.mm ) )
    {
      snprintf ( aux, sizeof (aux), "%s%s%s%s%s", b->e.YYYY, b->e.MM, b->e.DD, b->e.HH, b->e.mm );
    }

  if ( strlen ( aux ) != 12 )
    {
      return 1;
    }

  memset ( &tim, 0, sizeof ( struct tm ) );
  strptime ( aux, "%Y%m%d%H%M", &tim );

  t = timegm ( &tim ); // the BUFR date is UTC: mktime() would shift it by the local offset
  gmtime_r ( &t, &tim );
  snprintf ( b->s0.YY, sizeof(b->s0.YY), "%02d", tim.tm_mday );
  snprintf ( b->s0.GG, sizeof(b->s0.GG), "%02d", tim.tm_hour );
  snprintf ( b->s0.MM, sizeof(b->s0.MM), "%02d", (tim.tm_mon + 1) % 100 );
  snprintf ( b->s0.J, sizeof(b->s0.J), "%d", tim.tm_year % 10 );
  snprintf ( b->s0.gg, sizeof(b->s0.gg), "%02d", tim.tm_min );

  return 0;
}

/*!
  \fn int parse_subset_as_buoy(struct metreport *m, struct bufr_subset_sequence_data *sq, char *err)
  \brief parses a subset sequence as an Buoy SYNOP FM-18 report
  \param [in,out] m Pointer to a struct \ref metreport where set some results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state
  \param [in] sq Pointer to a struct \ref bufr_subset_sequence_data with the parsed sequence on input
  \param [out] err String with detected errors, if any
  \return 0 if all is OK, 1 otherwise (also fills the \a err string)
*/
int parse_subset_as_buoy ( struct metreport *m, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq, char *err )
{
  size_t is;
  char aux[32];
  struct buoy_chunks *b;

  //
  b = &m->buoy;

  // clean data
  bufr2tac_clean_buoy_chunks ( b );

  // reject if still not coded type
  if ( strcmp ( s->type_report,"ZZYY" ) )
    {
      snprintf ( err, ERR_SIZE, "bufr2tac: '%s' report still not decoded in this software", s->type_report );
      return 1;
    }

  strcpy ( b->s0.MiMi, "ZZ" );
  strcpy ( b->s0.MjMj, "YY" );

  strcpy ( m->type, "ZZYY" );

  b->mask = BUOY_SEC0;

  // no time significance (0 08 021) yet
  s->isq_val = -1;

  /**** First pass, sequential analysis *****/
  for ( is = 0; is < sq->nd; is++ )
    {
      // check if is a significance qualifier
      if ( sq->sequence[is].desc.x == 8 )
        {
          s->i = is;
          s->a = &sq->sequence[is];
          buoy_parse_x08 ( b, s );
        }

      if ( sq->sequence[is].mask & DESCRIPTOR_VALUE_MISSING ||
           s->isq   // case of an significance qualifier
         )
        {
          // a missing depth still opens a new level, so that its data are not set to the former depth
          if ( s->isq == 0 && sq->sequence[is].desc.x == 7 &&
               ( sq->sequence[is].desc.y == 62 || sq->sequence[is].desc.y == 63 ) )
            {
              s->i = is;
              s->a = &sq->sequence[is];
              buoy_parse_x07 ( b, s );
            }
          continue;
        }

      s->i = is;
      s->ival = bufr2tac_value_to_int ( sq->sequence[is].val );
      s->val = sq->sequence[is].val;
      s->a = &sq->sequence[is];
      if ( is > 0 )
        {
          s->a1 = &sq->sequence[is - 1];
        }

      switch ( sq->sequence[is].desc.x )
        {

        case 1: //localization descriptors
          buoy_parse_x01 ( b, s );
          break;

        case 2: //Date time descriptors
          buoy_parse_x02 ( b, s );
          break;

        case 4: //Date time descriptors
          buoy_parse_x04 ( b, s );
          break;

        case 5: //Position
          buoy_parse_x05 ( b, s );
          break;

        case 6: // Horizontal Position -2
          buoy_parse_x06 ( b, s );
          break;

        case 7: // Vertical Position
          buoy_parse_x07 ( b, s );
          break;

        case 10: // Air Pressure descriptors
          buoy_parse_x10 ( b, s );
          break;

        case 11: // wind  data
          buoy_parse_x11 ( b, s );
          break;

        case 12: //Temperature descriptors
          buoy_parse_x12 ( b, s );
          break;

        case 13: // Humidity and precipitation data
          buoy_parse_x13 ( b, s );
          break;

        case 14: // Radiation
          buoy_parse_x14 ( b, s );
          break;

        case 20: // Cloud data
          buoy_parse_x20 ( b, s );
          break;

        case 22: // Oceanographic data
          buoy_parse_x22 ( b, s );
          break;

        case 31: // Replicators
          buoy_parse_x31 ( b, s );
          break;


        case 33: // Quality data
          buoy_parse_x33 ( b, s );
          break;


        default:
          break;
        }

    }

    if (BUFR2TAC_STRICT_MODE) {
        // Check for errors of severity 2 (errors)
        if (bufr2tac_error_severity_count(&s->e, 2) > 0) {
            if (BUFR2TAC_DEBUG_LEVEL > 0) {
                snprintf(err, ERR_SIZE, "bufr2tac: %s(): strict mode enabled and errors present", __func__);
            }
            return 1;
        }
    }

    if ( ( ( s->mask & SUBSET_MASK_HAVE_LATITUDE ) == 0 ) ||
       ( ( s->mask & SUBSET_MASK_HAVE_LONGITUDE ) == 0 ) ||
       ( ( s->mask & SUBSET_MASK_HAVE_YEAR ) == 0 ) ||
       ( ( s->mask & SUBSET_MASK_HAVE_MONTH ) == 0 ) ||
       ( ( s->mask & SUBSET_MASK_HAVE_DAY ) == 0 ) ||
       ( ( s->mask & SUBSET_MASK_HAVE_HOUR ) == 0 ) )
    {
      snprintf ( err, ERR_SIZE, "bufr2tac: parse_subset_as_buoy(): lack of mandatory descriptor in sequence" );
      return 1;
    }

  // The identifier A1bwnbnbnb (0 01 003/020/005, 0 01 015 or 0 01 087) is mandatory: the WIGOS id alone
  // cannot be put in the TAC
  if ( ( s->mask & SUBSET_MASK_HAVE_WMO_ID ) == 0 || b->s0.nbnbnb[0] == '\0' )
    {
      snprintf ( err, ERR_SIZE, "bufr2tac: parse_subset_as_buoy(): lack of mandatory buoy identifier" );
      return 1;
    }

  // copy WIGOS ID, if any 
  memcpy(&m->g.wid, &m->buoy.wid, sizeof (struct wigos_id) );
  
  /****** Second pass. Global results and consistence analysis ************/

  // adjust iw. Unlike SYNOP, bufr2tac_clean_buoy_chunks() leaves iw and ff empty, not '/', so an empty iw
  // is the one not known. Without 0 02 002 the speed has been coded in m/s (see iw_is_knots()), so iw = 1
  if ( ( b->s0.iw[0] == '\0' || b->s0.iw[0] == '/' ) && b->s1.ff[0] && b->s1.ff[0] != '/' )
    {
      strcpy ( b->s0.iw, "1" );
    }

  // fill date fields YYYYMMDDHHmm
  buoy_YYYYMMDDHHmm_to_JMMYYGGgg ( b );
  b->mask |= BUOY_EXT;

  // Fill some metreport fields. A position out of range is a fatal error for a buoy
  if ( ( ( s->mask & SUBSET_MASK_HAVE_LATITUDE ) && fabs ( s->lat ) > 90.0 ) ||
       ( ( s->mask & SUBSET_MASK_HAVE_LONGITUDE ) && fabs ( s->lon ) > 180.0 ) )
    {
      return 1;
    }
  met_geo_set_position ( &m->g, s );
  if ( s->mask & SUBSET_MASK_HAVE_ALTITUDE )
    {
      m->g.alt = s->alt;
    }
  if ( s->mask & SUBSET_MASK_HAVE_NAME )
    {
      memcpy ( m->g.name, s->name, sizeof(m->g.name) );
    }
  snprintf ( aux, sizeof(aux), "%s%s%s%s%s", b->e.YYYY, b->e.MM, b->e.DD, b->e.HH, b->e.mm );
  YYYYMMDDHHmm_to_met_datetime ( &m->t, aux );

  // Fill some metreport fields
  if ( b->s0.A1[0] && b->s0.bw[0] && b->s0.nbnbnb[0] )
    {
      snprintf ( m->g.index, sizeof(m->g.index), "%s%s%s", b->s0.A1, b->s0.bw, b->s0.nbnbnb );
    }

  // check if set both LaLaLa and LoLoLoLo to set Qc
  if ( ( b->s0.Qc[0] == 0 ) && b->s0.LaLaLaLaLa[0] && b->s0.LoLoLoLoLoLo[0] )
    {
      if ( s->mask & SUBSET_MASK_LATITUDE_SOUTH )
        {
          if ( s->mask & SUBSET_MASK_LONGITUDE_WEST )
            {
              strcpy ( b->s0.Qc, "5" );
            }
          else
            {
              strcpy ( b->s0.Qc, "3" );
            }
        }
      else
        {
          if ( s->mask & SUBSET_MASK_LONGITUDE_WEST )
            {
              strcpy ( b->s0.Qc, "7" );
            }
          else
            {
              strcpy ( b->s0.Qc, "1" );
            }
        }
    }

  // check Qx
  if ( b->s2.Qd[0] ==  0 )
    {
      b->s2.Qd[0] = '0';
    }
  if ( b->s3.k2[0] == 0 )
    {
      b->s3.k2[0] = '0';
    }
  if ( b->s1.Qx[0] == 0 && b->s1.Qd[0] )
    {
      b->s1.Qx[0] = '9';
    }
  if ( b->s2.Qx[0] == 0 && b->s2.Qd[0] )
    {
      b->s2.Qx[0] = '9';
    }

  if ( b->s3.Qd1[0] ==  0 )
    {
      b->s3.Qd1[0] = '0';
    }
  if ( b->s3.Qd2[0] ==  0 )
    {
      b->s3.Qd2[0] = '0';
    }

  if ( b->s3.k3[0] == 0 )
    {
      b->s3.k3[0] = '/';
    }
  if ( b->s3.k6[0] == 0 )
    {
      b->s3.k6[0] = '/';
    }

  return 0;
}
