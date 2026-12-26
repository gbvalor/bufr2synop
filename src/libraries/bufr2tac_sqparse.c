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
 \file bufr2tac_sqparse.c
 \brief file with the code to parse a sequence of descriptors for a subset
 */
#include "bufr2tac_internal.h"

/*!
  \fn int find_descriptor(const int *haystack, size_t nlst, int needle)
  \brief Try to find a descriptor in an array
  \param [in] haystack Array of integers as descriptors
  \param [in] nlst Number of descriptors in array
  \param [in] needle Descriptor to find
  \return 1 if found, 0 otherwise
*/
int find_descriptor ( const int *haystack, size_t nlst, int needle )
{
  size_t i = 0;
  while ( ( i < nlst ) && ( haystack[i] != needle ) )
    {
      i++;
    }
  return ( i < nlst );
}


/*!
  \fn int find_descriptor_interval(const int *haystack, size_t nlst, int needlemin, int needlemax)
  \brief Try to find a descriptor in an array between two limits
  \param [in] haystack Array of integers as descriptors
  \param [in] nlst Number of descriptors in array
  \param [in] needlemin Minimum descriptor to find
  \param [in] needlemax Maximum descriptor to find
  \return 1 if found (descriptor >= needlemin and <= needlemax), 0 otherwise
*/
int find_descriptor_interval ( const int *haystack, size_t nlst, int needlemin, int needlemax )
{
  size_t i = 0;

  while ( ( i < nlst ) && ( haystack[i] > needlemax || haystack[i] < needlemin ) )
    {
      i++;
    }
  return ( i < nlst );
}

/*!
  \fn static int find_other_station(const struct bufr_subset_sequence_data *sq, int *first, int *other)
  \brief Check if a subset has the data of more than one station
  \param [in] sq Pointer to struct \ref bufr_subset_sequence_data with the values of the subset
  \param [out] first WMO index (IIiii) of the first station
  \param [out] other WMO index (IIiii) of the first station that differs from it
  \return 1 if there is a different station, 0 otherwise
*/
static int find_other_station ( const struct bufr_subset_sequence_data *sq, int *first, int *other )
{
  size_t i;
  int block = -1, index;

  *first = -1;
  for ( i = 0; i < sq->nd; i++ )
    {
      const struct bufr_atom_data *a = &sq->sequence[i];

      if ( a->desc.f != 0 || a->desc.x != 1 || ( a->mask & DESCRIPTOR_VALUE_MISSING ) ||
           a->val < 0.0 || a->val > 999.0 ) // out of the range of IIiii
        continue;
      if ( a->desc.y == 1 ) // 0 01 001, WMO block number
        block = ( int ) a->val;
      else if ( a->desc.y == 2 && block >= 0 ) // 0 01 002, WMO station number
        {
          index = block * 1000 + ( int ) a->val;
          if ( *first < 0 )
            *first = index;
          else if ( index != *first )
            {
              *other = index;
              return 1;
            }
        }
    }
  return 0;
}

