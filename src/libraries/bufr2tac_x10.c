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
 \file bufr2tac_x10.c
 \brief decodes the descriptors with X = 10 (air pressure)
 */
#include "bufr2tac_internal.h"

/*!
  \fn char * pascal_to_ppp ( char *target, size_t lmax, double P )
  \brief Converts pascal values (variation) into a ppp string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] P Pressure variation in Pascal units
  \return Pointer to target string
*/
char * pascal_to_ppp ( char *target, size_t lmax, double P )
{
  int ic;
  // Rounded, not truncated, for pressures given with more resolution than 10 Pa (operator 2 07 YYY)
  if ( P > 0 )
    {
      ic = ( int ) ( P * 0.1 + 0.5 );
    }
  else
    {
      ic = ( int ) ( -P * 0.1 + 0.5 );
    }
  snprintf ( target, lmax, "%03d", ic % 1000 );
  return target;
}

/*!
  \fn char * pascal_to_pnpnpn ( char *target, size_t lmax, double P )
  \brief Converts pascal values into a pnpnpn string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] P Pressure variation in Pascal units
  \return Pointer to target string
  
  If the value is below 10000.0 it should be expressed in decapascal units
  otherwise in hectopascal units
*/
char * pascal_to_pnpnpn ( char *target, size_t lmax, double P )
{
  int ic;
  if ( P >= 10000.0 ) 
    {
      ic = ( int ) ( P * 0.01 + 0.5 );
    }
  else
    {
      ic = ( int ) ( P * 0.1 + 0.5 );
      if (ic == 1000)
        ic = 999;
    }
  snprintf ( target, lmax, "%03d", ic % 1000 );
  return target;
}


/*!
  \fn char * pascal_to_PPPP ( char *target, size_t lmax, double P )
  \brief Converts pascal values into a PPPP string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] P Pressure variation in Pascal units
  \return Pointer to target string
*/
char * pascal_to_PPPP ( char *target, size_t lmax, double P )
{
  int ic;
  // Rounded, not truncated, for pressures given with more resolution than 10 Pa (operator 2 07 YYY)
  ic = ( int ) ( P * 0.1 + 0.5 );
  snprintf ( target, lmax, "%04d", ic % 10000 );
  return target;
}

