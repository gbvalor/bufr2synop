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
 \file bufr2tac_json.c
 \brief Output a struct \ref metreport in json form
*/
#include "bufr2tac.h"

/*!
  \fn static void print_json_string ( FILE *f, const char *s )
  \brief Prints the content of a json string, with '"', '\\' and control characters escaped
  \param [in] f File pointer to output stream
  \param [in] s String to print
*/
static void print_json_string ( FILE *f, const char *s )
{
  for ( ; *s; s++ )
    {
      if ( *s == '"' || *s == '\\' )
        fprintf ( f, "\\%c", *s );
      else if ( ( unsigned char ) *s < 0x20 )
        fprintf ( f, "\\u%04x", ( unsigned char ) *s );
      else
        fputc ( *s, f );
    }
}

/*!
  \fn int print_json_alphanum(FILE *f, const char *type, const char *alphanum, const struct metreport *m)
  \brief Prints a single alphanumeric report in JSON format
  \param [in] f File pointer to output stream
  \param [in] type Report type string
  \param [in] alphanum Alphanumeric report string
  \param [in] m Pointer to struct \ref metreport containing the data
  \return 0 on success
*/
int print_json_alphanum ( FILE *f, const char *type, const char *alphanum, const struct metreport *m )
{
  fprintf ( f, " { \n  \"type\": \"%s\",\n", type );
  if ( m->h != NULL )
    {
      fprintf ( f, "  \"bufrfile\": \"" );
      print_json_string ( f, m->h->filename );
      fprintf ( f, "\",\n" );
      fprintf ( f, "  \"gts_header\": \"%s %s %s %s\",\n", m->h->bname, m->h->center, m->h->dtrel, m->h->order );
    }
  fprintf ( f, "  \"observation_datetime\": \"%s\",\n", m->t.datime );
  fprintf ( f, "  \"geo\": { \n" );
  if ( strlen ( m->g.index ) )
    {
      fprintf ( f, "    \"index\": \"%s\",\n", m->g.index );
    }
  if ( strlen ( m->g.name ) )
    {
      fprintf ( f, "    \"name\": \"" );
      print_json_string ( f, m->g.name );
      fprintf ( f, "\",\n" );
    }
  if ( strlen ( m->g.country ) )
    {
      fprintf ( f, "    \"country\": \"" );
      print_json_string ( f, m->g.country );
      fprintf ( f, "\",\n" );
    }
  fprintf ( f, "    \"latitude\": %.6lf,\n", m->g.lat );
  fprintf ( f, "    \"longitude\": %.6lf,\n", m->g.lon );
  fprintf ( f, "    \"altitude\": %.1lf\n", m->g.alt );
  fprintf ( f, "    },\n" );
  fprintf ( f, "  \"report\": \"%s\"\n", alphanum );
  fprintf ( f, "  }" );
  return 0;
}
/*!
  \fn int print_json(FILE *f, const struct metreport *m)
  \brief prints a struct \ref metreport in json format
  \param [in] f Pointer to a file already open by caller routine
  \param [in] m Pointer to struct \ref metreport containing the data to print
  \return 0 on success
*/
int print_json ( FILE *f, const struct metreport *m )
{
  // A report with more than one part (e.g. TEMP TTAA/TTBB/TTCC/TTDD) needs a JSON array to
  // hold them; a single-part report keeps the plain object shape used since json output
  // was introduced, so existing single-part consumers see no change.
  int multipart = ( m->alphanum2[0] || m->alphanum3[0] || m->alphanum4[0] );

  fprintf ( f, "{\"metreport\" :%s", multipart ? " [" : "" );
  if ( m->alphanum[0] )
    {
      print_json_alphanum ( f, m->type, m->alphanum, m );
    }

  if ( m->alphanum2[0] ) //TTBB
    {
      fprintf ( f, "," );
      print_json_alphanum ( f, m->type2, m->alphanum2, m );
    }

  if ( m->alphanum3[0] ) //TTCC
    {
      fprintf ( f, "," );
      print_json_alphanum ( f, m->type3, m->alphanum3, m );
    }
  if ( m->alphanum4[0] ) //TTDD
    {
      fprintf ( f, "," );
      print_json_alphanum ( f, m->type4, m->alphanum4, m );
    }

  fprintf ( f, "%s\n}\n", multipart ? " ]" : "" );
  return 0;
}