/*!
  \fn int parse_subset_sequence(struct metreport *m, struct bufr_subset_sequence_data *sq, struct bufr2tac_subset_state *st,  const int *kdtlst, size_t nlst, const int *ksec1, char *err)
  \brief Parse a sequence of expanded descriptors for a subset
  \param [in,out] m Pointer to struct \ref metreport where to set the data
  \param [in] sq Pointer to struct \ref bufr_subset_sequence_data where the values for sequence of descriptors for a subset has been decoded
  \param [in,out] st Pointer to struct \ref bufr2tac_subset_state
  \param [in] kdtlst Array of integers with descriptors
  \param [in] nlst Number of descriptors in kdtlst
  \param [in] ksec1 Array of auxiliary integers decoded by bufrdc ECMWF library
  \param [out] err String where to write errors if any
  \return 0 on success, 1 on error
*/
int parse_subset_sequence ( struct metreport *m, struct bufr_subset_sequence_data *sq, struct bufr2tac_subset_state *st,  const int *kdtlst, size_t nlst, const int *ksec1, char *err )
{
  int station, other;

  /* Clean the state */
  memset ( st, 0, sizeof ( struct bufr2tac_subset_state ) );

  // Some BUFR repeat the template for several stations in one subset (25 of Latvia, UMRR 2021). A report
  // is made from one subset, so it would mix the data of all of them
  if ( find_other_station ( sq, &station, &other ) )
    {
      snprintf ( err, ERR_SIZE, "Several stations in one subset (%05d, %05d...)", station, other );
      return 1;
    }

  /* First task to do is figure out the type of report */
  switch ( ksec1[5] )
    {
    case 0:
      // Some centres (e.g. RKSK) give the expanded contents of 3 07 071 and 3 07 072 instead of the sequences:
      // international data subcategory 20 (CLIMAT) with the mean of daily maximum and minimum temperatures
      // (0 12 118, 0 12 119) of 3 07 071. Lists of daily values with subcategory 20 have no such data
      if ( find_descriptor_interval ( kdtlst, nlst, 307071, 307073 ) ||
           ( ksec1[6] == 20 && find_descriptor ( kdtlst, nlst, 12118 ) && find_descriptor ( kdtlst, nlst, 12119 ) ) )
        {
          strcpy ( st->type_report, "CLIMAT" );  // FM-71 CLIMAT
        }
      else if ( find_descriptor ( kdtlst, nlst,307090 ) ||
                find_descriptor ( kdtlst, nlst,301092 ) )
        {
          // Explicit, unambiguous FM-14 sequence: check this before the
          // ksec1[6] (subcategory_local, a centre-specific and often unset
          // field) fallback below, otherwise a message reporting
          // subcategory_local == 0 would be misclassified as AAXX even
          // though it contains 307090/301092.
          strcpy ( st->type_report,"OOXX" );  // FM-14 synop-mobil
        }
      else if ( find_descriptor ( kdtlst, nlst, 308009 ) ||
                find_descriptor ( kdtlst, nlst, 308014 ) )
        {
          strcpy ( st->type_report,"BBXX" );  // FM-13 ship (308014: VOS observation data)
        }
      else if ( find_descriptor_interval ( kdtlst, nlst, 307079, 307086 ) ||
                find_descriptor ( kdtlst, nlst,307091 ) ||
                find_descriptor ( kdtlst, nlst,307092 ) ||
                find_descriptor ( kdtlst, nlst,307096 ) ||
                find_descriptor ( kdtlst, nlst,307182 ) ||
                ksec1[6] == 0 || ksec1[6] == 1 || ksec1[6] == 2 )
        {
          if (find_descriptor (kdtlst, nlst, 1010 ) )
             strcpy ( st->type_report,"BBXX" );  // Fixed Buoy platform as ship
          else
             strcpy ( st->type_report,"AAXX" );  // FM-12 synop
        }
      else if ( ksec1[6] == 3 || ksec1[6] == 4 || ksec1[6] == 5 )
        {
          strcpy ( st->type_report,"OOXX" );  // FM-14 synop-mobil
        }
      break;
    case 1:
      if ( find_descriptor_interval ( kdtlst, nlst, 308004, 308005 ) ||
           find_descriptor ( kdtlst, nlst,301093 ) ||
           find_descriptor ( kdtlst, nlst,308009 ) || 
           find_descriptor ( kdtlst, nlst,308014 ) ||  // VOS observation data
           find_descriptor ( kdtlst, nlst,1011 ) )
        {
          strcpy ( st->type_report,"BBXX" );  // FM-13 ship
        }
      else if ( find_descriptor_interval ( kdtlst, nlst, 308001, 308003 ) ||
                find_descriptor ( kdtlst, nlst,315008 ) ||
                find_descriptor ( kdtlst, nlst,315009 ) ||
                find_descriptor ( kdtlst, nlst,1005 ) ||
                find_descriptor ( kdtlst, nlst,2036 ) ||
                find_descriptor ( kdtlst, nlst,2149 ) ||
                ksec1[6] == 25 )
        {
          strcpy ( st->type_report,"ZZYY" );  // FM-18 buoy
        }
      else if ( find_descriptor_interval ( kdtlst, nlst, 308011, 308013 ) )
        {
          strcpy ( st->type_report, "CLIMAT SHIP" );  // FM-71 CLIMAT SHIP
        }
      else if ( find_descriptor ( kdtlst, nlst,307090 ) )
        {
          // FIXME Some FM-14 are coded as category 1
          strcpy ( st->type_report,"OOXX" );  // FM-14 synop-mobil
        }
      break;
    case 2:
      if ( find_descriptor_interval ( kdtlst, nlst, 309050, 309051 ) )
        {
          strcpy ( st->type_report,"PPXX" );  // PILOT, PILOT SHIP or PILOT MOBIL
        }
      else if ( find_descriptor ( kdtlst, nlst, 309052 ) ||
                find_descriptor ( kdtlst, nlst, 309057 ) 
              )
        {
          strcpy ( st->type_report,"TTXX" );  // TEMP, TEMP SHIP, TEMP MOBIL
        }
      break;
    default:
      break;
    }

  // Some centres put a wrong data category in Section 1 (e.g. EBUM buoys with 3 15 008 as category 0,
  // WIIX ships with 3 08 014 as category 31). When the category gives no type, these templates,
  // which can only be a buoy or a ship, decide it
  if ( st->type_report[0] == '\0' )
    {
      if ( find_descriptor ( kdtlst, nlst, 315008 ) || find_descriptor ( kdtlst, nlst, 315009 ) )
        {
          strcpy ( st->type_report, "ZZYY" );  // FM-18 buoy
        }
      else if ( find_descriptor ( kdtlst, nlst, 308009 ) || find_descriptor ( kdtlst, nlst, 308014 ) )
        {
          strcpy ( st->type_report, "BBXX" );  // FM-13 ship
        }
    }

  if ( st->type_report[0] == '\0' )
    {
      if ( ksec1[5] > 2 )
        snprintf ( err, ERR_SIZE, "The data category %d is not parsed at the moment", ksec1[5] );
      else
        snprintf ( err, ERR_SIZE, "Cannot find the report type\n" );
      return 1;
    }

  //if(DEBUG)
  //  printf("Going to parse a %s report\n", st->type_report);


  if ( strcmp ( st->type_report,"AAXX" ) == 0 || strcmp ( st->type_report,"BBXX" ) == 0 || strcmp ( st->type_report,"OOXX" ) == 0 )
    {
      // Parse FM-12, FM-13 and FM-14
      if ( parse_subset_as_synop ( m, st, sq, err ) == 0 )
        {
          bufr2tac_print_error(&st->e, BUFR2TAC_DEBUG_LEVEL);
          return print_synop_report ( m );
        }
        
    }
  else if ( strcmp ( st->type_report,"ZZYY" ) == 0 )
    {
      // parse BUOY
      if ( parse_subset_as_buoy ( m, st, sq, err ) == 0 )
        {
          bufr2tac_print_error(&st->e, BUFR2TAC_DEBUG_LEVEL);
          return print_buoy_report ( m );
        }
    }
  else if ( strcmp ( st->type_report,"TTXX" ) == 0 )
    {
      // psrse TEMP
      if ( parse_subset_as_temp ( m, st, sq, err ) == 0 )
        {
          bufr2tac_print_error(&st->e, BUFR2TAC_DEBUG_LEVEL);
          return print_temp_report ( m );
        }
    }
  else if ( strcmp ( st->type_report,"PPXX" ) == 0 )
    {
      // parse PILOT
      if ( parse_subset_as_pilot ( m, st, sq, err ) == 0 )
        {
          bufr2tac_print_error(&st->e, BUFR2TAC_DEBUG_LEVEL);
          return print_pilot_report ( m );
        }
    }
  else if ( strcmp ( st->type_report,"CLIMAT" ) == 0 )
    {
      // psrse CLIMAT
      if ( parse_subset_as_climat ( m, st, sq, err ) == 0 )
        {
          bufr2tac_print_error(&st->e, BUFR2TAC_DEBUG_LEVEL);
          return print_climat_report ( m );
        }
    }

  // when reached this point we have han error
  bufr2tac_print_error(&st->e, BUFR2TAC_DEBUG_LEVEL);
  return 1;
}

