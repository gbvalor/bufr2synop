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
 \file bufr2tac_print.c
 \brief file with the code to print the results
 */
#include "bufr2tac_internal.h"

/*!
  \fn size_t print_synop_sec0 (char **sec0, size_t lmax, const struct synop_chunks *syn)
  \brief Prints the synop section 0 (header)
  \param [in,out] sec0 Pointer to the output buffer where section 0 will be written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in] syn Pointer to struct \ref synop_chunks where the parse results are set
  \return Number of characters written to the buffer
*/
size_t print_synop_sec0 ( char **sec0, size_t lmax, const struct synop_chunks *syn )
{
  char *c = *sec0;
  size_t used = 0;
  int set_id = 0;

  used += snprintf_append ( c, used, lmax,  "%s%s%s%s%s", syn->e.YYYY, syn->e.MM, syn->e.DD, syn->e.HH, syn->e.mm );

  // Print type
  used += snprintf_append ( c, used, lmax,    " %s%s", syn->s0.MiMi, syn->s0.MjMj );

  if ( syn->s0.D_D[0] )
    {
      used += snprintf_append ( c, used, lmax,  " %s", syn->s0.D_D );
      set_id = 1;
    }
  else if ( syn->s0.A1[0] && syn->s0.bw[0] && syn->s0.nbnbnb[0] )
    {
      used += snprintf_append ( c, used, lmax,  " %s%s%s", syn->s0.A1, syn->s0.bw, syn->s0.nbnbnb );
      set_id = 1;
    }


  // print YYGGiw
  used += snprintf_append ( c, used, lmax, " %s%s%s", syn->s0.YY, syn->s0.GG, syn->s0.iw );

  // print IIiii
  if ( set_id == 0 && syn->s0.II[0] )
    {
      used += snprintf_append ( c, used, lmax, " %s%s", syn->s0.II, syn->s0.iii );
    }
  else
    {
      if ( syn->s0.LaLaLa[0] )
        {
          used += snprintf_append ( c, used, lmax, " 99%s", syn->s0.LaLaLa );
        }
      else
        {
          used += snprintf_append ( c, used, lmax, " 99///" );
        }

      if ( syn->s0.Qc[0] && syn->s0.LoLoLoLo[0] )
        {
          used += snprintf_append ( c, used, lmax, " %s%s", syn->s0.Qc, syn->s0.LoLoLoLo );
        }
      else
        {
          used += snprintf_append ( c, used, lmax, " /////" );
        }
    }

  if ( strcmp ( syn->s0.MiMi, "OO" ) == 0 )
    {
      if ( syn->s0.MMM[0] && syn->s0.Ula[0] && syn->s0.Ulo[0] )
        {
          used += snprintf_append ( c, used, lmax, " %s%s%s", syn->s0.MMM, syn->s0.Ula, syn->s0.Ulo );
        }
      if ( syn->s0.h0h0h0h0[0] )
        {
          used += snprintf_append ( c, used, lmax, " %s%s", syn->s0.h0h0h0h0, syn->s0.im );
        }

    }

  *sec0 = c + used;
  return used;
}

