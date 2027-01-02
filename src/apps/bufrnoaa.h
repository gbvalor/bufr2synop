/***************************************************************************
 *   Copyright (C) 2004-2027 by Guillermo Ballester Valor                  *
 *   gbv@ogimet.com                                                        *
 *                                                                         *
 *   This file is part of Ogimet                                           *
 *                                                                         *
 *   Ogimet is free software; you can redistribute it and/or modify        *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   Ogimet is distributed in the hope that it will be useful,             *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, see <http://www.gnu.org/licenses/>.  *
 *                                                                         *
 ***************************************************************************/
/*!
   \file bufrnoaa.h
   \brief inclusion file for binary bufrnoaa
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <time.h>
#include <utime.h>
#include <sys/time.h>
#include <sys/stat.h>

#define BLEN 1024
// longitud maxima de un bufr 8 MB
#define BUFRLEN (8388608)

extern int STAGE, SELECT, INDIVIDUAL, COLECT, VERBOSE;
extern int LISTF;
extern unsigned char BUFR[BUFRLEN];
extern unsigned char BUF[BLEN];
extern char ENTRADA[256], PREFIX[64];
extern struct stat INSTAT;
extern char SEL[64], SELS[64], SELO[64], SELU[64], SELP[64], SELT[64], SELX[64], SELZ[64];
extern char OWN[];
extern char HEADER_MARK;
extern char FINAL_SEP[4];
extern char SEP[];

// Functions
int is_bufr ( const unsigned char *b );
int is_endb ( const unsigned char *b );
int is_head ( const unsigned char *b );
int is_head_custom ( const unsigned char *b, char mark );
int all_digits ( const unsigned char *s, int n );
int timeval_substract ( struct timeval *result, const struct timeval *x, struct timeval *y );
int read_args ( int _argc, char * _argv[] );
void print_usage ( void );
void print_version ( void );
int bufr_is_selected ( const char *name );
int date_mtime_from_stat ( char *date, const struct stat *st, int seconds );
int write_bulletin ( const char *name, const unsigned char *bufr, size_t nb );
int mtime_from_stat ( char *filename, const struct stat *st );