/*!
  \fn static size_t find_observations(const struct bufrdeco_subset_sequence_data *sq, size_t *start, size_t *len)
  \brief Finds the observations of a subset that has several ones of the same station
  \param [in] sq Pointer to the data of the subset
  \param [out] start Index of the first datum of the first observation
  \param [out] len Amount of data of each observation
  \return The amount of observations, 1 if the subset is not of this kind

  LOWM sends in a subset the observations of a station every 10 minutes: the data of the station, a
  delayed replicator, and a block for each observation that begins with its date. To be sure that it is
  this and not other thing, the blocks have to fill the rest of the subset and to be all equal.
*/
static size_t find_observations ( const struct bufrdeco_subset_sequence_data *sq, size_t *start, size_t *len )
{
  size_t i, j, n;

  *start = 0;
  *len = sq->nd;
  for ( i = 1; i < sq->nd; i++ )
    {
      if ( sq->sequence[i].desc.f == 0 && sq->sequence[i].desc.x == 4 && sq->sequence[i].desc.y == 1 )
        break; // the first year
    }
  if ( i >= sq->nd || sq->sequence[i - 1].desc.f != 0 || sq->sequence[i - 1].desc.x != 31 ||
       sq->sequence[i - 1].desc.y > 2 || ( sq->sequence[i - 1].mask & DESCRIPTOR_VALUE_MISSING ) ||
       sq->sequence[i - 1].val < 2.0 )
    return 1;

  n = ( size_t ) sq->sequence[i - 1].val;
  if ( ( sq->nd - i ) % n || ( sq->nd - i ) / n < 5 )
    return 1;
  *len = ( sq->nd - i ) / n;
  for ( j = i; j < sq->nd; j++ )
    {
      const struct bufr_descriptor *d = &sq->sequence[j].desc, *d0 = &sq->sequence[i + ( j - i ) % *len].desc;

      if ( d->f != d0->f || d->x != d0->x || d->y != d0->y ||
           ( j - i < 5 && ( d->f != 0 || d->x != 4 || d->y != j - i + 1 ) ) ) // from the year to the minute
        {
          *len = sq->nd;
          return 1;
        }
    }
  *start = i;
  return n;
}

