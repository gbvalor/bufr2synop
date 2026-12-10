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
 \file bufr2tac_xml.c
 \brief Output a struct \ref metreport in xml form
*/
#include "bufr2tac_internal.h"

/*!
  \fn static void print_xml_string ( FILE *f, const char *s )
  \brief Prints a string as xml text or attribute value, with '&', '<', '>' and '"' escaped
  \param [in] f File pointer to output stream
  \param [in] s String to print
*/
static void print_xml_string ( FILE *f, const char *s )
{
  for ( ; *s; s++ )
    {
      if ( *s == '&' )
        fputs ( "&amp;", f );
      else if ( *s == '<' )
        fputs ( "&lt;", f );
      else if ( *s == '>' )
        fputs ( "&gt;", f );
      else if ( *s == '"' )
        fputs ( "&quot;", f );
      else
        fputc ( *s, f );
    }
}

/*!
  \fn int print_xml_alphanum(FILE *f, const char *type, const char *alphanum, const struct metreport *m)
  \brief Prints a single alphanumeric report in XML format
  \param [in] f File pointer to output stream
  \param [in] type Report type string
  \param [in] alphanum Alphanumeric report string
  \param [in] m Pointer to struct \ref metreport containing the data
  \return 0 on success
*/
int print_xml_alphanum ( FILE *f, const char *type, const char *alphanum, const struct metreport *m )
{
  // one <metreport> element per part of the report, inside the root <metreports> of print_xml_header()
  fprintf ( f, " <metreport type=\"" );
  print_xml_string ( f, type );
  fprintf ( f, "\">\n" );
  // print GTS_HEADER
  if ( m->h != NULL )
    {
      fprintf ( f, "  <bufrfile>" );
      print_xml_string ( f, m->h->filename );
      fprintf ( f, "</bufrfile>\n" );
      fprintf ( f, "  <gts_header>" );
      print_xml_string ( f, m->h->bname );
      fputc ( ' ', f );
      print_xml_string ( f, m->h->center );
      fputc ( ' ', f );
      print_xml_string ( f, m->h->dtrel );
      fputc ( ' ', f );
      print_xml_string ( f, m->h->order );
      fprintf ( f, "</gts_header>\n" );
    }
  // print DATE AND TIME
  fprintf ( f, "  <observation_datetime>%s</observation_datetime>\n", m->t.datime );

  // Geo data
  fprintf ( f, "  <geo>\n" );
  if ( strlen ( m->g.index ) )
    {
      fprintf ( f, "   <index>" );
      print_xml_string ( f, m->g.index );
      fprintf ( f, "</index>\n" );
    }
  if ( strlen ( m->g.name ) )
    {
      fprintf ( f, "   <name>" );
      print_xml_string ( f, m->g.name );
      fprintf ( f, "</name>\n" );
    }
  if ( strlen ( m->g.country ) )
    {
      fprintf ( f, "   <country>" );
      print_xml_string ( f, m->g.country );
      fprintf ( f, "</country>\n" );
    }
  // elements omitted when the position is unknown, see met_geo_set_position()
  if ( m->g.mask & MET_GEO_HAVE_POSITION )
    {
      fprintf ( f, "   <latitude>%.6lf</latitude>\n", m->g.lat );
      fprintf ( f, "   <longitude>%.6lf</longitude>\n", m->g.lon );
    }
  fprintf ( f, "   <altitude>%.1lf</altitude>\n", m->g.alt );
  fprintf ( f, "  </geo>\n" );
  // the report already ends with '='
  fprintf ( f, "  <report>" );
  print_xml_string ( f, alphanum );
  fprintf ( f, "</report>\n" );
  fprintf ( f, " </metreport>\n" );
  return 0;
}


/*!
  \fn int print_xml_header(FILE *f)
  \brief Prints the start of an xml document: the xml declaration and the opening tag of the root element
  \param [in] f File pointer to output stream
  \return 0 on success

  An xml document has one root element, so the \<metreport\> elements written by \ref print_xml go inside
  \<metreports\>. Call it once before the first \ref print_xml, and \ref print_xml_footer after the last one.
*/
int print_xml_header ( FILE *f )
{
  fprintf ( f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" );
  fprintf ( f, "<metreports>\n" );
  return 0;
}

/*!
  \fn int print_xml_footer(FILE *f)
  \brief Prints the end of an xml document started by \ref print_xml_header
  \param [in] f File pointer to output stream
  \return 0 on success
*/
int print_xml_footer ( FILE *f )
{
  fprintf ( f, "</metreports>\n" );
  return 0;
}

/*!
  \fn int print_xml(FILE *f, const struct metreport *m)
  \brief prints a struct \ref metreport in xml format
  \param [in] f Pointer to a file already open by caller routine
  \param [in] m Pointer to struct \ref metreport containing the data to print
  \return 0 on success
*/
int print_xml ( FILE *f, const struct metreport *m )
{
  // Single report
  if ( m->alphanum[0] )
    {
      print_xml_alphanum ( f, m->type, m->alphanum, m );
    }

  if ( m->alphanum2[0] ) //TTBB
    {
      print_xml_alphanum ( f, m->type2, m->alphanum2, m );
    }

  if ( m->alphanum3[0] ) //TTCC
    {
      print_xml_alphanum ( f, m->type3, m->alphanum3, m );
    }

  if ( m->alphanum4[0] ) //TTDD
    {
      print_xml_alphanum ( f, m->type4, m->alphanum4, m );
    }

  return 0;
}
