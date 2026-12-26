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
 \file bufrdeco_wmo.c
 \brief This file has the code to read bufr files from WMO csv files
*/
#include "bufrdeco_internal.h"

/*!
   And these are the default directories when using WMO csv table files
*/
const char DEFAULT_BUFRTABLES_WMO_CSV_DIR1[] = "/usr/local/share/bufr2synop/";
const char DEFAULT_BUFRTABLES_WMO_CSV_DIR2[] = "/usr/share/bufr2synop/";

/*!
  \fn int get_wmo_tablenames ( struct bufrdeco *b)
  \brief Get the complete pathnames for WMO csv table files needed by a bufr message
  \param [in,out] b Pointer for a struct \ref bufrdeco
  \return if success return 0, otherwise 1

  For WMO files this format is adopted
       BUFR_XX_Y_Z_TableB_en for table B
       BUFR_XX_Y_Z_CodeFlag for Code table and Flag table. This is equivalent to table C in ECMWF package
       BUFR_XX_Y_Z_TableD_en for table D

  XX is the Version number of master table used
  Y is the revision (currently ignored)
  Z is minor revision (currently ignored)
*/
int get_wmo_tablenames ( struct bufrdeco *b )
{
  struct stat st;
  char aux[BUFRDECO_PATH_LENGTH - 32];

  bufrdeco_assert ( b != NULL );

  if ( b->bufrtables_dir[0] == '\0' )
    {
      // try to guess directory
      if ( stat ( DEFAULT_BUFRTABLES_WMO_CSV_DIR1, &st ) )
        {
          if ( stat ( DEFAULT_BUFRTABLES_WMO_CSV_DIR2, &st ) )
            {
              return 1;
            }
          else
            {
              if ( S_ISDIR ( st.st_mode ) )
                {
                  strcpy ( aux, DEFAULT_BUFRTABLES_WMO_CSV_DIR2 );
                }
            }
        }
      else
        {
          if ( S_ISDIR ( st.st_mode ) )
            {
              strcpy ( aux, DEFAULT_BUFRTABLES_WMO_CSV_DIR1 );
            }
        }
    }
  else
    {
      size_t n;

      strncpy_safe ( aux, b->bufrtables_dir, sizeof ( aux ) - 1 );
      // the names of the tables are appended to aux, so a directory given without its final '/'
      // (bufrtotac -t share) would give paths like shareBUFR_46_0_0_TableB_en.csv
      n = strlen ( aux );
      if ( n && aux[n - 1] != '/' )
        {
          aux[n] = '/';
          aux[n + 1] = '\0';
        }
    }

  switch ( b->sec1.master_version )
    {
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
      snprintf ( b->tables->b.path, sizeof ( b->tables->b.path ),"%sBUFR_13_0_0_TableB_en.csv", aux );
      snprintf ( b->tables->c.path, sizeof ( b->tables->c.path ),"%sBUFR_13_0_0_TableC_en.csv", aux );
      snprintf ( b->tables->d.path, sizeof ( b->tables->d.path ),"%sBUFR_13_0_0_TableD_en.csv", aux );
      break;
    case 18:
      snprintf ( b->tables->b.path, sizeof ( b->tables->b.path ),"%sBUFR_18_1_0_TableB_en.csv", aux );
      snprintf ( b->tables->c.path, sizeof ( b->tables->c.path ),"%sBUFR_18_1_0_TableC_en.csv", aux );
      snprintf ( b->tables->d.path, sizeof ( b->tables->d.path ),"%sBUFR_18_1_0_TableD_en.csv", aux );
      break;
    case 19:
      snprintf ( b->tables->b.path, sizeof ( b->tables->b.path ),"%sBUFR_19_1_1_TableB_en.csv", aux );
      snprintf ( b->tables->c.path, sizeof ( b->tables->c.path ),"%sBUFR_19_1_1_TableC_en.csv", aux );
      snprintf ( b->tables->d.path, sizeof ( b->tables->d.path ),"%sBUFR_19_1_1_TableD_en.csv", aux );
      break;
    case 22:
      snprintf ( b->tables->b.path, sizeof ( b->tables->b.path ),"%sBUFR_22_0_1_TableB_en.csv", aux );
      snprintf ( b->tables->c.path, sizeof ( b->tables->c.path ),"%sBUFR_22_0_1_TableC_en.csv", aux );
      snprintf ( b->tables->d.path, sizeof ( b->tables->d.path ),"%sBUFR_22_0_1_TableD_en.csv", aux );
      break;
    case 14:
    case 15:
    case 16:
    case 17:
    case 20:
    case 21:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 39:  
    case 40:  
    case 41:
    case 42:
    case 43:
    case 44: 
    case 45:
    case 46:
      snprintf ( b->tables->b.path, sizeof ( b->tables->b.path ),"%sBUFR_%d_0_0_TableB_en.csv", aux, b->sec1.master_version );
      snprintf ( b->tables->c.path, sizeof ( b->tables->c.path ),"%sBUFR_%d_0_0_TableC_en.csv", aux, b->sec1.master_version );
      snprintf ( b->tables->d.path, sizeof ( b->tables->d.path ),"%sBUFR_%d_0_0_TableD_en.csv", aux, b->sec1.master_version );
      break;
    case 38:
      snprintf ( b->tables->b.path, sizeof ( b->tables->b.path ),"%sBUFR_%d_1_0_TableB_en.csv", aux, b->sec1.master_version );
      snprintf ( b->tables->c.path, sizeof ( b->tables->c.path ),"%sBUFR_%d_1_0_TableC_en.csv", aux, b->sec1.master_version );
      snprintf ( b->tables->d.path, sizeof ( b->tables->d.path ),"%sBUFR_%d_1_0_TableD_en.csv", aux, b->sec1.master_version );
      break;
    default: // last version for BUFR tables
      snprintf ( b->tables->b.path, sizeof ( b->tables->b.path ),"%sBUFR_46_0_0_TableB_en.csv", aux );
      snprintf ( b->tables->c.path, sizeof ( b->tables->c.path ),"%sBUFR_46_0_0_TableC_en.csv", aux );
      snprintf ( b->tables->d.path, sizeof ( b->tables->d.path ),"%sBUFR_46_0_0_TableD_en.csv", aux );
      break;
    }

  // Check if local tables are needed, when sec1.master_local_version not zero. 
  // Thne tables needed are in local directory, and with the named schema 
  // local/tableB_LOCAL_XX_Y_Z.csv 
  // local/tableC_LOCAL_XX_Y_Z.csv 
  // local/tableD_LOCAL_XX_Y_Z.csv, where XX is sec1.master_local, Y is sec1.centre and Z is sec1.subcentre
  // if Z version for a subcentre is not found, then 0 is used as version, and then the file named local/tableB_LOCAL_XX_Y_0.csv is searched. 
  // If not found, then local tables are not use 
  // note that some local tables may not exist, but if at least one exist, then local tables are used, and the missing ones are not used but with the same format as WMO tables.

  // Always clean the local tables path. Struct b->tables is kept between two calls to bufrdeco_reset(),
  // so if this BUFR does not use local tables, the local paths of the previous BUFR must not remain,
  // otherwise its local tables are mixed with the master tables of this one
  b->tables->b.local_path[0] = '\0';
  b->tables->c.local_path[0] = '\0';
  b->tables->d.local_path[0] = '\0';

  if ( (b->mask & BUFRDECO_LOCAL_TABLES) && b->sec1.master_local != 0 )
    {
      // set the new local tables paths
      char local_path[BUFRDECO_PATH_LENGTH];

      // local table B
      snprintf ( local_path, sizeof ( local_path ), "%slocal/tableB_LOCAL_%u_%u_%u.csv", aux, b->sec1.master_local, b->sec1.centre, b->sec1.subcentre );
      if ( ! stat ( local_path, &st ) )
        {
          strncpy( b->tables->b.local_path, local_path, sizeof ( b->tables->b.local_path ) );
        }
      else
        {
          // if not found with subcentre, try with subcentre 0
          snprintf ( local_path, sizeof ( local_path ), "%slocal/tableB_LOCAL_%u_%u_0.csv", aux, b->sec1.master_local, b->sec1.centre );
          if ( ! stat ( local_path, &st ) )
            {
              strncpy( b->tables->b.local_path, local_path, sizeof ( b->tables->b.local_path ) );
            }
        }

      // local table C
      snprintf ( local_path, sizeof ( local_path ), "%slocal/tableC_LOCAL_%u_%u_%u.csv", aux, b->sec1.master_local, b->sec1.centre, b->sec1.subcentre );
      if ( ! stat ( local_path, &st ) )
        {
          strncpy( b->tables->c.local_path, local_path, sizeof ( b->tables->c.local_path ) );
        }
      else
        {
          // if not found with subcentre, try with subcentre 0
          snprintf ( local_path, sizeof ( local_path ), "%slocal/tableC_LOCAL_%u_%u_0.csv", aux, b->sec1.master_local, b->sec1.centre );
          if ( ! stat ( local_path, &st ) )
            {
              strncpy( b->tables->c.local_path, local_path, sizeof ( b->tables->c.local_path ) );
            }
        }

      // local table D  
      snprintf ( local_path, sizeof ( local_path ), "%slocal/tableD_LOCAL_%u_%u_%u.csv", aux, b->sec1.master_local, b->sec1.centre, b->sec1.subcentre );
      if ( ! stat ( local_path, &st ) )
        {
          strncpy( b->tables->d.local_path, local_path, sizeof ( b->tables->d.local_path ) );
        }
      else
        {
          // if not found with subcentre, try with subcentre 0
          snprintf ( local_path, sizeof ( local_path ), "%slocal/tableD_LOCAL_%u_%u_0.csv", aux, b->sec1.master_local, b->sec1.centre );
          if ( ! stat ( local_path, &st ) )
            {
              strncpy( b->tables->d.local_path, local_path, sizeof ( b->tables->d.local_path ) );
            }
        }
    }

  return 0;
}

