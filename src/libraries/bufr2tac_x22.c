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
 \file bufr2tac_x22.c
 \brief decodes the descriptors with X = 22 (oceanographic data)
*/
#include "bufr2tac_internal.h"

/*!
  \fn char * m_to_HwHw ( char *target, size_t lmax, double h )
  \brief Convert a wave height in meters to the HwHw format (units of 0.5 m)
  \param [out] target Buffer where to write HwHw string
  \param [in] lmax Maximum size of target buffer
  \param [in] h Wave height in meters
  \return Pointer to target string

  Used for HwaHwa, HwHw, Hw1Hw1 and Hw2Hw2. The height is rounded to the nearest
  half metre, so 1.3 m is 03 (1.5 m) and not 02 (1.0 m).
*/
char * m_to_HwHw ( char *target, size_t lmax, double h )
{
  int ih = ( int ) ( h * 2.0 + 0.5 );

  if ( ih > 99 )
    {
      ih = 99;
    }
  snprintf ( target, lmax, "%02d", ih );
  return target;
}

/*!
  \fn int syn_parse_x22 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 22 (Oceanographic data)
  \param [in,out] syn Pointer to a struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x22 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
{
  char aux[16];

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    return 0;

  switch ( s->a->desc.y )
    {
    case 1: // 0 22 001 Direction of waves
    case 2: // 0 22 002 Direction of wind waves
      // There is no TAC group for the direction of the instrumental or wind waves. dw1dw1 and dw2dw2 are
      // only for the swell
      break;

    case 3: // 0 22 003 Direction of swell waves
      if ( syn->s2.dw1dw1[0] == 0 )
        {
          direction_to_0877 ( syn->s2.dw1dw1, sizeof(syn->s2.dw1dw1), s->ival );
        }
      else if ( syn->s2.dw2dw2[0] == 0 )
        {
          direction_to_0877 ( syn->s2.dw2dw2, sizeof(syn->s2.dw2dw2), s->ival );
        }
      syn->mask |= SYNOP_SEC2; // have sec2 data
      break;

    // Instrumental waves (3 02 021) go to 1PwaPwaHwaHwa and 70HwaHwaHwa, wind waves
    // (3 02 022) to 2PwPwHwHw. WMO-No. 306, B/C10.6.2, B/C10.6.3 and Regulation 12.3.3
    case 11: // 0 22 011 Period of waves (instrumental) in seconds
      if ( syn->s2.PwaPwa[0] == 0 )
        {
          snprintf ( syn->s2.PwaPwa, sizeof(syn->s2.PwaPwa), "%02d", ( int ) ( s->val ) );
          syn->mask |= SYNOP_SEC2; // have sec2 data
        }
      break;

    case 12: // 0 22 012 Period of wind waves in seconds
      if ( syn->s2.PwPw[0] == 0 )
        {
          snprintf ( syn->s2.PwPw, sizeof(syn->s2.PwPw), "%02d", ( int ) ( s->val ) );
          syn->mask |= SYNOP_SEC2; // have sec2 data
        }
      break;

    case 13: // 0 22 013 swell wave period in seconds
      if ( syn->s2.Pw1Pw1[0] == 0 )
        {
          snprintf ( syn->s2.Pw1Pw1, sizeof(syn->s2.Pw1Pw1), "%02d", ( int ) ( s->val ) );
        }
      else if ( syn->s2.Pw2Pw2[0] == 0 )
        {
          snprintf ( syn->s2.Pw2Pw2, sizeof(syn->s2.Pw2Pw2), "%02d", ( int ) ( s->val ) );
        }
      syn->mask |= SYNOP_SEC2; // have sec2 data
      break;

    case 21: // 0 22 021 Height of waves (instrumental) in meters
      if ( syn->s2.HwaHwa[0] == 0 )
        {
          m_to_HwHw ( syn->s2.HwaHwa, sizeof(syn->s2.HwaHwa), s->val ); // 0.5 m units
          syn->mask |= SYNOP_SEC2; // have sec2 data
        }
      if ( syn->s2.HwaHwaHwa[0] == 0 )
        {
          snprintf ( syn->s2.HwaHwaHwa, sizeof(syn->s2.HwaHwaHwa), "%03d", ( int ) ( s->val * 10.0 + 0.5 ) ); // 0.1 m units
          syn->mask |= SYNOP_SEC2; // have sec2 data
        }
      break;

    case 22: // 0 22 022 Height of wind waves in meters
      if ( syn->s2.HwHw[0] == 0 )
        {
          m_to_HwHw ( syn->s2.HwHw, sizeof(syn->s2.HwHw), s->val ); // 0.5 m units
          syn->mask |= SYNOP_SEC2; // have sec2 data
        }
      break;

    case 23: // 0 22 023 swell wave heigh in meters
      if ( syn->s2.Hw1Hw1[0] == 0 )
        {
          m_to_HwHw ( syn->s2.Hw1Hw1, sizeof(syn->s2.Hw1Hw1), s->val );
        }
      else if ( syn->s2.Hw2Hw2[0] == 0 )
        {
          m_to_HwHw ( syn->s2.Hw2Hw2, sizeof(syn->s2.Hw2Hw2), s->val );
        }
      syn->mask |= SYNOP_SEC2; // have sec2 data
      break;

    case 42:
    case 43:
    case 45:
    case 49: // 0 22 049 Sea surface temperature
      if ( syn->s2.TwTwTw[0] == 0 )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              syn->s2.ss[0] = aux[0];
              memcpy ( syn->s2.TwTwTw, aux + 1, sizeof(syn->s2.TwTwTw) );
              syn->mask |= SYNOP_SEC2; // have sec2 data
            }
        }
      break;
    default:
      if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "syn_parse_x22()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int buoy_parse_x22 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 22 (Oceanographic data)
  \param [in,out] b Pointer to a struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x22 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
{
  char aux[16];

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    return 0;

  switch ( s->a->desc.y )
    {
    case 60: // 0 22 060 Lagrangian drifter drogue status
      // a detached drogue has no 9/ZdZdZd (note 4 of FM 18)
      b->s4.drogue_detached = ( s->ival == 0 );
      break;

    case 4: // 0 22 004 Direction of current
      if ( s->layer >= 0 && s->layer < 32 && s->deep >= 0 ) // only 32 max layers, with a known depth
        {
          if ( b->s3.l2[s->layer].dd[0] == 0 )
            {
              direction_to_0877 ( b->s3.l2[s->layer].dd, sizeof(b->s3.l2[s->layer].dd), s->ival );
              b->mask |= BUOY_SEC3;
            }
          if ( b->s3.l2[s->layer].zzzz[0] == 0 ) // also stores pendent deep
            {
              snprintf ( b->s3.l2[s->layer].zzzz, sizeof(b->s3.l2[s->layer].zzzz), "%04d", s->deep );
              b->mask |= BUOY_SEC3;
            }
        }
      break;  

    case 12: // 0 22 012 wind wave period in seconds
    case 74: // 0 22 074 significant wave period in seconds    
      if ( b->s2.PwaPwa[0] == 0 )
        {
          snprintf ( b->s2.PwaPwa, sizeof(b->s2.PwaPwa), "%02d", ( int ) ( s->val ) );
          b->mask |= BUOY_SEC2; // have sec2 data
          if ( b->s2.PwaPwaPwa[0] == 0 )
            snprintf ( b->s2.PwaPwaPwa, sizeof(b->s2.PwaPwaPwa), "%03d", ( int ) ( s->val * 10 + 0.5 ) );

        }
      break;

    case 22: // 0 22 022 wind wave heigh in meters
    case 70: // 0 22 070 significant wave height in meters    
      if ( b->s2.HwaHwa[0] == 0 )
        {
          snprintf ( b->s2.HwaHwa, sizeof(b->s2.HwaHwa), "%02d", ( int ) ( s->val * 2.0 + 0.01 ) ); // 0.5 m units
          b->mask |= BUOY_SEC2; // have sec2 data
        }
      if ( b->s2.HwaHwaHwa[0] == 0 )
        {
          snprintf ( b->s2.HwaHwaHwa, sizeof(b->s2.HwaHwaHwa), "%03d", ( int ) ( s->val * 10.0 + 0.01 ) ); // 0.1 m units
          b->mask |= BUOY_SEC2; // have sec2 data
        }
      break;

    case 31: // 0 22 031 current speed
      if ( s->layer >= 0 && s->layer < 32 && s->deep >= 0 ) // only 32 max layers, with a known depth
        {
          if ( b->s3.l2[s->layer].ccc[0] == 0 )
            {
              snprintf ( b->s3.l2[s->layer].ccc, sizeof(b->s3.l2[s->layer].ccc), "%03d", ( int ) ( s->val * 100.0 + 0.5 ) ) ;
              b->mask |= BUOY_SEC3;
            }
          if ( b->s3.l2[s->layer].zzzz[0] == 0 ) // also stores pendent deep
            {
              snprintf ( b->s3.l2[s->layer].zzzz, sizeof(b->s3.l2[s->layer].zzzz), "%04d", s->deep );
              b->mask |= BUOY_SEC3;
            }
        }
      break;

    case 42:
    case 43:
      if ( s->deep == 0 )
        {
          if ( b->s2.TwTwTw[0] == 0 )
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  b->s2.sn[0] = aux[0];
                  memcpy ( b->s2.TwTwTw, aux + 1, sizeof(b->s2.TwTwTw) );
                  b->mask |= BUOY_SEC2; // have sec2 data
                }
            }
        }
      if ( s->layer >= 0 && s->layer < 32 && s->deep >= 0 ) // only 32 max layers, with a known depth
        {
          if ( b->s3.l1[s->layer].TTTT[0] == 0 )
            {
              kelvin_to_TTTT ( b->s3.l1[s->layer].TTTT, sizeof(b->s3.l1[s->layer].TTTT), s->val );
              b->mask |= BUOY_SEC3;
            }
          if ( b->s3.l1[s->layer].zzzz[0] == 0 ) // also stores pendent deep
            {
              snprintf ( b->s3.l1[s->layer].zzzz, sizeof(b->s3.l1[s->layer].zzzz), "%04d", s->deep );
              b->mask |= BUOY_SEC3;
            }
        }
      break;

    case 45:
    case 49: // 0 22 049 Sea surface temperature
      if ( b->s2.TwTwTw[0] == 0 )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              b->s2.sn[0] = aux[0];
              memcpy ( b->s2.TwTwTw, aux + 1, sizeof(b->s2.TwTwTw) );
              b->mask |= BUOY_SEC2; // have sec2 data
            }
        }
      break;

    case 62: // 0 22 062 Salinity
      if ( s->layer >= 0 && s->layer < 32 && s->deep >= 0 ) // only 32 max layers, with a known depth
        {
          if ( b->s3.l1[s->layer].SSSS[0] == 0 )
            {
              snprintf ( b->s3.l1[s->layer].SSSS, sizeof(b->s3.l1[s->layer].SSSS), "%04d", ( int ) ( s->val * 100.0 + 0.5 ) );
              b->mask |= BUOY_SEC3;
            }
          if ( b->s3.l1[s->layer].zzzz[0] == 0 ) // also stores pendent deep
            {
              snprintf ( b->s3.l1[s->layer].zzzz, sizeof(b->s3.l1[s->layer].zzzz), "%04d", s->deep );
              b->mask |= BUOY_SEC3;
            }
        }
      break;

    default:
      if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "buoy_parse_x22()", "Descriptor not parsed" );
      break;
   }
  return 0;
}

/*!
  \fn int temp_parse_x22 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 22 (Oceanographic data)
  \param [in,out] t Pointer to a struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x22 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
{
  char aux[16];

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    return 0;

  switch ( s->a->desc.y )
    {
    case 43:
      if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
        {
          t->a.s7.sn[0] = aux[0];
          t->b.s7.sn[0] = aux[0];
          t->c.s7.sn[0] = aux[0];
          t->d.s7.sn[0] = aux[0];
          memcpy ( t->a.s7.TwTwTw, aux + 1, sizeof(t->a.s7.TwTwTw) );
          memcpy ( t->b.s7.TwTwTw, aux + 1, sizeof(t->b.s7.TwTwTw) );
          memcpy ( t->c.s7.TwTwTw, aux + 1, sizeof(t->c.s7.TwTwTw) );
          memcpy ( t->d.s7.TwTwTw, aux + 1, sizeof(t->d.s7.TwTwTw) );
          t->a.mask |= TEMP_SEC_7; // have sec7 data
        }
      break;

    default:
      if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "temp_parse_x22()", "Descriptor not parsed" );
      break;
    }

  return 0;
}
