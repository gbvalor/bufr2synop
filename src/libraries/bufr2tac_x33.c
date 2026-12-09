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
 \file bufr2tac_x33.c
 \brief decodes the descriptors with X = 33 (Quality data)
*/
#include "bufr2tac_internal.h"

/*!
  \fn int buoy_parse_x33 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 33 (Quality data)
  \param [in,out] b Pointer to a struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x33 ( struct buoy_chunks *b, struct bufr2tac_subset_state *s )
{
  // Code table 3334 (Ql, Qt, Qd): 0 not checked, 1 good, 2 inconsistent, 3 doubtful, 4 wrong, 5 changed.
  // BUFR code tables use other figures, so they are translated, never copied
  // 0 33 020: 0 good, 1 inconsistent, 2 doubtful, 3 wrong, 4 not checked, 5 changed, 6 estimated
  static const char *q020_to_3334[] = { "1", "2", "3", "4", "0", "5" };

  if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
    return 0;


  switch ( s->a->desc.y )
    {
    case 20: // 0 33 020. Quality control indication of following value
      // 6 (estimated) has no figure in code table 3334
      if ( s->ival >= 0 && s->ival <= 5 )
        {
          snprintf ( b->s0.Qt, sizeof(b->s0.Qt), "%s", q020_to_3334[s->ival] );
          b->mask |= BUOY_SEC1;
        }
      break;

    case 21: // 0 33 021. Quality of following value
      // Not taken as QP of group 1QPQ2QTWQ4: no BUOY sequence of Table D has it, so the following value
      // need not be the pressure
      break;

    case 22: // 0 33 022. Quality of buoy satellite transmission: 0 good, 1 dubious
      if ( s->ival == 0 || s->ival == 1 )
        {
          // QN of group 2QNQLQAQz, code table 3313 has the same figures
          snprintf ( b->s4.QN, sizeof(b->s4.QN), "%d", s->ival );
          b->mask |= BUOY_SEC4;
        }
      if ( s->ival == 0 )
        {
          // good -> 1 (data good) of code table 3334
          if ( b->s0.Qt[0] == 0 )
            snprintf ( b->s0.Qt, sizeof(b->s0.Qt), "1" );
          if ( b->s1.Qd[0] == 0 )
            snprintf ( b->s1.Qd, sizeof(b->s1.Qd), "1" );
          if ( b->s2.Qd[0] == 0 )
            snprintf ( b->s2.Qd, sizeof(b->s2.Qd), "1" );
        }
      else if ( s->ival == 1 )
        {
          // dubious -> 3 (data doubtful) of code table 3334
          if ( b->s0.Qt[0] == 0 )
            snprintf ( b->s0.Qt, sizeof(b->s0.Qt), "3" );
          if ( b->s1.Qd[0] == 0 )
            snprintf ( b->s1.Qd, sizeof(b->s1.Qd), "3" );
          if ( b->s2.Qd[0] == 0 )
            snprintf ( b->s2.Qd, sizeof(b->s2.Qd), "3" );
        }
      break;

    case 23: // 0 33 023 . Quality of buoy location: 0 reliable, 1 latest known, 2 dubious
      if ( s->ival >= 0 && s->ival <= 2 )
        {
          // Ql of group 6QlQtQA/ is code table 3334: reliable -> 1 (data good). Latest known (no location
          // over this pass) and dubious -> 3 (data doubtful)
          snprintf ( b->s0.Ql, sizeof(b->s0.Ql), "%s", s->ival == 0 ? "1" : "3" );
          // QL of group 2QNQLQAQz, code table 3311 has the same figures. QL = 2 requires the second solution
          // in QcLaLaLaLaLa LoLoLoLoLoLo of Section 4 (Regulation 18.6.4 (c)), which BUFR does not give: QL is
          // then '/', the dubious location is still in Ql = 3
          snprintf ( b->s4.QL, sizeof(b->s4.QL), "%s", s->ival == 2 ? "/" : ( s->ival == 1 ? "1" : "0" ) );
          b->mask |= BUOY_SEC4;
        }
      break;

    case 27: // 0 33 027. Location quality class (range of radius of 66% confidence)
      // Code table 3302 has the same figures 0 to 3. 4 (radius =< 100 m) is also radius < 250 m, that is 3.
      // 5 and 6 are reserved
      if ( s->ival >= 0 && s->ival <= 4 )
        {
          snprintf ( b->s0.QA, sizeof(b->s0.QA), "%d", s->ival == 4 ? 3 : s->ival );
          // QA of group 2QNQLQAQz
          snprintf ( b->s4.QA, sizeof(b->s4.QA), "%d", s->ival == 4 ? 3 : s->ival );
          b->mask |= BUOY_SEC4;
        }
      break;

    default:
      if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "syn_parse_x33()", "Descriptor not parsed" );
      break;
    }
  return 0;
}

/*!
  \fn int temp_parse_x33 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 33 (Quality data)
  \param [in,out] t Pointer to a struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 on success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x33 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
{

  switch ( s->a->desc.y )
    {
    case 24: // 0 33 024. Station elevation quality mark (for mobile stations)
      if ( s->a->mask & DESCRIPTOR_VALUE_MISSING )
        {
          strcpy ( t->a.s1.im, "/" );
          strcpy ( t->b.s1.im, "/" );
          strcpy ( t->c.s1.im, "/" );
          strcpy ( t->d.s1.im, "/" );
          return 0;
        }

      // code table 1845 has the same figures 1 to 8 as 0 33 024 (0 and 9 to 14 are reserved)
      if ( s->ival >= 1 && s->ival <= 8 )
        {
          snprintf ( t->a.s1.im, sizeof(t->a.s1.im), "%d", s->ival );
          snprintf ( t->b.s1.im, sizeof(t->b.s1.im), "%d", s->ival );
          snprintf ( t->c.s1.im, sizeof(t->c.s1.im), "%d", s->ival );
          snprintf ( t->d.s1.im, sizeof(t->d.s1.im), "%d", s->ival );
        }
      else
        {
          strcpy ( t->a.s1.im, "/" );
          strcpy ( t->b.s1.im, "/" );
          strcpy ( t->c.s1.im, "/" );
          strcpy ( t->d.s1.im, "/" );
        }
      break;  
    default:
      if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0 ) 
        bufr2tac_set_error ( s, 0, "temp_parse_x33()", "Descriptor not parsed" );
      break;
    }
  return 0;
}
