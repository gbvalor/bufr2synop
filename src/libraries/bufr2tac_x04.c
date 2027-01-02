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
 \file bufr2tac_x04.c
 \brief decodes the descriptors with X = 04 (date and time)
 */
#include "bufr2tac_internal.h"

/*!
  \def MAX_TIME_DISPLACEMENT
  \brief Largest time displacement taken, in seconds. About ten years, so the difference of two fits in an int
*/
#define MAX_TIME_DISPLACEMENT (315360000LL)

/*!
  \fn static void set_time_displacement ( struct bufr2tac_subset_state *s, int unit )
  \brief Sets the latest time displacement, in seconds, from the value being parsed
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state, with \a ival and \a itmask already set
  \param [in] unit Seconds of the unit of \a ival

  A displacement out of any sense, only possible in a wrong BUFR, is taken as missing: in seconds it may not fit
  in an int.
*/
static void set_time_displacement ( struct bufr2tac_subset_state *s, int unit )
{
  long long int t = ( long long int ) s->ival * unit;

  if ( t > MAX_TIME_DISPLACEMENT || t < -MAX_TIME_DISPLACEMENT )
    {
      s->itmask |= DESCRIPTOR_VALUE_MISSING;
      t = 0;
    }
  s->itval = ( int ) t;
}

/*!
  \fn int time_period_duration ( const struct bufr2tac_subset_state *s )
  \brief Get time period duration in seconds from time displacement descriptors
  \param [in] s Pointer to struct \ref bufr2tac_subset_state
  \return -1 if no duration is computed, otherwise returns time duration in seconds
*/
int time_period_duration ( const struct bufr2tac_subset_state *s )
{
  if ( s->k_itval == ( s->k_jtval + 1 ) )
    {
      // two consecutive time period displacements
      if ( ( s->itmask & DESCRIPTOR_VALUE_MISSING ) == 0  &&
           ( s->jtmask & DESCRIPTOR_VALUE_MISSING ) == 0 )
        {
          return ( abs ( s->itval - s->jtval ) );
        }
      else if ( ( s->itmask & DESCRIPTOR_VALUE_MISSING )  &&
                ( s->jtmask & DESCRIPTOR_VALUE_MISSING ) )
        {
          return 0;
        }
      else if ( ( s->itmask & DESCRIPTOR_VALUE_MISSING ) == 0 &&
                ( s->jtmask & DESCRIPTOR_VALUE_MISSING ) )
        {
          return ( abs ( s->itval ) );
        }
      else if ( ( s->jtmask & DESCRIPTOR_VALUE_MISSING ) == 0 &&
                ( s->itmask & DESCRIPTOR_VALUE_MISSING ) )
        {
          return -1;
        }
    }

  // just a single time period displacement
  if ( ( s->itmask & DESCRIPTOR_VALUE_MISSING ) == 0 )
    {
      return ( abs ( s->itval ) );
    }
  else
    {
      return 0;
    }
}

/*!
  \fn int hour_rounded( const struct synop_chunks *syn )
  \brief Get the rounded hour from a date, as GG (xx:30 is rounded to xx)
  \param [in] syn Pointer to the \ref synop_chunks struct with extended date/time
  \return The rounded hour if >= 0, negative value if problems
*/
int hour_rounded ( const struct synop_chunks *syn )
{
  time_t t;
  struct tm tim;
  char aux[32];

  snprintf ( aux, sizeof (aux), "%s%s%s%s%s", syn->e.YYYY,syn->e.MM,syn->e.DD,syn->e.HH, syn->e.mm );
  memset ( &tim, 0, sizeof ( struct tm ) );
  if ( strlen ( aux ) == 12 )
    {
      strptime ( aux, "%Y%m%d%H%M", &tim );
      t = timegm ( &tim );
      // As GG in synop_YYYYMMDDHHmm_to_YYGG(), xx:30 is rounded to xx, so that the hour for the periods of
      // precipitation is the GG of the report
      t += 1799;
      gmtime_r ( &t, &tim );
      return tim.tm_hour;
    }
  else if ( syn->e.mm[0] == 0 && syn->e.HH[0] )
    {
      return atoi ( syn->e.HH );
    }
  else
    return -1;
}

