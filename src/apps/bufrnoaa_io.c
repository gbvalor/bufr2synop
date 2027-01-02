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
   \file bufrnoaa_io.c
   \brief File with I/O code for bufrnoaa binary
*/
#ifndef CONFIG_H
# include "config.h"
# define CONFIG_H
#endif

#include "bufrnoaa.h"

/*!
  \fn void print_usage(void)
  \brief Print usage help message to stdout
*/
void print_usage ( void )
{
  print_version();
  printf ( "Usage: \n" );
  printf ( "\n%s -i input_file [-h][-v][-f][-l][-F prefix][-T T2_selection][-O selo][-S sels][-U selu][-P selp][-t selt][-X selx][-Z selz]\n" , OWN);
  printf ( "   -h Print this help\n" );
  printf ( "   -v Print information about build and version\n" );
  printf ( "   -i Input file. Complete input path file for NOAA *.bin bufr archive file\n" );
  printf ( "   -2 Input file is formatted in alternative form: Headers has '#' instead of '*' marks and no sep after '7777'\n");
  printf ( "   -l list the names of reports in input file\n" );
  printf ( "   -q Quiet: do not print the summary line at the end\n" );
  printf ( "   -f Extract selected reports and write them in files, one per bufr message, as \n" );
  printf ( "      example '20110601213442_ISIE06_SBBR_012100_RRB.bufr'. First field in name is input file timestamp \n" );
  printf ( "      Other fields are from header. If several different reports have the same header, each one after the\n" );
  printf ( "      first has a second more in that timestamp\n" );
  printf ( "   -F prefix. Builds an archive file with the same format as NOAA one but just with selected messages\n" );
  printf ( "      with option -T. Its name is prefix followed by the input name, as -F sel_ gives 'sel_sn.0000.bin'\n" );
  printf ( "      If no -F option no archive bin file is created.\n" );
  printf ( "      If no message is selected, the a void file is created.\n" );
  printf ( "      File timestamp is the same than input file\n" );
  printf ( "   -T T2_selection. A string with selection. A character per type (T2 code)\n" );
  printf ( "      'S' = Surface . 'O'= Oceanographic. 'U'= upper air\n" );
  printf ( "      If no -T argument then nothing is selected\n" );
  printf ( "   -S sels. String with selection for A1 when T2='S'\n" );
  printf ( "      By default all A1 are selected\n" );
  printf ( "   -O selo. String with selection for A1 when T2='O'\n" );
  printf ( "      By default all A1 are selected\n" );
  printf ( "   -U sels. String with selection for A1 when T2='U'\n" );
  printf ( "      By default all A1 are selected\n" );
  printf ( "   -P selp. String with selection for A1 when T2='P'\n" );
  printf ( "      By default all A1 are selected\n" );
  printf ( "   -t selt. String with selection for A1 when T2='T'\n" );
  printf ( "      By default all A1 are selected\n" );
  printf ( "   -X selx. String with selection for A1 when T2='X'\n" );
  printf ( "      By default all A1 are selected\n" );
  printf ( "   -Z sels. String with selection for A1 when T2='Z'\n" );
  printf ( "      By default all A1 are selected\n" );
}

/*!
  \fn char *bufrnoaa_get_version(char *version, size_t version_size, char *build, size_t build_size, char *builder, size_t builder_size, int *version_major, int *version_minor, int *version_patch)
  \brief Get strings with version information and build date and time
  \param [out] version  pointer to string with version as result if not NULL
  \param [in] version_size size of version
  \param [out] build pointer to string with compiler and compilation date and time if not NULL 
  \param [in] build_size size of build
  \param [out] builder pointer to string with builder utility. 'cmake' or 'autotools' if not NULL 
  \param [in] builder_size size of builder
  \param [out] version_major pointer to string with version_major component if not NULL
  \param [out] version_minor pointer to string with version_minor component if not NULL
  \param [out] version_patch pointer to string with version_patch component if not NULL
  
  Retuns string pointer \a version.  
 */
