/***************************************************************************
 *   Copyright (C) 2013-2027 by Guillermo Ballester Valor                  *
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
 \file bufr2tac_x12.c
 \brief decodes the descriptors with X = 12 (Temperature)
 */
#include "bufr2tac_internal.h"

/*!
  \brief Macro to check if a temperature value is within valid air temperature limits
  \param [in] _T Temperature value to check
  \return Returns NULL if the temperature is out of range
*/
#define check_temp_limits(_T) if ((_T) < BUFR2TAC_MIN_AIR_TEMPERATURE || (_T) > BUFR2TAC_MAX_AIR_TEMPERATURE) { return NULL; }

/*!
  \fn static char * kelvin_to_sn_tenths ( char *target, size_t lmax, double T )
  \brief Writes a temperature as its sign (0, or 1 if negative) and the tenths of degree
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] T Temperature in Kelvin, already checked
  \return Pointer to target string
*/
static char * kelvin_to_sn_tenths ( char *target, size_t lmax, double T )
{
  int ic;

  // tenths of degree (Celsius). 0.45 and not 0.5: a temperature given in tenths of kelvin, as 303.2 K for
  // 30.0 C (303.15 K), gives 30.05 C, that must be 30.0 C (patch of 22-Dec-2019 for India and Australia)
  ic = ( int ) ( floor ( 10.0 * ( T - 273.15 ) + 0.45 ) );
  if ( ic < 0 )
    {
      snprintf ( target, lmax, "1%03d",  -ic );
    }
  else
    {
      snprintf ( target, lmax, "0%03d",  ic );
    }
  return target;
}

/*!
  \fn char * kelvin_to_snTTT ( char *target, size_t lmax, double T )
  \brief Converts a kelvin temperature value into a snTTT string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string, or NULL if out of valid range
*/
char * kelvin_to_snTTT ( char *target, size_t lmax, double T )
{
  // Check if the temperature is within valid limits. A value out of them is not guessed: a temperature
  // in degrees Celsius sent as kelvin would give a false one
  check_temp_limits(T);

  return kelvin_to_sn_tenths ( target, lmax, T );
}

/*!
  \fn char * dewpoint_to_snTdTdTd ( char *target, size_t lmax, double Td )
  \brief Converts a dew point in kelvin into a snTdTdTd string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] Td Dew point in Kelvin
  \return Pointer to target string, or NULL if out of valid range

  As kelvin_to_snTTT(), but in the dry air of the Antarctic the dew point can be lower than any temperature
*/
char * dewpoint_to_snTdTdTd ( char *target, size_t lmax, double Td )
{
  if ( Td < BUFR2TAC_MIN_DEWPOINT || Td > BUFR2TAC_MAX_AIR_TEMPERATURE )
    return NULL;

  return kelvin_to_sn_tenths ( target, lmax, Td );
}

/*!
  \fn char * kelvin_to_snTT ( char *target, size_t lmax, double T )
  \brief Converts a kelvin temperature value into a snTT string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string, or NULL if out of valid range
*/
char * kelvin_to_snTT ( char *target, size_t lmax, double T )
{
  int ic;
  // Check if the temperature is within valid limits
  check_temp_limits(T);

  // Whole degrees (Celsius)
  ic = ( int ) ( floor ( ( T - 273.15 ) + 0.5 ) );
  if ( ic < 0 )
    {
      snprintf ( target, lmax, "1%02d", -ic );
    }
  else
    {
      snprintf ( target, lmax, "%03d", ic );
    }
  return target;
}

/*!
  \fn char * kelvin_to_TT ( char *target, size_t lmax, double T )
  \brief Converts a kelvin temperature value into a TT string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string, or NULL if out of valid range
*/
char * kelvin_to_TT ( char *target, size_t lmax, double T )
{
  int ic;
  // Check if the temperature is within valid limits
  check_temp_limits(T);

  // Whole degrees (Celsius)
  ic = ( int ) ( floor ( ( T - 273.15 ) + 0.5 ) );
  if ( ic < 0 )
    {
      snprintf ( target, lmax, "%02d", 50 - ic );
    }
  else
    {
      snprintf ( target, lmax, "%02d", ic );
    }
  return target;
}

