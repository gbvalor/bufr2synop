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
int bufr2tac_push_error(struct bufr2tac_error_stack* e, int severity, const char* description);

int bufr2tac_clean_error_stack(struct bufr2tac_error_stack* e);

int bufr2tac_set_error(struct bufr2tac_subset_state* s, int severity, const char* origin, const char* explanation);

int bufr2tac_error_severity_count(const struct bufr2tac_error_stack* e, int severity);

void bufr2tac_clean_buoy_chunks(struct buoy_chunks* b);

void bufr2tac_clean_synop_chunks(struct synop_chunks* s);

void bufr2tac_clean_temp_chunks(struct temp_chunks* t);

void bufr2tac_clean_pilot_chunks(struct pilot_chunks* p);

void bufr2tac_clean_climat_chunks(struct climat_chunks* c);

int integer_to_descriptor(struct bufr_descriptor* d, int id);

unsigned int three_bytes_to_uint(const unsigned char* source);

char* charray_to_string(char* s, const unsigned char* buf, size_t size);

char* adjust_string(char* s);

char* string_to_utf8(char* target, size_t dim, const char* source);
void met_geo_set_position(struct met_geo* g, const struct bufr2tac_subset_state* s);

char* get_explained_table_val(char* expl, size_t dim, const char tablec[MAXLINES_TABLEC][92], size_t nlines_tablec,
    const struct bufr_descriptor* d, int ival);

char* get_explained_flag_val(char* expl, size_t dim, const char tablec[MAXLINES_TABLEC][92], size_t nlines_tablec,
    const struct bufr_descriptor* d, unsigned long ival);

char* get_ecmwf_tablename(char* target, char type, const char* bufrtables_dir, const int ksec1[40]);