/*!
  \fn int syn_parse_x10 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 10 (air pressure)
  \param [in,out] syn Pointer to struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x10 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
{
  char aux[16];

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 4: // 0 10 004 . Pressure
#ifdef BUFR2TAC_CHECK_LIMITS
      if (s->val > BUFR2TAC_MAX_AIR_PRESSURE) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x10()", "Bad air pressure");
          return 1;
      }
#endif
      pascal_to_PPPP ( aux, sizeof(aux), s->val );
      memcpy ( syn->s1.PoPoPoPo, aux, 5 );
      syn->mask |= SYNOP_SEC1;
      break;

    case 9: // 0 10 009. Geopotential at standard level
      snprintf ( syn->s1.hhh, sizeof(syn->s1.hhh), "%03d", abs(s->ival) % 1000 );
      syn->mask |= SYNOP_SEC1;
      break;

    case 51: // 0 10 051 . Pressure reduced to mean sea level
#ifdef BUFR2TAC_CHECK_LIMITS
      if (s->val > BUFR2TAC_MAX_AIR_PRESSURE) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x10()", "Bad sea level air pressure");
          return 1;
      }
#endif
      pascal_to_PPPP ( aux, sizeof(aux), s->val );
      memcpy ( syn->s1.PPPP, aux, 5 );
      syn->mask |= SYNOP_SEC1;
      break;

    case 61: // 0 10 061 . 3-hour pressure change
#ifdef BUFR2TAC_CHECK_LIMITS
      if (fabs(s->val) > BUFR2TAC_MAX_AIR_PRESSURE_3H_CHANGE) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x10()", "Bad 3-hour air pressure change");
          return 1;
      }
#endif
      pascal_to_ppp ( aux, sizeof(aux), s->val );
      memcpy(syn->s1.ppp, aux, 4);
      syn->mask |= SYNOP_SEC1;
      break;

    case 62: // 0 10 062 . 24-hour pressure change
#ifdef BUFR2TAC_CHECK_LIMITS
      if (fabs(s->val) > BUFR2TAC_MAX_AIR_PRESSURE_24H_CHANGE) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "syn_parse_x10()", "Bad 24-hour air pressure change");
          return 1;
      }
#endif
      pascal_to_ppp ( aux, sizeof(aux), s->val );
      memcpy ( syn->s3.ppp24, aux, 4 );
      if ( s->val >= 0 )
        {
          syn->s3.snp24[0] = '8';
        }
      else
        {
          syn->s3.snp24[0] = '9';
        }
      syn->mask |= SYNOP_SEC3;
      break;

    case 63: // 0 10 063 . Characteristic of pressure tendency
      // Code table 0200 has figures 0 to 8 only; 9 to 14 are reserved in BUFR
      if ( s->ival > 8 || s->ival < 0)
        return 1;
      snprintf ( syn->s1.a, sizeof(syn->s1.a), "%1d",s->ival );
      syn->mask |= SYNOP_SEC1;
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "syn_parse_x10()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int buoy_parse_x10 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 10 (air pressure)
  \param [in,out] b Pointer to struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x10 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
{
  char aux[16];

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 4: // 0 10 004 . Pressure
#ifdef BUFR2TAC_CHECK_LIMITS
      if (fabs(s->val) > BUFR2TAC_MAX_AIR_PRESSURE) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "buoy_parse_x10()", "Bad air pressure");
          return 1;
      }
#endif
      pascal_to_PPPP ( aux, sizeof(aux), s->val );
      memcpy ( b->s1.PoPoPoPo, aux, 5 );
      b->mask |= BUOY_SEC1;
      break;

    case 51: // 0 10 051 . Pressure reduced to mean sea level
#ifdef BUFR2TAC_CHECK_LIMITS
      if (fabs(s->val) > BUFR2TAC_MAX_AIR_PRESSURE) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "buoy_parse_x10()", "Bad air pressure reduced to mean sea level");
          return 1;
      }
#endif
      pascal_to_PPPP ( aux, sizeof(aux), s->val );
      memcpy ( b->s1.PPPP, aux, 5 );
      b->mask |= BUOY_SEC1;
      break;

    case 63: // 0 10 063 . Characteristic of pressure tendency
      // Code table 0200 has figures 0 to 8 only; 9 to 14 are reserved in BUFR
      if ( s->ival > 8 || s->ival < 0)
        return 1;
      snprintf ( b->s1.a, sizeof(b->s1.a), "%1d",s->ival );
      b->mask |= BUOY_SEC1;
      break;

    case 61: // 0 10 061 . 3-hour pressure change
#ifdef BUFR2TAC_CHECK_LIMITS
      if (fabs(s->val) > BUFR2TAC_MAX_AIR_PRESSURE_3H_CHANGE) {
          if (BUFR2TAC_DEBUG_LEVEL > 0)
              bufr2tac_set_error(s, 2, "buoy_parse_x10()", "Bad 3-hour air pressure change");
          return 1;
      }
#endif
      pascal_to_ppp ( aux, sizeof(aux), s->val );
      memcpy( b->s1.ppp, aux, 4 );
      b->mask |= BUOY_SEC1;
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "buoy_parse_x10()", "Descriptor not parsed" );
      break;
    }
  return 0;
}


/*!
  \fn int climat_parse_x10 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 10 (air pressure)
  \param [in,out] c Pointer to struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x10 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
{
  char aux[16];

  if ( c == NULL || s == NULL )
    {
      return 1;
    }

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 4: // 0 10 004 . Pressure
      if ( s->isq_val == 4 )
        {
#ifdef BUFR2TAC_CHECK_LIMITS
          if (fabs(s->val) > BUFR2TAC_MAX_AIR_PRESSURE) {
              if (BUFR2TAC_DEBUG_LEVEL > 0)
                  bufr2tac_set_error(s, 2, "climat_parse_x10()", "Bad air pressure");
              return 1;
          }
#endif
          pascal_to_PPPP ( aux, sizeof(aux), s->val );
          if ( s->is_normal == 0 )
            {
              memcpy ( c->s1.PoPoPoPo, aux, 5 );
              c->mask |= CLIMAT_SEC1;
            }
          else
            {
              memcpy ( c->s2.PoPoPoPo, aux, 5 );
              c->mask |= CLIMAT_SEC2;
            }
        }
      break;

    case 9: // 0 10 009 . Heigh of geopotential
      if ( s->isq_val == 4 )
        {
          if ( s->is_normal == 0 )
            {
              snprintf ( c->s1.PPPP, sizeof(c->s1.PPPP), "%04d", s->ival );
              c->mask |= CLIMAT_SEC1;
            }
          else
            {
              snprintf ( c->s1.PPPP, sizeof(c->s1.PPPP), "%04d", s->ival );
              c->mask |= CLIMAT_SEC2;
            }
        }
      break;

    case 51: // 0 10 051 . Pressure reduced to mean sea level
      if ( s->isq_val == 4 )
        {
#ifdef BUFR2TAC_CHECK_LIMITS
          if (fabs(s->val) > BUFR2TAC_MAX_AIR_PRESSURE) {
              if (BUFR2TAC_DEBUG_LEVEL > 0)
                  bufr2tac_set_error(s, 2, "climat_parse_x10()", "Bad air pressure reduced to mean sea level");
              return 1;
          }
#endif
          pascal_to_PPPP ( aux, sizeof(aux), s->val );
          if ( s->is_normal == 0 )
            {
              memcpy ( c->s1.PPPP, aux, 5 );
              c->mask |= CLIMAT_SEC1;
            }
          else
            {
              memcpy ( c->s2.PPPP, aux, 5 );
              c->mask |= CLIMAT_SEC2;
            }
        }
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "climat_parse_x10()", "Descriptor not parsed" );
      break;

    }
  return 0;
}

/*!
  \fn int temp_parse_x10 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 10 (air pressure)
  \param [in] t Pointer to struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x10 ( const struct temp_chunks *t, struct bufr2tac_subset_state *s )
{
  if ( t == NULL || s == NULL )
    {
      return 1;
    }

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 9: // 0 10 009. geopotential
      if ( s->rep > 0 && s->r->n > 0 )
        {
          s->r->raw[s->r->n - 1].h = s->val;
        }
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "temp_parse_x10()", "Descriptor not parsed" );
      break;
    }
  return 0;
}
