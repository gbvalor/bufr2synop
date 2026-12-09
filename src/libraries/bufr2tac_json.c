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
#include "bufr2tac_internal.h"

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
  if ( m->g.mask & MET_GEO_HAVE_POSITION )
    {
      fprintf ( f, "    \"latitude\": %.6lf,\n", m->g.lat );
      fprintf ( f, "    \"longitude\": %.6lf,\n", m->g.lon );
    }
  else
    {
      // unknown position (land SYNOP without it), see met_geo_set_position()
      fprintf ( f, "    \"latitude\": null,\n" );
      fprintf ( f, "    \"longitude\": null,\n" );
    }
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
  // Output shape, one object per subset:
  //   one part (SYNOP, BUOY...):  {"metreport" : { "type": ..., "report": ... } }
  //   several parts (TEMP A-D):  {"metreport" : [ {...}, {...} ] }
  // The parts are in m->alphanum..alphanum4 and any of them can be empty (e.g. a TEMP without
  // part A), so the commas go between the parts actually printed. A subset without any part
  // prints nothing: an empty {"metreport" : } is not valid JSON.
  const char *type[4] = { m->type, m->type2, m->type3, m->type4 };
  const char *alphanum[4] = { m->alphanum, m->alphanum2, m->alphanum3, m->alphanum4 };
  int i, nparts = 0, n = 0;

  for ( i = 0; i < 4; i++ )
    {
      if ( alphanum[i][0] )
        nparts++;
    }
  if ( nparts == 0 )
    return 0;

  fprintf ( f, "{\"metreport\" :%s", nparts > 1 ? " [" : "" );
  for ( i = 0; i < 4; i++ )
    {
      if ( alphanum[i][0] == 0 )
        continue;
      if ( n++ )
        fprintf ( f, "," );
      print_json_alphanum ( f, type[i], alphanum[i], m );
    }
  fprintf ( f, "%s\n}\n", nparts > 1 ? " ]" : "" );
  return 0;
}
