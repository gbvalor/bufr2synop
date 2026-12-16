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
 \file bufrdeco_internal.h
 \brief Declarations shared by the source files of libbufrdeco, not part of its API

 bufrdeco.h is the public API: the types, macros and functions that programs use. This header adds
 the functions and global variables that the source files of the library share among themselves. It
 is not installed and may change in any version. The unit tests include it.
*/
#ifndef BUFRDECO_INTERNAL_H
#define BUFRDECO_INTERNAL_H

#include "bufrdeco.h"

// If is used by c++ code
#ifdef __cplusplus
extern "C" {
#endif

// Uncomment following line to debug
extern const char DEFAULT_BUFRTABLES_ECMWF_DIR1[];
extern const char DEFAULT_BUFRTABLES_ECMWF_DIR2[];
extern const char DEFAULT_BUFRTABLES_WMO_CSV_DIR1[];
extern const char DEFAULT_BUFRTABLES_WMO_CSV_DIR2[];
extern const double pow10pos[8];
extern const double pow10neg[8];
extern const int32_t pow10pos_int[10];
extern const struct bufr_descriptor DESCRIPTOR_ROOT;

/************ Main API functions **************/
int bufrdeco_get_bufr(struct bufrdeco* b, char* filename);

// Memory funcions
int bufrdeco_init_expanded_tree(struct bufrdeco_expanded_tree** t);
int bufrdeco_free_expanded_tree(struct bufrdeco_expanded_tree** t);
int bufrdeco_init_tables(struct bufr_tables** t);
int bufrdeco_free_tables(struct bufr_tables** t);
int bufrdeco_substitute_tables(struct bufr_tables** replaced, struct bufr_tables* source, struct bufrdeco* b);
int bufrdeco_init_subset_sequence_data(struct bufrdeco_subset_sequence_data* ba);
int bufrdeco_clean_subset_sequence_data(struct bufrdeco_subset_sequence_data* ba);
int bufrdeco_free_subset_sequence_data(struct bufrdeco_subset_sequence_data* ba);
int bufrdeco_increase_data_array(struct bufrdeco_subset_sequence_data* s);
int bufrdeco_increase_subset_sequence_data_count(struct bufrdeco_subset_sequence_data* d, struct bufrdeco* b);
int bufrdeco_free_compressed_data_references(struct bufrdeco_compressed_data_references* rf);
int bufrdeco_init_compressed_data_references(struct bufrdeco_compressed_data_references* rf);
int bufrdeco_increase_compressed_ref_array(struct bufrdeco_compressed_data_references* r);
int bufrdeco_store_tables(struct bufr_tables** t, struct bufr_tables_cache* c, uint8_t ver, uint8_t local_ver, uint8_t centre, uint8_t subcentre);
int bufrdeco_cache_tables_search(const struct bufr_tables_cache* c, uint8_t ver, uint8_t local_ver, uint8_t centre, uint8_t subcentre);
int bufrdeco_free_cache_tables(struct bufr_tables_cache* c);
int bufrdeco_add_event_to_bitacora(struct bufrdeco* b, const struct bufrdeco_decode_subset_event* event);
int bufrdeco_init_subset_bitacora(struct bufrdeco* b);
int bufrdeco_increase_decode_subset_bitacora_array(struct bufrdeco_decode_subset_bitacora* dsb);
int bufrdeco_free_decode_subset_bitacora(struct bufrdeco_decode_subset_bitacora* dsb);
int bufrdeco_pop_associated_field(struct bufrdeco_associated_field* popped, struct bufrdeco_associated_field_stack* afs);
int bufrdeco_push_associated_field(const struct bufrdeco_associated_field* pushed, struct bufrdeco_associated_field_stack* afs);
int bufrdeco_add_associated_field(const struct bufrdeco_associated_field* added, struct bufrdeco_associated_field_array* afa);

// Read bufr WMO csv table files
int get_wmo_tablenames(struct bufrdeco* b);
int bufr_read_tableB(struct bufrdeco* b);
int bufr_read_tableC(struct bufrdeco* b);
int bufr_read_tableD(struct bufrdeco* b);
int bufr_read_tables(struct bufrdeco* b);

// Print and output functions
int print_bufrdeco_compressed_ref(const struct bufrdeco_compressed_ref* r, buf_t index);
int fprint_bufrdeco_compressed_ref(FILE* f, const struct bufrdeco_compressed_ref* r, buf_t index);
int bufrdeco_print_atom_data_stdout(struct bufr_atom_data* a);
int bufrdeco_print_atom_data_file(FILE* f, struct bufr_atom_data* a);
char* bufrdeco_print_atom_data(char* target, size_t lmax, struct bufr_atom_data* a);
char* bufrdeco_print_atom_data_html(char* target, size_t lmax, struct bufr_atom_data* a, uint32_t ss);
char* get_formatted_value_from_escale(char* fmt, size_t dim, int32_t escale, double val);
char* get_formatted_value_from_escale2(char* fmt, size_t dim, int32_t escale, double val);
int bufrdeco_print_event(const struct bufrdeco_decode_subset_event* e, const struct bufrdeco* b);

// To parse. General
int bufrdeco_parse_tree_recursive(struct bufrdeco* b, struct bufr_sequence* father, buf_t father_idesc, const char* key);
int bufrdeco_decode_data_subset(struct bufrdeco* b);
int bufrdeco_decode_subset_data_recursive(struct bufrdeco_subset_sequence_data* d, struct bufr_sequence* l, struct bufrdeco* b);
int bufrdeco_decode_replicated_subsequence(struct bufrdeco_subset_sequence_data* d, struct bufr_replicator* r, struct bufrdeco* b);
int bufrdeco_parse_f2_descriptor(struct bufrdeco_subset_sequence_data* s, const struct bufr_descriptor* d, struct bufrdeco* b);

// To parse compressed bufr
int bufrdeco_parse_compressed(struct bufrdeco_compressed_data_references* r, struct bufrdeco* b);
int bufrdeco_parse_compressed_recursive(struct bufrdeco_compressed_data_references* r, struct bufr_sequence* l, struct bufrdeco* b);
int bufr_decode_subset_data_compressed(struct bufrdeco_subset_sequence_data* s, struct bufrdeco_compressed_data_references* r,
    struct bufrdeco* b);
int bufrdeco_decode_replicated_subsequence_compressed(struct bufrdeco_compressed_data_references* r, struct bufr_replicator* rep,
    struct bufrdeco* b);
int bufrdeco_parse_f2_compressed(struct bufrdeco_compressed_data_references* r, struct bufr_descriptor* d, struct bufrdeco* b);
int bufrdeco_tableB_compressed(struct bufrdeco_compressed_ref* r, struct bufrdeco* b, struct bufr_descriptor* d, int mode);
int bufrdeco_get_atom_data_from_compressed_data_ref(struct bufr_atom_data* a, struct bufrdeco_compressed_ref* r,
    buf_t subset, struct bufrdeco* b);
int bufrdeco_increase_compressed_data_references_count(struct bufrdeco_compressed_data_references* r, struct bufrdeco* b);

// To parse and print data and tree in json format
buf_t bufrdeco_print_json_sec0(FILE* out, const struct bufrdeco* b);
buf_t bufrdeco_print_json_sec1(FILE* out, const struct bufrdeco* b);
buf_t bufrdeco_print_json_sec2(FILE* out, const struct bufrdeco* b);
buf_t bufrdeco_print_json_sec3(FILE* out, const struct bufrdeco* b);
buf_t bufrdeco_print_json_tree_recursive(FILE* out, struct bufrdeco* b, struct bufr_sequence* seq);
buf_t bufrdeco_print_json_subset_data_prologue(FILE* out, const struct bufrdeco* b);
buf_t bufrdeco_print_json_subset_data_epilogue(FILE* out);
buf_t bufrdeco_print_json_object_atom_data(FILE* out, struct bufr_atom_data* a, buf_t index_data, const struct bufrdeco* b, const char* aux);
buf_t bufrdeco_print_json_object_operator_descriptor(FILE* out, const struct bufr_descriptor* d, const char* aux);
buf_t bufrdeco_print_json_object_replicator_descriptor(FILE* out, const struct bufr_descriptor* d, const char* aux);
buf_t bufrdeco_print_json_object_event_data(FILE* out, struct bufr_atom_data* a, const struct bufrdeco_decode_subset_event* event, struct bufrdeco* b, const char* add);
buf_t bufrdeco_print_json_sequence_descriptor_header(FILE* out, const struct bufr_sequence* seq);
buf_t bufrdeco_print_json_sequence_descriptor_final(FILE* out);
buf_t bufrdeco_print_json_separator(FILE* out);
buf_t bufrdeco_print_json_scape_string_cvals(FILE* out, const char* source);

// Functions to get bits of data
uint32_t two_bytes_to_uint32(const uint8_t* source);
uint32_t three_bytes_to_uint32(const uint8_t* source);
uint32_t get_bits_as_uint32_t(uint32_t* target, uint8_t* has_data, uint8_t* source, buf_t* bit0_offset,
    buf_t bit_length);
uint32_t get_bits_as_char_array(char* target, uint8_t* has_data, uint8_t* source, buf_t* bit0_offset,
    buf_t bit_length);

// Utilities for tables
char* bufrdeco_explained_table_val(char* expl, size_t dim, struct bufr_tableC* tc, uint32_t* index,
    const struct bufr_descriptor* d, uint32_t ival);
char* bufrdeco_explained_flag_val(char* expl, size_t dim, struct bufr_tableC* tc, const struct bufr_descriptor* d,
    uint64_t ival, uint8_t nbits);
char* bufrdeco_explained_table_csv_val(char* expl, size_t dim, struct bufr_tableC* tc, uint32_t* index,
    struct bufr_descriptor* d, uint32_t ival);
char* bufrdeco_explained_flag_csv_val(char* expl, size_t dim, struct bufr_tableC* tc, struct bufr_descriptor* d,
    uint64_t ival, uint8_t nbits);
int bufrdeco_tableD_get_descriptors_array(struct bufr_sequence* s, struct bufrdeco* b,
    const char* key);
int bufrdeco_tableB_val(struct bufr_atom_data* a, struct bufrdeco* b, const struct bufr_descriptor* d, buf_t mode);
int bufrdeco_check_end_of_sec4(struct bufrdeco* b, const struct bufr_descriptor* d);
int bufr_find_tableB_index(buf_t* index, struct bufr_tableB* tb, const char* key);
void bufr_restore_original_tableB_references(struct bufr_tableB* tb);
int get_table_b_reference_from_uint32_t(int32_t* target, uint8_t bits, uint32_t source);
int bufr_find_tableC_csv_index(buf_t* index, struct bufr_tableC* tc, const char* key, uint32_t code);
char* bufrdeco_get_f2_descriptor_explanation(char* e, size_t dim, const struct bufr_descriptor* d);

// utilities for bitmaps
int bufrdeco_allocate_bitmap(struct bufrdeco* b);
int bufrdeco_clean_bitmaps(struct bufrdeco* b);
int bufrdeco_free_bitmap_array(struct bufrdeco_bitmap_array* a);
int bufrdeco_add_to_bitmap(struct bufrdeco_bitmap* bm, buf_t index_to, buf_t index_by);
int bufrdeco_check_bitmap(struct bufrdeco* b, buf_t ixloop, int marker);
int bufrdeco_get_bitmaped_info(struct bufrdeco_bitmap_related_vars* brv, uint32_t target, struct bufrdeco* b);

// utilities for descriptors
int two_bytes_to_descriptor(struct bufr_descriptor* d, const uint8_t* source);
int is_a_delayed_descriptor(const struct bufr_descriptor* d);
int is_a_local_descriptor(const struct bufr_descriptor* d);
int is_a_short_delayed_descriptor(const struct bufr_descriptor* d);

#ifdef __cplusplus
} /* closing brace for extern "C" */
#endif

#endif // from ifndef BUFRDECO_INTERNAL_H