/*!
  \fn char * kelvin_to_TTTT ( char *target, size_t lmax, double T )
  \brief Converts a kelvin temperature value into a TTTT string
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string, or NULL if out of valid range
*/
char * kelvin_to_TTTT ( char *target, size_t lmax, double T )
{
  int ic;
  // Check if the temperature is within valid limits
  check_temp_limits(T);
  
  // hundreth of degrees (Celsius)
  ic = ( int ) ( floor ( 100.0 * ( T - 273.15 ) + 0.5 ) );
  if ( ic < 0 )
    {
      ic = 5000 - ic;
    }
  snprintf ( target, lmax, "%04d", ic );
  return target;
}


/*!
  \fn char * kelvin_to_TTTa(char *target, double T)
  \brief Set temperature TTTa
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string
*/
char * kelvin_to_TTTa ( char *target, size_t lmax, double T )
{
  int ix;

  if ( T == MISSING_REAL )
    {
      snprintf ( target, lmax, "///" );
      return target;
    }

  ix = ( int ) ( 10.0 * ( T - 273.15 ) );

  if ( ix >= 0 )
    {
      ix &= ~1;
    }
  else
    {
      ix = ( -ix );
      ix |= 1;
    }
  snprintf ( target, lmax, "%03d", ix );
  return target;
}

/*!
  \fn  char * dewpoint_depression_to_DnDn ( char * target, size_t lmax, double T, double Td )
  \brief Set DnDn (dewpoint depression, code table 0777)
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] T Temperature in Kelvin
  \param [in] Td Dewpoint temperature in Kelvin
  \return Pointer to target string, or NULL if invalid
*/
char * dewpoint_depression_to_DnDn ( char * target, size_t lmax, double T, double Td )
{
  int ix;
  double dpd = T - Td;

  if ( T == MISSING_REAL || Td == MISSING_REAL )
    {
      strcpy ( target, "//" );
      return target;
    }

  if ( dpd < -1.0 )
    {
      strcpy ( target, "//" ); // dew point well above the temperature: not valid
      return target;
    }
  if ( dpd < 0.0 )
    {
      dpd = 0.0; // saturation, the dew point can not be above the temperature
    }

  if ( dpd > 50.0 )
    {
      strcpy ( target, "//" );
      return target;
    }

  // Code table 0777: 00-50 tenths of degree up to 5.0, 51-55 not used, 56-99 whole degrees
  // from 6 to 49. Rounded, 5.1-5.4 are coded as 50 and not as the unused 51-54, and 49.5-50 as 99
  ix = ( int ) ( 10.0 * dpd + 0.5 ); // tenths, rounded

  if ( ix > 50 )
    {
      ix = ( int ) ( dpd + 0.5 ); // whole degrees, rounded
      if ( ix <= 5 )
        {
          ix = 50; // 5.1 to 5.4 is nearer to 5 than to 6
        }
      else if ( ix > 49 )
        {
          ix = 99;
        }
      else
        {
          ix += 50;
        }
    }
  snprintf ( target, lmax, "%02d", ix );

  return target;
}

/*!
  \fn char * temperature_change_to_dT ( char *target, size_t lmax, double dt )
  \brief Sets dT (code table 0822) from a temperature change
  \param [out] target Pointer to the dT string
  \param [in] lmax Maximum size of target
  \param [in] dt The temperature change (K or C), with its sign
  \return Pointer to target, or NULL if the change is less than 5 C and must not be reported

  5-9 C are coded 5-9, 10-13 C are 0-3 and 14 C or more is 4.
*/
char * temperature_change_to_dT ( char *target, size_t lmax, double dt )
{
  int ix = ( int ) ( fabs ( dt ) + 0.5 );

  if ( ix < 5 )
    {
      return NULL;
    }
  snprintf ( target, lmax, "%d", ix >= 14 ? 4 : ix % 10 );
  return target;
}