/*!
  \fn size_t print_synop_sec1 (char **sec1, size_t lmax, struct synop_chunks *syn)
  \brief Prints the synop section 1
  \param [in,out] sec1 Pointer to the output buffer where section 1 will be written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in] syn Pointer to struct \ref synop_chunks where the parse results are set
  \return Number of characters written to the buffer
*/
size_t print_synop_sec1 ( char **sec1, size_t lmax, struct synop_chunks *syn )
{
  char *c = *sec1;
  size_t used = 0;

  // iRixhVV and Nddff are mandatory (FM 12, FM 13 and FM 14), so they are printed even when
  // there are no other data of section 1, with '/' for the items not known
  used += snprintf_append ( c, used, lmax, " %s%s%s%s", syn->s1.ir, syn->s1.ix, syn->s1.h, syn->s1.VV );
  used += snprintf_append ( c, used, lmax, " %s%s%s", syn->s1.N, syn->s1.dd, syn->s1.ff );

  if ( syn->mask & SYNOP_SEC1 )
    {
      if ( strlen ( syn->s1.fff ) )
        {
          used += snprintf_append ( c, used, lmax, " 00%s", syn->s1.fff );
        }

      // printf 1snTTT

      if ( syn->s1.TTT[0] )
        {
          used += snprintf_append ( c, used, lmax, " 1%s%s", syn->s1.sn1, syn->s1.TTT );
        }

      // printf 2snTdTdTd or 29UUU
      if ( syn->s1.TdTdTd[0] )
        {
          used += snprintf_append ( c, used, lmax, " 2%s%s", syn->s1.sn2, syn->s1.TdTdTd );
        }
      else if ( syn->s1.UUU[0] )
        {
          used += snprintf_append ( c, used, lmax, " 29%s", syn->s1.UUU );
        }
      else if ( BUFR2TAC_PRINT_BITMASK & PRINT_BITMASK_SYNOP_AIR_DEWPOINT )
        {
          used += snprintf_append ( c, used, lmax, " 2////" );
        } 

      // printf 3PoPoPoPo
      if ( syn->s1.PoPoPoPo[0] )
        {
          used += snprintf_append ( c, used, lmax, " 3%s", syn->s1.PoPoPoPo );
        }
      else if ( BUFR2TAC_PRINT_BITMASK & PRINT_BITMASK_SYNOP_STATION_PRESSURE )
        {
          used += snprintf_append ( c, used, lmax, " 3////" );
        }

      // printf 4PPPP or 4a3hhh
      if ( syn->s1.PPPP[0] )
        {
          used += snprintf_append ( c, used, lmax, " 4%s", syn->s1.PPPP );
        }
      else if ( syn->s1.hhh[0] )
        {
          if ( syn->s1.a3[0] == 0 )
            {
              syn->s1.a3[0] = '/';
            }
          used += snprintf_append ( c, used, lmax, " 4%s%s", syn->s1.a3, syn->s1.hhh );
        }
      else if ( BUFR2TAC_PRINT_BITMASK & PRINT_BITMASK_SYNOP_AIR_PRESSURE )
        {
          used += snprintf_append ( c, used, lmax, " 4////" );
        }

      // printf 5appp
      if ( syn->s1.a[0] || syn->s1.ppp[0] )
        {
          if ( syn->s1.a[0] == 0 )
            {
              syn->s1.a[0] = '/';
            }
          if ( syn->s1.ppp[0] == 0 )
            {
              strcpy ( syn->s1.ppp, "///" );
            }
          used += snprintf_append ( c, used, lmax, " 5%s%s", syn->s1.a, syn->s1.ppp );
        }

      // printf 6RRRtr
      if ( syn->s1.tr[0] || syn->s1.RRR[0] )
        {
          if ( syn->s1.tr[0] == 0 )
            {
              syn->s1.tr[0] = '/';
            }
          if ( syn->s1.RRR[0] == 0 )
            {
              strcpy ( syn->s1.RRR, "///" );
            }
          used += snprintf_append ( c, used, lmax, " 6%s%s", syn->s1.RRR, syn->s1.tr );
        }

      if ( syn->s1.ww[0] || syn->s1.W1[0] || syn->s1.W2[0] )
        {
          if ( syn->s1.ww[0] == 0 )
            {
              strcpy ( syn->s1.ww, "//" );
            }
          if ( syn->s1.W1[0] == 0 )
            {
              strcpy ( syn->s1.W1, "/" );
            }
          if ( syn->s1.W2[0] == 0 )
            {
              strcpy ( syn->s1.W2, "/" );
            }
          used += snprintf_append ( c, used, lmax, " 7%s%s%s", syn->s1.ww, syn->s1.W1, syn->s1.W2 );
        }

      // In SYNOP the group is omitted when N = 0 or 9 (Regulation 12.2.7.1), but not in SHIP. With N = /
      // it is kept if there is any cloud datum, such as Nh from a ceilometer, not to lose it
      if ( ( strcmp ( syn->s0.MiMi, "AA" ) || ( syn->s1.N[0] != '0' && syn->s1.N[0] != '9' ) ) &&
           (
           ( syn->s1.Nh[0] && syn->s1.Nh[0] != '0' && syn->s1.Nh[0] != '/' ) ||
           ( syn->s1.Cl[0] && syn->s1.Cl[0] != '0' && syn->s1.Cl[0] != '/' ) ||
           ( syn->s1.Cm[0] && syn->s1.Cm[0] != '0' && syn->s1.Cm[0] != '/' ) ||
           ( syn->s1.Ch[0] && syn->s1.Ch[0] != '0' && syn->s1.Ch[0] != '/' ) ) )
        {
          if ( syn->s1.Nh[0] == 0 )
            {
              strcpy ( syn->s1.Nh, "/" );
            }
          if ( syn->s1.Cl[0] == 0 )
            {
              strcpy ( syn->s1.Cl, "/" );
            }
          if ( syn->s1.Cm[0] == 0 )
            {
              strcpy ( syn->s1.Cm, "/" );
            }
          if ( syn->s1.Ch[0] == 0 )
            {
              strcpy ( syn->s1.Ch, "/" );
            }
          used += snprintf_append ( c, used, lmax, " 8%s%s%s%s", syn->s1.Nh, syn->s1.Cl, syn->s1.Cm, syn->s1.Ch );
        }

      if ( syn->s1.GG[0] )
        {
          used += snprintf_append ( c, used, lmax, " 9%s%s", syn->s1.GG, syn->s1.gg );
        }
    }
  *sec1 = c + used;
  return used;
}