/*!
  \fn static int bufrdeco_is_cached ( const struct bufrdeco *b )
  \brief Checks whether b->tables is an element of the cache
  \param [in] b Pointer to the basic struct
  \return 1 if it is, 0 otherwise
*/
static int bufrdeco_is_cached ( const struct bufrdeco *b )
{
  buf_t i;

  for ( i = 0; i < BUFRDECO_TABLES_CACHE_SIZE; i++ )
    {
      if ( b->tables != NULL && b->cache.tab[i] == b->tables )
        return 1;
    }
  return 0;
}

/*!
  \fn static int bufrdeco_same_tables ( const struct bufr_tables *t, const struct bufr_tables *n )
  \brief Checks whether some tables were read from the files that are needed now
  \param [in] t Tables already read
  \param [in] n Struct with the paths of the files needed
  \return 1 if they are the same files, 0 otherwise

  A table that could not be read has an empty old_path, so it is never the same.
*/
static int bufrdeco_same_tables ( const struct bufr_tables *t, const struct bufr_tables *n )
{
  return strcmp ( t->b.old_path, n->b.path ) == 0 && strcmp ( t->b.local_path_old, n->b.local_path ) == 0 &&
         strcmp ( t->c.old_path, n->c.path ) == 0 && strcmp ( t->c.local_path_old, n->c.local_path ) == 0 &&
         strcmp ( t->d.old_path, n->d.path ) == 0 && strcmp ( t->d.local_path_old, n->d.local_path ) == 0;
}

