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
 \file bufr2tac_print_buoy.c
 \brief file with the code to print the results for buoy reports
 */
#include "bufr2tac_internal.h"

/*!
  \fn size_t print_buoy_sec0 (char **sec0, size_t lmax, const struct buoy_chunks *b)
  \brief Prints the buoy section 0 (identification and basic data)
  \param [in,out] sec0 Pointer to the pointer where to print section
  \param [in] lmax Maximum length permitted
  \param [in] b Pointer to a struct \ref buoy_chunks where the parse results are set
  \return Number of characters written
*/
size_t print_buoy_sec0 ( char **sec0, size_t lmax, const struct buoy_chunks *b )
{
  size_t used = 0;
  char *c = *sec0;

  used += snprintf_append ( c, used, lmax, "%s%s%s%s%s", b->e.YYYY, b->e.MM, b->e.DD, b->e.HH, b->e.mm );

  // Print type
  used += snprintf_append ( c, used, lmax, " %s%s", b->s0.MiMi, b->s0.MjMj );

  if ( b->s0.A1[0] && b->s0.bw[0] && b->s0.nbnbnb[0] )
    {
      used += snprintf_append ( c, used, lmax, " %s%s%s", b->s0.A1, b->s0.bw, b->s0.nbnbnb );
    }
  else if ( b->s0.D_D[0] )
    {
      used += snprintf_append ( c, used, lmax, " %s", b->s0.D_D );
    }


  used += snprintf_append ( c, used, lmax, " %s%s%s", b->s0.YY, b->s0.MM, b->s0.J );

  if ( b->s0.iw[0] )
    {
      used += snprintf_append ( c, used, lmax, " %s%s%s", b->s0.GG, b->s0.gg, b->s0.iw );
    }
  else
    {
      used += snprintf_append ( c, used, lmax, " %s%s/", b->s0.GG, b->s0.gg );
    }

  used += snprintf_append ( c, used, lmax, " %s%s", b->s0.Qc, b->s0.LaLaLaLaLa );


  used += snprintf_append ( c, used, lmax, " %s", b->s0.LoLoLoLoLoLo );

  if ( b->s0.QA[0] || b->s0.Ql[0] || b->s0.Qt[0] )
    {
      if ( b->s0.Ql[0] )
        {
          used += snprintf_append ( c, used, lmax,  " 6%s", b->s0.Ql );
        }
      else
        {
          used += snprintf_append ( c, used, lmax, " 6/" );
        }

      if ( b->s0.Qt[0] )
        {
          used += snprintf_append ( c, used, lmax, "%s", b->s0.Qt );
        }
      else
        {
          used += snprintf_append ( c, used, lmax,  "/" );
        }

      if ( b->s0.QA[0] )
        {
          used += snprintf_append ( c, used, lmax,  "%s/", b->s0.QA );
        }
      else
        {
          used += snprintf_append ( c, used, lmax, "//" );
        }
    }

  *sec0 = c + used;
  return used;
}