/*!
  \fn size_t print_synop_sec2 (char **sec2, size_t lmax, const struct synop_chunks *syn)
  \brief Prints the synop section 2
  \param [in,out] sec2 Pointer to the output buffer where section 2 will be written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in] syn Pointer to struct \ref synop_chunks where the parse results are set
  \return Number of characters written to the buffer
*/
size_t print_synop_sec2 ( char **sec2, size_t lmax, const struct synop_chunks *syn )
{
  char *c = *sec2;
  size_t used = 0;

  if ( syn->mask & SYNOP_SEC2 )
    {
      // 222Dsvs
      used += snprintf_append ( c, used, lmax, " 222" );
      if ( syn->s2.Ds[0] )
        {
          used += snprintf_append ( c, used, lmax, "%s", syn->s2.Ds );
        }
      else
        {
          used += snprintf_append ( c, used, lmax, "/" );
        }

      if ( syn->s2.vs[0] )
        {
          used += snprintf_append ( c, used, lmax, "%s", syn->s2.vs );
        }
      else
        {
          used += snprintf_append ( c, used, lmax, "/" );
        }

      // printf 0ssTwTwTw
      if ( syn->s2.TwTwTw[0] )
        {
          used += snprintf_append ( c, used, lmax, " 0%s%s", syn->s2.ss, syn->s2.TwTwTw );
        }

      if ( syn->s2.PwaPwa[0] || syn->s2.HwaHwa[0] )
        {
          if ( syn->s2.PwaPwa[0] )
            {
              used += snprintf_append ( c, used, lmax, " 1%s", syn->s2.PwaPwa );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, " 1//" );
            }

          if ( syn->s2.HwaHwa[0] )
            {
              used += snprintf_append ( c, used, lmax, "%s", syn->s2.HwaHwa );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, "//" );
            }
        }

      if ( syn->s2.PwPw[0] || syn->s2.HwHw[0] )
        {
          if ( syn->s2.PwPw[0] )
            {
              used += snprintf_append ( c, used, lmax, " 2%s", syn->s2.PwPw );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, " 2//" );
            }

          if ( syn->s2.HwHw[0] )
            {
              used += snprintf_append ( c, used, lmax, "%s", syn->s2.HwHw );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, "//" );
            }
        }

      if ( syn->s2.dw1dw1[0] || syn->s2.dw2dw2[0] )
        {
          if ( syn->s2.dw1dw1[0] )
            {
              used += snprintf_append ( c, used, lmax, " 3%s", syn->s2.dw1dw1 );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, " 3//" );
            }

          if ( syn->s2.dw2dw2[0] )
            {
              used += snprintf_append ( c, used, lmax, "%s", syn->s2.dw2dw2 );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, "//" );
            }
        }

      if ( syn->s2.Pw1Pw1[0] || syn->s2.Hw1Hw1[0] )
        {
          if ( syn->s2.Pw1Pw1[0] )
            {
              used += snprintf_append ( c, used, lmax, " 4%s", syn->s2.Pw1Pw1 );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, " 4//" );
            }

          if ( syn->s2.Hw1Hw1[0] )
            {
              used += snprintf_append ( c, used, lmax, "%s", syn->s2.Hw1Hw1 );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, "//" );
            }
        }


      if ( syn->s2.Pw2Pw2[0] || syn->s2.Hw2Hw2[0] )
        {
          if ( syn->s2.Pw2Pw2[0] )
            {
              used += snprintf_append ( c, used, lmax, " 5%s", syn->s2.Pw2Pw2 );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, " 5//" );
            }

          if ( syn->s2.Hw2Hw2[0] )
            {
              used += snprintf_append ( c, used, lmax, "%s", syn->s2.Hw2Hw2 );
            }
          else
            {
              used += snprintf_append ( c, used, lmax, "//" );
            }
        }

      // 6IsEsEsRs, ice accretion on ships (Regulation 12.3.5)
      if ( synop_have_icing ( syn ) )
        {
          used += snprintf_append ( c, used, lmax, " %s", syn->s2.ICING );
        }

      // 70HwaHwaHwa is not reported with a calm sea (1PwaPwaHwaHwa = 10000), Regulation 12.3.3.5 (a)
      if ( syn->s2.HwaHwaHwa[0] &&
           ( strcmp ( syn->s2.PwaPwa, "00" ) || strcmp ( syn->s2.HwaHwa, "00" ) ) )
        {
          used += snprintf_append ( c, used, lmax, " 70%s", syn->s2.HwaHwaHwa );
        }


      if ( syn->s2.TbTbTb[0] )
        {
          used += snprintf_append ( c, used, lmax, " 8%s%s", syn->s2.sw, syn->s2.TbTbTb );
        }

      // ICE ciSibiDizi, last data of section 2 (Regulation 12.3.7)
      if ( synop_have_ice ( syn ) )
        {
          used += snprintf_append ( c, used, lmax, " ICE %s", syn->s2.ICE );
        }

    }
  *sec2 = c + used;
  return used;
}

