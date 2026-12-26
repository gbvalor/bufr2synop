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
 \file bufrtotac_io.c
 \brief file with the i/o code for binary bufrtotac
 */
#ifndef CONFIG_H
# include "config.h"
# define CONFIG_H
#endif

#include "bufrtotac.h"

/*!
  \fn void bufrtotac_print_usage(void)
  \brief Print usage help message to stdout
*/
void bufrtotac_print_usage ( void )
{
  bufrtotac_print_version ();
  printf ( "\nUsage: \n" );
  printf ( "%s {-i input_file | -I list_of_files} [-t bufrtable_dir] [-o output] [-s] [-v][-j][-x][-X][-c][-h][more optional args....]\n", SELF );
  printf ( "       -c. The output is in csv format\n" );
  printf ( "       -D debug level. 0 = No debug, 1 = Debug, 2 = Verbose debug (default = 0)\n" );
  printf ( "       -E. Print expanded tree in json format\n" );
  printf ( "       -F station[,YYYYMMDDHHmm]. With -l, list only this station (index, call sign or WIGOS id) and time. The time can be cut, as YYYYMMDDHH or YYYYMMDD\n" );
  printf ( "       -G. Print latitude, logitude and altitude \n" );
  printf ( "       -g. Print WIGOS ID\n" );
  printf ( "       -h Print this help\n" );
  printf ( "       -H. The output is in html format\n" );
  printf ( "       -i Input file. Complete input path file for bufr file\n" );
  printf ( "       -I list_of_files. Pathname of a file with the list of files to parse, one filename per line\n" );
  printf ( "       -j. The output is in json format\n" );
  printf ( "       -J. Output expanded subset SEC 4 data in json format\n");
  printf ( "       -l. List the stations of the BUFR with their subset, date and position, in json format, instead of the reports\n" );
  printf ( "       -N. Do not use local tables\n" );
  printf ( "       -n. Do not try to decode to TAC, just parse BUFR report\n" );
  printf ( "       -o output. Pathname of output file. Default is standar output\n" );
  printf ( "       -p mode. Permisive mode. Not strict about errors (1=permissive, 0=strict). Default is 1. Use -p 0 to enable strict mode\n" );
  printf ( "       -P. Print non mandatory Synop Sec 1. 2snTdTdTd, 3PoPoPoPo and 4PPPP as 2//// 3//// 4//// if no data available\n" );
  printf ( "       -R. Read bit_offsets file if exists. The path of these files is to add '.offs' to the name of input BUFR file\n");
  printf ( "       -s prints a long output with explained sequence of descriptors\n" );
  printf ( "       -S first..last . Print only results for subsets in range first..last (First subset available is 0). Default is all subsets\n" );
  printf ( "       -t bufrtable_dir. Pathname of bufr tables directory\n" );
  printf ( "       -T. Use cache of tables to optimize execution time\n");
  printf ( "       -W. Write bit_offsets file. The path of these files is to add '.offs' to the name of input BUFR file\n");
  printf ( "       -V. Verbose output\n" );
  printf ( "       -v. Print version\n" );
  printf ( "       -x. The output is in xml format\n" );
  printf ( "       -X. Try to extract an embebed bufr in a file seraching for a first '7777' after first 'BUFR'\n" );
  printf ( "       -B  bufr_xfile. In case of -X flag, write the extracted BUFR to bufr_xfile\n");
  printf ( "       -0. Prints BUFR Sec 0 information in json format\n");
  printf ( "       -1. Prints BUFR Sec 1 information in json format\n");
  printf ( "       -2. Prints BUFR Sec 2 information in json format\n");
  printf ( "       -3. Prints BUFR Sec 3 information in json format\n");
}