/*!
  \fn size_t print_buoy_sec1 (char **sec1, size_t lmax, struct buoy_chunks *b)
  \brief Prints the buoy section 1 (meteorological data)
  \param [in,out] sec1 Pointer to the pointer where to print section
  \param [in] lmax Maximum length permitted
  \param [in,out] b Pointer to a struct \ref buoy_chunks where the parse results are set
  \return Number of characters written
*/
size_t print_buoy_sec1 ( char **sec1, size_t lmax, struct buoy_chunks *b )
{
  size_t used = 0;
  char *c = *sec1;

  if ( b->mask & BUOY_SEC1 )
    {
      // 111QdQx
      used += snprintf_append ( c, used, lmax," 111" );

      if ( b->s1.Qd[0] )
        {
          used += snprintf_append ( c, used, lmax,"%s", b->s1.Qd );
        }
      else
        {
          used += snprintf_append ( c, used, lmax,"/" );
        }

      if ( b->s1.Qx[0] )
        {
          used += snprintf_append ( c, used, lmax,"%s", b->s1.Qx );
        }
      else
        {
          used += snprintf_append ( c, used, lmax,"/" );
        }

      // 0ddff
      if ( b->s1.dd[0] || b->s1.ff[0] )
        {
          used += snprintf_append ( c, used, lmax, " 0" );
          if ( b->s1.dd[0] )
            {
              used += snprintf_append ( c, used, lmax, "%s", b->s1.dd );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, "//" );
            }

          if ( b->s1.ff[0] )
            {
              used += snprintf_append ( c, used, lmax, "%s", b->s1.ff );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, "//" );
            }
        }

      // 1snTTT
      if ( b->s1.TTT[0] )
        {
          used += snprintf_append ( c, used, lmax, " 1%s%s", b->s1.sn1, b->s1.TTT );
        }

      // 2snTdTdTd or 29UUU, as in SYNOP (Regulation 12.2.3.3.1)
      if ( b->s1.TdTdTd[0] )
        {
          used += snprintf_append ( c, used, lmax, " 2%s%s", b->s1.sn2, b->s1.TdTdTd );
        }
      else if ( b->s1.UUU[0] )
        {
          used += snprintf_append ( c, used, lmax, " 29%s", b->s1.UUU );
        }

      // 3PoPoPoPo
      if ( b->s1.PoPoPoPo[0] )
        {
          used += snprintf_append ( c, used, lmax, " 3%s", b->s1.PoPoPoPo );
        }

      // printf 4PPPP
      if ( b->s1.PPPP[0] )
        {
          used += snprintf_append ( c, used, lmax, " 4%s", b->s1.PPPP );
        }

      // printf 5appp
      if ( b->s1.a[0] || b->s1.ppp[0] )
        {
          if ( b->s1.a[0] == 0 )
            {
              b->s1.a[0] = '/';
            }
          if ( b->s1.ppp[0] == 0 )
            {
              strcpy ( b->s1.ppp, "///" );
            }
          used += snprintf_append ( c, used, lmax, " 5%s%s", b->s1.a, b->s1.ppp );
        }
    }

  *sec1 = c + used;
  return used;
}

/*!
  \fn size_t print_buoy_sec2 (char **sec2, size_t lmax, const struct buoy_chunks *b)
  \brief Prints the buoy section 2 (sea data)
  \param [in,out] sec2 Pointer to the pointer where to print section
  \param [in] lmax Maximum length permitted
  \param [in] b Pointer to a struct \ref buoy_chunks where the parse results are set
  \return Number of characters written
*/
size_t print_buoy_sec2 ( char **sec2, size_t lmax, const struct buoy_chunks *b )
{
  size_t used = 0;
  char *c = *sec2;

  if ( b->mask & BUOY_SEC2 )
    {
      // 222QdQx
      used += snprintf_append ( c, used, lmax," 222" );

      if ( b->s2.Qd[0] )
        {
          used += snprintf_append ( c, used, lmax,"%s", b->s2.Qd );
        }
      else
        {
          used += snprintf_append ( c, used, lmax,"/" );
        }

      if ( b->s2.Qx[0] )
        {
          used += snprintf_append ( c, used, lmax,"%s", b->s2.Qx );
        }
      else
        {
          used += snprintf_append ( c, used, lmax,"/" );
        }

      // 0snTwTwTw
      if ( b->s2.TwTwTw[0] )
        {
          used += snprintf_append ( c, used, lmax, " 0%s%s", b->s2.sn, b->s2.TwTwTw );
        }

      // 1PwaPwaHwaHwa
      if ( b->s2.PwaPwa[0] || b->s2.HwaHwa[0] )
        {
          used += snprintf_append ( c, used, lmax, " 1" );
          if ( b->s2.PwaPwa[0] )
            {
              used += snprintf_append ( c, used, lmax,"%s", b->s2.PwaPwa );
            }
          else
            {
              used += snprintf_append ( c, used, lmax,"//" );
            }

          if ( b->s2.HwaHwa[0] )
            {
              used += snprintf_append ( c, used, lmax,"%s", b->s2.HwaHwa );
            }
          else
            {
              used += snprintf_append ( c, used, lmax,"//" );
            }
        }

      // 20PwaPwaPwa
      if ( b->s2.PwaPwaPwa[0] )
        {
          used += snprintf_append ( c, used, lmax, " 20%s", b->s2.PwaPwaPwa );
        }

      // 21HwaHwaHwa
      if ( b->s2.HwaHwaHwa[0] )
        {
          used += snprintf_append ( c, used, lmax, " 21%s", b->s2.HwaHwaHwa );
        }


    }

  *sec2 = c + used;
  return used;
}