/*!
  \fn size_t print_synop_sec3 (char **sec3, size_t lmax, struct synop_chunks *syn)
  \brief Prints the synop section 3
  \param [in,out] sec3 Pointer to the output buffer where section 3 will be written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in,out] syn Pointer to struct \ref synop_chunks where the parse results are set
  \return Number of characters written to the buffer
*/
size_t print_synop_sec3 ( char **sec3, size_t lmax, struct synop_chunks *syn )
{
  char *c = *sec3;
  size_t used = 0;

  if ( syn->mask & SYNOP_SEC3 )
    {
      used += snprintf_append ( c, used, lmax, " 333" );

      // init point to write info.
      // in case we finally write nothing in this section
      size_t used0 = used;

      // printf 0XoXoXoXo
      if ( syn->s3.XoXoXoXo[0] && ( strstr ( syn->s3.XoXoXoXo,"///" ) == NULL ) )
        {
          if ( syn->s3.XoXoXoXo[1] == 0 )
            {
              syn->s3.XoXoXoXo[1] = '/';
            }
          if ( syn->s3.XoXoXoXo[2] == 0 )
            {
              syn->s3.XoXoXoXo[2] = '/';
            }
          if ( syn->s3.XoXoXoXo[3] == 0 )
            {
              syn->s3.XoXoXoXo[3] = '/';
            }
          used += snprintf_append ( c, used, lmax, " 0%s", syn->s3.XoXoXoXo );
        }

      // printf 1snxTxTxTx
      if ( syn->s3.snx[0] )
        {
          used += snprintf_append ( c, used, lmax, " 1%s%s", syn->s3.snx, syn->s3.TxTxTx );
        }

      // printf 1snnTnTnTn
      if ( syn->s3.snn[0] )
        {
          used += snprintf_append ( c, used, lmax, " 2%s%s", syn->s3.snn, syn->s3.TnTnTn );
        }

      // printf 3Ejjj
      if ( syn->s3.E[0] || syn->s3.jjj[0] )
        {
          if ( syn->s3.E[0] == 0 )
            {
              syn->s3.E[0] = '/';
            }
          if ( syn->s3.jjj[0] == 0 )
            {
              strcpy ( syn->s3.jjj, "///" );
            }
          used += snprintf_append ( c, used, lmax, " 3%s%s", syn->s3.E, syn->s3.jjj );
        }

      // printf 4E1sss
      if ( syn->s3.E1[0] || syn->s3.sss[0] )
        {
          if ( syn->s3.E1[0] == 0 )
            {
              syn->s3.E1[0] = '/';
            }
          if ( syn->s3.sss[0] == 0 )
            {
              strcpy ( syn->s3.sss, "///" );
            }
          if ( syn->s3.E1[0] != '/' || strcmp ( syn->s3.sss, "999" ) )
            {
              used += snprintf_append ( c, used, lmax, " 4%s%s", syn->s3.E1, syn->s3.sss );
            }
        }

      // 5EEEiE and 54g0sndT go before the sunshine and radiation groups (Regulation 12.4.7.1.3)
      if ( syn->s3.EEE[0] )
        {
          used += snprintf_append ( c, used, lmax, " 5%s%s", syn->s3.EEE, syn->s3.ie[0] ? syn->s3.ie : "/" );
        }
      if ( syn->s3.dt[0] )
        {
          used += snprintf_append ( c, used, lmax, " 54%s%s%s", syn->s3.go, syn->s3.snt, syn->s3.dt );
        }

      /**** Radiation Sunshine gropus ***/

      // print 55SSS
      if ( syn->s3.SSS[0] )
        {
          if ( strcmp ( syn->s3.SSS, "///" ) )
            {
              used += snprintf_append ( c, used, lmax, " 55%s", syn->s3.SSS );
            }
          else if ( syn->s3.j524[0][0] || syn->s3.j524[1][0] ||
                    syn->s3.j524[2][0] || syn->s3.j524[3][0] ||
                    syn->s3.j524[4][0] || syn->s3.j524[5][0] ||
                    syn->s3.j524[6][0] )
            {
              used += snprintf_append ( c, used, lmax, " 55%s", syn->s3.SSS );
            }

          for ( size_t i = 0; i < 7; i++ )
            {
              if ( syn->s3.j524[i][0] )
                {
                  used += snprintf_append ( c, used, lmax, " %s%s", syn->s3.j524[i], syn->s3.FFFF24[i] );
                }
            }
        }

      // print 553SS
      if ( syn->s3.SS[0] )
        {
          if ( strcmp ( syn->s3.SS, "//" ) )
            {
              used += snprintf_append ( c, used, lmax, " 553%s", syn->s3.SS );
            }
          else if ( syn->s3.j5[0][0] || syn->s3.j5[1][0] ||
                    syn->s3.j5[2][0] || syn->s3.j5[3][0] ||
                    syn->s3.j5[4][0] || syn->s3.j5[5][0] ||
                    syn->s3.j5[6][0] )
            {
              used += snprintf_append ( c, used, lmax, " 553%s", syn->s3.SS );
            }

          for ( size_t i = 0; i < 7; i++ )
            {
              if ( syn->s3.j5[i][0] )
                {
                  used += snprintf_append ( c, used, lmax, " %s%s", syn->s3.j5[i], syn->s3.FFFF[i] );
                }
            }
        }

      // print 55407
      if ( syn->s3.FFFF407[0] )
        {
          used += snprintf_append ( c, used, lmax, " 55407 4%s", syn->s3.FFFF407 );
        }

      // print 55408
      if ( syn->s3.FFFF408[0] )
        {
          used += snprintf_append ( c, used, lmax, " 55408 4%s", syn->s3.FFFF408 );
        }

      // print 55507
      // the 24-hour supplementary group is 5F24F24F24F24, not 4FFFF (Regulation 12.4.7.1.2 (g))
      if ( syn->s3.FFFF507[0] )
        {
          used += snprintf_append ( c, used, lmax, " 55507 5%s", syn->s3.FFFF507 );
        }

      // print 55508
      // the 24-hour supplementary group is 5F24F24F24F24, not 4FFFF (Regulation 12.4.7.1.2 (h))
      if ( syn->s3.FFFF508[0] )
        {
          used += snprintf_append ( c, used, lmax, " 55508 5%s", syn->s3.FFFF508 );
        }

      // print 56DlDmDh
      if ( syn->s3.Dl[0] || syn->s3.Dm[0] || syn->s3.Dh[0] )
        {
          if ( syn->s3.Dl[0] == 0 )
            {
              syn->s3.Dl[0] = '/';
            }
          if ( syn->s3.Dm[0] == 0 )
            {
              syn->s3.Dm[0] = '/';
            }
          if ( syn->s3.Dh[0] == 0 )
            {
              syn->s3.Dh[0] = '/';
            }

          used += snprintf_append ( c, used, lmax, " 56%s%s%s", syn->s3.Dl, syn->s3.Dm, syn->s3.Dh );
        }

      // print 57CDeec
      if ( syn->s3.Da[0] || syn->s3.ec[0] )
        {
          if ( syn->s3.C[0] == 0 )
            {
              // C not known: / so that the group has its 5 figures
              syn->s3.C[0] = '/';
            }
          if ( syn->s3.Da[0] == 0 )
            {
              syn->s3.Da[0] = '/';
            }
          if ( syn->s3.ec[0] == 0 )
            {
              syn->s3.ec[0] = '/';
            }

          used += snprintf_append ( c, used, lmax, " 57%s%s%s", syn->s3.C, syn->s3.Da, syn->s3.ec );
        }

      // print 58ppp24 or 59ppo24
      if ( syn->s3.ppp24[0] )
        {
          used += snprintf_append ( c, used, lmax, " 5%s%s", syn->s3.snp24, syn->s3.ppp24 );
        }

      // printf 6RRRtr
      if ( syn->s3.tr[0] || syn->s3.RRR[0] )
        {
          if ( syn->s3.tr[0] == 0 )
            {
              syn->s3.tr[0] = '/';
            }
          if ( syn->s3.RRR[0] == 0 )
            {
              strcpy ( syn->s3.RRR, "///" );
            }
          used += snprintf_append ( c, used, lmax, " 6%s%s", syn->s3.RRR,syn->s3.tr );
        }

      if ( syn->s3.RRRR24[0] )
        {
          used += snprintf_append ( c, used, lmax, " 7%s", syn->s3.RRRR24 );
        }

      // additional cloud layers
      for ( size_t i = 0; i < 4 ; i++ )
        {
          if ( syn->s3.nub[i].hshs[0] )
            {
              if ( syn->s3.nub[i].Ns[0] == 0 && syn->s3.nub[i].C[0] == 0 )
                {
                  used += snprintf_append ( c, used, lmax, " 8//%s", syn->s3.nub[i].hshs ); // Detected cloud but no anymore info
                }
              else
                {
                  used += snprintf_append ( c, used, lmax, " 8" );
                  if ( syn->s3.nub[i].Ns[0] )
                    {
                      used += snprintf_append ( c, used, lmax, "%s", syn->s3.nub[i].Ns );
                    }
                  else
                    {
                      used += snprintf_append ( c, used, lmax, "/" );
                    }

                  if ( syn->s3.nub[i].C[0] )
                    {
                      used += snprintf_append ( c, used, lmax, "%s", syn->s3.nub[i].C );
                    }
                  else
                    {
                      used += snprintf_append ( c, used, lmax, "/" );
                    }

                  used += snprintf_append ( c, used, lmax, "%s", syn->s3.nub[i].hshs );

                }
            }
        }

      // additional info
      for ( size_t i = 0; i < syn->s3.d9.n && i < SYNOP_NMISC ; i++ )
        {
          if ( syn->s3.d9.misc[i].SpSp[0] && syn->s3.d9.misc[i].spsp[0] )
            {
              used += snprintf_append ( c, used, lmax, " %s%s", syn->s3.d9.misc[i].SpSp, syn->s3.d9.misc[i].spsp );
            }
        }


      // aditional regional info
      if ( syn->mask & SYNOP_SEC3_8 )
        {
          used += snprintf_append ( c, used, lmax, " 80000" );
          for ( size_t i = 0; i < SYNOP_NMISC; i++ )
            {
              if ( syn->s3.R8[i][0] || syn->s3.R8[i][1] || syn->s3.R8[i][2] || syn->s3.R8[i][3] )
                {
                  if ( syn->s3.R8[i][0] == 0 )
                    {
                      syn->s3.R8[i][0] = '/';
                    }
                  if ( syn->s3.R8[i][1] == 0 )
                    {
                      syn->s3.R8[i][1] = '/';
                    }
                  if ( syn->s3.R8[i][2] == 0 )
                    {
                      syn->s3.R8[i][2] = '/';
                    }
                  if ( syn->s3.R8[i][3] == 0 )
                    {
                      syn->s3.R8[i][3] = '/';
                    }
                  used += snprintf_append ( c, used, lmax, " %zu%s", i, syn->s3.R8[i] );
                }
            }
        }

      if ( used != used0 )
        {
          *sec3 = c + used;
        }
      else
        used = 0;

    }
  return used;
}