int parse_subset_as_buoy(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

int synop_omit_7wwW1W2(struct synop_chunks* syn);

int parse_subset_as_synop(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

int temp_parse_sequence(struct temp_chunks* t, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq);

int parse_subset_as_pilot(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

int parse_pilot_raw_data(struct pilot_chunks* p, const struct temp_raw_data* r, struct bufr2tac_error_stack* e);

int parse_pilot_raw_wind_shear_data(struct pilot_chunks* p, const struct temp_raw_wind_shear_data* w);

int parse_subset_as_temp(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

int parse_subset_as_climat(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq,
    char* err);

int bufr2tac_value_to_int(double v);

int YYYYMMDDHHmm_to_met_datetime(struct met_datetime* t, const char* source);

int round_met_datetime_to_hour(struct met_datetime* target, const struct met_datetime* source);

int synop_YYYYMMDDHHmm_to_YYGG(struct synop_chunks* syn);

char* met_datetime_to_YYGG(char* target, size_t lmax, const struct met_datetime* t);

int buoy_YYYYMMDDHHmm_to_JMMYYGGgg(struct buoy_chunks* b);

int check_date_from_future(const struct metreport* m);

char* guess_WMO_region(char* A1, char* Reg, const char* II, const char* iii);

char* guess_WMO_region_synop(struct synop_chunks* syn);

char* guess_WMO_region_temp(struct temp_chunks* temp);

int read_table_c(char tablec[MAXLINES_TABLEC][92], size_t* nlines_tablec, const char* bufrtables_dir, int ksec1[40]);

int find_descriptor(const int* haystack, size_t nlst, int needle);

int find_descriptor_interval(const int* haystack, size_t nlst, int needlemin, int needlemax);

int bufr_set_environment(char* default_bufrtables, char* bufrtables_dir);

int read_bufr(unsigned char* bufr, const char* filename, int* length);

int time_period_duration(const struct bufr2tac_subset_state* s);

int hour_rounded(const struct synop_chunks* syn);

void direction_to_0877(char* dd, size_t lmax, uint32_t ival);

// Unit conversion functions
char* latlon_to_MMM(char* target, size_t lmax, double lat, double lon);

char* kelvin_to_TTTT(char* target, size_t lmax, double T);

char* kelvin_to_snTTT(char* target, size_t lmax, double T);

char* kelvin_to_snTT(char* target, size_t lmax, double T);

char* kelvin_to_TT(char* target, size_t lmax, double T);

char* kelvin_to_TTTa(char* target, size_t lmax, double T);

char* dewpoint_depression_to_DnDn(char* target, size_t lmax, double T, double Td);

char* m_to_h(char* target, size_t lmax, double h);

char* m_to_hh(char* target, size_t lmax, double h);

char* m_to_H1H1(char* target, size_t lmax, double h);

char* m_to_9h(char* target, size_t lmax, double h);

char* m_to_RR(char* target, size_t lmax, double m);

char* m_to_HwHw(char* target, size_t lmax, double h);

char* pascal_to_ppp(char* target, size_t lmax, double P);

char* pascal_to_pnpnpn(char* target, size_t lmax, double P);

char* pascal_to_PPPP(char* target, size_t lmax, double P);

char* percent_to_okta(char* target, size_t lmax, double perc);

int precipitation_is_valid(double r);

struct synop_cloud4* synop_cloud4_layer(struct synop_chunks* syn, const struct bufr2tac_subset_state* s);

char* temperature_change_to_dT(char* target, size_t lmax, double dt);

int sea_temperature_method_to_ss(int sign, int method);

int wet_bulb_method_to_sw(int sign, int method);

size_t snprintf_append(char* buf, size_t used, size_t lmax, const char* fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 4, 5)))
#endif
    ;

int region_ii_24h_RRR(struct synop_chunks* syn, double r);

char* prec_to_RRR(char* target, size_t lmax, double r);

char* prec_to_RRRR(char* target, size_t lmax, double r);

char* prec_to_RRRR24(char* target, size_t lmax, double r);

int iw_is_knots(const char* iw);

char* ms_to_vs(char* vs, size_t lmax, double ms, const char* iw);

char* secs_to_tt(char* tt, size_t lmax, int secs);

char* vism_to_VV(char* target, size_t lmax, double V);

char* vism_to_VV_sea(char* target, size_t lmax, double V);

char* recent_snow_to_ss(char* target, size_t lmax, double r);

char* total_snow_depth_to_sss(char* target, size_t lmax, double r);

char* wind_to_dndnfnfnfn(char* target, size_t lmax, double dd, double ff);

char* grad_to_D(char* D, size_t lmax, double grad);

char* grad_to_ec(char* target, size_t lmax, double grad);

int check_kj_m2(double val);

int check_j_cm2(double val);

// Geographic and WIGOS ID print functions
size_t print_geo(char** geo, size_t lmax, const struct metreport* m);

size_t print_wigos_id(char** wid, size_t lmax, const struct metreport* m);

// SYNOP print functions
int print_synop_report(struct metreport* m);

size_t print_synop_sec0(char** sec0, size_t lmax, const struct synop_chunks* syn);

size_t print_synop_sec1(char** sec1, size_t lmax, struct synop_chunks* syn);

size_t print_synop_sec2(char** sec2, size_t lmax, const struct synop_chunks* syn);

size_t print_synop_sec3(char** sec3, size_t lmax, struct synop_chunks* syn);

// BUOY print functions
int print_buoy_report(struct metreport* m);

size_t print_buoy_sec0(char** sec0, size_t lmax, const struct buoy_chunks* b);

size_t print_buoy_sec1(char** sec1, size_t lmax, struct buoy_chunks* b);

size_t print_buoy_sec2(char** sec2, size_t lmax, const struct buoy_chunks* b);

size_t print_buoy_sec3(char** sec3, size_t lmax, const struct buoy_chunks* b);

size_t print_buoy_sec4(char** sec4, size_t lmax, const struct buoy_chunks* b);

size_t print_buoy_wigos_id(char** wid, size_t lmax, const struct buoy_chunks* b);

// CLIMAT print functions
int print_climat_report(struct metreport* m);

size_t print_climat_sec0(char** sec0, size_t lmax, const struct climat_chunks* cl);

size_t print_climat_sec1(char** sec1, size_t lmax, struct climat_chunks* cl);

size_t print_climat_sec2(char** sec2, size_t lmax, struct climat_chunks* cl);

size_t print_climat_sec3(char** sec3, size_t lmax, struct climat_chunks* cl);

size_t print_climat_sec4(char** sec4, size_t lmax, struct climat_chunks* cl);

// PILOT print functions
int print_pilot_report(struct metreport* m);

// TEMP print functions
int print_temp_report(struct metreport* m);

int print_temp_a(struct metreport* m);

size_t print_temp_a_sec1(char** sec1, size_t lmax, const struct temp_chunks* t);

size_t temp_std_levels_with_wind(const struct temp_std_level_data* std, size_t n, char id);

size_t print_temp_a_sec2(char** sec2, size_t lmax, const struct temp_chunks* t);

size_t print_temp_a_sec3(char** sec3, size_t lmax, const struct temp_chunks* t);

size_t print_temp_a_sec4(char** sec4, size_t lmax, const struct temp_chunks* t);

size_t print_temp_a_sec7(char** sec7, size_t lmax, const struct temp_chunks* t);

int print_temp_b(struct metreport* m);

size_t print_temp_b_sec1(char** sec1, size_t lmax, const struct temp_chunks* t);

size_t print_temp_b_sec5(char** sec5, size_t lmax, const struct temp_chunks* t);

size_t print_temp_b_sec6(char** sec6, size_t lmax, const struct temp_chunks* t);

size_t print_temp_b_sec7(char** sec7, size_t lmax, const struct temp_chunks* t);

size_t print_temp_b_sec8(char** sec8, size_t lmax, const struct temp_chunks* t);

int print_temp_c(struct metreport* m);

size_t print_temp_c_sec1(char** sec1, size_t lmax, const struct temp_chunks* t);

size_t print_temp_c_sec2(char** sec2, size_t lmax, const struct temp_chunks* t);

size_t print_temp_c_sec3(char** sec3, size_t lmax, const struct temp_chunks* t);

size_t print_temp_c_sec4(char** sec4, size_t lmax, const struct temp_chunks* t);

size_t print_temp_c_sec7(char** sec7, size_t lmax, const struct temp_chunks* t);

int print_temp_d(struct metreport* m);

size_t print_temp_d_sec1(char** sec1, size_t lmax, const struct temp_chunks* t);

size_t print_temp_d_sec5(char** sec5, size_t lmax, const struct temp_chunks* t);

size_t print_temp_d_sec6(char** sec6, size_t lmax, const struct temp_chunks* t);

size_t print_temp_d_sec7(char** sec7, size_t lmax, const struct temp_chunks* t);

// TEMP raw data parsing functions
int temp_std_pressure(double p);

int parse_temp_raw_data(struct temp_chunks* t, struct temp_raw_data* r, struct bufr2tac_error_stack* e);

int parse_temp_raw_wind_shear_data(struct temp_chunks* t, struct temp_raw_wind_shear_data* w);

int print_temp_raw_data(const struct temp_raw_data* r);

int print_temp_raw_wind_shear_data(const struct temp_raw_wind_shear_data* w);

// SYNOP descriptor parsing functions (class X)
// These functions parse BUFR descriptors from class X (0-3) for SYNOP reports
// Each function handles specific descriptor categories
int syn_parse_x01(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x02(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x04(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x05(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x06(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x07(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x08(const struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x10(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x11(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x12(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x13(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x14(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x20(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int synop_have_icing(const struct synop_chunks* syn);

int synop_have_ice(const struct synop_chunks* syn);

int syn_parse_x22(struct synop_chunks* syn, struct bufr2tac_subset_state* s);

int syn_parse_x31(const struct synop_chunks* syn, struct bufr2tac_subset_state* s);

// BUOY descriptor parsing functions (class X)
// These functions parse BUFR descriptors from class X (0-3) for BUOY reports
// Each function handles specific descriptor categories for marine data
int buoy_parse_x01(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x02(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x04(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x05(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x06(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x07(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x08(const struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x10(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x11(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x12(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x13(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x14(const struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x20(const struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x22(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x31(const struct buoy_chunks* b, struct bufr2tac_subset_state* s);

int buoy_parse_x33(struct buoy_chunks* b, struct bufr2tac_subset_state* s);

// CLIMAT descriptor parsing functions (class X)
// These functions parse BUFR descriptors from class X (0-3) for CLIMAT reports
// Each function handles specific descriptor categories for climate data
int climat_parse_x01(struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x02(struct climat_chunks* c, struct bufr2tac_subset_state* s);

char* climat_day_of_occurrence(char* target, size_t lmax, const struct bufr2tac_subset_state* s);

int climat_parse_x04(struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x05(const struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x06(const struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x07(const struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x08(struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x10(struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x11(struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x12(struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x13(struct climat_chunks* c, struct bufr2tac_subset_state* s);

int climat_parse_x14(struct climat_chunks* c, struct bufr2tac_subset_state* s);

// TEMP descriptor parsing functions (class X)
// These functions parse BUFR descriptors from class X (0-3) for TEMP/PILOT reports
// Each function handles specific descriptor categories for upper-air soundings
int temp_parse_x01(struct temp_chunks* t, struct bufr2tac_subset_state* s);

char* wind_instrument_to_iw(char* iw, size_t lmax, int flags);

char* radiosonde_to_rara(char* rara, size_t lmax, int bufr);

int temp_parse_x02(struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x04(struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x05(struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x06(struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x07(struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x08(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x10(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x11(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x12(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x20(struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x22(struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x31(const struct temp_chunks* t, struct bufr2tac_subset_state* s);

int temp_parse_x33(struct temp_chunks* t, struct bufr2tac_subset_state* s);

// ECMWF BUFR library function prototypes
// These are wrapper functions for the ECMWF BUFR library (written in FORTRAN)
// The trailing underscore follows FORTRAN naming conventions for C interoperability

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
void clean_report_date_ext ( struct report_date_ext *s );

void clean_syn_sec0 ( struct synop_sec0 *s );

void clean_syn_sec1 ( struct synop_sec1 *s );

void clean_syn_sec2 ( struct synop_sec2 *s );

void clean_syn_sec3 ( struct synop_sec3 *s );

void clean_syn_sec4 ( struct synop_sec4 *s );

void clean_syn_sec5 ( struct synop_sec5 *s );

#ifdef __cplusplus
} /* closing brace for extern "C" */
#endif

#endif // from ifndef BUFR2TAC_INTERNAL_H