/*!
  \fn char *bufrtotac_get_version(char *version, size_t dversion, char *build, size_t dbuild, char *builder, size_t dbuilder, int *version_major, int *version_minor, int *version_patch)
  \brief Get strings with version information and build date and time
  \param [out] version pointer to string with version as result if not NULL
  \param [in] dversion dimension of string version
  \param [out] build pointer to string with compiler and compilation date and time if not NULL 
  \param [in] dbuild dimension of string build
  \param [out] builder pointer to string with builder utility. 'cmake' or 'autotools' if not NULL 
  \param [in] dbuilder dimension of string builder
  \param [out] version_major pointer to int with version_major component if not NULL
  \param [out] version_minor pointer to int with version_minor component if not NULL
  \param [out] version_patch pointer to int with version_patch component if not NULL
  
  \return string pointer version
 */
char *bufrtotac_get_version(char *version, size_t dversion, char *build, size_t dbuild, char *builder, size_t dbuilder, 
                           int *version_major, int *version_minor, int *version_patch)
{
  int major = 0, minor = 0, patch = 0;
  size_t used;

  if (version == NULL)
    return NULL;
  snprintf(version, dversion, "%s", VERSION);
  // default  
  sscanf(version, "%d.%d.%d", &major, &minor, &patch);

  if (build)
    {
       used = 0;
#if defined(__INTEL_COMPILER)
       used += snprintf(build + used, dbuild - used, "using INTEL C compiler icc %d.%d ", __INTEL_COMPILER, __INTEL_COMPILER_UPDATE);
#elif defined(__clang_version__) 
       used += snprintf(build + used, dbuild - used, "using clang C compiler %s ", __clang_version__);
#elif defined(__GNUC__) 
       used += snprintf(build + used, dbuild - used, "using GNU C compiler gcc %d.%d.%d ", __GNUC__ , __GNUC_MINOR__ , __GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER) 
       used += snprintf(build + used, dbuild - used, "using MICROSOFT C compiler %d ", _MSC_VER);
#else
       used += snprintf(build + used, dbuild - used, "using an unknown C compiler ");
#endif
       snprintf(build + used, dbuild - used,"at %s %s",__DATE__,__TIME__);
    }
    
  if (builder)
#ifdef BUILD_USING_CMAKE
    strncpy(builder, "cmake", dbuilder);
#else
    strncpy(builder, "autotools", dbuilder);
#endif    
  if (version_major)
    *version_major = major;
  if (version_minor)
    *version_minor = minor;
  if (version_patch)
    *version_patch = patch;
  return version;  
}

/*!
  \fn void bufrtotac_print_version(void)
  \brief Print version and build information to stdout
*/
void bufrtotac_print_version()
{
  char version[16], build[128], builder[32];

  bufrtotac_get_version ( version, sizeof (version), build, sizeof (build), builder, sizeof (builder), NULL, NULL, NULL );
  printf ( "%s: Version '%s' built %s and %s.\n", SELF, VERSION, build, builder );
  bufr2tac_get_version ( version, sizeof (version), build, sizeof (build), builder, sizeof (builder), NULL, NULL, NULL );
  printf ( "Linked to bufr2tac library version '%s' built %s and %s.\n", version, build, builder );
  bufrdeco_get_version ( version, sizeof (version), build, sizeof (build), builder, sizeof (builder), NULL, NULL, NULL );
  printf ( "Linked to bufrdeco library version '%s' built %s and %s.\n", version, build, builder );
}