/*!
  \fn size_t print_synop_sec4 (char **sec4, size_t lmax, struct synop_chunks *syn)
  \brief Prints the synop section 4
  \param [in,out] sec4 Pointer to the output buffer where section 4 will be written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in,out] syn Pointer to struct \ref synop_chunks where the parse results are set
  \return Number of characters written to the buffer
*/
size_t print_synop_sec4 ( char **sec4, size_t lmax, struct synop_chunks *syn )
{
  char *c = *sec4;
  size_t used = 0;

  if ( syn->mask & SYNOP_SEC4 ) // clouds with base below station level (0 08 002 = 10, 11), not SYNOP_SEC5
    {
      used += snprintf_append ( c, used, lmax, " 444" );

      // init point to write info.
      // in case we finally write nothing in this section
      size_t used0 = used;

      // a group N'C'H'H'Ct for each layer. With two or more, Ct is 9 in all but the one with the greatest
      // cloud amount (Regulation 12.5.5)
      size_t i, imax = 0;
      for ( i = 1; i < syn->s4.n && i < SYNOP_NCLOUD4; i++ )
        {
          // N1 of 0-8 oktas (9 is sky obscured, / not known), compared as chars
          if ( syn->s4.l[i].N1[0] >= '0' && syn->s4.l[i].N1[0] <= '8' &&
               ( syn->s4.l[imax].N1[0] < '0' || syn->s4.l[imax].N1[0] > '8' || syn->s4.l[i].N1[0] > syn->s4.l[imax].N1[0] ) )
            {
              imax = i;
            }
        }
      for ( i = 0; i < syn->s4.n && i < SYNOP_NCLOUD4; i++ )
        {
          struct synop_cloud4 *l4 = &syn->s4.l[i];

          // only if any of them is known, not to print a group /////
          if ( ( l4->N1[0] == 0 || l4->N1[0] == '/' ) && ( l4->C1[0] == 0 || l4->C1[0] == '/' ) &&
               ( l4->H1H1[0] == 0 || l4->H1H1[0] == '/' ) && ( l4->Ct[0] == 0 || l4->Ct[0] == '/' ) )
            {
              continue;
            }
          if ( l4->N1[0] == 0 )
            {
              l4->N1[0] = '/';
            }
          if ( l4->C1[0] == 0 )
            {
              l4->C1[0] = '/';
            }
          if ( syn->s4.n > 1 && i != imax )
            {
              strcpy ( l4->Ct, "9" ); // two or more layers at different levels, code table 0552
            }
          else if ( l4->Ct[0] == 0 )
            {
              l4->Ct[0] = '/';
            }
          if ( l4->H1H1[0] == 0 )
            {
              strcpy ( l4->H1H1, "//" );
            }
          used += snprintf_append ( c, used, lmax, " %s%s%s%s", l4->N1, l4->C1, l4->H1H1, l4->Ct );
        }

      if ( used != used0 )
        {
          *sec4 = c + used;
        }
      else
        used = 0;
    }
  return used;
}