/*!
  \fn int syn_parse_x04 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 04 (Date and time)
  \param [in,out] syn Pointer to a struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x04 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
{
  switch ( s->a->desc.y )
    {
    case 1: // 0 04 001 .Year
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      else if ( s->ival < 2000 || s->ival > 2050 )
        {
          bufr2tac_set_error ( s, 2, "syn_parse_x04()", "Bad year" );
          return 1;
        }
#endif
      snprintf ( syn->e.YYYY, sizeof(syn->e.YYYY), "%04d", s->ival );
      s->mask |= SUBSET_MASK_HAVE_YEAR;
      break;

    case 2: // 0 04 002 . Month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 1 || s->ival > 12 )
        {
          bufr2tac_set_error ( s, 2, "syn_parse_x04()", "Bad month" );
          return 1;
        }
#endif
      snprintf ( syn->e.MM, sizeof(syn->e.MM), "%02d", s->ival );
      s->mask |= SUBSET_MASK_HAVE_MONTH;
      break;

    case 3: // 0 04 003 . Day of month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 1 || s->ival > 31 )
        {
          bufr2tac_set_error ( s, 2, "syn_parse_x04()", "Bad day of month" );
          return 1;
        }
#endif
      snprintf ( syn->e.DD, sizeof(syn->e.DD), "%02d", s->ival );
      s->mask |= SUBSET_MASK_HAVE_DAY;
      break;

    case 4: // 0 04 004 . Hour
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 23 )
        {
          bufr2tac_set_error ( s, 2, "syn_parse_x04()", "Bad hour" );
          return 1;
        }
#endif
      snprintf ( syn->e.HH, sizeof(syn->e.HH), "%02d", s->ival );
      s->mask |= SUBSET_MASK_HAVE_HOUR;
      break;

    case 5: // 0 04 005 . Minute
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 59 )
        {
          bufr2tac_set_error ( s, 2, "syn_parse_x04()", "Bad minute" );
          return 1;
        }
#endif
      snprintf ( syn->e.mm, sizeof(syn->e.mm), "%02d", s->ival );
      s->mask |= SUBSET_MASK_HAVE_MINUTE;
      break;

    // store latest displacement in seconds
    case 23: // 0 04 023 . Time period of displacement (days)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          s->k_jtval = s->k_itval;
          s->jtval = s->itval;
          s->jtmask = s->itmask;
          s->k_itval = s->i;
          s->itmask = s->a->mask; // a missing displacement is not taken as a displacement of 0
          s->itval = 0;
          return 0;
        }
      s->k_jtval = s->k_itval;
      s->jtval = s->itval;
      s->jtmask = s->itmask;
      s->k_itval = s->i;
      s->itmask = s->a->mask;
      set_time_displacement ( s, 86400 );
      break;

    case 24: // 0 04 024 .  Time period of displacement (hours)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          s->k_jtval = s->k_itval;
          s->jtval = s->itval;
          s->jtmask = s->itmask;
          s->k_itval = s->i;
          s->itmask = s->a->mask; // a missing displacement is not taken as a displacement of 0
          s->itval = 0;
          return 0;
        }
      s->k_jtval = s->k_itval;
      s->jtval = s->itval;
      s->jtmask = s->itmask;
      s->k_itval = s->i;
      s->itmask = s->a->mask;
      set_time_displacement ( s, 3600 );
      break;

    case 25: // 0 04 025  Time period of displacement (minutes)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          s->k_jtval = s->k_itval;
          s->jtval = s->itval;
          s->jtmask = s->itmask;
          s->k_itval = s->i;
          s->itmask = s->a->mask; // a missing displacement is not taken as a displacement of 0
          s->itval = 0;
          return 0;
        }
      s->k_jtval = s->k_itval;
      s->jtval = s->itval;
      s->jtmask = s->itmask;
      s->k_itval = s->i;
      s->itmask = s->a->mask;
      set_time_displacement ( s, 60 );
      break;

    case 26: // 0 04 026 .  Time period of displacement (seconds)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          s->k_jtval = s->k_itval;
          s->jtval = s->itval;
          s->jtmask = s->itmask;
          s->k_itval = s->i;
          s->itmask = s->a->mask; // a missing displacement is not taken as a displacement of 0
          s->itval = 0;
          return 0;
        }
      s->k_jtval = s->k_itval;
      s->jtval = s->itval;
      s->jtmask = s->itmask;
      s->k_itval = s->i;
      s->itmask = s->a->mask;
      set_time_displacement ( s, 1 );
      break;

    default:
      if ( ( s->a->mask & DESCRIPTOR_VALUE_MISSING ) == 0 )
        bufr2tac_set_error ( s, 0, "syn_parse_x04()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int buoy_parse_x04 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 04 (Date and time)
  \param [in,out] b Pointer to a struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x04 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
{

  switch ( s->a->desc.y )
    {
    case 1: // 0 04 001 . Year
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 2000 || s->ival > 2050 )
        {
          bufr2tac_set_error ( s, 2, "buoy_parse_x04()", "Bad year" );
          return 1;
        }
#endif
      else if ( s->ival < 2000 || s->ival > 2050 )
        {
          bufr2tac_set_error ( s, 2, "buoy_parse_x04()", "Bad year" );
          return 1;
        }

      // the nominal reporting time is the time of observation, though a former date and time be given
      if ( b->e.YYYY[0] == 0 || s->isq_val == 25 )
        {
          snprintf ( b->e.YYYY, sizeof(b->e.YYYY), "%04d", s->ival );
        }
      if ( s->isq_val == 26 ) // time of last known position, for YYMMJ GGgg/ of Section 4
        {
          snprintf ( b->s4.J, sizeof(b->s4.J), "%d", s->ival % 10 );
        }
      s->mask |= SUBSET_MASK_HAVE_YEAR;
      break;

    case 2: // 0 04 002 . Month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 1 || s->ival > 12 )
        {
          bufr2tac_set_error ( s, 2, "buoy_parse_x04()", "Bad month" );
          return 1;
        }
#endif
      // the nominal reporting time is the time of observation, though a former date and time be given
      if ( b->e.MM[0] == 0 || s->isq_val == 25 )
        {
          snprintf ( b->e.MM, sizeof(b->e.MM), "%02d", s->ival );
        }
      if ( s->isq_val == 26 ) // time of last known position, for YYMMJ GGgg/ of Section 4
        {
          snprintf ( b->s4.MM, sizeof(b->s4.MM), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_MONTH;
      break;

    case 3: // 0 04 003 . Day of month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 1 || s->ival > 31 )
        {
          bufr2tac_set_error ( s, 2, "buoy_parse_x04()", "Bad day of month" );
          return 1;
        }
#endif
      // the nominal reporting time is the time of observation, though a former date and time be given
      if ( b->e.DD[0] == 0 || s->isq_val == 25 )
        {
          snprintf ( b->e.DD, sizeof(b->e.DD), "%02d", s->ival );
        }
      if ( s->isq_val == 26 ) // time of last known position, for YYMMJ GGgg/ of Section 4
        {
          snprintf ( b->s4.YY, sizeof(b->s4.YY), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_DAY;
      //snprintf ( b->s0.YY, sizeof(b->s0.YY), "%02d", (int) sq->sequence[is].val);
      break;

    case 4: // 0 04 004 . Hour
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 23 )
        {
          bufr2tac_set_error ( s, 2, "buoy_parse_x04()", "Bad hour" );
          return 1;
        }
#endif
      // the nominal reporting time is the time of observation, though a former date and time be given
      if ( b->e.HH[0] == 0 || s->isq_val == 25 )
        {
          snprintf ( b->e.HH, sizeof(b->e.HH), "%02d", s->ival );
        }
      if ( s->isq_val == 26 ) // time of last known position, for YYMMJ GGgg/ of Section 4
        {
          // GG in the first two figures of GGgg (bufr2tac_clean_buoy_chunks() leaves it filled with zeros)
          b->s4.GGgg[0] = '0' + ( s->ival / 10 ) % 10;
          b->s4.GGgg[1] = '0' + s->ival % 10;
        }
      s->mask |= SUBSET_MASK_HAVE_HOUR;
      //snprintf ( b->s0.GG, sizeof(b->s0.GG), "%02d", (int) sq->sequence[is].val);
      break;

    case 5: // 0 04 005 . Minute
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 59 )
        {
          bufr2tac_set_error ( s, 2, "buoy_parse_x04()", "Bad minute" );
          return 1;
        }
#endif
      // the nominal reporting time is the time of observation, though a former date and time be given
      if ( b->e.mm[0] == 0 || s->isq_val == 25 )
        {
          snprintf ( b->e.mm, sizeof(b->e.mm), "%02d", s->ival );
        }
      if ( s->isq_val == 26 ) // time of last known position, for YYMMJ GGgg/ of Section 4
        {
          // gg after GG (0 04 004 goes before 0 04 005)
          if ( b->s4.GGgg[0] && b->s4.GGgg[1] )
            {
              b->s4.GGgg[2] = '0' + ( s->ival / 10 ) % 10;
              b->s4.GGgg[3] = '0' + s->ival % 10;
              b->s4.GGgg[4] = 0;
            }
        }
      s->mask |= SUBSET_MASK_HAVE_MINUTE;
      break;

    // store latest displacement in seconds
    case 23: // 0 04 023 . Time period of displacement (days)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          s->k_jtval = s->k_itval;
          s->jtval = s->itval;
          s->k_itval = s->i;
          s->itval = 0;
          return 0;
        }
      s->k_jtval = s->k_itval;
      s->jtval = s->itval;
      s->k_itval = s->i;
      set_time_displacement ( s, 86400 );
      break;

    case 24: // 0 04 024 . Time period of displacement (hours)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          s->k_jtval = s->k_itval;
          s->jtval = s->itval;
          s->k_itval = s->i;
          s->itval = 0;
          return 0;
        }
      s->k_jtval = s->k_itval;
      s->jtval = s->itval;
      s->k_itval = s->i;
      set_time_displacement ( s, 3600 );
      break;

    case 25: // 0 04 025 . Time period of displacement (minutes)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          s->k_jtval = s->k_itval;
          s->jtval = s->itval;
          s->k_itval = s->i;
          s->itval = 0;
          return 0;
        }
      s->k_jtval = s->k_itval;
      s->jtval = s->itval;
      s->k_itval = s->i;
      set_time_displacement ( s, 60 );
      break;

    case 26: // 0 04 026 .  Time period of displacement (seconds)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          s->k_jtval = s->k_itval;
          s->jtval = s->itval;
          s->k_itval = s->i;
          s->itval = 0;
          return 0;
        }
      s->k_jtval = s->k_itval;
      s->jtval = s->itval;
      s->k_itval = s->i;
      set_time_displacement ( s, 1 );
      break;

    default:
      if (( s->a->mask & DESCRIPTOR_VALUE_MISSING ) == 0 )
        bufr2tac_set_error ( s, 0, "buoy_parse_x04()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn char * climat_day_of_occurrence ( char *target, size_t lmax, const struct bufr2tac_subset_state *s )
  \brief Sets the day of occurrence of an extreme of section 4 of a CLIMAT (yx, yn, yax, yan, yr, yfx)
  \param [out] target Pointer to string where result will be stored
  \param [in] lmax Maximum length of target buffer
  \param [in] s Pointer to struct \ref bufr2tac_subset_state with the day and the day of occurrence qualifier
  \return Pointer to target string

  If the extreme occurred on more than one day (0 08 053 = 1), 50 is added to the first day (Regulation
  71.6.1). If 0 08 053 is 0 or missing, the day is coded as it is. Day 0 ('no day', as the highest daily
  precipitation of a month without rain) is coded as //.
*/
char * climat_day_of_occurrence ( char *target, size_t lmax, const struct bufr2tac_subset_state *s )
{
  if ( s->day == 0 )
    {
      snprintf ( target, lmax, "//" );
      return target;
    }
  snprintf ( target, lmax, "%02d", ( s->more_days == 1 ) ? ( s->day + 50 ) % 100 : s->day );
  return target;
}

