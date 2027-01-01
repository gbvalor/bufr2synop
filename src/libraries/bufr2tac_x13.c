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
 \file bufr2tac_x13.c
 \brief decodes the descriptors with X = 13 . Precipitation and hidrology
 */
#include "bufr2tac_internal.h"

/*!
  \fn int precipitation_is_valid ( double r )
  \brief Checks if a precipitation in Kg/m2 is valid
  \param [in] r Precipitation in Kg/m2
  \return 1 if valid, 0 otherwise

  A precipitation is valid if it is 0 or more, or a trace (-0.1, BUFR Table B, class 13, Note 1).
*/
int precipitation_is_valid ( double r )
{
  return ( r >= 0.0 || ( r > -0.11 && r < -0.09 ) ) ? 1 : 0;
}

/*!
  \fn int region_ii_24h_RRR ( struct synop_chunks *syn, double r )
  \brief Puts a 24-hour precipitation in the group 6RRRtR of section 1 of a Region II report
  \param [in,out] syn Pointer to the synop chunks
  \param [in] r Precipitation in Kg/m2
  \return 1 if the group of section 1 has been set, 0 otherwise

  In Region II the group 6RRRtR of section 1 reports the precipitation of the preceding 6, 12, 18 or 24
  hours, at main and intermediate times (WMO-No. 306, Vol. II, Regulations 2/12.4.1 and 2/12.4.2). An
  amount of 6, 12 or 18 hours already in section 1 is kept. An amount of another period is moved to the
  group 6RRRtR of section 3 if this is empty, otherwise it is kept in section 1.
*/
int region_ii_24h_RRR ( struct synop_chunks *syn, double r )
{
  if ( syn->s1.RRR[0] && strchr ( "123", syn->s1.tr[0] ) != NULL )
    {
      return 0;
    }
  if ( syn->s1.RRR[0] && syn->s1.tr[0] != '4' )
    {
      if ( syn->s3.RRR[0] )
        {
          return 0;
        }
      syn->s3.tr[0] = syn->s1.tr[0];
      memcpy ( syn->s3.RRR, syn->s1.RRR, sizeof ( syn->s3.RRR ) );
      syn->mask |= SYNOP_SEC3;
    }
  syn->s1.tr[0] = '4'; // 24 hour
  prec_to_RRR ( syn->s1.RRR, sizeof ( syn->s1.RRR ), r );
  syn->mask |= SYNOP_SEC1;
  return 1;
}

/*!
  \fn char * prec_to_RRR ( char *target, size_t lmax, double r )
  \brief Converts a precipitation in Kg/m2 into a RRR string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] r Precipitation in Kg/m2
  \return Pointer to target string
*/
char * prec_to_RRR ( char *target, size_t lmax, double r )
{
  if ( r == 0.0 )
    {
      strcpy ( target,"000" );
    }
  else if ( r > -0.11 && r < -0.09 ) // this is an approach to -0.1
    {
      strcpy ( target,"990" );
    }
  else if ( r < 0.95 )
    {
      snprintf ( target, lmax, "99%d", ( int ) ( r * 10.0 + 0.5 ) );
    }
  else if ( r >= 989.0 )
    {
      strcpy ( target,"989" );
    }
  else
    {
      snprintf ( target, lmax, "%03d", ( int ) ( r + 0.5 ) );
    }
  return target;

}

/*!
  \fn char * prec_to_RRRR ( char *target, size_t lmax, double r )
  \brief Converts a precipitation in Kg/m2 into a RRRR string (code table 3596)
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] r Precipitation in Kg/m2
  \return Pointer to target string

  0000 no precipitation, 0001-8898 in whole mm, 8899 for 8899 mm or more and 9999 for more than zero and
  less than 1 mm.
*/
char * prec_to_RRRR ( char *target, size_t lmax, double r )
{
  // 9999 is more than zero and less than 1 mm (code table 3596), also a trace (0 13 060 = -0.1).
  // As 0 13 060 has a resolution of 0.1 mm, less than 0.95 is less than 1 mm
  if ( r < 0.0 || ( r > 0.0 && r < 0.95 ) )
    {
      strcpy ( target,"9999" );
    }
  else if ( r <= 8899.0 )
    {
      snprintf ( target, lmax, "%04d", ( int ) ( r + 0.5 ) );
    }
  else
    {
      strcpy ( target,"8899" );
    }
  return target;
}