char *bufrnoaa_get_version(char *version, size_t version_size, char *build, size_t build_size, char *builder, size_t builder_size, int *version_major, int *version_minor, int *version_patch)
{
  int major = 0, minor = 0, patch = 0;
  char *c;
  
  if (version == NULL)
    return NULL;
  snprintf(version, version_size, "%s", VERSION);
  // default values
  sscanf(version, "%d.%d.%d", &major, &minor, &patch);
  if (build)
    {
       c = build;
#if defined(__INTEL_COMPILER)
       c += snprintf(build, build_size, "using INTEL C compiler icc %d.%d ", __INTEL_COMPILER, __INTEL_COMPILER_UPDATE);
#elif defined(__clang_version__) 
       c += snprintf(build, build_size, "using clang C compiler %s ", __clang_version__);
#elif defined(__GNUC__) 
       c += snprintf(build, build_size, "using GNU C compiler gcc %d.%d.%d ", __GNUC__ , __GNUC_MINOR__ , __GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER) 
       c += snprintf(build, build_size, "using MICROSOFT C compiler %d ", _MSC_VER);
#else
       c += snprintf(build, build_size, "using an unknown C compiler ");
#endif
       snprintf(c, build_size - (c - build),"at %s %s",__DATE__,__TIME__);
    }

  if (builder) {
#ifdef BUILD_USING_CMAKE
    strncpy(builder, "cmake", builder_size);
    builder[builder_size-1] = '\0';
#else
    strncpy(builder, "autotools", builder_size);
    builder[builder_size-1] = '\0';
#endif 
  } 
  if (version_major)
    *version_major = major;
  if (version_minor)
    *version_minor = minor;
  if (version_patch)
    *version_patch = patch;
  return version;  
}

/*!
  \fn void print_version(void)
  \brief Print version and build information to stdout
*/
void print_version()
{
   char version[16], build[96], builder[32];

   bufrnoaa_get_version(version, sizeof (version),build, sizeof(build),builder, sizeof(builder),NULL, NULL, NULL);
   printf ("%s: Version '%s' built %s and %s.\n" , OWN, VERSION, build, builder);
}

/*!
  \fn int read_args( int _argc, char * _argv[])
  \brief read the arguments from stdio
  \param [in] _argc number of arguments passed
  \param [in] _argv array of arguments

  Returns 1 if succcess, -1 othewise
*/
int read_args ( int _argc, char * _argv[] )
{
  int iopt;

  ENTRADA[0] = '\0';
  SEL[0] = '\0';
  SELS[0] = '\0';
  SELO[0] = '\0';
  SELU[0] = '\0';
  SELP[0] = '\0';
  SELT[0] = '\0';
  SELX[0] = '\0';
  SELZ[0] = '\0';
  
  PREFIX[0] =  '\0';
  SELECT = 0;
  INDIVIDUAL = 0;
  COLECT = 0;
  LISTF = 0;
  VERBOSE = 1;
  HEADER_MARK = '*';
  strcpy(FINAL_SEP, SEP);
  
  /*
     Read input options
  */
  while ( ( iopt = getopt ( _argc, _argv, "hv2i:flF:O:P:qS:t:T:U:X:Z:" ) ) !=-1 )
    switch ( iopt )
      {
      case 'i':
        if ( strlen ( optarg ) < 256 )
          strcpy ( ENTRADA, optarg );
        break;
      case '2':
        HEADER_MARK = '#';
        FINAL_SEP[0] = 0;
        break;
      case 'f':
        INDIVIDUAL = 1;
        break;
      case 'q':
        VERBOSE = 0;
        break;
      case 'l':
        LISTF = 1;
        break;
      case 'F':
        if ( strlen ( optarg ) && strlen ( optarg ) < 64 )
          {
            strcpy ( PREFIX, optarg );
            COLECT = 1;
          }
        break;
      case 'T':
        if ( strlen ( optarg ) < 64 )
          {
            strcpy ( SEL, optarg );
            SELECT = 1;
          }
        break;
      case 'S':
        if ( strlen ( optarg ) < 64 )
          {
            strcpy ( SELS, optarg );
          }
        break;
      case 'O':
        if ( strlen ( optarg ) < 64 )
          {
            strcpy ( SELO, optarg );
          }
        break;
      case 'U':
        if ( strlen ( optarg ) < 64 )
          {
            strcpy ( SELU, optarg );
          }
        break;
      case 'P':
        if ( strlen ( optarg ) < 64 )
          {
            strcpy ( SELP, optarg );
          }
        break;
      case 't':
        if ( strlen ( optarg ) < 64 )
          {
            strcpy ( SELT, optarg );
          }
        break;
      case 'X':
        if ( strlen ( optarg ) < 64 )
          {
            strcpy ( SELX, optarg );
          }
        break;
      case 'Z':
        if ( strlen ( optarg ) < 64 )
          {
            strcpy ( SELZ, optarg );
          }
        break;
      case 'v':
          print_version();
          exit ( EXIT_SUCCESS );
        break;  
      case 'h':
        print_usage();
        exit ( EXIT_SUCCESS );

      default:
        // getopt has already said which option is wrong
        print_usage();
        exit ( EXIT_FAILURE );
      }

  if ( ENTRADA[0] == '\0' )
    {
      printf ( "%s: It is needed an input file. Use -i option\n", OWN );
      return -1;
    }
  return 1;
}