/*!
  \fn static int bufrdeco_cache_get_tables ( struct bufrdeco *b )
  \brief Sets b->tables to the element of the cache with the tables of a BUFR, or to the one where to read them
  \param [in,out] b Pointer to the basic struct, with Section 1 already parsed
  \return 0 on success, 1 otherwise

  The key is the path of the files, not the version and the centre: most of the centres have no local
  tables and share the ones of WMO. When they are not in the cache the oldest element is replaced.
*/
static int bufrdeco_cache_get_tables ( struct bufrdeco *b )
{
  struct bufr_tables_cache *c = & ( b->cache );
  struct bufr_tables *names, *t = NULL;
  buf_t i;

  if ( b->tables == NULL && bufrdeco_init_tables ( & ( b->tables ) ) )
    {
      snprintf ( b->error, sizeof ( b->error ), "%s(): Cannot allocate memory for tables\n", __func__ );
      return 1;
    }

  // The paths are written in the current tables. This does not spoil them: what was read is in old_path
  if ( get_wmo_tablenames ( b ) )
    {
      snprintf ( b->error, sizeof ( b->error ),"%s(): Cannot find bufr tables\n", __func__ );
      return 1;
    }
  names = b->tables;

  for ( i = 0; i < BUFRDECO_TABLES_CACHE_SIZE && t == NULL; i++ )
    {
      if ( c->tab[i] != NULL && bufrdeco_same_tables ( c->tab[i], names ) )
        t = c->tab[i];
    }

  if ( t == NULL )
    {
      i = c->next;
      if ( c->tab[i] == NULL )
        {
          // the tables allocated by bufrdeco_init() are the first element
          if ( bufrdeco_is_cached ( b ) == 0 )
            c->tab[i] = b->tables;
          else if ( bufrdeco_init_tables ( & ( c->tab[i] ) ) )
            {
              snprintf ( b->error, sizeof ( b->error ), "%s(): Cannot allocate memory for tables\n", __func__ );
              return 1;
            }
          ( c->nt )++;
        }
      t = c->tab[i];
      c->ver[i] = ( int8_t ) b->sec1.master_version;
      c->local_ver[i] = ( int8_t ) b->sec1.master_local;
      c->centre[i] = ( int8_t ) b->sec1.centre;
      c->subcentre[i] = ( int8_t ) b->sec1.subcentre;
      c->next = ( i + 1 ) % BUFRDECO_TABLES_CACHE_SIZE;
    }

  if ( t != names )
    {
      memcpy ( t->b.path, names->b.path, sizeof ( t->b.path ) );
      memcpy ( t->b.local_path, names->b.local_path, sizeof ( t->b.local_path ) );
      memcpy ( t->c.path, names->c.path, sizeof ( t->c.path ) );
      memcpy ( t->c.local_path, names->c.local_path, sizeof ( t->c.local_path ) );
      memcpy ( t->d.path, names->d.path, sizeof ( t->d.path ) );
      memcpy ( t->d.local_path, names->d.local_path, sizeof ( t->d.local_path ) );
      // the tables that are not in the cache have no other owner
      if ( bufrdeco_is_cached ( b ) == 0 )
        bufrdeco_free_tables ( & ( b->tables ) );
      b->tables = t;
    }
  return 0;
}