/*!
  \fn char * prec_to_RRRR24 ( char *target, size_t lmax, double r )
  \brief Converts a precipitation in Kg/m2 into a RRRR24 string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] r Precipitation in Kg/m2
  \return Pointer to target string
*/
char * prec_to_RRRR24 ( char *target, size_t lmax, double r )
{
  if ( r < 0.0 || ( r > 0.0 && r < 0.1 ) )
    {
      strcpy ( target,"9999" );
    }
  else if ( r <= 999.8 )
    {
      snprintf ( target, lmax, "%04d", ( int ) ( r * 10.0 + 0.5 ) );
    }
  else
    {
      strcpy ( target,"9998" );
    }
  return target;
}

/*!
  \fn char * prec_to_RxRxRxRx ( char *target, size_t lmax, double r )
  \brief Converts a precipitation in Kg/m2 into a RxRxRxRx string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] r Precipitation in Kg/m2
  \return Pointer to target string
*/
char * prec_to_RxRxRxRx ( char *target, size_t lmax, double r )
{
  snprintf ( target, lmax, "%04d", ( int ) ( r * 10.0 + 0.5 ) );
  return target;
}



/*!
  \fn char * total_snow_depth_to_sss ( char *target, size_t lmax, double r )
  \brief Converts total snow depth in m to sss (code table 3889)
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] r Total snow depth in meters
  \return Pointer to target string
*/
char * total_snow_depth_to_sss ( char *target, size_t lmax, double r )
{
  int i;
  if ( r >= 0.0 )
    i = ( int ) ( r * 100.0 + 0.5 ); // convert to cm
  else
    i = ( int ) ( r * 100.0 - 0.5 ); // convert to cm

  if ( i > 0 && i <= 996 )
    {
      snprintf ( target, lmax, "%03d", i );
    }
  else if ( i == -1 )
    {
      snprintf ( target, lmax, "997" );
    }
  else if ( i == -2 )
    {
      snprintf ( target, lmax, "998" );
    }
  else
    {
      snprintf ( target, lmax, "999" );
    }
  return target;
}

/*!
  \fn char * recent_snow_to_ss( char *target, size_t lmax, double r )
  \brief Converts recent snow in m to ss (code table 3870)
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] r Recent snow depth in meters
  \return Pointer to target string

  91-96 for 1 to 6 mm, 01-55 in steps of 10 mm up to 550 mm, 56-90 in steps of 100 mm from 600 to 4000 mm,
  97 less than 1 mm and 98 more than 4000 mm. A depth between two values of the table is coded with the
  nearest one.
*/
char * recent_snow_to_ss ( char *target, size_t lmax, double r )
{
  int i;

  // 0 13 118 = -0.001 m is a little snow (less than 0.5 mm) and -0.002 m snow cover not continuous (Note 10
  // of class 13 in BUFR Table B). The sign is checked before rounding
  if ( r < 0.0 )
    {
      snprintf ( target, lmax, "97" );
      return target;
    }
  i = ( int ) ( r * 1000.0 + 0.5 ); // convert to mm

  if ( i == 0 )
    {
      snprintf ( target, lmax, "00" );
    }
  else if ( i < 7 )
    {
      snprintf ( target, lmax, "%02d", i + 90 );
    }
  else if ( i < 575 )
    {
      // 01-55 in steps of 10 mm up to 550 mm, rounded to the nearest one
      i = ( i + 5 ) / 10;
      snprintf ( target, lmax, "%02d", i > 55 ? 55 : i );
    }
  else if ( i <= 4000 )
    {
      // 56-90 in steps of 100 mm from 600 to 4000 mm, rounded to the nearest one
      snprintf ( target, lmax, "%02d", 50 + ( i + 50 ) / 100 );
    }
  else 
    {
      snprintf ( target, lmax, "98" );
    }
  return target;
}