/*!
  \fn int read_args( int _argc, char * _argv[])
  \brief read the arguments from stdio
  \param [in] _argc number of arguments passed
  \param [in] _argv array of arguments

  Returns 1 if succcess, -1 othewise
*/
int bufrtotac_read_args ( int _argc, char * _argv[] )
{
  int iopt;
  size_t i;
  char *c;
  char aux[128];

  // Initial and default values
  INPUTFILE[0] = '\0';
  OUTPUTFILE[0] = '\0';
  LISTOFFILES[0] = '\0';
  BUFRTABLES_DIR[0] = '\0';
  BUFR_XFILE[0] = '\0';
  VERBOSE = 0;
  SHOW_SEQUENCE = 0;
  DEBUG = 0;
  NFILES = 0;
  XML = 0;
  JSON = 0;
  CSV= 0;
  EXTRACT = 0;
  HTML = 0;
  NOTAC = 0;
  FIRST_SUBSET = 0;
  LAST_SUBSET = -1;
  PRINT_WIGOS_ID = 0;
  READ_OFFSETS = 0;
  WRITE_OFFSETS = 0;
  USE_CACHE = 0;
  PRINT_JSON_DATA = 0;
  PRINT_JSON_SEC1 = 0;
  PRINT_JSON_SEC2 = 0;
  PRINT_JSON_SEC3 = 0;
  PRINT_JSON_EXPANDED_TREE = 0;
  LOCAL_TABLES = 1; // by default try to read and use local tables if needed
  PRINT_SYNOP_NON_MANDATORY_SEC1 = 0;
  INVENTORY = 0;
  FIND_STATION[0] = '\0';
  FIND_DATIME[0] = '\0';

  /*
     Read input options
  */
  while ( ( iopt = getopt ( _argc, _argv, "cD:EF:hi:jJHI:lNnp:Po:S:st:TvgGVWRxX0123B:" ) ) !=-1 )
    switch ( iopt )
      {
      case 'i':
        if ( strlen ( optarg ) < BUFRDECO_PATH_LENGTH )
        {
          strcpy ( INPUTFILE, optarg );
          snprintf( OFFSETFILE, sizeof (OFFSETFILE), "%s.offs", INPUTFILE);
        }
        break;
        
      case 'E':
        PRINT_JSON_EXPANDED_TREE = 1;
        break;

      case 'l':
        INVENTORY = 1;
        break;

      case 'F':
        // station[,datetime], the station can be empty
        c = strchr ( optarg, ',' );
        i = c ? ( size_t ) ( c - optarg ) : strlen ( optarg );
        if ( i >= sizeof ( FIND_STATION ) ||
             ( c && ( strlen ( c + 1 ) > 12 || strspn ( c + 1, "0123456789" ) != strlen ( c + 1 ) ) ) )
          {
            // a wrong filter must not list all the stations
            printf ( "read_args(): bad argument '%s' for option -F\n", optarg );
            return -1;
          }
        snprintf ( FIND_STATION, sizeof ( FIND_STATION ), "%.*s", ( int ) i, optarg );
        snprintf ( FIND_DATIME, sizeof ( FIND_DATIME ), "%s", c ? c + 1 : "" );
        break;

      case 'j':
        JSON = 1;
        break;
        
      case 'J':
        PRINT_JSON_DATA = 1;
        break;
        
      case 'I':
        if ( strlen ( optarg ) < BUFRDECO_PATH_LENGTH )
          strcpy ( LISTOFFILES, optarg );
        break;
        
      case 'n':
        NOTAC = 1;
        break;
        
      case 'o':
        if ( strlen ( optarg ) < BUFRDECO_PATH_LENGTH )
          strcpy ( OUTPUTFILE, optarg );
        break;
        
      case 't':
        if ( strlen ( optarg ) < BUFRDECO_PATH_LENGTH )
          {
            strcpy ( BUFRTABLES_DIR, optarg );
          }
        break;
        
      case 'T':
        USE_CACHE = 1;
        break;

      case 'D':
        if ( strlen ( optarg ) < 2 )
          {
            DEBUG = atoi ( optarg );
            if (DEBUG < 3)
             bufr2tac_set_debug_level ( DEBUG ); // set debug level to bufr2tac library
          }
        break;
        
      case 'H':
        HTML = 1;
        break;
        
      case 'V':
        VERBOSE = 1;
        break;
        
      case 'v':
        bufrtotac_print_version();
        exit ( EXIT_SUCCESS );
        break;
        
      case 's':
        SHOW_SEQUENCE = 1;
        break;
        
      case 'S':
        // Process subset sequence to show
        if ( strlen ( optarg ) < 128 &&
             strspn ( optarg, "0123456789." ) == strlen ( optarg ) )
          {
            if ( strstr ( optarg, ".." ) != NULL )
              {
                strcpy ( aux, optarg );
                c = strstr ( aux, ".." );
                if ( strlen ( c ) > 2 )
                  {
                    LAST_SUBSET = atoi ( c + 2 );
                  }
                *c = '\0';
                if ( aux[0] )
                  {
                    FIRST_SUBSET = atoi ( aux );
                  }
              }
            else
              {
                FIRST_SUBSET = atoi ( optarg );
                LAST_SUBSET = FIRST_SUBSET;
              }
          }
        break;
        
      case 'x':
        XML = 1;
        break;
        
      case 'c':
        CSV = 1;
        break;
        
      case 'X':
        EXTRACT = 1;
        break;
        
      case 'g':
        PRINT_WIGOS_ID = 1;
        break;
        
      case 'G':
        PRINT_GEO = 1;
        break;
        
      case 'W':
        WRITE_OFFSETS = 1;
        break;
        
      case 'R':
         READ_OFFSETS = 1;
         break;
         
      case '0':
         PRINT_JSON_SEC0 = 1;
         break;

      case '1':
         PRINT_JSON_SEC1 = 1;
         break;
         
      case '2':
         PRINT_JSON_SEC2 = 1;
         break;
         
      case '3':
         PRINT_JSON_SEC3 = 1;
         break;
         
      case 'P':
         PRINT_SYNOP_NON_MANDATORY_SEC1 = 1;
         break;
         
      case 'B':
        if ( strlen ( optarg ) < BUFRDECO_PATH_LENGTH )
          strcpy ( BUFR_XFILE, optarg );
        break;

      case 'N':
         LOCAL_TABLES = 0;
         break;

      case 'p': // Set strict/permissive mode for bufr2tac library
        if ( strlen ( optarg ) < 2 &&
             strspn ( optarg, "01" ) == strlen ( optarg ) )
          {
            bufr2tac_set_strict_mode( atoi ( optarg ) == 0 ? 1 : 0);
          }
        break;  

      case 'h':
        bufrtotac_print_usage();
        exit ( EXIT_SUCCESS );

      default:
        // getopt has already said which option is wrong
        bufrtotac_print_usage();
        exit ( EXIT_FAILURE );
      }

  if ( INPUTFILE[0] == 0 && LISTOFFILES[0] == 0 )
    {
      printf ( "read_args(): It is needed an input file. Use -i or -I option\n" );
      bufrtotac_print_usage();
      return -1;
    }
    
  // Open oututfile if needed or stdout
  if (OUTPUTFILE[0])
  {
    if ((OUT = fopen (OUTPUTFILE,"w")) == NULL)
    {
      printf ( "%s(): Cannot open file %s to write to\n", __func__ , OUTPUTFILE);
      bufrtotac_print_usage();
      return -1;
    }
  }
  else
    OUT = stdout;
  
  return 1;
}