/*!
  \fn int bufr_read_tables (struct bufrdeco *b)
  \brief Read the tables according with bufr file data from a bufr table directory
  \param [in,out] b Basic struct with needed data
  \return if success return 0, otherwise 1

  The default directories where to search bufr tables are stored in \ref DEFAULT_BUFRTABLES_WMO_CSV_DIR1 and \ref DEFAULT_BUFRTABLES_WMO_CSV_DIR2
*/
int bufr_read_tables ( struct bufrdeco *b )
{
  bufrdeco_assert ( b != NULL );

  if ( b->mask & BUFRDECO_USE_TABLES_CACHE )
    {
      // When using cache, member b->tables is actually a pointer in array b->cache.tab[]
      if ( bufrdeco_cache_get_tables ( b ) )
        {
          return 1;
        }
    }
  else
    {
      // If tables still not initialized then do it
      if ( b->tables == NULL && bufrdeco_init_tables ( & ( b->tables ) ) )
        {
          snprintf ( b->error, sizeof ( b->error ), "%s(): Cannot allocate memory for tables\n", __func__ );
          return 1;
        }
      // get tablenames
      if ( get_wmo_tablenames ( b ) )
        {
          snprintf ( b->error, sizeof ( b->error ),"%s(): Cannot find bufr tables\n", __func__ );
          return 1;
        }
    }

  // And now read the tables. If they are the ones already in b->tables, only the original values are restored
  if ( bufr_read_tableB ( b ) || bufr_read_tableC ( b ) || bufr_read_tableD ( b ) )
    {
      return 1;
    }
  return 0;
}

/*!
 * \fn int bufrdeco_free_cache_tables (struct bufr_tables_cache *c)
 * \brief deallocate and clean a \ref bufr_tables_cache
 * \param [in,out] c Pointer to the struct to clean
 * \return 0 if success
 */
int bufrdeco_free_cache_tables ( struct bufr_tables_cache *c )
{
  buf_t  i;

  for ( i = 0; i < BUFRDECO_TABLES_CACHE_SIZE; i++ )
    {
      if ( c->tab[i] )
        {
          free ( ( void * ) c->tab[i] );
        }
    }
  // then clean
  memset ( c, 0, sizeof ( struct bufr_tables_cache ) );
  return 0;
}