/*!
  \fn int climat_parse_x04 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 04 (Date and time)
  \param [in,out] c Pointer to a struct \ref climat_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int climat_parse_x04 ( struct climat_chunks *c, struct bufr2tac_subset_state *s )
{
  if ( c == NULL )
    {
      return 1;
    }


  switch ( s->a->desc.y )
    {
    case 1: // 0 04 001 .Year
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      else if ( c->e.YYYY[0] == '\0' )
        {
          // First year of the subset: year of the report
          if ( s->ival < 2000 || s->ival > 2050 )
            {
              bufr2tac_set_error ( s, 2, "climat_parse_x04()", "Bad year" );
              return 1;
            }
        }
      else if ( ( s->ival < 0 || s->ival > 99 ) && ( s->ival < 1800 || s->ival > 2050 ) )
        {
          // Following years are begin/end of reference (normal) periods. Some centres (e.g. EGRR, LTAA, SABM) code
          // them with two digits (61, 90, 91, 20), others with four (1961, 1990). Only the last two digits are used below
          bufr2tac_set_error ( s, 2, "climat_parse_x04()", "Bad year of reference period" );
          return 1;
        }
#endif

      if ( s->i && ( s->a1->desc.x == 4 ) && ( s->a1->desc.y == 1 ) )
        {
          // this is the final year of a normal period
          s->is_normal = 1;
          snprintf ( c->s2.YcYc, sizeof(c->s2.YcYc), "%02d", s->ival % 100 );
          // then we fill the begin from tatest descriptor
          // It may be missing, then it is given as //
          if ( ( s->a1->mask & DESCRIPTOR_VALUE_MISSING ) == 0 )
            {
              snprintf ( c->s2.YbYb, sizeof(c->s2.YbYb), "%02d", abs ( bufr2tac_value_to_int ( s->a1->val ) % 100 ) );
            }
        }
      else if ( c->e.YYYY[0] == '\0' )
        {
          snprintf ( c->e.YYYY, sizeof(c->e.YYYY), "%04d", s->ival );
          s->mask |= SUBSET_MASK_HAVE_YEAR;
          snprintf ( c->s0.JJJ, sizeof(c->s0.JJJ), "%03d", abs ( s->ival ) % 1000 );
          c->mask |= CLIMAT_SEC0;
        }
      break;

    case 2: // 0 04 002 . Month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 1 || s->ival > 12 )
        {
          bufr2tac_set_error ( s, 2, "climat_parse_x04()", "Bad month" );
          return 1;
        }
#endif
      snprintf ( c->e.MM, sizeof(c->e.MM), "%02d", s->ival );
      s->mask |= SUBSET_MASK_HAVE_MONTH;
      snprintf ( c->s0.MM, sizeof(c->s0.MM), "%02d", s->ival );
      c->mask |= CLIMAT_SEC0;
      break;

    case 3: // 0 04 003 . Day of month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
      // more_days is the 0 08 053 just before this day, if any, not the one of a previous extreme. A missing
      // one (-1) is not more than one day
      if ( s->a1 != NULL && s->a1->desc.x == 8 && s->a1->desc.y == 53 )
        {
          s->more_days = s->isq_val;
        }
      else
        {
          s->more_days = 0;
        }
      if ( s->ival == 0 )
        {
          // In a CLIMAT this is the day of occurrence of an extreme, not a day of the report.
          // Day 0 means 'no day' (e.g. highest daily precipitation = 0.0 when it did not rain in the month).
          // It is kept in s->day, so the day of occurrence is coded as //, not the day of the previous extreme
          s->day = 0;
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 1 || s->ival > 31 )
        {
          bufr2tac_set_error ( s, 2, "climat_parse_x04()", "Bad day of month" );
          return 1;
        }
#endif
      if ( c->e.DD[0] == 0 )
        {
          snprintf ( c->e.DD, sizeof(c->e.DD), "%02d", s->ival );
        }
      s->day = s->ival;
      s->mask |= SUBSET_MASK_HAVE_DAY;
      break;

    case 4: // 0 04 004 . Hour
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 23 )
        {
          bufr2tac_set_error ( s, 2, "climat_parse_x04()", "Bad hour" );
          return 1;
        }
#endif
      if ( c->e.HH[0] == 0 )
        {
          snprintf ( c->e.HH, sizeof(c->e.HH), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_HOUR;
      break;

    case 5: // 0 04 005 . Minute
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 59 )
        {
          bufr2tac_set_error ( s, 2, "climat_parse_x04()", "Bad minute" );
          return 1;
        }
#endif
      if ( c->e.mm[0] == 0 )
        {
          snprintf ( c->e.mm, sizeof(c->e.mm), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_MINUTE;
      break;

    case 22: // 0 04 022 . Num month. Case of sec2 with normals
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
      s->month = s->ival;
      break;

    case 23: // 0 04 023 . Num days in month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
      if ( s->nday == 0 )
        {
          s->nday = s->ival;
        }
      break;

    case 51: // 0 04 051 . Principal time of daily reading of maximum
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
      snprintf ( c->s4.GxGx, sizeof(c->s4.GxGx), "%02d", s->ival );
      s->mask |= CLIMAT_SEC4;
      break;

    case 52: // 0 04 052 . Principal time of daily reading of minimum
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
      snprintf ( c->s4.GnGn, sizeof(c->s4.GnGn), "%02d", s->ival );
      s->mask |= CLIMAT_SEC4;
      break;

    case 53: // 0 04 053 . Number of days with precipitation equal to or more than 1 mm
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
      if ( s->is_normal == 0 )
        {
          snprintf ( c->s1.nrnr, sizeof(c->s1.nrnr), "%02d", s->ival );
          s->mask |= CLIMAT_SEC1;
        }
      else
        {
          snprintf ( c->s2.nrnr, sizeof(c->s2.nrnr), "%02d", s->ival );
          s->mask |= CLIMAT_SEC2;
        }
      break;


    case 74: // 0 04 074 . (UTC - LST)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
      s->dift = s->ival;
      break;

    default:
      if ( ( s->a->mask & DESCRIPTOR_VALUE_MISSING ) == 0 )
        bufr2tac_set_error ( s, 0, "climat_parse_x04()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int temp_parse_x04 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 04 (Date and time)
  \param [in,out] t Pointer to a struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x04 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
{
  switch ( s->a->desc.y )
    {
    case 1: // 0 04 001 . Year
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 2000 || s->ival > 2050 )
        {
          bufr2tac_set_error ( s, 2, "temp_parse_x04()", "Bad year" );
          return 1;
        }
#endif
      if ( t->a.e.YYYY[0] == 0 )
        {
          snprintf ( t->a.e.YYYY, sizeof(t->a.e.YYYY), "%04d", s->ival );
          snprintf ( t->b.e.YYYY, sizeof(t->b.e.YYYY), "%04d", s->ival );
          snprintf ( t->c.e.YYYY, sizeof(t->c.e.YYYY), "%04d", s->ival );
          snprintf ( t->d.e.YYYY, sizeof(t->d.e.YYYY), "%04d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_YEAR;
      break;

    case 2: // 0 04 002 . Month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 1 || s->ival > 12 )
        {
          bufr2tac_set_error ( s, 2, "temp_parse_x04()", "Bad month" );
          return 1;
        }
#endif
      if ( t->a.e.MM[0] == 0 )
        {
          snprintf ( t->a.e.MM, sizeof(t->a.e.MM), "%02d", s->ival );
          snprintf ( t->b.e.MM, sizeof(t->b.e.MM), "%02d", s->ival );
          snprintf ( t->c.e.MM, sizeof(t->c.e.MM), "%02d", s->ival );
          snprintf ( t->d.e.MM, sizeof(t->d.e.MM), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_MONTH;
      break;

    case 3: // 0 04 003 . Day of month
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 1 || s->ival > 31 )
        {
          bufr2tac_set_error ( s, 2, "temp_parse_x04()", "Bad day of month" );
          return 1;
        }
#endif
      if ( t->a.e.DD[0] == 0 )
        {
          snprintf ( t->a.e.DD, sizeof(t->a.e.DD), "%02d", s->ival );
          snprintf ( t->b.e.DD, sizeof(t->b.e.DD), "%02d", s->ival );
          snprintf ( t->c.e.DD, sizeof(t->c.e.DD), "%02d", s->ival );
          snprintf ( t->d.e.DD, sizeof(t->d.e.DD), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_DAY;
      //snprintf ( t->s0.YY, sizeof(t->s0.YY), "%02d", (int) sq->sequence[is].val);
      break;

    case 4: // 0 04 004 . Hour
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 23 )
        {
          bufr2tac_set_error ( s, 2, "temp_parse_x04()", "Bad hour" );
          return 1;
        }
#endif
      if ( t->a.e.HH[0] == 0 )
        {
          snprintf ( t->a.e.HH, sizeof(t->a.e.HH), "%02d", s->ival );
          snprintf ( t->b.e.HH, sizeof(t->b.e.HH), "%02d", s->ival );
          snprintf ( t->c.e.HH, sizeof(t->c.e.HH), "%02d", s->ival );
          snprintf ( t->d.e.HH, sizeof(t->d.e.HH), "%02d", s->ival );
          snprintf ( t->a.s7.GG, sizeof(t->a.s7.GG), "%02d", s->ival );
          snprintf ( t->b.s7.GG, sizeof(t->b.s7.GG), "%02d", s->ival );
          snprintf ( t->c.s7.GG, sizeof(t->c.s7.GG), "%02d", s->ival );
          snprintf ( t->d.s7.GG, sizeof(t->d.s7.GG), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_HOUR;
      //snprintf ( t->s0.GG, sizeof(t->s0.GG), "%02d", (int) sq->sequence[is].val);
      break;

    case 5: // 0 04 005 . Minute
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 59 )
        {
          bufr2tac_set_error ( s, 2, "temp_parse_x04()", "Bad minute" );
          return 1;
        }
#endif
      if ( t->a.e.mm[0] == 0 )
        {
          snprintf ( t->a.e.mm, sizeof(t->a.e.mm), "%02d", s->ival );
          snprintf ( t->b.e.mm, sizeof(t->b.e.mm), "%02d", s->ival );
          snprintf ( t->c.e.mm, sizeof(t->c.e.mm), "%02d", s->ival );
          snprintf ( t->d.e.mm, sizeof(t->d.e.mm), "%02d", s->ival );
          snprintf ( t->a.s7.gg, sizeof(t->a.s7.gg), "%02d", s->ival );
          snprintf ( t->b.s7.gg, sizeof(t->b.s7.gg), "%02d", s->ival );
          snprintf ( t->c.s7.gg, sizeof(t->c.s7.gg), "%02d", s->ival );
          snprintf ( t->d.s7.gg, sizeof(t->d.s7.gg), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_MINUTE;
      break;

    case 6: // 0 04 006 . Second
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
      if ( s->ival < 0 || s->ival > 59 )
        {
          bufr2tac_set_error ( s, 2, "temp_parse_x04()", "Bad second" );
          return 1;
        }
#endif
      if ( t->a.e.ss[0] == 0 )
        {
          snprintf ( t->a.e.ss, sizeof(t->a.e.ss), "%02d", s->ival );
          snprintf ( t->b.e.ss, sizeof(t->b.e.ss), "%02d", s->ival );
          snprintf ( t->c.e.ss, sizeof(t->c.e.ss), "%02d", s->ival );
          snprintf ( t->d.e.ss, sizeof(t->d.e.ss), "%02d", s->ival );
        }
      s->mask |= SUBSET_MASK_HAVE_SECOND;
      break;

    case 86: // 0 04 086 . Long time period or displacement (since launch time)

      // s->rep is used to check what type of point we are dealing from
      // see repliator 0 31 001 and 0 31 002 to understand it better
      // Because this is the first descriptor in a sequence for a point, we use this
      // descriptor to set properly the current index
      if ( s->rep > 0 )
        {
          // case of Temperature, humidty ... point
          if ( ( int ) s->r->n < s->rep )
            {
              // Because of there are bufr reports with a lot of not significant points
              // we only collect the first one and significant points, i.e. those that flags are non zero
              // When flags are zero we just overwrite points
              if ( s->r->n < ( RAW_TEMP_NMAX_POINTS ) &&
                   ( s->r->n == 0 || s->r->raw[s->r->n - 1].flags ) )
                {
                  s->r->n += 1; // Here we update the index
                }
            }
          s->r->raw[s->r->n - 1].dt = s->ival;
        }
      else
        {
          // case of wind shear point
          if ( ( int ) s->w->n < s->itval )
            {
              s->w->n += 1;
            }
          s->w->raw[s->w->n - 1].dt = s->ival;
        }
      break;

    default:
      if ( ( s->a->mask & DESCRIPTOR_VALUE_MISSING ) == 0 )
        bufr2tac_set_error ( s, 0, "temp_parse_x04()", "Descriptor not parsed" );
      break;
    }
  return 0;
}
