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
   \file bufrnoaa_utils.c
   \brief File with some routines for bufrnoaa binary
*/
#include "bufrnoaa.h"

/*!
  \fn int is_bufr(unsigned char *b)
  \brief checks if an unsigned char from an array is the first char of 'BUFR'
  \param [in] b pointer to unsigned char to check

  Returns 1 if success, 0 othewise
*/
int is_bufr ( const unsigned char *b )
{
  if ( b[0] == 'R' && b[1] == 'F' && b[2] == 'U' && b[3] == 'B' )
    return 1;
  return 0;
}

/*!
 \fn int is_head(unsigned char *b)
 \brief checks if an unsigned char from an array is the first char of '****'
 \param [in] b pointer to unsigned char to check

  Returns 1 if success, 0 othewise
*/
int is_head (const unsigned char *b )
{
  if ( b[0] == '*' && b[1] == '*' && b[2] == '*' && b[3] == '*' )
    return 1;
  return 0;
}

/*!
 \fn int is_head_custom(unsigned char *b, char mark)
 \brief checks if an unsigned char from an array is the first char of repeated mark char four times
 \param [in] b pointer to unsigned char to check
 \param [in] mark char to be found repeated four times since \a b 
  Returns 1 if success, 0 othewise
*/
int is_head_custom ( const unsigned char *b, char mark )
{
  if ( b[0] == mark && b[1] == mark && b[2] == mark && b[3] == mark )
    return 1;
  return 0;
}

/*!
 \fn int all_digits(const unsigned char *s, int n)
 \brief checks if the first \a n chars of \a s are decimal digits
 \param [in] s pointer to the first char to check
 \param [in] n number of chars to check

  Returns 1 if success, 0 othewise
*/
int all_digits ( const unsigned char *s, int n )
{
  for ( int i = 0; i < n; i++ )
    if ( s[i] < '0' || s[i] > '9' )
      return 0;
  return 1;
}


/*!
 \fn int is_endb(unsigned char *b)
 \brief checks if an unsigned char from an array is the first char of '7777'
 \param [in] b pointer to unsigned char to check

  Returns 1 if success, 0 othewise
*/
int is_endb ( const unsigned char *b )
{
  if ( b[0] == '7' && b[1] == '7' && b[2] == '7' && b[3] == '7' )
    return 1;
  return 0;
}

/*!
   \fn int timeval_substract (struct timeval *result, struct timeval *x, struct timeval *y)
   \brief Subtract the struct timeval values X and Y, storing the result in RESULT.
   \param [out] result pointer to a struct timeval where to set the result
   \param [in] x pointer to struct timeval as X in (X - Y)
   \param [in,out] y pointer to struct timeval as Y in (X - Y)

   Return 1 if the difference is negative, otherwise 0.
*/

int timeval_substract ( struct timeval *result, const struct timeval *x,
                        struct timeval *y )
{
  /* Perform the carry for the later subtraction by updating Y. */
  if ( x->tv_usec < y->tv_usec )
    {
      int nsec = ( y->tv_usec - x->tv_usec ) / 1000000 + 1;
      y->tv_usec -= 1000000 * nsec;
      y->tv_sec += nsec;
    }
  if ( x->tv_usec - y->tv_usec > 1000000 )
    {
      int nsec = ( x->tv_usec - y->tv_usec ) / 1000000;
      y->tv_usec += 1000000 * nsec;
      y->tv_sec -= nsec;
    }

  /* Compute the time remaining to wait.
     `tv_usec' is certainly positive. */
  result->tv_sec = x->tv_sec - y->tv_sec;
  result->tv_usec = x->tv_usec - y->tv_usec;

  /* Return 1 if result is negative. */
  return x->tv_sec < y->tv_sec;
}

/*!
  \fn int bufr_is_selected(char *name)
  \brief returns 1 if selected message 0 otherwise
  \param [in] name string with name to check
*/
int bufr_is_selected ( const char *name )
{
  // the A1 selection of each T2, given with -S, -O, -U, -P, -t, -X and -Z
  static const char t2[] = "SOUPTXZ";
  const char *a1[] = { SELS, SELO, SELU, SELP, SELT, SELX, SELZ };
  const char *c;

  if ( SEL[0] == '\0' || name[1] == '\0' || strchr ( SEL, name[1] ) == NULL )
    return 0;

  // a T2 without its own A1 selection selects every A1
  if ( ( c = strchr ( t2, name[1] ) ) == NULL || a1[c - t2][0] == '\0' )
    return 1;

  return name[2] != '\0' && strchr ( a1[c - t2], name[2] ) != NULL;
}