/*!
 * \fn int bufrtotac_parse_subset_sequence(struct metreport *m, struct bufr2tac_subset_state *st, struct bufrdeco *b, int k, char *err)
 * \brief Parse a BUFR subset sequence and convert to TAC format
 * \param [out] m pointer to struct \ref metreport where to store the parsed report
 * \param [in,out] st pointer to struct \ref bufr2tac_subset_state with parsing state
 * \param [in] b pointer to struct \ref bufrdeco with BUFR data
 * \param [in] k index of the observation, 0 if the subset has only one
 * \param [out] err string buffer to write error messages
 * \return 0 if success, 1 otherwise
 * 
 * Sets the options of this run in the report and calls bufr2tac_parse_observation() of the library
 */
int bufrtotac_parse_subset_sequence ( struct metreport *m, struct bufr2tac_subset_state *st,
                                      struct bufrdeco *b, int k, char *err )
{
  // options of this run, kept by bufr2tac_parse_observation()
  bufr2tac_clean_metreport( m );
  m->subset = SUBSET;

  if (PRINT_WIGOS_ID)
    m->print_mask |= PRINT_BITMASK_WIGOS;

  if (PRINT_GEO)
    m->print_mask |= PRINT_BITMASK_GEO;

  if (PRINT_SYNOP_NON_MANDATORY_SEC1) {
      m->print_mask |= PRINT_BITMASK_SYNOP_AIR_PRESSURE;
      m->print_mask |= PRINT_BITMASK_SYNOP_AIR_DEWPOINT;
      m->print_mask |= PRINT_BITMASK_SYNOP_STATION_PRESSURE;
  }