/*!
  \fn size_t print_buoy_sec3 (char **sec3, size_t lmax, const struct buoy_chunks *b)
  \brief Prints the buoy section 3 (oceanographic data - temperature and salinity profiles)
  \param [in,out] sec3 Pointer to the pointer where to print section
  \param [in] lmax Maximum length permitted
  \param [in] b Pointer to a struct \ref buoy_chunks where the parse results are set
  \return Number of characters written
*/
size_t print_buoy_sec3 ( char **sec3, size_t lmax, const struct buoy_chunks *b )
{
  size_t used = 0;
  char *c = *sec3;
  size_t l;
  int n1 = 0, n2 = 0; // levels with data of temperature and salinity, and of current

  // Levels without data (no zzzz) are skipped, as the first ones are often empty in BUFR. Without any level
  // there is no Section 3 (Regulation 18.5)
  for ( l = 0; l < 32; l++ )
    {
      if ( b->s3.l1[l].zzzz[0] )
        n1++;
      if ( b->s3.l2[l].zzzz[0] )
        n2++;
    }

  if ( ( b->mask & BUOY_SEC3 ) && ( n1 || n2 ) )
    {
      used += snprintf_append ( c, used, lmax, " 333%s%s", b->s3.Qd1, b->s3.Qd2 );

      // check if has 8887k2
      n1 = 0;
      for ( l = 0; l < 32; l++ )
        {
          if ( b->s3.l1[l].zzzz[0] == 0 )
            continue;
          if ( n1++ == 0 )
            {
              used += snprintf_append ( c, used, lmax, " 8887%s", b->s3.k2 );
            }
          used += snprintf_append ( c, used, lmax,  " 2%s", b->s3.l1[l].zzzz );

          if ( b->s3.l1[l].TTTT[0] )
            {
              used += snprintf_append ( c, used, lmax,  " 3%s", b->s3.l1[l].TTTT );
            }

          if ( b->s3.l1[l].SSSS[0] )
            {
              used += snprintf_append ( c, used, lmax,  " 4%s", b->s3.l1[l].SSSS );
            }
        }

      n2 = 0;
      for ( l = 0; l < 32; l++ )
        {
          if ( b->s3.l2[l].zzzz[0] == 0 )
            continue;
          if ( n2++ == 0 )
            {
              used += snprintf_append ( c, used, lmax, " 66%s9%s", b->s3.k6, b->s3.k3 );
            }
          used += snprintf_append ( c, used, lmax,  " 2%s", b->s3.l2[l].zzzz );

          if ( b->s3.l2[l].dd[0] || b->s3.l2[l].ccc[0] )
            {
              if ( b->s3.l2[l].dd[0] )
                {
                  used += snprintf_append ( c, used, lmax,  " %s", b->s3.l2[l].dd );
                }
              else
                {
                  used += snprintf_append ( c, used, lmax,  " //" );
                }
              if ( b->s3.l2[l].ccc[0] )
                {
                  used += snprintf_append ( c, used, lmax,  "%s", b->s3.l2[l].ccc );
                }
              else
                {
                  used += snprintf_append ( c, used, lmax,  "///" );
                }
            }
        }
    }

  *sec3 = c + used;
  return used;
}

/*!
  \fn size_t print_buoy_sec4 ( char **sec4, size_t lmax, const struct buoy_chunks *b )
  \brief Prints the section 4 of a buoy report
  \param [in,out] sec4 Pointer to a pointer of string with the result
  \param [in] lmax Maximum length permitted
  \param [in] b Pointer to a struct \ref buoy_chunks where the parsed values are
  \return Number of characters written

  The groups are included as data are available (Regulation 18.6.1)
*/
size_t print_buoy_sec4 ( char **sec4, size_t lmax, const struct buoy_chunks *b )
{
  size_t used = 0;
  char *c = *sec4;
  // QL = 1 and the time of the last known position complete
  int last_position = ( strcmp ( b->s4.QL, "1" ) == 0 && strlen ( b->s4.YY ) == 2 && strlen ( b->s4.MM ) == 2 &&
                        strlen ( b->s4.J ) == 1 && strlen ( b->s4.GGgg ) == 4 );

  // no 444 without groups, as with only a detached drogue
  if ( ( b->mask & BUOY_SEC4 ) && ( b->s4.QN[0] || b->s4.QL[0] || b->s4.QA[0] || b->s4.XtXt[0] ||
                                    ( b->s4.ZdZdZd[0] && b->s4.drogue_detached == 0 ) ) )
    {
      used += snprintf_append ( c, used, lmax, " 444" );

      // 2QNQLQAQz, Qz is not given in BUFR
      if ( b->s4.QN[0] || b->s4.QL[0] || b->s4.QA[0] )
        {
          used += snprintf_append ( c, used, lmax, " 2%s%s%s/", b->s4.QN[0] ? b->s4.QN : "/",
                                    b->s4.QL[0] ? b->s4.QL : "/", b->s4.QA[0] ? b->s4.QA : "/" );
        }

      // QL = 1 (the position of Section 0 is the latest known): YYMMJ GGgg/ with the time of that position,
      // and later 7VBVBdBdB with the drift there (Regulations 18.6.4 (b), 18.6.7 and 18.6.12)
      if ( last_position )
        {
          used += snprintf_append ( c, used, lmax, " %s%s%s %s/", b->s4.YY, b->s4.MM, b->s4.J, b->s4.GGgg );
        }

      // 5BtBtXtXt, only when the type of drogue is known
      if ( b->s4.XtXt[0] )
        {
          used += snprintf_append ( c, used, lmax, " 5%s%s", b->s4.BtBt[0] ? b->s4.BtBt : "//", b->s4.XtXt );
        }

      if ( last_position )
        {
          used += snprintf_append ( c, used, lmax, " 7%s%s", b->s4.VBVB[0] ? b->s4.VBVB : "//",
                                    b->s4.dBdB[0] ? b->s4.dBdB : "//" );
        }

      // 9/ZdZdZd, not with a detached drogue
      if ( b->s4.ZdZdZd[0] && b->s4.drogue_detached == 0 )
        {
          used += snprintf_append ( c, used, lmax, " 9/%s", b->s4.ZdZdZd );
        }
    }

  *sec4 = c + used;
  return used;
}