/*!
  \fn int date_mtime_from_stat(char *date, const struct stat *st, int seconds)
  \brief get a string with date and time from a struct stat
  \param [out] date string with the result
  \param [in] st pointer to a struct stat
  \param [in] seconds seconds to add to the time in \a st
*/
int date_mtime_from_stat ( char *date, const struct stat *st, int seconds )
{
  struct tm tim;
  time_t t = st->st_mtime + seconds;
  memset ( &tim, 0, sizeof ( tim ) );
  gmtime_r ( &t, &tim );
  strftime ( date, 16, "%Y%m%d%H%M%S", &tim );
  return 1;
}

/*!
  \fn static int is_already_written(const char *filename)
  \brief checks if this run has already written a file, and if not adds it to the list of them
  \param [in] filename name of the file

  Returns 1 if it was written, 0 if not, -1 if there is no memory
*/
static int is_already_written ( const char *filename )
{
  static char **list = NULL;
  static size_t n = 0, dim = 0;

  for ( size_t i = 0; i < n; i++ )
    if ( strcmp ( list[i], filename ) == 0 )
      return 1;

  if ( n == dim )
    {
      char **p = realloc ( list, ( dim + 1024 ) * sizeof ( char * ) );
      if ( p == NULL )
        return -1;
      list = p;
      dim += 1024;
    }
  if ( ( list[n] = strdup ( filename ) ) == NULL )
    return -1;
  n++;
  return 0;
}

/*!
  \fn static int has_content(const char *filename, const unsigned char *bufr, size_t nb)
  \brief checks if a file has just the bytes of a BUFR
  \param [in] filename name of the file
  \param [in] bufr pointer to the BUFR
  \param [in] nb length of the BUFR

  Returns 1 if it is the same, 0 otherwise
*/
static int has_content ( const char *filename, const unsigned char *bufr, size_t nb )
{
  unsigned char buf[BLEN];
  size_t n, pos = 0;
  int same = 1;
  FILE *f = fopen ( filename, "r" );

  if ( f == NULL )
    return 0;
  while ( same && ( n = fread ( buf, 1, sizeof ( buf ), f ) ) > 0 )
    {
      if ( n > nb - pos || memcmp ( buf, bufr + pos, n ) )
        same = 0;
      pos += n;
    }
  fclose ( f );
  return same && pos == nb;
}

/*!
  \fn int write_bulletin(const char *name, const unsigned char *bufr, size_t nb)
  \brief writes a BUFR to a file of its own, named with the time of the archive and the name of the bulletin
  \param [in] name name of the bulletin, as TTAAii_CCCC_YYGGgg[_BBB]
  \param [in] bufr pointer to the BUFR
  \param [in] nb length of the BUFR

  An archive may have several different BUFR with the same name. The first one gets the time of the
  archive and each of the next ones a second more: the name keeps its format and length, and who reads
  the names of a folder does not need to know about it. The same BUFR repeated is written once.

  Returns 0 if success, 1 if the file cannot be created. If it cannot be written exits
*/
int write_bulletin ( const char *name, const unsigned char *bufr, size_t nb )
{
  char filename[512];
  int seconds = 0, res;
  size_t nw;
  FILE *f;

  for ( ;; )
    {
      date_mtime_from_stat ( filename, &INSTAT, seconds );
      snprintf ( filename + 14, sizeof ( filename ) - 14, "_%s.bufr", name );
      // a '/' from a damaged name would be a folder
      for ( char *c = filename; *c; c++ )
        if ( *c == '/' )
          *c = '_';
      if ( ( res = is_already_written ( filename ) ) < 0 )
        {
          printf ( "%s: Error: no memory for the names of the files\n", OWN );
          exit ( EXIT_FAILURE );
        }
      if ( res == 0 )
        break;
      if ( has_content ( filename, bufr, nb ) )
        return 0;
      seconds++;
    }

  if ( ( f = fopen ( filename, "w" ) ) == NULL )
    {
      printf ( "%s: Error: cannot open %s\n", OWN, filename );
      return 1;
    }
  nw = fwrite ( bufr, sizeof ( unsigned char ), nb, f );
  // with a full disk the last bytes may fail in fclose()
  if ( fclose ( f ) || nw != nb )
    {
      printf ( "%s: Error: cannot write the %zu bytes of %s\n", OWN, nb, filename );
      exit ( EXIT_FAILURE );
    }
  mtime_from_stat ( filename, &INSTAT );
  return 0;
}

/*!
 \fn int mtime_from_stat(char *filename, struct stat *st)
 \brief modifies a file update time from a struct stat
 \param [in] filename string with the pathname of file to modify
 \param [in] st pointer to a struct stat as reference
*/
int mtime_from_stat ( char *filename, const struct stat *st )
{
  struct utimbuf ut;
  ut.modtime = st->st_mtime;
  ut.actime = st->st_mtime;
  utime ( filename, &ut );
  return 1;
}