  return bufr2tac_parse_observation ( m, st, b, k, err );
}

/*!
  \fn char * get_bufrfile_path(char *filename, char *fileoffset, char *err)
  \brief Get bufr file names to parse
  \param [out] filename string where the file is on output
  \param [out] fileoffset string where to set the offset filename
  \param [out] err string where to set the error if any
  \return pointer to filename if success, NULL if no more files or error

  If success, it returns a pointer to filename. If there is no more files
  to parse, or error returns NULL.

  This routine is also opens the file with file list and close it when no more
  file available in list

  The content format in LISTOFFILES is compatible with 'ls -1'. Example assume we
  want to parse all *.bufr files in current directory, we can do

  \code
  ls -1 *.bufr > list_file && bufrtotac -I list_file
  \endcode
*/
char * get_bufrfile_path ( char *filename, char *fileoffset, char *err )
{
  char aux[256];
  if ( LISTOFFILES[0] == 0 )
    {
      if ( NFILES == 0 )
        {
          if ( filename != INPUTFILE )
            strncpy_safe ( filename, INPUTFILE, BUFRDECO_PATH_LENGTH );
          return filename;
        }
      else
        return 0;
    }
  else if ( NFILES == 0 )
    {
      if ( ( FL = fopen ( LISTOFFILES,"r" ) ) == NULL )
        {
          snprintf ( err, ERR_SIZE, "Cannot open '%s'", LISTOFFILES );
          return NULL;
        }
    }
  if ( fgets ( aux, 256, FL ) )
    {
      char *c =  strrchr ( aux,'\n' );
      if ( c )
        *c = 0;
      strncpy_safe ( filename, aux, BUFRDECO_PATH_LENGTH );
      snprintf (fileoffset, BUFRDECO_PATH_LENGTH , "%s.offs", filename);
      return filename;
    }
  else
    {
      fclose ( FL );
      return NULL;
    }
}

/*!
 * \fn int bufrtotac_set_bufrdeco_bitmask(struct bufrdeco *b)
 * \brief Set the bufrdeco struct bitmask according with readed args from shell
 * \param [in,out] b Pointer to struct \ref bufrdeco already inited
 * \return 0 if succeded 
 */
int bufrtotac_set_bufrdeco_bitmask (struct bufrdeco *b)
{
  bufrdeco_assert ( b != NULL);
  
  if ( HTML )
    b->mask |= BUFRDECO_OUTPUT_HTML;
  
  if (USE_CACHE)
    b->mask |= BUFRDECO_USE_TABLES_CACHE;

  if (PRINT_JSON_DATA)
    b->mask |= BUFRDECO_OUTPUT_JSON_SUBSET_DATA;

  if (PRINT_JSON_SEC0)
    b->mask |= BUFRDECO_OUTPUT_JSON_SEC0;

  if (PRINT_JSON_SEC1)
    b->mask |= BUFRDECO_OUTPUT_JSON_SEC1;
  
  if (PRINT_JSON_SEC2)
    b->mask |= BUFRDECO_OUTPUT_JSON_SEC2;

  if (PRINT_JSON_SEC3)
    b->mask |= BUFRDECO_OUTPUT_JSON_SEC3;
  
  if (PRINT_JSON_EXPANDED_TREE)
    b->mask |= BUFRDECO_OUTPUT_JSON_EXPANDED_TREE;

  if (LOCAL_TABLES)
    b->mask |= BUFRDECO_LOCAL_TABLES;
  
  return 0;
}
