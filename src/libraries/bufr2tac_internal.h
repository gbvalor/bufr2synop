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
 \file bufr2tac_internal.h
 \brief Declarations shared by the source files of libbufr2tac, not part of its API

 bufr2tac.h is the public API: the report types (struct metreport and the chunks of each TAC) and the
 functions that programs use. This header adds the functions and global variables that the source
 files of the library share among themselves, such as the parsers of each class of descriptors
 (syn_parse_x01() ...) and the code tables converters (kelvin_to_snTTT() ...). It is not installed and
 may change in any version. The unit tests include it.
*/
#ifndef BUFR2TAC_INTERNAL_H
#define BUFR2TAC_INTERNAL_H

#include "bufr2tac.h"

// If is used by c++ code
#ifdef __cplusplus
extern "C" {
#endif

// project includes
/*!
  \fn int bufr2tac_push_error(struct bufr2tac_error_stack *e, int severity, const char *description)
  \brief Push an error or warning into the error stack
  \param [in,out] e Pointer to error stack
  \param [in] severity Level of severity (1=warning, 2=error)
  \param [in] description String with error description
  \return 0 on success, 1 if stack is full
*/
int bufr2tac_push_error(struct bufr2tac_error_stack* e, int severity, const char* description);

/*!
  \fn int bufr2tac_clean_error_stack(struct bufr2tac_error_stack *e)
  \brief Clean/reset an error stack
  \param [in,out] e Pointer to error stack to clean
  \return 0 on success
*/
int bufr2tac_clean_error_stack(struct bufr2tac_error_stack* e);

/*!
  \fn int bufr2tac_set_error(struct bufr2tac_subset_state *s, int severity, const char *origin, const char *explanation)
  \brief Set an error in the subset state error stack
  \param [in,out] s Pointer to subset state
  \param [in] severity Level of severity (1=warning, 2=error)
  \param [in] origin String indicating where the error occurred
  \param [in] explanation String explaining the error
  \return 0 on success, 1 on error
*/
int bufr2tac_set_error(struct bufr2tac_subset_state* s, int severity, const char* origin, const char* explanation);

/*!
  \fn int bufr2tac_error_severity_count(const struct bufr2tac_error_stack* e, int severity)
  \brief Count the number of errors with a specific severity in the error stack
  \param [in] e Pointer to error stack to check
  \param [in] severity Severity level to count (0 = INFO, 1 = WARNING, 2 = ERROR)
  \return Number of errors with the specified severity
*/
int bufr2tac_error_severity_count(const struct bufr2tac_error_stack* e, int severity);

/*!
  \fn void bufr2tac_clean_buoy_chunks(struct buoy_chunks *b)
  \brief Clean/reset all data in a buoy_chunks structure
  \param [in,out] b Pointer to buoy_chunks structure to clean
*/
void bufr2tac_clean_buoy_chunks(struct buoy_chunks* b);

/*!
  \fn void bufr2tac_clean_synop_chunks(struct synop_chunks *s)
  \brief Clean/reset all data in a synop_chunks structure
  \param [in,out] s Pointer to synop_chunks structure to clean
*/
void bufr2tac_clean_synop_chunks(struct synop_chunks* s);

/*!
  \fn void bufr2tac_clean_temp_chunks(struct temp_chunks *t)
  \brief Clean/reset all data in a temp_chunks structure
  \param [in,out] t Pointer to temp_chunks structure to clean
*/
void bufr2tac_clean_temp_chunks(struct temp_chunks* t);

/*!
  \fn void bufr2tac_clean_pilot_chunks(struct pilot_chunks *p)
  \brief Clean/reset all data in a pilot_chunks structure
  \param [in,out] p Pointer to pilot_chunks structure to clean
*/
void bufr2tac_clean_pilot_chunks(struct pilot_chunks* p);

/*!
  \fn void bufr2tac_clean_climat_chunks(struct climat_chunks *c)
  \brief Clean/reset all data in a climat_chunks structure
  \param [in,out] c Pointer to climat_chunks structure to clean
*/
void bufr2tac_clean_climat_chunks(struct climat_chunks* c);

/*!
  \fn int set_environment(char *default_bufrtables, char *bufrtables_dir)
  \brief Set up the environment for BUFR tables directory
  \param [in] default_bufrtables Default BUFR tables path
  \param [out] bufrtables_dir String where to write the configured directory
  \return 0 on success, 1 on error
*/
int set_environment(char* default_bufrtables, char* bufrtables_dir);

/*!
  \fn int integer_to_descriptor(struct bufr_descriptor *d, int id)
  \brief Convert an integer to a BUFR descriptor structure
  \param [out] d Pointer to descriptor structure to fill
  \param [in] id Integer representation of descriptor
  \return 0 on success, 1 on error
*/
int integer_to_descriptor(struct bufr_descriptor* d, int id);

/*!
  \fn unsigned int three_bytes_to_uint(const unsigned char *source)
  \brief Convert three bytes to an unsigned integer
  \param [in] source Pointer to three bytes array
  \return Unsigned integer value
*/
unsigned int three_bytes_to_uint(const unsigned char* source);

/*!
  \fn char * charray_to_string(char *s, const unsigned char *buf, size_t size)
  \brief Convert a character array to a null-terminated string
  \param [out] s Pointer to output string buffer
  \param [in] buf Pointer to input character array
  \param [in] size Size of input array
  \return Pointer to output string
*/
char* charray_to_string(char* s, const unsigned char* buf, size_t size);

/*!
  \fn char * adjust_string(char *s)
  \brief Adjust a string removing trailing spaces and control characters
  \param [in,out] s String to adjust
  \return Pointer to adjusted string
*/
char* adjust_string(char* s);

/*!
  \fn char * string_to_utf8(char *target, size_t dim, const char *source)
  \brief Copies a string from a BUFR CCITT IA5 element as valid UTF-8
  \param [out] target Pointer to the result
  \param [in] dim Size of target, terminating zero included
  \param [in] source String to copy
  \return Pointer to target
*/
char* string_to_utf8(char* target, size_t dim, const char* source);
void met_geo_set_position(struct met_geo* g, const struct bufr2tac_subset_state* s);

/*!
  \fn char * get_explained_table_val(char *expl, size_t dim, const char tablec[MAXLINES_TABLEC][92], size_t nlines_tablec, const struct bufr_descriptor *d, int ival)
  \brief Get explanation from table C for a given descriptor value
  \param [out] expl Buffer where to write explanation
  \param [in] dim Size of explanation buffer
  \param [in] tablec Table C data
  \param [in] nlines_tablec Number of lines in table C
  \param [in] d Pointer to descriptor
  \param [in] ival Integer value to explain
  \return Pointer to explanation string
*/
char* get_explained_table_val(char* expl, size_t dim, const char tablec[MAXLINES_TABLEC][92], size_t nlines_tablec,
    const struct bufr_descriptor* d, int ival);

/*!
  \fn char * get_explained_flag_val(char *expl, size_t dim, const char tablec[MAXLINES_TABLEC][92], size_t nlines_tablec, const struct bufr_descriptor *d, unsigned long ival)
  \brief Get explanation from table C for a given flag descriptor value
  \param [out] expl Buffer where to write explanation
  \param [in] dim Size of explanation buffer
  \param [in] tablec Table C data
  \param [in] nlines_tablec Number of lines in table C
  \param [in] d Pointer to descriptor
  \param [in] ival Unsigned long value to explain
  \return Pointer to explanation string
*/
char* get_explained_flag_val(char* expl, size_t dim, const char tablec[MAXLINES_TABLEC][92], size_t nlines_tablec,
    const struct bufr_descriptor* d, unsigned long ival);

/*!
  \fn char * get_ecmwf_tablename(char *target, char type, const char *bufrtables_dir, const int ksec1[40])
  \brief Get ECMWF BUFR table filename
  \param [out] target Buffer where to write table filename
  \param [in] type Type of table ('B', 'C', or 'D')
  \param [in] bufrtables_dir Directory where tables are located
  \param [in] ksec1 BUFR section 1 data array
  \return Pointer to table filename string
*/
char* get_ecmwf_tablename(char* target, char type, const char* bufrtables_dir, const int ksec1[40]);

/*!
  \fn int parse_subset_as_buoy(struct metreport *m, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq, char *err)
  \brief Parse a BUFR subset as a buoy report
  \param [out] m Pointer to metreport structure to fill
  \param [in,out] s Pointer to subset state
  \param [in] sq Pointer to subset sequence data
  \param [out] err Buffer for error messages
  \return 0 on success, 1 on error
*/
int parse_subset_as_buoy(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

/*!
  \fn int synop_omit_7wwW1W2(struct synop_chunks *syn)
  \brief Omits the group 7wwW1W2 or 7wawaWa1Wa2 of a SYNOP if the weather has no significance, adjusting ix
  \param [in,out] syn Pointer to struct \ref synop_chunks with the parsed results
  \return 1 if the group is omitted, 0 otherwise
*/
int synop_omit_7wwW1W2(struct synop_chunks* syn);

/*!
  \fn int parse_subset_as_synop(struct metreport *m, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq, char *err)
  \brief Parse a BUFR subset as a synop report
  \param [out] m Pointer to metreport structure to fill
  \param [in,out] s Pointer to subset state
  \param [in] sq Pointer to subset sequence data
  \param [out] err Buffer for error messages
  \return 0 on success, 1 on error
*/
int parse_subset_as_synop(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

/*!
  \fn int temp_parse_sequence(struct temp_chunks *t, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq)
  \brief First pass of a TEMP or a PILOT: parses every descriptor of the subset sequence in order
  \param [in,out] t Pointer to temp_chunks structure where to set section 1 and 7 data
  \param [in,out] s Pointer to subset state, with s->r and s->w already allocated
  \param [in] sq Pointer to subset sequence data
  \return 0 on success, 1 on error
*/
int temp_parse_sequence(struct temp_chunks* t, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq);

/*!
  \fn int parse_subset_as_pilot(struct metreport *m, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq, char *err)
  \brief Parse a BUFR subset as a PILOT, PILOT SHIP or PILOT MOBIL report
  \param [in,out] m Pointer to metreport structure where to set the results
  \param [in,out] s Pointer to subset state structure
  \param [in] sq Pointer to subset sequence data
  \param [out] err Error message buffer
  \return 0 on success, 1 on error
*/
int parse_subset_as_pilot(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

/*!
  \fn int parse_pilot_raw_data(struct pilot_chunks *p, const struct temp_raw_data *r, struct bufr2tac_error_stack *e)
  \brief Fill the four parts of a PILOT from the sounding levels
  \param [in,out] p Pointer to pilot_chunks structure
  \param [in] r Pointer to the sounding levels
  \param [in,out] e Pointer to the error stack for warnings. It can be NULL
  \return 0 on success, 1 on error
*/
int parse_pilot_raw_data(struct pilot_chunks* p, const struct temp_raw_data* r, struct bufr2tac_error_stack* e);

/*!
  \fn int parse_pilot_raw_wind_shear_data(struct pilot_chunks *p, const struct temp_raw_wind_shear_data *w)
  \brief Set the vertical wind shear of the maximum wind levels of a PILOT
  \param [in,out] p Pointer to pilot_chunks structure
  \param [in] w Pointer to the wind shear data
  \return 0 on success, 1 if there are no data
*/
int parse_pilot_raw_wind_shear_data(struct pilot_chunks* p, const struct temp_raw_wind_shear_data* w);

/*!
  \fn int parse_subset_as_temp(struct metreport *m, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq, char *err)
  \brief Parse a BUFR subset as a temp report
  \param [out] m Pointer to metreport structure to fill
  \param [in,out] s Pointer to subset state
  \param [in] sq Pointer to subset sequence data
  \param [out] err Buffer for error messages
  \return 0 on success, 1 on error
*/
int parse_subset_as_temp(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

/*!
  \fn int parse_subset_as_climat(struct metreport *m, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq, char *err)
  \brief Parse a BUFR subset as a climat report
  \param [out] m Pointer to metreport structure to fill
  \param [in,out] s Pointer to subset state
  \param [in] sq Pointer to subset sequence data
  \param [out] err Buffer for error messages
  \return 0 on success, 1 on error
*/
int parse_subset_as_climat(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

/*!
  \fn int bufr2tac_value_to_int(double v)
  \brief Convert the value of a descriptor to int without undefined behaviour
  \param [in] v The value
  \return (int) v, or MISSING_INTEGER if v is missing or out of the range of int
*/
int bufr2tac_value_to_int(double v);

/*!
  \fn int YYYYMMDDHHmm_to_met_datetime(struct met_datetime *t, const char *source)
  \brief Convert a YYYYMMDDHHmm string to met_datetime structure
  \param [out] t Pointer to met_datetime structure to fill
  \param [in] source String in YYYYMMDDHHmm format
  \return 0 on success, 1 on error
*/
int YYYYMMDDHHmm_to_met_datetime(struct met_datetime* t, const char* source);

/*!
  \fn int round_met_datetime_to_hour(struct met_datetime *target, const struct met_datetime *source)
  \brief Round a datetime to the nearest hour
  \param [out] target Pointer to target datetime structure
  \param [in] source Pointer to source datetime structure
  \return 0 on success, 1 on error
*/
int round_met_datetime_to_hour(struct met_datetime* target, const struct met_datetime* source);

/*!
  \fn int synop_YYYYMMDDHHmm_to_YYGG(struct synop_chunks *syn)
  \brief Convert datetime in synop structure to YYGG format
  \param [in,out] syn Pointer to synop_chunks structure
  \return 0 on success, 1 on error
*/
int synop_YYYYMMDDHHmm_to_YYGG(struct synop_chunks* syn);

/*!
  \fn char *met_datetime_to_YYGG(char *target, size_t lmax, const struct met_datetime *t)
  \brief Convert met_datetime to YYGG string format
  \param [out] target Buffer where to write YYGG string
  \param [in] lmax Maximum size of target buffer
  \param [in] t Pointer to met_datetime structure
  \return Pointer to target string
*/
char* met_datetime_to_YYGG(char* target, size_t lmax, const struct met_datetime* t);

/*!
  \fn int buoy_YYYYMMDDHHmm_to_JMMYYGGgg(struct buoy_chunks *b)
  \brief Convert datetime in buoy structure to JMMYYGGgg format
  \param [in,out] b Pointer to buoy_chunks structure
  \return 0 on success, 1 on error
*/
int buoy_YYYYMMDDHHmm_to_JMMYYGGgg(struct buoy_chunks* b);

/*!
  \fn int check_date_from_future(const struct metreport *m)
  \brief Check if a report date is in the future
  \param [in] m Pointer to metreport structure
  \return 0 if date is valid, 1 if from future
*/
int check_date_from_future(const struct metreport* m);

/*!
  \fn char *guess_WMO_region(char *A1, char *Reg, const char *II, const char *iii)
  \brief Guess WMO region from station indices
  \param [out] A1 Buffer for area indicator (A1)
  \param [out] Reg Buffer for region name
  \param [in] II Station block number
  \param [in] iii Station number
  \return Pointer to A1 string
*/
char* guess_WMO_region(char* A1, char* Reg, const char* II, const char* iii);

/*!
  \fn char * guess_WMO_region_synop(struct synop_chunks *syn)
  \brief Guess WMO region for a synop report
  \param [in,out] syn Pointer to synop_chunks structure
  \return Pointer to A1 string in synop structure
*/
char* guess_WMO_region_synop(struct synop_chunks* syn);

/*!
  \fn char *guess_WMO_region_temp(struct temp_chunks *temp)
  \brief Guess WMO region for a temp report
  \param [in,out] temp Pointer to temp_chunks structure
  \return Pointer to A1 string in temp structure
*/
char* guess_WMO_region_temp(struct temp_chunks* temp);

/*!
  \fn int read_table_c(char tablec[MAXLINES_TABLEC][92], size_t *nlines_tablec, const char *bufrtables_dir, int ksec1[40])
  \brief Read BUFR table C
  \param [out] tablec Array where to store table C data
  \param [out] nlines_tablec Pointer to store number of lines read
  \param [in] bufrtables_dir Directory where tables are located
  \param [in] ksec1 BUFR section 1 data array
  \return 0 on success, 1 on error
*/
int read_table_c(char tablec[MAXLINES_TABLEC][92], size_t* nlines_tablec, const char* bufrtables_dir, int ksec1[40]);

/*!
  \fn int find_descriptor(const int *haystack, size_t nlst, int needle)
  \brief Find a descriptor in a descriptor list
  \param [in] haystack Array of descriptors to search in
  \param [in] nlst Number of descriptors in array
  \param [in] needle Descriptor to find
  \return Index of descriptor if found, -1 otherwise
*/
int find_descriptor(const int* haystack, size_t nlst, int needle);

/*!
  \fn int find_descriptor_interval(const int *haystack, size_t nlst, int needlemin, int needlemax)
  \brief Find a descriptor in a range within a descriptor list
  \param [in] haystack Array of descriptors to search in
  \param [in] nlst Number of descriptors in array
  \param [in] needlemin Minimum descriptor value in range
  \param [in] needlemax Maximum descriptor value in range
  \return Index of first descriptor in range if found, -1 otherwise
*/
int find_descriptor_interval(const int* haystack, size_t nlst, int needlemin, int needlemax);

/*!
  \fn int bufr_set_environment(char *default_bufrtables, char *bufrtables_dir)
  \brief Set up BUFR environment and tables directory
  \param [in] default_bufrtables Default BUFR tables path
  \param [out] bufrtables_dir String where to write the configured directory
  \return 0 on success, 1 on error
*/
int bufr_set_environment(char* default_bufrtables, char* bufrtables_dir);

/*!
  \fn int read_bufr(unsigned char *bufr, const char *filename, int *length)
  \brief Read a BUFR file into memory
  \param [out] bufr Buffer where to store BUFR data
  \param [in] filename Name of file to read
  \param [out] length Pointer to store length of data read
  \return 0 on success, 1 on error
*/
int read_bufr(unsigned char* bufr, const char* filename, int* length);

/*!
  \fn int time_period_duration(const struct bufr2tac_subset_state *s)
  \brief Get time period duration from subset state
  \param [in] s Pointer to subset state
  \return Duration in seconds, -1 on error
*/
int time_period_duration(const struct bufr2tac_subset_state* s);

/*!
  \fn int hour_rounded(const struct synop_chunks *syn)
  \brief Check if synop hour is rounded
  \param [in] syn Pointer to synop_chunks structure
  \return 1 if rounded, 0 otherwise
*/
int hour_rounded(const struct synop_chunks* syn);

/*!
  \fn void direction_to_0877(char *dd, size_t lmax, uint32_t ival)
  \brief Convert direction integer value to 0877 format string
  \param [out] dd Buffer where to write direction string
  \param [in] lmax Maximum size of dd buffer
  \param [in] ival Integer direction value
*/
void direction_to_0877(char* dd, size_t lmax, uint32_t ival);

// Unit conversion functions
/*!
  \fn char * latlon_to_MMM(char *target, size_t lmax, double lat, double lon)
  \brief Convert latitude and longitude to MMM format (Marsden square)
  \param [out] target Buffer where to write MMM string
  \param [in] lmax Maximum size of target buffer
  \param [in] lat Latitude in degrees
  \param [in] lon Longitude in degrees
  \return Pointer to target string
*/
char* latlon_to_MMM(char* target, size_t lmax, double lat, double lon);

/*!
  \fn char * kelvin_to_TTTT(char *target, size_t lmax, double T)
  \brief Convert temperature from Kelvin to TTTT format (tenths of degree)
  \param [out] target Buffer where to write TTTT string
  \param [in] lmax Maximum size of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string
*/
char* kelvin_to_TTTT(char* target, size_t lmax, double T);

/*!
  \fn char * kelvin_to_snTTT(char *target, size_t lmax, double T)
  \brief Convert temperature from Kelvin to snTTT format with sign
  \param [out] target Buffer where to write snTTT string
  \param [in] lmax Maximum size of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string
*/
char* kelvin_to_snTTT(char* target, size_t lmax, double T);

/*!
  \fn char * kelvin_to_snTT(char *target, size_t lmax, double T)
  \brief Convert temperature from Kelvin to snTT format with sign
  \param [out] target Buffer where to write snTT string
  \param [in] lmax Maximum size of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string
*/
char* kelvin_to_snTT(char* target, size_t lmax, double T);

/*!
  \fn char * kelvin_to_TT(char *target, size_t lmax, double T)
  \brief Convert temperature from Kelvin to TT format (whole degrees)
  \param [out] target Buffer where to write TT string
  \param [in] lmax Maximum size of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string
*/
char* kelvin_to_TT(char* target, size_t lmax, double T);

/*!
  \fn char * kelvin_to_TTTa(char *target, size_t lmax, double T)
  \brief Convert temperature from Kelvin to TTTa format (air temperature)
  \param [out] target Buffer where to write TTTa string
  \param [in] lmax Maximum size of target buffer
  \param [in] T Temperature in Kelvin
  \return Pointer to target string
*/
char* kelvin_to_TTTa(char* target, size_t lmax, double T);

/*!
  \fn char * dewpoint_depression_to_DnDn(char * target, size_t lmax, double T, double Td)
  \brief Convert temperature and dewpoint to dewpoint depression DnDn format
  \param [out] target Buffer where to write DnDn string
  \param [in] lmax Maximum size of target buffer
  \param [in] T Temperature in Kelvin
  \param [in] Td Dewpoint temperature in Kelvin
  \return Pointer to target string
*/
char* dewpoint_depression_to_DnDn(char* target, size_t lmax, double T, double Td);

/*!
  \fn char * m_to_h(char *target, size_t lmax, double h)
  \brief Convert height from meters to h format
  \param [out] target Buffer where to write h string
  \param [in] lmax Maximum size of target buffer
  \param [in] h Height in meters
  \return Pointer to target string
*/
char* m_to_h(char* target, size_t lmax, double h);

/*!
  \fn char * m_to_hh(char *target, size_t lmax, double h)
  \brief Convert height from meters to hh format
  \param [out] target Buffer where to write hh string
  \param [in] lmax Maximum size of target buffer
  \param [in] h Height in meters
  \return Pointer to target string
*/
char* m_to_hh(char* target, size_t lmax, double h);

/*!
  \fn char * m_to_H1H1(char *target, size_t lmax, double h)
  \brief Convert the altitude of the top of clouds below the station from meters to H'H' (hundreds of meters)
  \param [out] target Buffer where to write H'H' string
  \param [in] lmax Maximum size of target buffer
  \param [in] h Altitude in meters
  \return Pointer to target string
*/
char* m_to_H1H1(char* target, size_t lmax, double h);

/*!
  \fn char * m_to_9h(char *target, size_t lmax, double h)
  \brief Convert height from meters to 9h format (cloud height)
  \param [out] target Buffer where to write 9h string
  \param [in] lmax Maximum size of target buffer
  \param [in] h Height in meters
  \return Pointer to target string
*/
char* m_to_9h(char* target, size_t lmax, double h);

/*!
  \fn char * m_to_RR(char *target, size_t lmax, double m)
  \brief Convert precipitation from meters to RR format (mm)
  \param [out] target Buffer where to write RR string
  \param [in] lmax Maximum size of target buffer
  \param [in] m Precipitation in meters
  \return Pointer to target string
*/
char* m_to_RR(char* target, size_t lmax, double m);

/*!
  \fn char * m_to_HwHw(char *target, size_t lmax, double h)
  \brief Convert a wave height in meters to the HwHw format (units of 0.5 m)
  \param [out] target Buffer where to write HwHw string
  \param [in] lmax Maximum size of target buffer
  \param [in] h Wave height in meters
  \return Pointer to target string
*/
char* m_to_HwHw(char* target, size_t lmax, double h);

/*!
  \fn char * pascal_to_ppp(char *target, size_t lmax, double P)
  \brief Convert pressure from Pascals to ppp format (tenths of hPa)
  \param [out] target Buffer where to write ppp string
  \param [in] lmax Maximum size of target buffer
  \param [in] P Pressure in Pascals
  \return Pointer to target string
*/
char* pascal_to_ppp(char* target, size_t lmax, double P);

/*!
  \fn char * pascal_to_pnpnpn(char *target, size_t lmax, double P)
  \brief Convert pressure from Pascals to pnpnpn format (pressure change)
  \param [out] target Buffer where to write pnpnpn string
  \param [in] lmax Maximum size of target buffer
  \param [in] P Pressure in Pascals
  \return Pointer to target string
*/
char* pascal_to_pnpnpn(char* target, size_t lmax, double P);

/*!
  \fn char * pascal_to_PPPP(char *target, size_t lmax, double P)
  \brief Convert pressure from Pascals to PPPP format (hPa)
  \param [out] target Buffer where to write PPPP string
  \param [in] lmax Maximum size of target buffer
  \param [in] P Pressure in Pascals
  \return Pointer to target string
*/
char* pascal_to_PPPP(char* target, size_t lmax, double P);

/*!
  \fn char * percent_to_okta(char *target, size_t lmax, double perc)
  \brief Convert cloud cover from percentage to okta format
  \param [out] target Buffer where to write okta string
  \param [in] lmax Maximum size of target buffer
  \param [in] perc Cloud cover in percentage
  \return Pointer to target string
*/
char* percent_to_okta(char* target, size_t lmax, double perc);

/*!
  \fn int precipitation_is_valid(double r)
  \brief Checks if a precipitation in Kg/m2 is valid, 0 or more or a trace (-0.1)
  \param [in] r Precipitation in Kg/m2
  \return 1 if valid, 0 otherwise
*/
int precipitation_is_valid(double r);

/*!
  \fn struct synop_cloud4 * synop_cloud4_layer(struct synop_chunks *syn, const struct bufr2tac_subset_state *s)
  \brief Returns the group N'C'H'H'Ct of the current cloud layer with base below station level
  \param [in,out] syn Pointer to a struct \ref synop_chunks
  \param [in] s Pointer to a struct \ref bufr2tac_subset_state with the number of these layers found
  \return Pointer to the group, or NULL if there is no room for it
*/
struct synop_cloud4* synop_cloud4_layer(struct synop_chunks* syn, const struct bufr2tac_subset_state* s);

/*!
  \fn char * temperature_change_to_dT(char *target, size_t lmax, double dt)
  \brief Sets dT (code table 0822) from a temperature change
  \param [out] target Pointer to the dT string
  \param [in] lmax Maximum size of target
  \param [in] dt The temperature change (K or C), with its sign
  \return Pointer to target, or NULL if the change is less than 5 C and must not be reported
*/
char* temperature_change_to_dT(char* target, size_t lmax, double dt);

/*!
  \fn int sea_temperature_method_to_ss(int sign, int method)
  \brief Returns ss (code table 3850) from the sign and the method of sea temperature measurement (0 02 038)
  \param [in] sign 0 if the temperature is positive or 0, 1 if negative
  \param [in] method The value of 0 02 038, or -1 if not known
  \return The figure of ss
*/
int sea_temperature_method_to_ss(int sign, int method);

/*!
  \fn int wet_bulb_method_to_sw(int sign, int method)
  \brief Returns sw (code table 3855) from the sign and the method of wet-bulb temperature measurement (0 02 039)
  \param [in] sign 0 if the temperature is positive or 0, 1 if negative
  \param [in] method The value of 0 02 039, or -1 if not known
  \return The figure of sw
*/
int wet_bulb_method_to_sw(int sign, int method);

/*!
  \fn size_t snprintf_append(char* buf, size_t used, size_t lmax, const char* fmt, ...)
  \brief Appends a formatted string at buf + used, without going beyond lmax
  \param [in,out] buf Pointer to the buffer
  \param [in] used Number of chars already written in buf
  \param [in] lmax Size of buf
  \param [in] fmt Format string, as in printf()
  \return The number of chars actually written
*/
size_t snprintf_append(char* buf, size_t used, size_t lmax, const char* fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 4, 5)))
#endif
    ;

/*!
  \fn int region_ii_24h_RRR(struct synop_chunks* syn, double r)
  \brief Puts a 24-hour precipitation in the group 6RRRtR of section 1 of a Region II report
  \param [in,out] syn Pointer to the synop chunks
  \param [in] r Precipitation in Kg/m2
  \return 1 if the group of section 1 has been set, 0 otherwise
*/
int region_ii_24h_RRR(struct synop_chunks* syn, double r);

/*!
  \fn char * prec_to_RRR(char *target, size_t lmax, double r)
  \brief Convert precipitation to RRR format (mm)
  \param [out] target Buffer where to write RRR string
  \param [in] lmax Maximum size of target buffer
  \param [in] r Precipitation in kg/m2 or mm
  \return Pointer to target string
*/
char* prec_to_RRR(char* target, size_t lmax, double r);

/*!
  \fn char * prec_to_RRRR(char *target, size_t lmax, double r)
  \brief Convert a monthly precipitation in kg m-2 to R1R1R1R1 of CLIMAT (code table 3596)
  \param [out] target Buffer where to write R1R1R1R1 string
  \param [in] lmax Maximum size of target buffer
  \param [in] r Precipitation in kg m-2
  \return Pointer to target string
*/
char* prec_to_RRRR(char* target, size_t lmax, double r);

/*!
  \fn char * prec_to_RRRR24(char *target, size_t lmax, double r)
  \brief Convert 24-hour precipitation to RRRR24 format (mm)
  \param [out] target Buffer where to write RRRR24 string
  \param [in] lmax Maximum size of target buffer
  \param [in] r Precipitation in kg/m2 or mm
  \return Pointer to target string
*/
char* prec_to_RRRR24(char* target, size_t lmax, double r);

/*!
  \fn int iw_is_knots(const char *iw)
  \brief Check if the indicator iw (code table 1855) gives the wind speed in knots
  \param [in] iw The iw string
  \return 1 if iw = 3 or 4 (knots), 0 otherwise
*/
int iw_is_knots(const char* iw);

/*!
  \fn char * ms_to_vs(char *vs, size_t lmax, double ms, const char *iw)
  \brief Converts the speed of a ship in m/s to vs (code table 4451), in knots or km/h as given by iw
  \param [out] vs Pointer to target buffer for the resulting code
  \param [in] lmax Maximum size of the target buffer
  \param [in] ms The speed (m/s)
  \param [in] iw The wind speed indicator, code table 1855
  \return Pointer to the resulting vs string
*/
char* ms_to_vs(char* vs, size_t lmax, double ms, const char* iw);

/*!
  \fn char * secs_to_tt(char *tt, size_t lmax, int secs)
  \brief Convert time period from seconds to tt format
  \param [out] tt Buffer where to write tt string
  \param [in] lmax Maximum size of tt buffer
  \param [in] secs Time period in seconds
  \return Pointer to tt string
*/
char* secs_to_tt(char* tt, size_t lmax, int secs);

/*!
  \fn char * vism_to_VV(char *target, size_t lmax, double V)
  \brief Convert visibility from meters to VV format (km)
  \param [out] target Buffer where to write VV string
  \param [in] lmax Maximum size of target buffer
  \param [in] V Visibility in meters
  \return Pointer to target string
*/
char* vism_to_VV(char* target, size_t lmax, double V);

/*!
  \fn char * vism_to_VV_sea(char *target, size_t lmax, double V)
  \brief Convert horizontal visibilty in meters to a VV string of the decile 90-99, for sea stations
  \param [out] target The resulting VV string
  \param [in] lmax Maximum length of target string
  \param [in] V The visibility (m)
  \return Pointer to the target string
*/
char* vism_to_VV_sea(char* target, size_t lmax, double V);

/*!
  \fn char * recent_snow_to_ss(char *target, size_t lmax, double r)
  \brief Convert recent snow depth to ss format (cm)
  \param [out] target Buffer where to write ss string
  \param [in] lmax Maximum size of target buffer
  \param [in] r Snow depth in meters
  \return Pointer to target string
*/
char* recent_snow_to_ss(char* target, size_t lmax, double r);

/*!
  \fn char * total_snow_depth_to_sss(char *target, size_t lmax, double r)
  \brief Convert total snow depth to sss format (cm)
  \param [out] target Buffer where to write sss string
  \param [in] lmax Maximum size of target buffer
  \param [in] r Snow depth in meters
  \return Pointer to target string
*/
char* total_snow_depth_to_sss(char* target, size_t lmax, double r);

/*!
  \fn char * wind_to_dndnfnfnfn(char *target, size_t lmax, double dd, double ff)
  \brief Convert wind direction and speed to dndnfnfnfn format
  \param [out] target Buffer where to write wind string
  \param [in] lmax Maximum size of target buffer
  \param [in] dd Wind direction in degrees
  \param [in] ff Wind speed in m/s
  \return Pointer to target string
*/
char* wind_to_dndnfnfnfn(char* target, size_t lmax, double dd, double ff);

/*!
  \fn char * grad_to_D(char *D, size_t lmax, double grad)
  \brief Convert angle from gradians to D format
  \param [out] D Buffer where to write D string
  \param [in] lmax Maximum size of D buffer
  \param [in] grad Angle in gradians
  \return Pointer to D string
*/
char* grad_to_D(char* D, size_t lmax, double grad);

/*!
  \fn char * grad_to_ec(char *target, size_t lmax, double grad)
  \brief Convert angle from gradians to ec format (elevation correction)
  \param [out] target Buffer where to write ec string
  \param [in] lmax Maximum size of target buffer
  \param [in] grad Angle in gradians
  \return Pointer to target string
*/
char* grad_to_ec(char* target, size_t lmax, double grad);

/*!
  \fn int check_kj_m2(double val)
  \brief Check if value is valid in kJ/m2 units
  \param [in] val Value to check
  \return 1 if valid, 0 otherwise
*/
int check_kj_m2(double val);

/*!
  \fn int check_j_cm2(double val)
  \brief Check if value is valid in J/cm2 units
  \param [in] val Value to check
  \return 1 if valid, 0 otherwise
*/
int check_j_cm2(double val);

// Geographic and WIGOS ID print functions
/*!
  \fn size_t print_geo(char **geo, size_t lmax, const struct metreport *m)
  \brief Print geographic information (lat/lon/alt) from metreport
  \param [out] geo Pointer to string pointer where to write geographic info
  \param [in] lmax Maximum size available
  \param [in] m Pointer to metreport structure
  \return Number of bytes written
*/
size_t print_geo(char** geo, size_t lmax, const struct metreport* m);

/*!
  \fn size_t print_wigos_id(char **wid, size_t lmax, const struct metreport *m)
  \brief Print WIGOS identifier from metreport
  \param [out] wid Pointer to string pointer where to write WIGOS ID
  \param [in] lmax Maximum size available
  \param [in] m Pointer to metreport structure
  \return Number of bytes written
*/
size_t print_wigos_id(char** wid, size_t lmax, const struct metreport* m);

// SYNOP print functions
/*!
  \fn int print_synop_report(struct metreport *m)
  \brief Print a complete SYNOP report from metreport structure
  \param [in,out] m Pointer to metreport structure containing SYNOP data
  \return 0 on success, 1 on error
*/
int print_synop_report(struct metreport* m);

/*!
  \fn size_t print_synop_sec0(char **sec0, size_t lmax, const struct synop_chunks *syn)
  \brief Print SYNOP section 0 (header)
  \param [out] sec0 Pointer to string pointer where to write section 0
  \param [in] lmax Maximum size available
  \param [in] syn Pointer to synop_chunks structure
  \return Number of bytes written
*/
size_t print_synop_sec0(char** sec0, size_t lmax, const struct synop_chunks* syn);

/*!
  \fn size_t print_synop_sec1(char **sec1, size_t lmax, struct synop_chunks *syn)
  \brief Print SYNOP section 1 (surface observations)
  \param [out] sec1 Pointer to string pointer where to write section 1
  \param [in] lmax Maximum size available
  \param [in,out] syn Pointer to synop_chunks structure
  \return Number of bytes written
*/
size_t print_synop_sec1(char** sec1, size_t lmax, struct synop_chunks* syn);

/*!
  \fn size_t print_synop_sec2(char **sec2, size_t lmax, const struct synop_chunks *syn)
  \brief Print SYNOP section 2 (ship/mobile station data)
  \param [out] sec2 Pointer to string pointer where to write section 2
  \param [in] lmax Maximum size available
  \param [in] syn Pointer to synop_chunks structure
  \return Number of bytes written
*/
size_t print_synop_sec2(char** sec2, size_t lmax, const struct synop_chunks* syn);

/*!
  \fn size_t print_synop_sec3(char **sec3, size_t lmax, struct synop_chunks *syn)
  \brief Print SYNOP section 3 (regional/national data)
  \param [out] sec3 Pointer to string pointer where to write section 3
  \param [in] lmax Maximum size available
  \param [in,out] syn Pointer to synop_chunks structure
  \return Number of bytes written
*/
size_t print_synop_sec3(char** sec3, size_t lmax, struct synop_chunks* syn);

/*!
  \fn size_t print_synop_wigos_id(char **wid, size_t lmax, struct synop_chunks *syn)
  \brief Print WIGOS identifier for SYNOP report
  \param [out] wid Pointer to string pointer where to write WIGOS ID
  \param [in] lmax Maximum size available
  \param [in,out] syn Pointer to synop_chunks structure
  \return Number of bytes written
*/
size_t print_synop_wigos_id(char** wid, size_t lmax, struct synop_chunks* syn);

// BUOY print functions
/*!
  \fn int print_buoy_report(struct metreport *m)
  \brief Print a complete BUOY report from metreport structure
  \param [in,out] m Pointer to metreport structure containing BUOY data
  \return 0 on success, 1 on error
*/
int print_buoy_report(struct metreport* m);

/*!
  \fn size_t print_buoy_sec0(char **sec0, size_t lmax, const struct buoy_chunks *b)
  \brief Print BUOY section 0 (header)
  \param [out] sec0 Pointer to string pointer where to write section 0
  \param [in] lmax Maximum size available
  \param [in] b Pointer to buoy_chunks structure
  \return Number of bytes written
*/
size_t print_buoy_sec0(char** sec0, size_t lmax, const struct buoy_chunks* b);

/*!
  \fn size_t print_buoy_sec1(char **sec1, size_t lmax, struct buoy_chunks *b)
  \brief Print BUOY section 1 (identification and position)
  \param [out] sec1 Pointer to string pointer where to write section 1
  \param [in] lmax Maximum size available
  \param [in,out] b Pointer to buoy_chunks structure
  \return Number of bytes written
*/
size_t print_buoy_sec1(char** sec1, size_t lmax, struct buoy_chunks* b);

/*!
  \fn size_t print_buoy_sec2(char **sec2, size_t lmax, const struct buoy_chunks *b)
  \brief Print BUOY section 2 (meteorological data)
  \param [out] sec2 Pointer to string pointer where to write section 2
  \param [in] lmax Maximum size available
  \param [in] b Pointer to buoy_chunks structure
  \return Number of bytes written
*/
size_t print_buoy_sec2(char** sec2, size_t lmax, const struct buoy_chunks* b);

/*!
  \fn size_t print_buoy_sec3(char **sec3, size_t lmax, const struct buoy_chunks *b)
  \brief Print BUOY section 3 (regional/national data)
  \param [out] sec3 Pointer to string pointer where to write section 3
  \param [in] lmax Maximum size available
  \param [in] b Pointer to buoy_chunks structure
  \return Number of bytes written
*/
size_t print_buoy_sec3(char** sec3, size_t lmax, const struct buoy_chunks* b);

/*!
  \fn size_t print_buoy_sec4(char **sec4, size_t lmax, const struct buoy_chunks *b)
  \brief Print BUOY section 4 (quality and engineering data)
  \param [in,out] sec4 Pointer to output buffer pointer
  \param [in] lmax Maximum length of output buffer
  \param [in] b Pointer to buoy_chunks structure
  \return Number of characters written
*/
size_t print_buoy_sec4(char** sec4, size_t lmax, const struct buoy_chunks* b);

/*!
  \fn size_t print_buoy_wigos_id(char **wid, size_t lmax, const struct buoy_chunks *b)
  \brief Print WIGOS identifier for BUOY report
  \param [out] wid Pointer to string pointer where to write WIGOS ID
  \param [in] lmax Maximum size available
  \param [in] b Pointer to buoy_chunks structure
  \return Number of bytes written
*/
size_t print_buoy_wigos_id(char** wid, size_t lmax, const struct buoy_chunks* b);

// CLIMAT print functions
/*!
  \fn int print_climat_report(struct metreport *m)
  \brief Print a complete CLIMAT report from metreport structure
  \param [in,out] m Pointer to metreport structure containing CLIMAT data
  \return 0 on success, 1 on error
*/
int print_climat_report(struct metreport* m);

/*!
  \fn size_t print_climat_sec0(char **sec0, size_t lmax, const struct climat_chunks *cl)
  \brief Print CLIMAT section 0 (header)
  \param [out] sec0 Pointer to string pointer where to write section 0
  \param [in] lmax Maximum size available
  \param [in] cl Pointer to climat_chunks structure
  \return Number of bytes written
*/
size_t print_climat_sec0(char** sec0, size_t lmax, const struct climat_chunks* cl);

/*!
  \fn size_t print_climat_sec1(char **sec1, size_t lmax, struct climat_chunks *cl)
  \brief Print CLIMAT section 1 (monthly means)
  \param [out] sec1 Pointer to string pointer where to write section 1
  \param [in] lmax Maximum size available
  \param [in,out] cl Pointer to climat_chunks structure
  \return Number of bytes written
*/
size_t print_climat_sec1(char** sec1, size_t lmax, struct climat_chunks* cl);

/*!
  \fn size_t print_climat_sec2(char **sec2, size_t lmax, struct climat_chunks *cl)
  \brief Print CLIMAT section 2 (monthly extremes)
  \param [out] sec2 Pointer to string pointer where to write section 2
  \param [in] lmax Maximum size available
  \param [in,out] cl Pointer to climat_chunks structure
  \return Number of bytes written
*/
size_t print_climat_sec2(char** sec2, size_t lmax, struct climat_chunks* cl);

/*!
  \fn size_t print_climat_sec3(char **sec3, size_t lmax, struct climat_chunks *cl)
  \brief Print CLIMAT section 3 (monthly totals)
  \param [out] sec3 Pointer to string pointer where to write section 3
  \param [in] lmax Maximum size available
  \param [in,out] cl Pointer to climat_chunks structure
  \return Number of bytes written
*/
size_t print_climat_sec3(char** sec3, size_t lmax, struct climat_chunks* cl);

/*!
  \fn size_t print_climat_sec4(char **sec4, size_t lmax, struct climat_chunks *cl)
  \brief Print CLIMAT section 4 (regional data)
  \param [out] sec4 Pointer to string pointer where to write section 4
  \param [in] lmax Maximum size available
  \param [in,out] cl Pointer to climat_chunks structure
  \return Number of bytes written
*/
size_t print_climat_sec4(char** sec4, size_t lmax, struct climat_chunks* cl);

/*!
  \fn size_t print_climat_wigos_id(char **wid, size_t lmax, struct climat_chunks *cl)
  \brief Print WIGOS identifier for CLIMAT report
  \param [out] wid Pointer to string pointer where to write WIGOS ID
  \param [in] lmax Maximum size available
  \param [in,out] cl Pointer to climat_chunks structure
  \return Number of bytes written
*/
size_t print_climat_wigos_id(char** wid, size_t lmax, struct climat_chunks* cl);

// PILOT print functions
/*!
  \fn int print_pilot_report(struct metreport *m)
  \brief Print the parts with data of a PILOT report from metreport structure
  \param [in,out] m Pointer to metreport structure containing PILOT data
  \return 0 on success, 1 on error
*/
int print_pilot_report(struct metreport* m);

// TEMP print functions
/*!
  \fn int print_temp_report(struct metreport *m)
  \brief Print a complete TEMP report from metreport structure
  \param [in,out] m Pointer to metreport structure containing TEMP data
  \return 0 on success, 1 on error
*/
int print_temp_report(struct metreport* m);

/*!
  \fn int print_temp_a(struct metreport *m)
  \brief Print TEMP part A (mandatory levels)
  \param [in,out] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
int print_temp_a(struct metreport* m);

/*!
  \fn size_t print_temp_a_sec1(char **sec1, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part A section 1
  \param [out] sec1 Pointer to string pointer where to write section 1
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_a_sec1(char** sec1, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t temp_std_levels_with_wind(const struct temp_std_level_data *std, size_t n, char id)
  \brief Returns how many standard isobaric surfaces get a wind group, as given by Id (code table 1734)
  \param [in] std Array of standard isobaric surfaces, in ascending order with respect to altitude
  \param [in] n Number of elements of std
  \param [in] id Indicator Id
  \return Wind groups are printed for std[0] ... std[result - 1]
*/
size_t temp_std_levels_with_wind(const struct temp_std_level_data* std, size_t n, char id);

/*!
  \fn size_t print_temp_a_sec2(char **sec2, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part A section 2
  \param [out] sec2 Pointer to string pointer where to write section 2
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_a_sec2(char** sec2, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_a_sec3(char **sec3, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part A section 3
  \param [out] sec3 Pointer to string pointer where to write section 3
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_a_sec3(char** sec3, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_a_sec4(char **sec4, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part A section 4
  \param [out] sec4 Pointer to string pointer where to write section 4
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_a_sec4(char** sec4, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_a_sec7(char **sec7, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part A section 7
  \param [out] sec7 Pointer to string pointer where to write section 7
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_a_sec7(char** sec7, size_t lmax, const struct temp_chunks* t);

/*!
  \fn int print_temp_b(struct metreport *m)
  \brief Print TEMP part B (wind at mandatory levels)
  \param [in,out] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
int print_temp_b(struct metreport* m);

/*!
  \fn size_t print_temp_b_sec1(char **sec1, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part B section 1
  \param [out] sec1 Pointer to string pointer where to write section 1
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_b_sec1(char** sec1, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_b_sec5(char **sec5, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part B section 5
  \param [out] sec5 Pointer to string pointer where to write section 5
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_b_sec5(char** sec5, size_t lmax, const struct temp_chunks* t);

/*!
 \fn size_t print_temp_b_sec6(char **sec6, size_t lmax, const struct temp_chunks *t)
 \brief Print TEMP part B section 6
 \param [out] sec6 Pointer to string pointer where to write section 6
 \param [in] lmax Maximum size available
 \param [in] t Pointer to temp_chunks structure
 \return Number of bytes written
*/
size_t print_temp_b_sec6(char** sec6, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_b_sec7(char **sec7, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part B section 7
  \param [out] sec7 Pointer to string pointer where to write section 7
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_b_sec7(char** sec7, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_b_sec8(char **sec8, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part B section 8
  \param [out] sec8 Pointer to string pointer where to write section 8
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_b_sec8(char** sec8, size_t lmax, const struct temp_chunks* t);

/*!
  \fn int print_temp_c(struct metreport *m)
  \brief Print TEMP part C (significant levels)
  \param [in,out] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
int print_temp_c(struct metreport* m);

/*!
  \fn size_t print_temp_c_sec1(char **sec1, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part C section 1
  \param [out] sec1 Pointer to string pointer where to write section 1
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_c_sec1(char** sec1, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_c_sec2(char **sec2, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part C section 2
  \param [out] sec2 Pointer to string pointer where to write section 2
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_c_sec2(char** sec2, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_c_sec3(char **sec3, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part C section 3
  \param [out] sec3 Pointer to string pointer where to write section 3
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_c_sec3(char** sec3, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_c_sec4(char **sec4, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part C section 4
  \param [out] sec4 Pointer to string pointer where to write section 4
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_c_sec4(char** sec4, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_c_sec7(char **sec7, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part C section 7
  \param [out] sec7 Pointer to string pointer where to write section 7
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_c_sec7(char** sec7, size_t lmax, const struct temp_chunks* t);

/*!
  \fn int print_temp_d(struct metreport *m)
  \brief Print TEMP part D (wind at significant levels)
  \param [in,out] m Pointer to metreport structure
  \return 0 on success, 1 on error
*/
int print_temp_d(struct metreport* m);

/*!
  \fn size_t print_temp_d_sec1(char **sec1, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part D section 1
  \param [out] sec1 Pointer to string pointer where to write section 1
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_d_sec1(char** sec1, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_d_sec5(char **sec5, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part D section 5
  \param [out] sec5 Pointer to string pointer where to write section 5
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_d_sec5(char** sec5, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_d_sec6(char **sec6, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part D section 6
  \param [out] sec6 Pointer to string pointer where to write section 6
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_d_sec6(char** sec6, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_d_sec7(char **sec7, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part D section 7
  \param [out] sec7 Pointer to string pointer where to write section 7
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_d_sec7(char** sec7, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_d_sec8(char **sec8, size_t lmax, const struct temp_chunks *t)
  \brief Print TEMP part D section 8
  \param [out] sec8 Pointer to string pointer where to write section 8
  \param [in] lmax Maximum size available
  \param [in] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_d_sec8(char** sec8, size_t lmax, const struct temp_chunks* t);

/*!
  \fn size_t print_temp_wigos_id(char **wid, size_t lmax, struct temp_chunks *t)
  \brief Print WIGOS identifier for TEMP report
  \param [out] wid Pointer to string pointer where to write WIGOS ID
  \param [in] lmax Maximum size available
  \param [in,out] t Pointer to temp_chunks structure
  \return Number of bytes written
*/
size_t print_temp_wigos_id(char** wid, size_t lmax, struct temp_chunks* t);

// TEMP raw data parsing functions
/*!
  \fn int temp_std_pressure(double p)
  \brief Returns the standard isobaric surface (hPa) of Parts A and C of a TEMP report for a pressure (Pa)
  \param [in] p Pressure in Pa
  \return The pressure of the standard isobaric surface in hPa, or 0 if p is not a standard isobaric surface
*/
int temp_std_pressure(double p);

/*!
  \fn int parse_temp_raw_data(struct temp_chunks *t, struct temp_raw_data *r, struct bufr2tac_error_stack *e)
  \brief Parse raw temperature/humidity data from TEMP
  \param [out] t Pointer to temp_chunks structure to fill
  \param [in] r Pointer to temp_raw_data structure with raw data
  \param [in,out] e Pointer to the error stack for the warnings about levels not coded. It can be NULL
  \return 0 on success, 1 on error
*/
int parse_temp_raw_data(struct temp_chunks* t, struct temp_raw_data* r, struct bufr2tac_error_stack* e);

/*!
  \fn int parse_temp_raw_wind_shear_data(struct temp_chunks *t, struct temp_raw_wind_shear_data *w)
  \brief Parse raw wind shear data from TEMP
  \param [out] t Pointer to temp_chunks structure to fill
  \param [in] w Pointer to temp_raw_wind_shear_data structure with raw data
  \return 0 on success, 1 on error
*/
int parse_temp_raw_wind_shear_data(struct temp_chunks* t, struct temp_raw_wind_shear_data* w);

/*!
  \fn int print_temp_raw_data(const struct temp_raw_data *r)
  \brief Print raw temperature/humidity data for debugging
  \param [in] r Pointer to temp_raw_data structure
  \return 0 on success, 1 on error
*/
int print_temp_raw_data(const struct temp_raw_data* r);

/*!
  \fn int print_temp_raw_wind_shear_data(const struct temp_raw_wind_shear_data *w)
  \brief Print raw wind shear data for debugging
  \param [in] w Pointer to temp_raw_wind_shear_data structure
  \return 0 on success, 1 on error
*/
int print_temp_raw_wind_shear_data(const struct temp_raw_wind_shear_data* w);

// SYNOP descriptor parsing functions (class X)
// These functions parse BUFR descriptors from class X (0-3) for SYNOP reports
// Each function handles specific descriptor categories
/*!
  \fn int syn_parse_x01(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 01 descriptors (identification) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x01(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x02(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 02 descriptors (instrumentation) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x02(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x04(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 04 descriptors (location) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x04(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x05(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 05 descriptors (horizontal coordinates) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x05(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x06(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 06 descriptors (vertical coordinates) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x06(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x07(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 07 descriptors (height, altitude, pressure) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x07(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x08(const struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 08 descriptors (significance qualifiers) for SYNOP
  \param [in] syn Pointer to synop_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x08(const struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x10(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 10 descriptors (pressure) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x10(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x11(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 11 descriptors (wind data) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x11(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x12(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 12 descriptors (temperature and dew point) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x12(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x13(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 13 descriptors (humidity and moisture) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x13(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x14(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 14 descriptors (radiation and brightness) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x14(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x20(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 20 descriptors (visibility, clouds, and weather phenomena) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x20(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int synop_have_icing(const struct synop_chunks *syn)
  \brief Checks if group 6IsEsEsRs of a SHIP reports ice accretion
  \param [in] syn Pointer to struct \ref synop_chunks
  \return 1 if the group must be printed, 0 otherwise
*/
int synop_have_icing(const struct synop_chunks* syn);

/*!
  \fn int synop_have_ice(const struct synop_chunks *syn)
  \brief Checks if group ciSibiDizi of a SHIP must be printed (Regulation 12.3.7.2)
  \param [in] syn Pointer to struct \ref synop_chunks
  \return 1 if the group must be printed, 0 otherwise
*/
int synop_have_ice(const struct synop_chunks* syn);

/*!
  \fn int syn_parse_x22(struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 22 descriptors (oceanographic and hydrographic data) for SYNOP
  \param [in,out] syn Pointer to synop_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x22(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

/*!
  \fn int syn_parse_x31(const struct synop_chunks *syn, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 31 descriptors (data description and delayed replication factors) for SYNOP
  \param [in] syn Pointer to synop_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int syn_parse_x31(const struct synop_chunks* syn, struct bufr2tac_subset_state* s);

// BUOY descriptor parsing functions (class X)
// These functions parse BUFR descriptors from class X (0-3) for BUOY reports
// Each function handles specific descriptor categories for marine data
/*!
  \fn int buoy_parse_x01(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 01 descriptors (identification) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x01(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x02(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 02 descriptors (instrumentation) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x02(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x04(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 04 descriptors (location) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x04(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x05(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 05 descriptors (horizontal coordinates) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x05(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x06(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 06 descriptors (vertical coordinates) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x06(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x07(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 07 descriptors (height, altitude, pressure) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x07(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x08(const struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 08 descriptors (significance qualifiers) for BUOY
  \param [in] b Pointer to buoy_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x08(const struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x10(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 10 descriptors (pressure) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x10(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x11(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 11 descriptors (wind data) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x11(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x12(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 12 descriptors (temperature and dew point) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x12(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x13(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 13 descriptors (humidity and moisture) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x13(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x14(const struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 14 descriptors (radiation and brightness) for BUOY
  \param [in] b Pointer to buoy_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x14(const struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x20(const struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 20 descriptors (visibility, clouds, and weather phenomena) for BUOY
  \param [in] b Pointer to buoy_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x20(const struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x22(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 22 descriptors (oceanographic and hydrographic data) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x22(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x31(const struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 31 descriptors (data description and delayed replication factors) for BUOY
  \param [in] b Pointer to buoy_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x31(const struct buoy_chunks* b, struct bufr2tac_subset_state* s);

/*!
  \fn int buoy_parse_x33(struct buoy_chunks *b, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 33 descriptors (data quality information) for BUOY
  \param [in,out] b Pointer to buoy_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int buoy_parse_x33(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

// CLIMAT descriptor parsing functions (class X)
// These functions parse BUFR descriptors from class X (0-3) for CLIMAT reports
// Each function handles specific descriptor categories for climate data
/*!
  \fn int climat_parse_x01(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 01 descriptors (identification) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x01(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x02(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 02 descriptors (instrumentation) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x02(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn char * climat_day_of_occurrence(char *target, size_t lmax, const struct bufr2tac_subset_state *s)
  \brief Sets the day of occurrence of an extreme of section 4 of a CLIMAT, adding 50 if on more than one day
  \param [out] target Buffer where to write the day
  \param [in] lmax Maximum size of target buffer
  \param [in] s Pointer to struct \ref bufr2tac_subset_state with the day and the day of occurrence qualifier
  \return Pointer to target string
*/
char* climat_day_of_occurrence(char* target, size_t lmax, const struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x04(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 04 descriptors (location) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x04(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x05(const struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 05 descriptors (horizontal coordinates) for CLIMAT
  \param [in] c Pointer to climat_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x05(const struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x06(const struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 06 descriptors (vertical coordinates) for CLIMAT
  \param [in] c Pointer to climat_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x06(const struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x07(const struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 07 descriptors (height, altitude, pressure) for CLIMAT
  \param [in] c Pointer to climat_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x07(const struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x08(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 08 descriptors (significance qualifiers) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x08(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x10(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 10 descriptors (pressure) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x10(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x11(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 11 descriptors (wind data) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x11(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x12(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 12 descriptors (temperature and dew point) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x12(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x13(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 13 descriptors (humidity and moisture) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x13(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x14(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 14 descriptors (radiation and brightness) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x14(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x20(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 20 descriptors (visibility, clouds, and weather phenomena) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x20(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x22(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 22 descriptors (oceanographic and hydrographic data) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x22(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x31(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 31 descriptors (data description and delayed replication factors) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x31(struct climat_chunks* c, struct bufr2tac_subset_state* s);

/*!
  \fn int climat_parse_x33(struct climat_chunks *c, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 33 descriptors (data quality information) for CLIMAT
  \param [in,out] c Pointer to climat_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int climat_parse_x33(struct climat_chunks* c, struct bufr2tac_subset_state* s);

// TEMP descriptor parsing functions (class X)
// These functions parse BUFR descriptors from class X (0-3) for TEMP/PILOT reports
// Each function handles specific descriptor categories for upper-air soundings
/*!
  \fn int temp_parse_x01(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 01 descriptors (identification) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x01(struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn char * wind_instrument_to_iw(char *iw, size_t lmax, int flags)
  \brief Sets iw (code table 1855) from the type of instrumentation for wind measurement (flag table 0 02 002)
  \param [in,out] iw Pointer to the iw string, left unchanged if there is no iw for flags
  \param [in] lmax Maximum size of the iw buffer
  \param [in] flags The value of 0 02 002
  \return Pointer to the iw string
*/
char* wind_instrument_to_iw(char* iw, size_t lmax, int flags);

/*!
  \fn char * radiosonde_to_rara(char *rara, size_t lmax, int bufr)
  \brief Converts the radiosonde type of BUFR (code table 0 02 011) to rara (code table 3685)
  \param [out] rara Pointer to target buffer for the resulting code
  \param [in] lmax Maximum size of the target buffer
  \param [in] bufr The BUFR code figure
  \return Pointer to the resulting rara string
*/
char* radiosonde_to_rara(char* rara, size_t lmax, int bufr);

/*!
  \fn int temp_parse_x02(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 02 descriptors (instrumentation) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x02(struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x04(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 04 descriptors (location) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x04(struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x05(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 05 descriptors (horizontal coordinates) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x05(struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x06(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 06 descriptors (vertical coordinates) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x06(struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x07(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 07 descriptors (height, altitude, pressure) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x07(struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x08(const struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 08 descriptors (significance qualifiers) for TEMP
  \param [in] t Pointer to temp_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x08(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x10(const struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 10 descriptors (pressure) for TEMP
  \param [in] t Pointer to temp_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x10(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x11(const struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 11 descriptors (wind data) for TEMP
  \param [in] t Pointer to temp_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x11(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x12(const struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 12 descriptors (temperature and dew point) for TEMP
  \param [in] t Pointer to temp_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x12(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x20(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 20 descriptors (visibility, clouds, and weather phenomena) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x20(struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x22(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 22 descriptors (oceanographic and hydrographic data) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x22(struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x31(const struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 31 descriptors (data description and delayed replication factors) for TEMP
  \param [in] t Pointer to temp_chunks structure
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x31(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

/*!
  \fn int temp_parse_x33(struct temp_chunks *t, struct bufr2tac_subset_state *s)
  \brief Parse BUFR class 33 descriptors (data quality information) for TEMP
  \param [in,out] t Pointer to temp_chunks structure to fill
  \param [in,out] s Pointer to subset state
  \return 0 on success, 1 on error
*/
int temp_parse_x33(struct temp_chunks* t, struct bufr2tac_subset_state* s);

// ECMWF BUFR library function prototypes
// These are wrapper functions for the ECMWF BUFR library (written in FORTRAN)
// The trailing underscore follows FORTRAN naming conventions for C interoperability
/*!
  \fn int bus012_(int *, unsigned int *, int *, int *, int *, int *, int *)
  \brief ECMWF BUFR library function - Set up BUFR tables
  \return Status code
*/
int bus012_(int*, unsigned int*, int*, int*, int*, int*, int*);

/*!
  \fn int buprs0_(int *)
  \brief ECMWF BUFR library function - Print section 0 of BUFR message
  \return Status code
*/
int buprs0_(int*);

/*!
  \fn int buprs1_(int *)
  \brief ECMWF BUFR library function - Print section 1 of BUFR message
  \return Status code
*/
int buprs1_(int*);

/*!
  \fn int buprs3_(int *, int *, int *, int *, int *, int *, char **)
  \brief ECMWF BUFR library function - Print section 3 of BUFR message
  \return Status code
*/
int buprs3_(int*, int*, int*, int*, int*, int*, char**);

/*!
  \fn int bufrex_(int *, int *, int *, int *, int *, int *, int *, int *, int *, char **, char **, int *, double *, char **, int *)
  \brief ECMWF BUFR library function - Expand BUFR message
  \return Status code
*/
int bufrex_(int*, int*, int*, int*, int*, int*, int*, int*, int*, char**, char**, int*, double*, char**, int*);

/*!
  \fn int busel_(int *, int *, int *, int *, int *)
  \brief ECMWF BUFR library function - Select BUFR subset
  \return Status code
*/
int busel_(int*, int*, int*, int*, int*);

/*!
  \fn int busel2_(int *, int *, int *, char **, int *, char **, char **, char **, int *)
  \brief ECMWF BUFR library function - Enhanced BUFR subset selection
  \return Status code
*/
int busel2_(int*, int*, int*, char**, int*, char**, char**, char**, int*);

/*!
  \fn int buukey_(int *, int *, int *, int *, int *)
  \brief ECMWF BUFR library function - Get key information
  \return Status code
*/
int buukey_(int*, int*, int*, int*, int*);

/*!
  \fn int buprt_(int *, int *, int *, int *, char **, char **, char **, int *, double *, int *, int *, int *)
  \brief ECMWF BUFR library function - Print expanded BUFR data
  \return Status code
*/
int buprt_(int*, int*, int*, int*, char**, char**, char**, int*, double*, int*, int*, int*);

/*! \brief Set the print bitmask for a metreport based on bufr2tac settings
  \param [in] m Pointer to the metreport structure
  \return 0 on success
*/
int bufr2tac_set_print_bitmask_from_metreport(const struct metreport *m);

// Global variables
/*! Global debug level variable - Controls verbosity of debug output (0=none, higher=more verbose) */
extern int BUFR2TAC_DEBUG_LEVEL;
extern int BUFR2TAC_STRICT_MODE;
extern int BUFR2TAC_PRINT_BITMASK;

/*! Path to BUFR tables directory - Can be set via environment variable */
extern char BUFR_TABLES_DIRENV[PATH_MAX];

// from metsynop.h
/*!
  \fn void clean_report_date_ext(struct report_date_ext *s)
  \brief Initialize/reset a report_date_ext structure
  \param [out] s Pointer to report_date_ext structure to clean
*/
void clean_report_date_ext ( struct report_date_ext *s );

/*!
  \fn void clean_synop_chunks(struct synop_chunks *syn)
  \brief Initialize/reset all synop_chunks structure members
  \param [out] syn Pointer to synop_chunks structure to clean
*/
void clean_synop_chunks ( struct synop_chunks *syn );

/*!
  \fn void clean_syn_sec0(struct synop_sec0 *s)
  \brief Initialize/reset synop section 0 structure
  \param [out] s Pointer to synop_sec0 structure to clean
*/
void clean_syn_sec0 ( struct synop_sec0 *s );

/*!
  \fn void clean_syn_sec1(struct synop_sec1 *s)
  \brief Initialize/reset synop section 1 structure
  \param [out] s Pointer to synop_sec1 structure to clean
*/
void clean_syn_sec1 ( struct synop_sec1 *s );

/*!
  \fn void clean_syn_sec2(struct synop_sec2 *s)
  \brief Initialize/reset synop section 2 structure
  \param [out] s Pointer to synop_sec2 structure to clean
*/
void clean_syn_sec2 ( struct synop_sec2 *s );

/*!
  \fn void clean_syn_sec3(struct synop_sec3 *s)
  \brief Initialize/reset synop section 3 structure
  \param [out] s Pointer to synop_sec3 structure to clean
*/
void clean_syn_sec3 ( struct synop_sec3 *s );

/*!
  \fn void clean_syn_sec4(struct synop_sec4 *s)
  \brief Initialize/reset synop section 4 structure
  \param [out] s Pointer to synop_sec4 structure to clean
*/
void clean_syn_sec4 ( struct synop_sec4 *s );

/*!
  \fn void clean_syn_sec5(struct synop_sec5 *s)
  \brief Initialize/reset synop section 5 structure
  \param [out] s Pointer to synop_sec5 structure to clean
*/
void clean_syn_sec5 ( struct synop_sec5 *s );

#ifdef __cplusplus
} /* closing brace for extern "C" */
#endif

#endif // from ifndef BUFR2TAC_INTERNAL_H