/*!
  \fn int syn_parse_x13 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 13 (precipitation and hydrology)
  \param [in,out] syn Pointer to struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x13 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
{
  int tpd, hr;
  char aux[8];

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 33: // 0 13 033 . Evaporation/evapotranspiration
      // EEE of group 5EEEiE, in tenths of mm over the preceding 24 hours, only at 00, 06 or 12 UTC
      // (B/C1.11.1, Regulation 12.4.7.2.2)
      hr = hour_rounded ( syn );
      if ( s->itval == -86400 && s->val >= 0.0 && s->val < 99.95 && ( hr == 0 || hr == 6 || hr == 12 ) )
        {
          snprintf ( syn->s3.EEE, sizeof(syn->s3.EEE), "%03d", ( int ) ( s->val * 10.0 + 0.5 ) );
          syn->mask |= SYNOP_SEC3;
        }
      break;

    case 3: // 0 13 003 . Relative humidity %
      if ( s->ival < 0 || s->ival > 100 )
        {
          return 0;
        }
      snprintf ( syn->s1.UUU, sizeof(syn->s1.UUU), "%03d", s->ival );
      syn->mask |= SYNOP_SEC1;
      break;

    case 11: // 0 13 011 . Total precipitation
      if ( precipitation_is_valid ( s->val ) == 0 )
        {
          return 0;
        }
      tpd = time_period_duration ( s );
      hr = hour_rounded ( syn );
      if ( tpd ==  3600 )
        {
          if ( syn->s3.RRR[0] == 0 )
            {
              if ( strcmp ( "1", syn->s0.A1 ) == 0 || // REG I
                   strcmp ( "2", syn->s0.A1 ) == 0 || // REG II
                   strcmp ( "3", syn->s0.A1 ) == 0 || // REG III
                   strcmp ( "4", syn->s0.A1 ) == 0 || // REG IV
                   strcmp ( "5", syn->s0.A1 ) == 0 || // REG V
                   strcmp ( "6", syn->s0.A1 ) == 0 )   // REG VI
                {
                  syn->s3.tr[0] = '5'; // 1 hour
                  prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
                  syn->mask |= SYNOP_SEC3;
                }
            }
          else if ( syn->s5.RRR[0] == 0 )
            {
              syn->s5.tr[0] = '5'; // 1 hour
              prec_to_RRR ( syn->s5.RRR, sizeof(syn->s5.RRR), s->val );
              syn->mask |= SYNOP_SEC5;
            }
        }
      else if ( tpd == 7200 )
        {
          // In Region II the 2-hour amount goes to section 3 when section 1 has already the 24-hour one
          // (WMO-No. 306, Vol. II, 2/12.4.1)
          if ( strcmp ( "2", syn->s0.A1 ) == 0 && syn->s1.tr[0] == '4' && syn->s3.RRR[0] == 0 )
            {
              syn->s3.tr[0] = '6'; // 2 hour
              prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( syn->s1.RRR[0] == 0 )
            {
              if ( strcmp ( "6", syn->s0.A1 ) )
                {
                  //Not for REG VI
                  syn->s1.tr[0] = '6'; // 2 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
        }
      else if ( tpd == 10800 )
        {
          if ( ( hr % 3 ) == 0 )
            {
              if ( syn->s3.tr[0] == '5' )
                {
                  syn->s5.tr[0] = '5';
                  memcpy ( syn->s5.RRR, syn->s3.RRR, sizeof(syn->s5.RRR) );
                  syn->mask |= SYNOP_SEC5;
                }
              syn->s3.tr[0] = '7'; // 3 hour
              prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
              syn->mask |= SYNOP_SEC3;
            }
        }
      else if ( tpd == ( 6 * 3600 ) )
        {
          if ( strcmp ( "1", syn->s0.A1 ) == 0 ) // REG I
            {
              if ( ( hr % 12 ) == 0 )
                {
                  syn->s1.tr[0] = '1'; // 6 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "2", syn->s0.A1 ) == 0 ) // REG II
            {
              if ( ( hr % 3 )  == 0 )
                {
                  syn->s1.tr[0] = '1'; // 6 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "3", syn->s0.A1 ) == 0 ) // REG III
            {
              if ( hr == 0 ||
                   hr == 6 ||
                   hr == 18 )
                {
                  syn->s1.tr[0] = '1'; // 6 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "4", syn->s0.A1 ) == 0 ) // REG IV
            {
              if ( ( hr % 6 ) == 0 )
                {
                  syn->s1.tr[0] = '1'; // 6 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "5", syn->s0.A1 ) == 0 ) // REG V
            {
              if ( hr == 6  ||
                   hr == 12 ||
                   hr == 18 )
                {
                  syn->s1.tr[0] = '1'; // 6 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "6", syn->s0.A1 ) == 0 ) // REG VI
            {
              if ( hr == 0 ||
                   hr == 18 )
                {
                  syn->s1.tr[0] = '1'; // 6 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "7", syn->s0.A1 ) == 0 ) // REG VII
            {
              if ( hr == 6 )
                {
                  syn->s1.tr[0] = '1'; // 6 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }

          // last chance
          if ( syn->s1.RRR[0] == 0 )
            {
              if ( ( hr % 6 ) == 0 )
                {
                  syn->s1.tr[0] = '1'; // 6 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
        }
      else if ( tpd == ( 9 * 3600 ) )
        {
          if ( syn->s3.RRR[0] == 0 )
            {
              syn->s3.tr[0] = '8'; // 9 hour
              prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( syn->s5.RRR[0] == 0 )
            {
              syn->s5.tr[0] = '8'; // 9 hour
              prec_to_RRR ( syn->s5.RRR, sizeof(syn->s5.RRR), s->val );
              syn->mask |= SYNOP_SEC5;
            }
        }
      else if ( tpd == ( 12 * 3600 ) )
        {
          if ( strcmp ( "1", syn->s0.A1 ) == 0 ) // REG I
            {
              if ( hr == 18 )
                {
                  syn->s1.tr[0] = '2'; // 12 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "2", syn->s0.A1 ) == 0 ) // REG II
            {
              if ( ( hr % 3 ) == 0 )
                {
                  syn->s1.tr[0] = '2'; // 12 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "6", syn->s0.A1 ) == 0 ) // REG VI
            {
              if ( ( hr % 12 ) == 6 )
                {
                  syn->s1.tr[0] = '2'; // 12 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val ) ;
                  syn->mask |= SYNOP_SEC1;
                }
              else if ( strcmp( syn->s0.II, "08") == 0  && syn->s0.iii[0] == '5' ) // Portugal exception
                {
                  syn->s1.tr[0] = '2'; // 12 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
          else if ( strcmp ( "7", syn->s0.A1 ) == 0 ) // REG VII
            {
              if ( hr == 12 )
                {
                  syn->s1.tr[0] = '2'; // 12 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }

          // last chance
          if ( syn->s1.RRR[0] == 0 )
            {
              if ( ( hr % 6 ) == 0 )
                {
                  syn->s1.tr[0] = '2'; // 12 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
              else if ( ( hr % 3 ) == 0 )
                {
                  if ( syn->s3.RRR[0] == 0 )
                    {
                      syn->s3.tr[0] = '2'; // 12 hour
                      prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
                      syn->mask |= SYNOP_SEC3;
                    }
                  else if ( syn->s3.tr[0] == '1' ||
                            syn->s3.tr[0] == '5' )
                    {
                      syn->s5.tr[0] =  syn->s3.tr[0];
                      memcpy ( syn->s5.RRR, syn->s3.RRR, sizeof(syn->s5.RRR) );
                      syn->mask |= SYNOP_SEC5;
                      syn->s3.tr[0] = '2'; // 12 hour
                      prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
                      syn->mask |= SYNOP_SEC3;
                    }
                }
            }
        }
      else if ( tpd == ( 15 * 3600 ) )
        {
          if ( syn->s3.RRR[0] == 0 )
            {
              syn->s3.tr[0] = '9'; // 15 hour
              prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( syn->s5.RRR[0] == 0 )
            {
              syn->s5.tr[0] = '9'; // 15 hour
              prec_to_RRR ( syn->s5.RRR, sizeof(syn->s5.RRR), s->val );
              syn->mask |= SYNOP_SEC5;
            }
        }
      else if ( tpd == ( 18 * 3600 ) )
        {
          if ( strcmp ( "7", syn->s0.A1 ) == 0 )
            {
              if ( hr == 18 )
                {
                  syn->s1.tr[0] = '3'; // 12 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
        }
      else if ( tpd == ( 24 * 3600 ) )
        {
          if ( strcmp ( "1", syn->s0.A1 ) == 0 )
            {
              if ( hr == 6 )
                {
                  syn->s1.tr[0] = '4'; // 24 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
              prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( strcmp ( "2", syn->s0.A1 ) == 0 )
            {
              // In Region II the 24-hour amount may also go in 6RRRtR of section 1 at any time
              region_ii_24h_RRR ( syn, s->val );
              prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( strcmp ( "3", syn->s0.A1 ) == 0 )
            {
              if ( hr == 12 )
                {
                  syn->s1.tr[0] = '4'; // 24 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
              prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( strcmp ( "4", syn->s0.A1 ) == 0 )
            {
              prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( strcmp ( "5", syn->s0.A1 ) == 0 )
            {
              if ( hr == 0 )
                {
                  syn->s1.tr[0] = '4'; // 24 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
              prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( strcmp ( "6", syn->s0.A1 ) == 0 )
            {
              if ( strcmp ( "07", syn->s0.II ) == 0 ) // France
                {
                  if ( strcmp ( "06", syn->e.HH ) == 0 )
                    {
                      prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
                      syn->mask |= SYNOP_SEC3;
                    }
                }
              else
                {
                  prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
                  syn->mask |= SYNOP_SEC3;
                }
            }
          else if ( strcmp ( "7", syn->s0.A1 ) == 0 )
            {
              if ( hr == 0 )
                {
                  syn->s1.tr[0] = '4'; // 24 hour
                  prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
                  syn->mask |= SYNOP_SEC1;
                }
            }
        }
      break;

    case 13: // 0 13 013 . Total snow depth
      if ( syn->s3.sss[0] == 0 )
        {
          total_snow_depth_to_sss ( syn->s3.sss, sizeof(syn->s3.sss), s->val );
          syn->mask |= SYNOP_SEC3;
        }
      break;

    case 19: // 0 13 019 . Total precipitaction past 1 hour
      // A trace (-0.1) is valid, any other negative value is not
      if ( precipitation_is_valid ( s->val ) == 0 )
        {
          return 0;
        }
      //hr = hour_rounded ( syn );
      if ( syn->s3.RRR[0] == 0 )
        {
          if ( strcmp ( "1", syn->s0.A1 ) == 0 ||
               strcmp ( "2", syn->s0.A1 ) == 0 ||
               strcmp ( "3", syn->s0.A1 ) == 0 ||
               strcmp ( "4", syn->s0.A1 ) == 0 ||
               strcmp ( "5", syn->s0.A1 ) == 0 ||
               strcmp ( "6", syn->s0.A1 ) == 0 )
            {
              /*if ( hr % 3)
                {*/
              syn->s3.tr[0] = '5'; // 1 hour
              prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
              syn->mask |= SYNOP_SEC3;
              /*}*/
            }
        }
      else if ( syn->s5.RRR[0] == 0 )
        {
          syn->s5.tr[0] = '5'; // 1 hour
          prec_to_RRR ( syn->s5.RRR, sizeof(syn->s5.RRR), s->val );
          syn->mask |= SYNOP_SEC5;
        }
      break;

    case 20: // 0 13 020 . Total precipitation past 3 hours
      // A trace (-0.1) is valid, any other negative value is not
      if ( precipitation_is_valid ( s->val ) == 0 )
        {
          return 0;
        }
      hr = hour_rounded ( syn );
      if ( ( hr % 3 ) == 0 )
        {
          if ( syn->s3.tr[0] == '5' )
            {
              syn->s5.tr[0] = '5';
              memcpy ( syn->s5.RRR, syn->s3.RRR, sizeof(syn->s5.RRR) );
              syn->mask |= SYNOP_SEC5;
            }
          syn->s3.tr[0] = '7'; // 3 hour
          prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
          syn->mask |= SYNOP_SEC3;
        }
      break;

    case 21: // 0 13 021 . Total precipitation past 6 hours
      // A trace (-0.1) is valid, any other negative value is not
      if ( precipitation_is_valid ( s->val ) == 0 )
        {
          return 0;
        }
      hr = hour_rounded ( syn );
      if ( strcmp ( "1", syn->s0.A1 ) == 0 )
        {
          if ( ( hr % 12 ) == 0 )
            {
              syn->s1.tr[0] = '1'; // 6 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "2", syn->s0.A1 ) == 0 )
        {
          if ( ( hr % 3 ) == 0 )
            {
              syn->s1.tr[0] = '1'; // 6 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "3", syn->s0.A1 ) == 0 )
        {
          if ( hr == 0 ||
               hr == 6 ||
               hr == 18 )
            {
              syn->s1.tr[0] = '1'; // 6 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "4", syn->s0.A1 ) == 0 )
        {
          if ( ( hr % 6 ) == 0 )
            {
              syn->s1.tr[0] = '1'; // 6 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "5", syn->s0.A1 ) == 0 )
        {
          if ( hr == 6 ||
               hr == 12 ||
               hr == 18 )
            {
              syn->s1.tr[0] = '1'; // 6 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "6", syn->s0.A1 ) == 0 )
        {
          if ( hr == 0 ||
               hr == 18 )
            {
              syn->s1.tr[0] = '1'; // 6 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "7", syn->s0.A1 ) == 0 )
        {
          if ( hr == 6 )
            {
              syn->s1.tr[0] = '1'; // 6 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }

      if ( syn->s1.RRR[0] == 0 )
        {
          if ( ( hr % 6 ) == 0 )
            {
              syn->s1.tr[0] = '1'; // 6 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      break;

    case 22: // 0 13 022 . Total precipitation past 12 hours
      // A trace (-0.1) is valid, any other negative value is not
      if ( precipitation_is_valid ( s->val ) == 0 )
        {
          return 0;
        }
      hr = hour_rounded ( syn );
      if ( strcmp ( "1", syn->s0.A1 ) == 0 )
        {
          if ( hr == 18 )
            {
              syn->s1.tr[0] = '2'; // 12 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "2", syn->s0.A1 ) == 0 )
        {
          if ( ( hr % 3 ) == 0 )
            {
              syn->s1.tr[0] = '2'; // 12 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "6", syn->s0.A1 ) == 0 )
        {
          if ( ( hr % 12 ) == 6 )
            {
              syn->s1.tr[0] = '2'; // 12 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      else if ( strcmp ( "7", syn->s0.A1 ) == 0 )
        {
          if ( hr == 12 )
            {
              syn->s1.tr[0] = '2'; // 12 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }

      // Last chance
      if ( syn->s1.RRR[0] == 0 )
        {
          if ( ( hr % 6 ) == 0 )
            {
              syn->s1.tr[0] = '2'; // 12 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
          else if ( ( hr % 3 ) == 0 )
            {
              if ( syn->s3.RRR[0] == 0 )
                {
                  syn->s3.tr[0] = '2'; // 12 hour
                  prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
                  syn->mask |= SYNOP_SEC3;
                }
              else if ( syn->s3.tr[0] == '1' ||
                        syn->s3.tr[0] == '5' )
                {
                  syn->s5.tr[0] =  syn->s3.tr[0];
                  memcpy ( syn->s5.RRR, syn->s3.RRR, sizeof(syn->s5.RRR) );
                  syn->mask |= SYNOP_SEC5;
                  syn->s3.tr[0] = '2'; // 12 hour
                  prec_to_RRR ( syn->s3.RRR, sizeof(syn->s3.RRR), s->val );
                  syn->mask |= SYNOP_SEC3;
                }
            }
        }

      break;

    case 23: // 0 13 023 . Total precipitaction past 24 hours
      // A trace (-0.1) is valid, as in 0 13 011, and gives 7R24R24R24R24 = 9999
      if ( precipitation_is_valid ( s->val ) == 0 )
        {
          return 0;
        }
      hr = hour_rounded ( syn );
      if ( strcmp ( "1", syn->s0.A1 ) == 0 )
        {
          if ( hr == 6 )
            {
              syn->s1.tr[0] = '4'; // 24 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
          prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
          syn->mask |= SYNOP_SEC3;
        }
      else if ( strcmp ( "2", syn->s0.A1 ) == 0 )
        {
          // In Region II the 24-hour amount may also go in 6RRRtR of section 1 at any time
          region_ii_24h_RRR ( syn, s->val );
          prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
          syn->mask |= SYNOP_SEC3;
        }
      else if ( strcmp ( "3", syn->s0.A1 ) == 0 )
        {
          if ( hr == 12 )
            {
              syn->s1.tr[0] = '4'; // 24 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
          prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
          syn->mask |= SYNOP_SEC3;
        }
      else if ( strcmp ( "4", syn->s0.A1 ) == 0 )
        {
          prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
          syn->mask |= SYNOP_SEC3;
        }
      else if ( strcmp ( "5", syn->s0.A1 ) == 0 )
        {
          if ( hr == 0 )
            {
              syn->s1.tr[0] = '4'; // 24 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
          prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
          syn->mask |= SYNOP_SEC3;
        }
      else if ( strcmp ( "6", syn->s0.A1 ) == 0 )
        {
          if ( strcmp ( "07", syn->s0.II ) == 0 ) // France
            {
              if ( strcmp ( "06", syn->e.HH ) == 0 )
                {
                  prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
                  syn->mask |= SYNOP_SEC3;
                }
            }
          else
            {
              prec_to_RRRR24 ( syn->s3.RRRR24, sizeof(syn->s3.RRRR24), s->val );
              syn->mask |= SYNOP_SEC3;
            }
        }
      else if ( strcmp ( "7", syn->s0.A1 ) == 0 )
        {
          if ( hr == 0 )
            {
              syn->s1.tr[0] = '4'; // 24 hour
              prec_to_RRR ( syn->s1.RRR, sizeof(syn->s1.RRR), s->val );
              syn->mask |= SYNOP_SEC1;
            }
        }
      break;

    case 56: // 0 13 056 . Character and intensity of precipitation
      if ( strcmp ( syn->s0.A1, "1" ) == 0 ) // Only for Region I
        {
          snprintf ( aux, sizeof(aux), "%d", s->ival );
          syn->s3.XoXoXoXo[2] = aux[0];
          syn->mask |= SYNOP_SEC3;
        }
      break;

    case 57: // 0 13 057 . Time of beginning or end of precipitation
      if ( strcmp ( syn->s0.A1, "1" ) == 0 ) // Only for region I
        {
          snprintf ( aux, sizeof(aux), "%d" , s->ival );
          syn->s3.XoXoXoXo[3] = aux[0];
          syn->mask |= SYNOP_SEC3;
        }
      break;

    case 118: // 0 13 118 . Recent snow depth
      if ( syn->s3.d9.n < SYNOP_NMISC )
        {
          snprintf ( syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "931%s", recent_snow_to_ss ( aux, sizeof(aux), s->val ) );
          ( syn->s3.d9.n ) ++;
        }
      break;
    default:
      if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "syn_parse_x13()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int buoy_parse_x13 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 13 (precipitation and hydrology)
  \param [in,out] b Pointer to struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x13 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
{

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  if ( b == NULL )
    {
      return 1;
    }


  switch ( s->a->desc.y )
    {
    case 3: // 0 13 003 . Relative humidity %, for group 29UUU when there is no dew point
      if ( s->ival < 0 || s->ival > 100 )
        {
          return 0;
        }
      snprintf ( b->s1.UUU, sizeof(b->s1.UUU), "%03d", s->ival );
      b->mask |= BUOY_SEC1;
      break;

    default:
      if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "buoy_parse_x13()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int climat_parse_x13 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 13 (precipitation and hydrology)
  \param [in,out] c Pointer to struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x13 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
{

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  if ( c == NULL )
    {
      return 1;
    }


  switch ( s->a->desc.y )
    {
    case 4: // 0 13 004 . Mean vapor pressure in tenths of hectopascal
      // eee are three digits
      if ( s->val < 0.0 || s->val >= 9995.0 )
        {
          return 0;
        }
      if ( s->is_normal == 0 )
        {
          snprintf ( c->s1.eee, sizeof(c->s1.eee), "%03d", ( int ) ( s->val * 0.1 + 0.5 ) );
          c->mask |= CLIMAT_SEC1;
        }
      else
        {
          snprintf ( c->s2.eee, sizeof(c->s2.eee), "%03d", ( int ) ( s->val * 0.1 + 0.5 ) );
          c->mask |= CLIMAT_SEC2;
        }
      break;

    case 51: // 0 13 051 . Frequency group precipitation
      if ( s->ival >= 0 && s->ival <= 6 )
        {
          snprintf ( c->s1.Rd, sizeof(c->s1.Rd), "%d", s->ival );
        }
      break;

    case 52: // 0 13 052 . Highest daily amount of precipitation
      // RxRxRxRx are four digits, in tenths of mm
      if ( precipitation_is_valid ( s->val ) == 0 || s->val >= 999.95 )
        {
          return 0;
        }
      prec_to_RxRxRxRx ( c->s4.RxRxRxRx, sizeof(c->s4.RxRxRxRx), s->val );
      climat_day_of_occurrence ( c->s4.yr, sizeof(c->s4.yr), s );
      c->mask |= CLIMAT_SEC4;
      break;

    case 60: // 0 13 060 . Total acumulated precipitation
      if ( s->is_normal == 0 )
        {
          prec_to_RRRR ( c->s1.R1R1R1R1, sizeof(c->s1.R1R1R1R1), s->val );
          c->mask |= CLIMAT_SEC1;
        }
      else
        {
          prec_to_RRRR ( c->s2.R1R1R1R1, sizeof(c->s2.R1R1R1R1), s->val );
          c->mask |= CLIMAT_SEC2;
        }
      break;

    default:
      if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "climat_parse_x13()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