/*!
  \fn int bufr2tac_count_observations(const struct bufrdeco *b)
  \brief Gives how many observations has the subset just decoded by bufrdeco
  \param [in] b Pointer to the \ref bufrdeco with the subset already decoded
  \return The amount of observations. It is 1 for almost all the BUFR, 0 if there is no data

  Each one gives a report with bufr2tac_parse_observation()
*/
int bufr2tac_count_observations ( const struct bufrdeco *b )
{
  size_t start, len;

  if ( b == NULL || b->seq.sequence == NULL || b->seq.nd == 0 )
    return 0;
  return ( int ) find_observations ( &b->seq, &start, &len );
}

/*!
  \fn int bufr2tac_parse_subset(struct metreport *m, struct bufr2tac_subset_state *st, struct bufrdeco *b, char *err)
  \brief Gets the TAC of the subset just decoded by bufrdeco
  \param [in,out] m Pointer to the \ref metreport where to set the report. The caller cleans it with
  bufr2tac_clean_metreport() and sets m->subset and the options of m->print_mask (PRINT_BITMASK_*)
  before the call; this function keeps them and sets m->h to the GTS header of b
  \param [out] st Pointer to the \ref bufr2tac_subset_state used while parsing (cleaned here)
  \param [in] b Pointer to the \ref bufrdeco with the subset already decoded, as left by
  bufrdeco_get_subset_sequence_data() or bufrdeco_get_target_subset_sequence_data()
  \param [out] err String of at least ERR_SIZE chars where to write the error, if any
  \return 0 if the subset gives a report, 1 otherwise (err says why)

  This is the entry point to libbufr2tac for a program that decodes with libbufrdeco: it does what
  every such program had to do by itself (bufrtotac, and the filters of ogimet), which is to turn the
  unexpanded descriptors of Section 3 into integers FXXYYY and to give the data category and the
  international data subcategory of Section 1, and then calls parse_subset_sequence().

  If the subset has several observations, the report is the one of the last. To get all of them see
  bufr2tac_count_observations() and bufr2tac_parse_observation().

  The subcategory is the international one (Common Code Table C-13), not the local one: the choice of
  report type in parse_subset_sequence() compares it with the values of C-13.
*/
int bufr2tac_parse_subset(struct metreport* m, struct bufr2tac_subset_state* st, struct bufrdeco* b, char* err)
{
  int n = bufr2tac_count_observations ( b );

  return bufr2tac_parse_observation ( m, st, b, n > 0 ? n - 1 : 0, err );
}