/*!
 *  \fn size_t print_buoy_wigos_id ( char **wid,  size_t lmax, const struct buoy_chunks *b )
 *  \brief Prints a WIGOS identifier in a buoy report
 *  \param [in,out] wid Pointer to the pointer where to print WIGOS ID
 *  \param [in] lmax Maximum length permitted
 *  \param [in] b Pointer to a struct \ref buoy_chunks with WIGOS identifier data
 *  \return Number of characters written
 */
size_t print_buoy_wigos_id ( char **wid,  size_t lmax, const struct buoy_chunks *b )
{
  char aux[40];
  size_t used = 0;
  char sep = '|';

  if ( b->wid.series == 0 && b->wid.issuer == 0 && b->wid.issue == 0 && b->wid.local_id[0] == '\0' )
    snprintf ( aux, sizeof(aux), "0-0-0-MISSING" );
  else
    snprintf ( aux, sizeof(aux), "%d-%d-%d-%s", b->wid.series, b->wid.issuer, b->wid.issue, b->wid.local_id );

  used = snprintf ( *wid, lmax, "%-32s%c", aux, sep );
  *wid += used;
  return used;
}


/*!
 \fn int print_buoy_report(struct metreport *m )
 \brief Prints a complete buoy report into the alphanum string
 \param [in,out] m Pointer to struct \ref metreport where are both target and source
 \return 0 if OK, 1 otherwise
*/
int print_buoy_report ( struct metreport *m )
{
  if (m == NULL)
    {
      return 1; // No buoy report to print
    }
  char *c = & ( m->alphanum[0] );
  size_t used = 0;
  size_t lmax = sizeof ( m->alphanum );
  struct buoy_chunks *b = &m->buoy;

  // Needs time extension
  if ( b->e.YYYY[0] == 0  || b->e.YYYY[0] == '0' )
    {
      return 1;
    }

  if ( m->print_mask & PRINT_BITMASK_WIGOS )
    {
      used += print_wigos_id ( &c, lmax, m );
    }

  if ( m->print_mask & PRINT_BITMASK_GEO )
    {
      used += print_geo ( &c, lmax, m );
    }

  // The length of section 0 is added to used, so that the following sections do not write beyond the end
  // of m->alphanum
  used += print_buoy_sec0 ( &c, lmax - used, b );

  if ( b->mask & ( BUOY_SEC1 | BUOY_SEC2 | BUOY_SEC3 ) )
    {
      used += print_buoy_sec1 ( &c, lmax - used, b );

      used += print_buoy_sec2 ( &c, lmax - used, b );

      used += print_buoy_sec3 ( &c, lmax - used, b );

      used += print_buoy_sec4 ( &c, lmax - used, b );
    }
  else
    {
      size_t n = snprintf_append ( c, 0, lmax - used, " NIL" );
      c += n;
      used += n;
    }
  snprintf ( c, lmax - used - 1, "=" );

  return 0;
}