/*!
  \fn size_t print_synop_sec5 (char **sec5, size_t lmax, struct synop_chunks *syn)
  \brief Prints the synop section 5
  \param [in,out] sec5 Pointer to the output buffer where section 5 will be written
  \param [in] lmax Maximum length permitted for the output buffer
  \param [in,out] syn Pointer to struct \ref synop_chunks where the parse results are set
  \return Number of characters written to the buffer
*/
size_t print_synop_sec5 ( char **sec5, size_t lmax, struct synop_chunks *syn )
{
  char *c = *sec5;
  size_t used = 0, used0;

  if ( syn->mask & SYNOP_SEC5 )
    {
      used += snprintf_append ( c, used, lmax, " 555" );

      // init point to write info.
      // in case we finally write nothing in this section
      used0 = used;

      // printf 6RRRtr
      if ( syn->s5.tr[0] || syn->s5.RRR[0] )
        {
          if ( syn->s5.tr[0] == 0 )
            {
              syn->s5.tr[0] = '/';
            }
          if ( syn->s5.RRR[0] == 0 )
            {
              strcpy ( syn->s5.RRR, "///" );
            }
          used += snprintf_append ( c, used, lmax, " 6%s%s", syn->s5.RRR,syn->s5.tr );
        }

      // additional info
      for ( size_t i = 0; i < syn->s5.d9.n && i < SYNOP_NMISC ; i++ ) // as in section 3
        {
          used += snprintf_append ( c, used, lmax, " %s%s", syn->s5.d9.misc[i].SpSp, syn->s5.d9.misc[i].spsp );
        }

      if ( used != used0 )
        {
          *sec5 = c + used;
        }
      else
        used = 0;
    }
  return used;
}


