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
 \file bufr2tac.h
 \brief Include header file for binary bufr2tac
*/
#ifndef BUFR2TAC_H
#define BUFR2TAC_H

// If is used by c++ code
#ifdef __cplusplus
extern "C" {
#endif

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

/*!
  \def BUFR2TAC_API
  \brief Marks a function of the public API of libbufr2tac

  The library is built with -fvisibility=hidden, so only the functions declared with this mark are
  exported from the shared library; the rest (declared in bufr2tac_internal.h) are not visible to
  programs. In a program that includes the header the mark is harmless.
*/
#ifndef BUFR2TAC_API
#if defined(__GNUC__) && __GNUC__ >= 4
#define BUFR2TAC_API __attribute__((visibility("default")))
#else
#define BUFR2TAC_API
#endif
#endif

#include <getopt.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

// project includes
#include "bufrdeco.h"
#include "metbuoy.h"
#include "metclimat.h"
#include "metpilot.h"
#include "metsynop.h"
#include "mettemp.h"
// #define DEBUG

// #define USE_BUFRDC

#ifdef USE_BUFRDC
/*!
  \def KELEM
  \brief max dimension of elements for a single report
*/
#define KELEM (8192 * 1)

/*!
  \def KVALS
  \brief dimension of arrays of doubles. It must store all the data for all subset
*/
#define KVALS (32768 * 512)

/*!
  \def KSUBS
  \brief Maximum number of subset this version can manage
*/
#define KSUBS (KVALS / KELEM)

#endif // USE_BUFRDC

/*!
 \def BUFR2TAC_CHECK_LIMITS
 \brief Enable or disable checking of limits for some data values in bufr2tac. As example, it can check if latitude and longitude values are within valid ranges.
*/
#define BUFR2TAC_CHECK_LIMITS 1

/*!
 \def SUBSET_MASK_LATITUDE_SOUTH
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data with south latitude
*/
#define SUBSET_MASK_LATITUDE_SOUTH (1)

/*!
 \def SUBSET_MASK_LONGITUDE_WEST
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data with west longitude
*/
#define SUBSET_MASK_LONGITUDE_WEST (2)

/*!
 \def SUBSET_MASK_HAVE_TYPE_STATION
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having type station information
*/
#define SUBSET_MASK_HAVE_TYPE_STATION (4)

/*!
 \def SUBSET_MASK_HAVE_NO_SIGNIFICANT_WW
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data without WW information
*/
#define SUBSET_MASK_HAVE_NO_SIGNIFICANT_WW (8)

/*!
 \def SUBSET_MASK_HAVE_NO_SIGNIFICANT_W1
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data without W1 information
*/
#define SUBSET_MASK_HAVE_NO_SIGNIFICANT_W1 (16)

/*!
 \def SUBSET_MASK_HAVE_NO_SIGNIFICANT_W2
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data without W1 information
*/
#define SUBSET_MASK_HAVE_NO_SIGNIFICANT_W2 (32)

/*!
 \def SUBSET_MASK_HAVE_LATITUDE
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having latitude
*/
#define SUBSET_MASK_HAVE_LATITUDE (64)

/*!
 \def SUBSET_MASK_HAVE_LONGITUDE
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having longitude
*/
#define SUBSET_MASK_HAVE_LONGITUDE (128)

/*!
 \def SUBSET_MASK_HAVE_ALTITUDE
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having altitude
*/
#define SUBSET_MASK_HAVE_ALTITUDE (256)

/*!
 \def SUBSET_MASK_HAVE_NAME
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having station name
*/
#define SUBSET_MASK_HAVE_NAME (512)

/*!
 \def SUBSET_MASK_HAVE_COUNTRY
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having country name
*/
#define SUBSET_MASK_HAVE_COUNTRY (1024)

/*!
 \def SUBSET_MASK_HAVE_YEAR
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having observation year
*/
#define SUBSET_MASK_HAVE_YEAR (2048)

/*!
 \def SUBSET_MASK_HAVE_MONTH
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having observation month
*/
#define SUBSET_MASK_HAVE_MONTH (4096)

/*!
 \def SUBSET_MASK_HAVE_DAY
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having observation day in a month
*/
#define SUBSET_MASK_HAVE_DAY (8192)

/*!
 \def SUBSET_MASK_HAVE_HOUR
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having observation hour
*/
#define SUBSET_MASK_HAVE_HOUR (16384)

/*!
 \def SUBSET_MASK_HAVE_MINUTE
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having observation minute
*/
#define SUBSET_MASK_HAVE_MINUTE (32768)

/*!
 \def SUBSET_MASK_HAVE_SECOND
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having observation second
*/
#define SUBSET_MASK_HAVE_SECOND (65536)

/*!
 \def SUBSET_MASK_HAVE_GUST
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having wind gust observation other than 10 minutes
*/
#define SUBSET_MASK_HAVE_GUST (131072)

/*!
 \def SUBSET_MASK_HAVE_GUST10
 \brief Bit mask to mark a struct \ref bufr_subset_sequence_data having wind gust observation other than 10 minutes
*/
#define SUBSET_MASK_HAVE_GUST10 (2 * 131072)

/*!
 \def SUBSET_MASK_HAVE_WIGOS_ID
 \brief Bit mask to mark if a subset has a WIGOS ID
*/
#define SUBSET_MASK_HAVE_WIGOS_ID (4 * 131072)

/*! \def SUBSET_MASK_HAVE_WMO_ID
 *  \brief Bit mask to mark if a subset has a legacy WMO ID, not WIGOS ID
 */
#define SUBSET_MASK_HAVE_WMO_ID (8 * 131072)

/*! \def SUBSET_MASK_HAVE_WEATHER_OMITTED
 *  \brief Bit mask to mark if the present weather (0 20 003) is 508 or 509, present and past weather omitted
 */
#define SUBSET_MASK_HAVE_WEATHER_OMITTED (16 * 131072)

/*!
  \def SUBSET_MASK_HAVE_SHIP_SPEED
  \brief Bit mask to mark a struct \ref bufr2tac_subset_state having the speed of the ship (0 01 013)
*/
#define SUBSET_MASK_HAVE_SHIP_SPEED (32 * 131072)


/*! \def BUFR2TAC_ERROR_STACK_DIM
 *  \brief set de dimension of a struct \ref bufr2tac_error_stack
 */
#define BUFR2TAC_ERROR_STACK_DIM 64

/*! \def BUFR2TAC_ERROR_DESCRIPTION_LENGTH
 *  \brief set de dimension of member \a description of a struct \ref bufr2tac_error
 */
#define BUFR2TAC_ERROR_DESCRIPTION_LENGTH 1024

/*! \def REPORT_LENGTH
 *  \brief Maximum length for a meteorological report in alphanumeric format (16KB)
 */
#define REPORT_LENGTH (16384)

/*!
 *  \def PRINT_BITMASK_WIGOS
 *  \brief Bit mask to member \a print_mask in struct \ref metreport to print WIGOS Identifier
 */
#define PRINT_BITMASK_WIGOS (1)

/*!
 *  \def PRINT_BITMASK_GEO
 *  \brief Bit mask to member \a print_mask in struct \ref metreport to print geographic position
 */
#define PRINT_BITMASK_GEO (2)

/*!
*  \def PRINT_BITMASK_SYNOP_AIR_PRESSURE 
*  \brief Bit mask to member \a print_mask in struct \ref metreport to print non mandatory Synop Sec 1. 4PPPP as 
          4//// if no data available
*/
#define PRINT_BITMASK_SYNOP_AIR_PRESSURE (4)

/*!
 * \def PRINT_BITMASK_SYNOP_AIR_DEWPOINT
 * \brief Bit mask to member \a print_mask in struct \ref metreport to print non mandatory Synop Sec 1. 2snTdTdTd as 
         2//// if no data available
*/
#define PRINT_BITMASK_SYNOP_AIR_DEWPOINT (8)

/*!
 * \def PRINT_BITMASK_SYNOP_STATION_PRESSURE
 * \brief Bit mask to member \a print_mask in struct \ref metreport to print non mandatory Synop Sec 1. 3PoPoPoPo as
        3//// if no data available
*/
#define PRINT_BITMASK_SYNOP_STATION_PRESSURE (16)

/*!
 * \def bufr_subset_sequence_data
 * \brief To use bufrdeco library with legacy old code using ECMWF library which is not used currently
 */
#define bufr_subset_sequence_data bufrdeco_subset_sequence_data

#ifdef BUFR2TAC_CHECK_LIMITS
#define BUFR2TAC_MAX_ALTITUDE 9999 ///< Maximum valid altitude in meters
#define BUFR2TAC_MIN_ALTITUDE -400 ///< Minimum valid altitude in meters
#define BUFR2TAC_MAX_AIR_PRESSURE 110000.0 ///< Maximum valid air pressure in Pascal
#define BUFR2TAC_MAX_AIR_PRESSURE_3H_CHANGE 5000.0 ///< Maximum valid 3-hour air pressure change in Pascal
#define BUFR2TAC_MAX_AIR_PRESSURE_24H_CHANGE 9990.0 ///< Maximum valid 24-hour air pressure change in Pascal (p24p24p24 has three figures)
#define BUFR2TAC_MAX_WIND_SPEED 150.0 ///< Maximum valid wind speed in m/s
#define BUFR2TAC_MAX_AIR_TEMPERATURE (60.0 + 273.15) ///< Maximum valid air temperature in kelvin
#define BUFR2TAC_MIN_AIR_TEMPERATURE (-100.0 + 273.15) ///< Minimum valid air temperature in kelvin
#endif

/*!
 * \struct bufr2tac_error
 * \brief Store an error/warning/info and its severity
 */
struct bufr2tac_error {
    int severity; /*!< Level of severity. if = 1 then is a warning. if = 2 is an error */
    char description[BUFR2TAC_ERROR_DESCRIPTION_LENGTH]; /*!< string with error description */
};

/*!
 * \struct bufr2tac_error_stack
 * \brief A stack of structs \ref bufr2tac_error
 */
struct bufr2tac_error_stack {
    size_t ne; /*!< Current warning/error active. If = 0 then no errors */
    int full; /*!< if 1 then one or more warnings cannot be pushed because of full stack. If = 2 an error cannot be pushed */
    struct bufr2tac_error err[BUFR2TAC_ERROR_STACK_DIM]; /*!< Dimension of stack array */
};

/*!
  \struct bufr2tac_subset_state
  \brief stores information needed to parse a sequential list of expanded descriptors for a subset
*/
struct bufr2tac_subset_state {
    char type_report[16]; /*!< The type of report to decode (MMMM) */
    struct bufr2tac_error_stack e; /*!< Pointer to a struct \ref bufr2tac_error_stack */
    struct bufr_atom_data* a; /*!< the current struct \ref bufr_atom_data being parsed */
    struct bufr_atom_data* a1; /*!< the prior struct \ref bufr_atom_data being parsed */
    size_t i; /*!< current index in array element */
    int rep; /*!< Latest delayed replicator */
    size_t k_rep; /*!< Index of latest delayed replicator */
    int ival; /*!< the integer value in the descriptor */
    double val; /*!< the float value in the descriptor */
    int itval; /*!< Latest parsed time displacement in seconds */
    int itmask; /*!< Latest time displacement descriptor mask */
    size_t k_itval; /*!< index in array of latest time displacemet descriptor */
    int jtval; /*!< Prior to latest parsed time displacement in seconds */
    int jtmask; /*!< Prior to latest time displacement descriptor mask */
    size_t k_jtval; /*!< index in array of time prior to latest displacemet descriptor */
    int isq; /*!< if 1, the current atom data is in a Significant qualifier squence, and not computed */
    int isq_val; /*!< Value of a significant qualifier */
    int type; /*!< type of station */
    int clayer; /*!< cloud layer being parsed */
    int layer; /*!< Layer/level of data when parsing Buoy report*/
    int deep; /*!< Latest parsed deep in meters of a layer */
    double lat; /*!< Latitude of station */
    double lon; /*!< longitude of station */
    double alt; /*!< Altitude (m)*/
    double altb; /*!< Altitude of barometer (m) */
    double hsensor; /*!< Sensor height over station ground (m) */
    double hwsensor; /*!< Sensor height over water surface (m) */
    char name[80]; /*!< Name of observatory, if any */
    char country[80]; /*!< Name of state/country if known */
    time_t tobs; /*!< Unix time reference*/
    int dift; /*!< UTC - LST , in hours */
    int day; /*!< Day of ephemerides in some reports */
    int more_days; /*!< If = 1 there are more than a day in ephemeride */
    int nday; /*!< period (days) in some reports */
    int month; /*!< month for some normal values */
    int is_normal; /*!< if 1, the values are normal of a defined period */
    int mask; /*!< mask which contain several information from the subset data taken at the moment */
    int SnSn; /*!< Latest int value of Synop suplementary information */
    int tw1w2; /*!< Period for synop w1w2 (seconds) */
    double ship_speed; /*!< Speed of motion of the ship (m/s), 0 01 013 */
    int sst_method; /*!< Method of sea temperature measurement (0 02 038) + 1, 0 if not known */
    int n4layer; /*!< Number of cloud layers with base below station level (0 08 002 = 10, 11) found */
    int wet_bulb_method; /*!< Method of wet-bulb temperature measurement (0 02 039) + 1, 0 if not known */
    struct temp_raw_data* r; /*!< pointer to a struct where to set the data from a temp profile being parsed */
    struct temp_raw_wind_shear_data* w; /*!< pointer to a struct where to set the data from a temp profile being parsed */
};

/*!
  \def MET_GEO_MISSING
  \brief Value of latitude and longitude of a \ref met_geo when the BUFR does not give them. It is the
  same value that ogimet (GEO_MISSING in filsql) uses for an unknown position, and it fits in the
  widths of the text output (-999.000 and -999.0000)
*/
#define MET_GEO_MISSING (-999.0)

/*!
  \def MET_GEO_HAVE_POSITION
  \brief Bit of \ref met_geo mask: latitude and longitude are known
*/
#define MET_GEO_HAVE_POSITION (1)

/*!
   \struct met_geo
   \brief Geographic meta information
*/
struct met_geo {
    struct wigos_id wid; /*!< The WIGOS Id if known or '0-0-0-MISSING' */
    char index[16]; /*!< The index indetifier of place, if any */
    char name[80]; /*!< The common name of place */
    char country[80]; /*!< The country name, if known */
    double lat; /*!< Latitude in degrees. North positive. \ref MET_GEO_MISSING if unknown */
    double lon; /*!< Longitude in degrees. East positive. \ref MET_GEO_MISSING if unknown */
    double alt; /*!< Altitude in metres */
    int mask; /*!< Bits MET_GEO_HAVE_* with the data that are known */
};

/*!
   \struct metreport
   \brief all the information for a meteorological report in WMO text format from a BUFR file
*/
struct metreport {
    char source[256]; /*!< The bufr source filename */
    int subset; /*!< Subset index in bufr report */
    int print_mask; /*!< Mode of print 0=legacy, 1= with WIGOS id, 2=with lat/lon/alt */
    struct gts_header* h; /*!< A pointer to a GTS Header Bulletin */
    struct met_datetime t; /*!< The date/time information for report */
    struct met_geo g; /*!< The geographical info */
    struct synop_chunks synop; /*!< The possible parsed synop */
    struct buoy_chunks buoy; /*!< The possible parsed buoy */
    struct temp_chunks temp; /*!< The possible parsed temp */
    struct climat_chunks climat; /*!< The pssible parsed climat */
    struct pilot_chunks pilot; /*!< The possible parsed pilot */
    char type[8]; /*!< The type of report as MiMiMjMj */
    char alphanum[REPORT_LENGTH]; /*!< The alphanumeric report */
    char type2[8]; /*!< The type of report of part 2 as MiMiMjMj */
    char alphanum2[REPORT_LENGTH]; /*!< The alphanumeric report, part 2 */
    char type3[8]; /*!< The type of report of part 3 as MiMiMjMj */
    char alphanum3[REPORT_LENGTH]; /*!< The alphanumeric report, part 3 */
    char type4[8]; /*!< The type of report of part 4 as MiMiMjMj */
    char alphanum4[REPORT_LENGTH]; /*!< The alphanumeric report, part 4 */
};

/* Functions definitions */

/*!
  \fn char *bufr2tac_get_version(char *version, size_t dversion, char *build, size_t dbuild, char *builder, size_t dbuilder, int *version_major, int *version_minor, int *version_patch)
  \brief Get version information of bufr2tac library
  \param [out] version String where to write version string
  \param [in] dversion Size of version buffer
  \param [out] build String where to write build date
  \param [in] dbuild Size of build buffer
  \param [out] builder String where to write builder information
  \param [in] dbuilder Size of builder buffer
  \param [out] version_major Pointer to integer for major version number
  \param [out] version_minor Pointer to integer for minor version number
  \param [out] version_patch Pointer to integer for patch version number
  \return Pointer to version string on success, NULL on error
*/
BUFR2TAC_API char* bufr2tac_get_version(char* version, size_t dversion, char* build, size_t dbuild, char* builder, size_t dbuilder,
    int* version_major, int* version_minor, int* version_patch);

/* Error/debug functions */

/*!
  \fn int bufr2tac_print_error(const struct bufr2tac_error_stack *e, int debug_level)
  \brief Print errors from the error stack according to the debug level
  \param [in] e Pointer to error stack to print
  \param [in] debug_level Debug level (0=no output, 1=errors only, 2=all entries)
  \return 0 on success
*/
BUFR2TAC_API int bufr2tac_print_error(const struct bufr2tac_error_stack* e, int debug_level);

/*!
  \fn int bufr2tac_set_debug_level(int level)
  \brief Set debug level for library
  \param [in] level Debug level (0=no debug, higher=more verbose)
  \return Previous debug level
*/
BUFR2TAC_API int bufr2tac_set_debug_level(int level);

/*!
  \fn int bufr2tac_set_strict_mode(int mode)
  \brief Set the strict mode for bufr2tac library
  \param [in] mode Strict mode to set (0=permissive, 1=strict)
  \return 0 on success
*/
BUFR2TAC_API int bufr2tac_set_strict_mode(int mode);


/*!
  \fn void bufr2tac_clean_metreport(struct metreport *m)
  \brief Clean/reset all data in a metreport structure
  \param [in,out] m Pointer to metreport structure to clean
*/
BUFR2TAC_API void bufr2tac_clean_metreport(struct metreport* m);

/*!
  \fn int descriptor_to_integer(int *id, const struct bufr_descriptor *d)
  \brief Convert a BUFR descriptor structure to an integer
  \param [out] id Pointer to integer where to write result
  \param [in] d Pointer to descriptor structure
  \return 0 on success, 1 on error
*/
BUFR2TAC_API int descriptor_to_integer(int* id, const struct bufr_descriptor* d);

/*!
  \fn void met_geo_set_position(struct met_geo *g, const struct bufr2tac_subset_state *s)
  \brief Sets the position of a report from the subset state, or marks it as unknown
*/

/*!
  \fn int parse_subset_sequence(struct metreport *m, struct bufr_subset_sequence_data *sq, struct bufr2tac_subset_state *st, const int *kdtlst, size_t nlst, const int *ksec1, char *err)
  \brief Parse a BUFR subset sequence
  \param [out] m Pointer to metreport structure to fill
  \param [in] sq Pointer to subset sequence data
  \param [in,out] st Pointer to subset state
  \param [in] kdtlst Array of descriptor list
  \param [in] nlst Number of descriptors in list
  \param [in] ksec1 BUFR section 1 data array
  \param [out] err Buffer for error messages
  \return 0 on success, 1 on error
*/
BUFR2TAC_API int parse_subset_sequence(struct metreport* m, struct bufr_subset_sequence_data* sq, struct bufr2tac_subset_state* st,
    const int* kdtlst, size_t nlst, const int* ksec1, char* err);

/*!
  \fn int bufr2tac_parse_subset(struct metreport *m, struct bufr2tac_subset_state *st, struct bufrdeco *b, char *err)
  \brief Gets the TAC of the subset just decoded by bufrdeco. See its definition in bufr2tac_sqparse.c
*/
BUFR2TAC_API int bufr2tac_parse_subset(struct metreport* m, struct bufr2tac_subset_state* st, struct bufrdeco* b, char* err);

/*!
  \fn int guess_gts_header(struct gts_header *h, const char *f)
  \brief Guess GTS header from filename
  \param [out] h Pointer to gts_header structure to fill
  \param [in] f Filename string
  \return 0 on success, 1 on error
*/
BUFR2TAC_API int guess_gts_header(struct gts_header* h, const char* f);

// Output format functions

/*!
  \fn int print_csv(FILE *f, const struct metreport *m)
  \brief Print metreport in CSV format
  \param [in] f File pointer where to write output
  \param [in] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
BUFR2TAC_API int print_csv(FILE* f, const struct metreport* m);

/*!
  \fn int print_csv_header(FILE *f)
  \brief Prints the header line of the csv output, with the columns written by \ref print_csv
  \param [in] f File pointer to output stream
  \return 0 on success
*/
BUFR2TAC_API int print_csv_header(FILE* f);

/*!
  \fn int print_json(FILE *f, const struct metreport *m)
  \brief Print metreport in JSON format
  \param [in] f File pointer where to write output
  \param [in] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
BUFR2TAC_API int print_json(FILE* f, const struct metreport* m);

/*!
  \fn int print_xml(FILE *f, const struct metreport *m)
  \brief Print metreport in XML format
  \param [in] f File pointer where to write output
  \param [in] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
BUFR2TAC_API int print_xml(FILE* f, const struct metreport* m);

/*!
  \fn int print_xml_header(FILE *f)
  \brief Print the xml declaration and the opening tag of the root element <metreports>, once before the
  first \ref print_xml
  \param [in] f File pointer to output stream
  \return 0 on success
*/
BUFR2TAC_API int print_xml_header(FILE* f);

/*!
  \fn int print_xml_footer(FILE *f)
  \brief Print the closing tag of the root element <metreports>, once after the last \ref print_xml
  \param [in] f File pointer to output stream
  \return 0 on success
*/
BUFR2TAC_API int print_xml_footer(FILE* f);

/*!
  \fn int print_plain(FILE *f, const struct metreport *m)
  \brief Print metreport in plain text format
  \param [in] f File pointer where to write output
  \param [in] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
BUFR2TAC_API int print_plain(FILE* f, const struct metreport* m);

/*!
  \fn int print_html(FILE *f, const struct metreport *m)
  \brief Print metreport in HTML format
  \param [in] f File pointer where to write output
  \param [in] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
BUFR2TAC_API int print_html(FILE* f, const struct metreport* m);

#ifndef PATH_MAX
#define PATH_MAX 1024
#endif

#ifdef __cplusplus
} /* closing brace for extern "C" */
#endif

#endif // from ifndef BUFR2TAC_H
