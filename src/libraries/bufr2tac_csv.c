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
 \file bufr2tac_csv.c
 \brief Output a struct \ref metreport in csv labeled form
*/
#include "bufr2tac_internal.h"

/*!
  \fn static void print_csv_field ( FILE *f, const char *s )
  \brief Prints a quoted csv field, with the double quotes in it doubled (RFC 4180), and a comma after it
  \param [in] f File pointer to output stream
  \param [in] s String to print. Nothing between the commas if it is empty
*/
static void print_csv_field ( FILE *f, const char *s )
{
  if ( s[0] )
    {
      fputc ( '"', f );
      for ( ; *s; s++ )
        {
          if ( *s == '"' )
            fputc ( '"', f );
          fputc ( *s, f );
        }
      fputc ( '"', f );
    }
  fputc ( ',', f );
}

/*!
  \fn int print_csv_header ( FILE *f )
  \brief Prints the header line of the csv output, with the columns written by \ref print_csv
  \param [in] f File pointer to output stream
  \return 0 on success
*/
int print_csv_header ( FILE *f )
{
  fprintf ( f, "TYPE,FILE,GTS_HEADER,DATETIME,INDEX,NAME,COUNTRY,LATITUDE,LONGITUDE,ALTITUDE,REPORT\n" );
  return 0;
}

/*!
  \fn int print_csv_alphanum(FILE *f, const char *type, const char *alphanum, const struct metreport *m)
  \brief Prints a single alphanumeric report in CSV format
  \param [in] f File pointer to output stream
  \param [in] type Report type string
  \param [in] alphanum Alphanumeric report string, already ended with '='
  \param [in] m Pointer to struct \ref metreport containing the data
  \return 0 on success
*/
int print_csv_alphanum ( FILE *f, const char *type, const char *alphanum, const struct metreport *m )
{
  char aux[64];

  print_csv_field ( f, type );
  // file and GTS header
  if ( m->h != NULL )
    {
      print_csv_field ( f, m->h->filename );
      snprintf ( aux, sizeof ( aux ), "%s %s %s %s", m->h->bname, m->h->center, m->h->dtrel, m->h->order );
      print_csv_field ( f, aux );
    }
  else
    {
      fprintf ( f, ",," );
    }
  print_csv_field ( f, m->t.datime );
  print_csv_field ( f, m->g.index );
  print_csv_field ( f, m->g.name );
  print_csv_field ( f, m->g.country );
  // empty latitude and longitude when the position is unknown, see met_geo_set_position()
  if ( m->g.mask & MET_GEO_HAVE_POSITION )
    fprintf ( f, "%.6lf,%.6lf,", m->g.lat, m->g.lon );
  else
    fprintf ( f, ",," );
  fprintf ( f, "%.1lf,", m->g.alt );
  // the report is the last column, no comma after it
  fprintf ( f, "\"%s\"\n", alphanum );
  return 0;
}

/*!
  \fn int print_csv(FILE *f, const struct metreport *m)
  \brief prints a struct \ref metreport in labeled csv format
  \param [in] f Pointer to a file already open by caller routine
  \param [in] m Pointer to struct \ref metreport containing the data to print
  \return 0 on success
*/
int print_csv ( FILE *f, const struct metreport *m )
{
  // Single report
  if ( m->alphanum[0] )
    {
      print_csv_alphanum ( f, m->type, m->alphanum, m );
    }

  if ( m->alphanum2[0] ) //TTBB
    {
      print_csv_alphanum ( f, m->type2, m->alphanum2, m );
    }

  if ( m->alphanum3[0] ) //TTCC
    {
      print_csv_alphanum ( f, m->type3, m->alphanum3, m );
    }

  if ( m->alphanum4[0] ) //TTDD
    {
      print_csv_alphanum ( f, m->type4, m->alphanum4, m );
    }

  return 0;
}