/*!
  \fn int syn_parse_x12 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 12 (temperature)
  \param [in,out] syn Pointer to struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x12 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
{
  char aux[16];

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 49: // 0 12 049 . Temperature change over specified period
      // group 54g0sndT, not used in Region VI. The first 0 04 024 is the period of W1W2 and the second one
      // the time of the change, g0 (B/C1.13.1). A period longer than 6 hours (as -24 h) is not of W1W2, so
      // it is not a sudden change. Only a change of 5 C or more is reported (Regulation 12.4.7.3)
      if ( syn->s0.A1[0] != '6' && s->jtval < 0 && s->jtval >= -6 * 3600 && s->itval <= 0 && s->itval > s->jtval &&
           temperature_change_to_dT ( syn->s3.dt, sizeof(syn->s3.dt), s->val ) != NULL )
        {
          snprintf ( syn->s3.go, sizeof(syn->s3.go), "%d", -s->itval / 3600 );
          strcpy ( syn->s3.snt, s->val < 0.0 ? "1" : "0" );
          syn->mask |= SYNOP_SEC3;
        }
      break;

    case 1: // 0 12 001 . Air temperature
    case 4: // 0 12 004 . Air temperatura at 2 m
    case 101: // 0 12 101 . Air temperature
    case 104: // 0 12 104 . Air temperature at 2 m
      if ( syn->s1.TTT[0] == 0 )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              syn->s1.sn1[0] = aux[0];
              memcpy ( syn->s1.TTT, aux + 1, 4 );
              //strcpy ( syn->s1.TTT, aux + 1 );
              syn->mask |= SYNOP_SEC1;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
        }
      break;

    case 3: // 0 12 003 . Dewpoint temperature
    case 6: // 0 12 006 . Dewpoint temperature at 2 m
    case 103: // 0 12 103 . Dewpoint temperature
    case 106: // 0 12 106 . Dewpoint temperature at 2 m
      if ( syn->s1.TdTdTd[0] == 0 )
        {
          if ( dewpoint_to_snTdTdTd ( aux, sizeof(aux), s->val ) )
            {
              syn->s1.sn2[0] = aux[0];
              memcpy ( syn->s1.TdTdTd, aux + 1, 4 );
              //strcpy ( syn->s1.TdTdTd, aux + 1 );
              syn->mask |= SYNOP_SEC1;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->dewpoint_to_snTdTdTd()", "Unspected parse problem" );
        }
      break;

    case 14: // 0 12 014 . Maximum temperature at 2 m , past 12 hours
    case 21: // 0 12 021 . Maximum temperature.
    case 114: // 0 12 114 . Maximum temperature at 2 m , past 12 hours
    case 116: // 0 12 116 . Maximum temperature at 2 m , past 24 hours
      if ( syn->s3.TxTxTx[0] == 0 && ( s->itval % ( 3 * 3600 ) ) == 0 ) // only for 3, 6 ... hours
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              syn->s3.snx[0] = aux[0];
              memcpy ( syn->s3.TxTxTx, aux + 1, 4 );
              //strcpy ( syn->s3.TxTxTx, aux + 1 );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
        }
      break;

    case 11: // 0 12 011 . Maximum temperature at heigh and over the period specified
    case 111: // 0 12 111 . Maximum temperature at heigh and over the period specified
      if ( syn->s3.TxTxTx[0] == 0 &&
           ( s->hsensor >= 1.0 || s->hsensor <= 0 ) &&
           ( time_period_duration ( s ) % ( 12 * 3600 ) ) == 0 ) // only for 12 , 24 hours
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              syn->s3.snx[0] = aux[0];
              memcpy ( syn->s3.TxTxTx, aux + 1, 4 );
              //strcpy ( syn->s3.TxTxTx, aux + 1
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
        }
      break;


    case 15: // 0 12 015 . Minimum temperature at 2 m , past 12 hours
    case 22: // 0 12 022 . Minimum temperature.
    case 115: // 0 12 115 . Minimum temperature at 2 m , past 12 hours
    case 117: // 0 12 117 . Minimum temperature at 2 m , past 24 hours
      if ( syn->s3.TnTnTn[0] == 0 && ( s->itval % ( 3 * 3600 ) ) == 0 ) // only for 3, 6 ... hours
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              syn->s3.snn[0] = aux[0];
              memcpy ( syn->s3.TnTnTn, aux + 1, 4 );
              //strcpy ( syn->s3.TnTnTn, aux + 1 );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
        }
      break;

    case 12: // 0 12 012 . Minimum temperature at heigh and over the period specified
    case 112: // 0 12 112 . Minimum temperature at heigh and over the period specified
      // In Region IV the minimum temperature at 0000 UTC is of the previous 18 hours (WMO-No. 306, Vol. II,
      // 4/12.6)
      if ( syn->s3.TnTnTn[0] == 0 &&
           ( s->hsensor >= 1.0 || s->hsensor <= 0 ) &&
           ( ( time_period_duration ( s ) % ( 12 * 3600 ) ) == 0 || // only for 12 , 24 hours
             ( strcmp ( "4", syn->s0.A1 ) == 0 && hour_rounded ( syn ) == 0 && time_period_duration ( s ) == 18 * 3600 ) ) )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              syn->s3.snn[0] = aux[0];
              memcpy ( syn->s3.TnTnTn, aux + 1, 4 );
              //strcpy ( syn->s3.TnTnTn, aux + 1
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
        }
      break;

    case 2: // 0 12 002 . Wet bulb temperature
    case 5: // 0 12 005 . Wet bulb temperature at 2 m
    case 102: // 0 12 102 . Wet bulb temperature
    case 105: // 0 12 105 . Wet bulb temperature at 2 m
      if ( syn->s2.TbTbTb[0] == 0 )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              syn->s2.sw[0] = aux[0];
              memcpy ( syn->s2.TbTbTb, aux + 1, 4 );
              //strcpy ( syn->s2.TbTbTb, aux + 1 );
              syn->mask |= SYNOP_SEC2;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
        }
      break;

    case 113: // 0 12 113 . Ground minimum temperature, past 12 hours
      if ( strcmp ( "6", syn->s0.A1 ) == 0 ||
           strcmp ( "3", syn->s0.A1 ) == 0 ||
           strcmp ( "2", syn->s0.A1 ) == 0
         ) // region III or VI
        {
          if ( kelvin_to_snTT ( aux, sizeof(aux), s->val ) )
            {
              memcpy ( syn->s3.jjj, aux, 4 );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTT()", "Unspected parse problem" );
        }
      else if ( strcmp ( "1", syn->s0.A1 ) == 0 )
        {
          if ( kelvin_to_TT ( aux, sizeof(aux), s->val ) )
            {
              syn->s3.XoXoXoXo[0] = aux[0];
              syn->s3.XoXoXoXo[1] = aux[1];
              if ( syn->s3.XoXoXoXo[2] == 0 )
                {
                  syn->s3.XoXoXoXo[2] = '/';
                }
              if ( syn->s3.XoXoXoXo[3] == 0 )
                {
                  syn->s3.XoXoXoXo[3] = '/';
                }
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTT()", "Unspected parse problem" );
        }
      break;

    case 121: // 0 12 121 . Ground minimum temperature (at the time of observation)
      if ( strcmp ( "2", syn->s0.A1 ) == 0 ) // region II
        {
          if ( kelvin_to_snTT ( aux, sizeof(aux), s->val ) )
            {
              if ( syn->s3.XoXoXoXo[0] == 0 )
                {
                  // E not known (yet), so that the group 0EsnTgTg is printed
                  syn->s3.XoXoXoXo[0] = '/';
                }
              syn->s3.XoXoXoXo[1] = aux[0];
              syn->s3.XoXoXoXo[2] = aux[1];
              syn->s3.XoXoXoXo[3] = aux[2];
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTT()", "Unspected parse problem" );
        }
      break;

    case 120: // 0 12 120 . Ground temperature
      if ( strcmp ( "2", syn->s0.A1 ) == 0 ) // Only for Region II
        {
          if ( kelvin_to_snTT ( aux, sizeof(aux), s->val ) )
            {
              if ( syn->s3.E1[0] )
                syn->s3.XoXoXoXo[0] = '/';
              else if ( syn->s3.E[0] )
                syn->s3.XoXoXoXo[0] = syn->s3.E[0];
              else
                syn->s3.XoXoXoXo[0] = '/'; // E not known (yet), so that the group is printed
              memcpy ( syn->s3.XoXoXoXo + 1, aux, 3 );
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_snTT()", "Unspected parse problem" );
        }
      break;

    case 122: // 0 12 122 . Ground minimum temperature during preceding night
      if ( strcmp ( "1", syn->s0.A1 ) == 0 ) // Only for Region I
        {
          if ( kelvin_to_TT ( aux, sizeof(aux), s->val ) )
            {
              syn->s3.XoXoXoXo[0] = aux[0];
              syn->s3.XoXoXoXo[1] = aux[1];
              if ( syn->s3.XoXoXoXo[2] == 0 )
                {
                  syn->s3.XoXoXoXo[2] = '/';
                }
              if ( syn->s3.XoXoXoXo[3] == 0 )
                {
                  syn->s3.XoXoXoXo[3] = '/';
                }
              syn->mask |= SYNOP_SEC3;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "syn_parse_x12()->kelvin_to_TT()", "Unspected parse problem" );
        }
      else if ( strcmp ( "2", syn->s0.A1 ) == 0 ||
                strcmp ( "3", syn->s0.A1 ) == 0 ) // Region II and III
        {
          if ( kelvin_to_snTT ( aux, sizeof(aux), s->val ) )
            {
              memcpy ( syn->s3.jjj, aux, 4 );
              //strcpy ( syn->s3.jjj, aux );
              syn->mask |= SYNOP_SEC3;
            }
        }
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "syn_parse_x12()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int buoy_parse_x12 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 12 (temperature)
  \param [in,out] b Pointer to struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x12 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
{
  char aux[16];

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    {
      return 0;
    }

  switch ( s->a->desc.y )
    {
    case 1: // 0 12 001 . Air temperature
    case 4: // 0 12 004 . Air temperatura at 2 m
    case 101: // 0 12 101 . Air temperature
    case 104: // 0 12 104 . Air temperature at 2 m
      if ( b->s1.TTT[0] == 0 )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              b->s1.sn1[0] = aux[0];
              
              b->s1.TTT[0] = aux[1];
              b->s1.TTT[1] = aux[2];
              b->s1.TTT[2] = aux[3];
              b->s1.TTT[3] = 0;
              //strcpy ( b->s1.TTT, aux + 1 );
              b->mask |= BUOY_SEC1;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "buoy_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
        }
      break;
    case 3: // 0 12 003 . Dewpoint temperature
    case 6: // 0 12 006 . Dewpoint temperature at 2 m
    case 103: // 0 12 103 . Dewpoint temperature
    case 106: // 0 12 106 . Dewpoint temperature at 2 m
      if ( b->s1.TdTdTd[0] == 0 )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              b->s1.sn2[0] = aux[0];
              memcpy ( b->s1.TdTdTd, aux + 1, 4 );
              //strcpy ( b->s1.TdTdTd, aux + 1 );
              b->mask |= BUOY_SEC1;
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "buoy_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
        }
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "buoy_parse_x12()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int climat_parse_x12 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 12 (temperature)
  \param [in,out] c Pointer to struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x12 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
{
  char aux[16];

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
    case 101:
      if ( s->is_normal == 0 )
        {
          if ( s->isq_val == 4 ) // mean value
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  c->s1.s[0] = aux[0];
                  memcpy ( c->s1.TTT, aux + 1, 4 );
                  //strcpy ( c->s1.TTT, aux + 1 );
                  c->mask |= CLIMAT_SEC1;
                }
              else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
                bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
            }
          else if ( s->isq_val == 2 ) // maximum value
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  c->s4.sax[0] = aux[0];
                  memcpy ( c->s4.Tax, aux + 1, 4 );
                  //strcpy ( c->s4.Tax, aux + 1 );
                  climat_day_of_occurrence ( c->s4.yax, sizeof(c->s4.yax), s );
                  c->mask |= CLIMAT_SEC4;
                }
              else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
                bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );

            }
          else if ( s->isq_val == 3 ) // minimum value
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  c->s4.san[0] = aux[0];
                  memcpy ( c->s4.Tan, aux + 1, 4 );
                  //strcpy ( c->s4.Tan, aux + 1 );
                  climat_day_of_occurrence ( c->s4.yan, sizeof(c->s4.yan), s );
                  c->mask |= CLIMAT_SEC4;
                }
              else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
                bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
            }
        }
      else
        {
          if ( c->s2.TTT[0] == 0 )
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  c->s2.s[0] = aux[0];
                  memcpy ( c->s2.TTT, aux + 1, 4 );
                  //  strcpy ( c->s2.TTT, aux + 1 );
                  c->mask |= CLIMAT_SEC2;
                }
              else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
                bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
            }

        }
      break;

    case 118: // 0 12 118 . Maximum temperature at heigh specified, past 24 h
      if ( s->is_normal == 0 )
        {
          if ( c->s1.TxTxTx[0] == 0 )
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  c->s1.sx[0] = aux[0];
                  memcpy ( c->s1.TxTxTx, aux + 1, 4 );
                  //strcpy ( c->s1.TxTxTx, aux + 1 );
                  c->mask |= CLIMAT_SEC1;
                }
              else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
                bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
            }
        }
      else
        {
          if ( c->s2.TxTxTx[0] == 0 )
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  c->s2.sx[0] = aux[0];
                  memcpy ( c->s2.TxTxTx, aux + 1, 4 );
                  //strcpy ( c->s2.TxTxTx, aux + 1 );
                  c->mask |= CLIMAT_SEC2;
                }
              else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
                bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
            }
        }
      break;

    case 119: // 0 12 119 . Minimum temperature at heigh specified, past 24 h
      if ( s->is_normal == 0 )
        {
          if ( c->s1.TnTnTn[0] == 0 )
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  c->s1.sn[0] = aux[0];
                  memcpy ( c->s1.TnTnTn, aux + 1, 4 );
                  //strcpy ( c->s1.TnTnTn, aux + 1 );
                  c->mask |= CLIMAT_SEC1;
                }
              else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
                bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
            }
        }
      else
        {
          if ( c->s2.TnTnTn[0] == 0 )
            {
              if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
                {
                  c->s2.sn[0] = aux[0];
                  memcpy ( c->s2.TnTnTn, aux + 1, 4 );
                  //strcpy ( c->s2.TnTnTn, aux + 1 );
                  c->mask |= CLIMAT_SEC2;
                }
              else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
                bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );
            }
        }
      break;

    case 151: // 0 12 151 . Standard deviation of daily mean temperature
      // ststst are three digits, in tenths of degree
      if ( s->val < 0.0 || s->val >= 99.95 )
        {
          return 0;
        }
      snprintf ( aux, sizeof(aux), "%03d", ( int ) ( s->val * 10.0 + 0.5 ) );
      if ( s->is_normal == 0 )
        {
          snprintf ( c->s1.ststst, sizeof(c->s1.ststst), "%.3s", aux );
          c->mask |= CLIMAT_SEC1;
        }
      else
        {
          snprintf ( c->s2.ststst, sizeof(c->s2.ststst), "%.3s", aux );
          c->mask |= CLIMAT_SEC2;
        }
      break;

    case 152: // 0 12 152 . Highest daily mean temperature
      if ( s->a1 != NULL && s->a1->desc.x == 4 && s->a1->desc.y == 3 )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              c->s4.sx[0] = aux[0];
              memcpy ( c->s4.Txd, aux + 1, 4 );
              //strcpy ( c->s4.Txd, aux + 1 );
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );

          climat_day_of_occurrence ( c->s4.yx, sizeof(c->s4.yx), s );
          c->mask |= CLIMAT_SEC4;
        }
      break;

    case 153: // 0 12 153 . Lowest daily mean temperature
      if ( s->a1 != NULL && s->a1->desc.x == 4 && s->a1->desc.y == 3 )
        {
          if ( kelvin_to_snTTT ( aux, sizeof(aux), s->val ) )
            {
              c->s4.sn[0] = aux[0];
              memcpy ( c->s4.Tnd, aux + 1, 4 );
              //strcpy ( c->s4.Tnd, aux + 1 );
            }
          else if ( BUFR2TAC_DEBUG_LEVEL > 0 )
            bufr2tac_set_error ( s, 1, "climat_parse_x12()->kelvin_to_snTTT()", "Unspected parse problem" );

          climat_day_of_occurrence ( c->s4.yn, sizeof(c->s4.yn), s );
          c->mask |= CLIMAT_SEC4;
        }
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "climat_parse_x12()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int temp_parse_x12 ( const struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 12 (temperature)
  \param [in] t Pointer to struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x12 ( const struct temp_chunks *t, struct bufr2tac_subset_state *s )
{
  if ( t == NULL )
    {
      return 1;
    }

  switch ( s->a->desc.y )
    {
    case 101: // 0 12 101. Temperature/dry-bulb temperature (scale 2)
      if ( s->rep > 0 && s->r->n > 0 )
        {
          if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
            {
              s->r->raw[s->r->n - 1].T = MISSING_REAL;
            }
          else
            {
              s->r->raw[s->r->n - 1].T = s->val;
            }
        }
      break;

    case 103: // 0 12 103. Dew-point temperature (scale 2)
      if ( s->rep > 0 && s->r->n > 0 )
        {
          if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
            {
              s->r->raw[s->r->n - 1].Td = MISSING_REAL;
            }
          else
            {
              s->r->raw[s->r->n - 1].Td = s->val;
            }
        }
      break;

    default:
      if ( BUFR2TAC_DEBUG_LEVEL > 1 && (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "temp_parse_x12()", "Descriptor not parsed" );
      break;
    }

  return 0;
}