/*!
 \fn int print_synop_report(struct metreport *m)
 \brief Prints a complete synop report into a string
 \param [in,out] m Pointer to struct \ref metreport where are both target and source

 \return 0 if successful, 1 otherwise
*/
int print_synop_report (struct metreport *m)
{
  if (m == NULL)
    {
      return 1; // No synop report to print
    }
  
  char *c = &(m->alphanum[0]);
  size_t used = 0;
  size_t lmax = sizeof(m->alphanum);
  struct synop_chunks *syn = &m->synop;
  
  // set the print bitmask
  bufr2tac_set_print_bitmask_from_metreport(m);

  // Needs time extension
  if ( syn->e.YYYY[0] == 0 || syn->e.YYYY[0] == '0' )
    {
      return 1;
    }

  if ( m->print_mask & PRINT_BITMASK_WIGOS )
    {
      used += print_wigos_id ( &c, lmax, m );
    }
  /*else
    {
      // Do not print a synop if no IIiii identifier when mode = 0
      if ( ( strcmp(syn->s0.MiMi, "AA") == 0 && strcmp(syn->s0.MjMj, "XX") == 0) && 
        ( syn->s0.II[0] == '\0' || syn->s0.iii[0] == '\0' || strcmp ( syn->s0.II, "00" ) == 0 ))
        return 1;
    }
  */
  if ( m->print_mask & PRINT_BITMASK_GEO )
    {
      used += print_geo ( &c, lmax, m );
    }
    
  used += print_synop_sec0 ( &c, lmax - used, syn );

  if ( syn->mask & ( SYNOP_SEC1 | SYNOP_SEC2 | SYNOP_SEC3 | SYNOP_SEC4 | SYNOP_SEC5 ) )
    {
      used += print_synop_sec1 ( &c, lmax - used, syn );

      used += print_synop_sec2 ( &c, lmax - used, syn );

      used += print_synop_sec3 ( &c, lmax - used, syn );

      used += print_synop_sec4 ( &c, lmax - used, syn );

      used += print_synop_sec5 ( &c, lmax - used, syn );
    }
  else
    {
      c += snprintf_append ( c, 0, lmax - used, " NIL" );
    }
  snprintf ( c, lmax - used - 1, "=" );

  return 0;
}
 