/*!
  \fn int bufr2tac_parse_observation(struct metreport *m, struct bufr2tac_subset_state *st, struct bufrdeco *b, int k, char *err)
  \brief Gets the TAC of one of the observations of the subset just decoded by bufrdeco
  \param [in,out] m Pointer to the \ref metreport where to set the report, as in bufr2tac_parse_subset().
  It has to be cleaned before each observation
  \param [out] st Pointer to the \ref bufr2tac_subset_state used while parsing (cleaned here)
  \param [in] b Pointer to the \ref bufrdeco with the subset already decoded
  \param [in] k Index of the observation, from 0 to bufr2tac_count_observations() - 1
  \param [out] err String of at least ERR_SIZE chars where to write the error, if any
  \return 0 if the observation gives a report, 1 otherwise (err says why)

  The report is made only with the data of the station and the ones of this observation, so a value that is
  missing in it is not taken from another one.
*/
int bufr2tac_parse_observation(struct metreport* m, struct bufr2tac_subset_state* st, struct bufrdeco* b, int k, char* err)
{
  struct bufrdeco_subset_sequence_data one, *sq;
  int ksec1[40]; // only elements 5 and 6 are used, the layout comes from the ECMWF bufrdc library
  int *kdtlst, res;
  size_t i, nlst, nobs, start, len;

  if ( m == NULL || st == NULL || b == NULL || err == NULL )
    {
      return 1;
    }

  nlst = ( size_t ) b->sec3.ndesc;
  if ( nlst == 0 )
    {
      snprintf ( err, ERR_SIZE, "%s(): no descriptors in Section 3", __func__ );
      return 1;
    }

  if ( ( kdtlst = ( int * ) calloc ( nlst, sizeof ( int ) ) ) == NULL )
    {
      snprintf ( err, ERR_SIZE, "%s(): cannot alloc memory for the descriptor list", __func__ );
      return 1;
    }

  sq = &b->seq;
  nobs = find_observations ( sq, &start, &len );
  if ( k < 0 || ( size_t ) k >= nobs )
    {
      snprintf ( err, ERR_SIZE, "%s(): the subset has no observation %d", __func__, k );
      free ( ( void * ) kdtlst );
      return 1;
    }
  if ( nobs > 1 )
    {
      // the data of the station followed by the ones of this observation
      one = b->seq;
      one.nd = start + len;
      one.dim = one.nd;
      if ( ( one.sequence = ( struct bufr_atom_data * ) malloc ( one.nd * sizeof ( struct bufr_atom_data ) ) ) == NULL )
        {
          snprintf ( err, ERR_SIZE, "%s(): cannot alloc memory for the observation", __func__ );
          free ( ( void * ) kdtlst );
          return 1;
        }
      memcpy ( one.sequence, b->seq.sequence, start * sizeof ( struct bufr_atom_data ) );
      memcpy ( one.sequence + start, b->seq.sequence + start + ( size_t ) k * len, len * sizeof ( struct bufr_atom_data ) );
      sq = &one;
    }

  // descriptors as integers FXXYYY, as the ECMWF library gave them
  for ( i = 0; i < nlst; i++ )
    {
      descriptor_to_integer ( &kdtlst[i], &b->sec3.unexpanded[i] );
    }

  memset ( ksec1, 0, sizeof ( ksec1 ) );
  ksec1[5] = b->sec1.category;
  ksec1[6] = b->sec1.subcategory;

  m->h = &b->header;
  res = parse_subset_sequence ( m, sq, st, kdtlst, nlst, ksec1, err );
  if ( nobs > 1 )
    {
      free ( ( void * ) one.sequence );
      st->a = st->a1 = NULL; // they pointed to the data just freed
    }
  free ( ( void * ) kdtlst );
  return res;
}
