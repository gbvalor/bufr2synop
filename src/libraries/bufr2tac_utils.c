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
  \file bufr2tac_utils.c
  \brief file with the utility routines for binary bufr2tac
*/
#include <stdarg.h>
#include "bufr2tac_internal.h"
#include <limits.h> // after bufr2tac_internal.h, which sets the feature test macros (strptime)

/*!
  \fn size_t snprintf_append ( char *buf, size_t used, size_t lmax, const char *fmt, ... )
  \brief Appends a formatted string at buf + used, without going beyond lmax
  \param [in,out] buf Pointer to the buffer
  \param [in] used Number of chars already written in buf
  \param [in] lmax Size of buf
  \param [in] fmt Format string, as in printf()
  \return The number of chars actually written

  As snprintf ( buf + used, lmax - used, fmt, ... ), but it returns the number of chars really written, not
  the ones that would have been written if there were room. So used never reaches lmax and lmax - used never
  goes round as a size_t, which would let the next call write beyond the end of buf.
*/
size_t snprintf_append ( char *buf, size_t used, size_t lmax, const char *fmt, ... )
{
  va_list ap;
  int n;

  if ( used + 1 >= lmax )
    {
      return 0; // no room even for the final '\0'
    }
  va_start ( ap, fmt );
  n = vsnprintf ( buf + used, lmax - used, fmt, ap );
  va_end ( ap );
  if ( n < 0 )
    {
      return 0;
    }
  if ( ( size_t ) n >= lmax - used )
    {
      return lmax - used - 1; // truncated
    }
  return ( size_t ) n;
}

/*!
  \fn unsigned int three_bytes_to_uint(const unsigned char *source)
  \brief returns the integer value from an array of three bytes, most significant first
  \param [in] source Pointer to array of three unsigned chars
  \return Unsigned integer value (big-endian conversion)
*/
unsigned int three_bytes_to_uint(const unsigned char* source)
{
    return (source[2] + source[1] * 256 + source[0] * 65536);
}

/*!
  \fn int integer_to_descriptor(struct bufr_descriptor *d, int id)
  \brief parse an integer with a descriptor from bufr ECMWF library
  \param [out] d Pointer to struct \ref bufr_descriptor where to set the result on output
  \param [in] id Integer with the descriptor from ECMWF
  \return 0 on success, 1 if d is NULL
*/
int integer_to_descriptor(struct bufr_descriptor* d, int id)
{
    if (d == NULL)
        return 1;
    d->f = id / 100000;
    d->x = (id % 100000) / 1000;
    d->y = id % 1000;
    snprintf(d->c, sizeof(d->c), "%06d", id);
    return 0;
}

/*!
  \fn int descriptor_to_integer(int *id, const struct bufr_descriptor *d)
  \brief parse a descriptor and sets an integer in the decimal format as fxxyyy
  \param [out] id Pointer to target integer
  \param [in] d Pointer to struct \ref bufr_descriptor with the source
  \return 0 on success, 1 if d is NULL
*/
int descriptor_to_integer(int* id, const struct bufr_descriptor* d)
{
    if (d == NULL)
        return 1;
    *id = 100000 * d->f + 1000 * d->x + d->y;
    return 0;
}

/*!
  \fn uint32_t get_flag_value(uint8_t width, uint8_t index)
  \brief Calculate flag value for a bit position in a flag table
  \param [in] width Total width of the flag table in bits
  \param [in] index Bit position (1-based) from the left
  \return Bit mask value with the specified bit set, 0 if invalid
*/
uint32_t get_flag_value(uint8_t width, uint8_t index)
{
    if (width == index)
        return (uint32_t)1;
    else if (width < index)
        return (uint32_t)0;
    else if (width <= 32)
        return (((uint32_t)1) << (width - index));
    else
        return (uint32_t)0;
}

/*!
  \fn char * charray_to_string(char *s, const unsigned char *buf, size_t size)
  \brief get a null terminated c-string from an array of unsigned chars
  \param [out] s Resulting null-terminated string
  \param [in] buf Pointer to first element in array
  \param [in] size Number of chars in array
  \return Pointer to s
*/
char* charray_to_string(char* s, const unsigned char* buf, size_t size)
{
    // copy
    memcpy(s, buf, size);
    // add final string mark
    s[size] = '\0';
    return s;
}

/*!
  \fn char * string_to_utf8 ( char *target, size_t dim, const char *source )
  \brief Copies a string from a BUFR CCITT IA5 element as valid UTF-8
  \param [out] target Pointer to the result
  \param [in] dim Size of target, terminating zero included
  \param [in] source String to copy
  \return Pointer to target

  CCITT IA5 (BUFR text elements such as 0 01 015) is 7-bit ASCII, but some centres write other bytes
  in the station names, and the JSON, XML and CSV outputs must be valid UTF-8. Examples of a day of
  real data (2026-12-04):
  - UTF-8 names cut in the middle of a character, because the element has a fixed width in bytes
    (0 01 015 is 20 characters) and the encoder fills it byte by byte: "Kolgrafarfjar\xc3\xb0arbr\xc3".
  - ISO 8859-1 (Latin-1) names: "\xd1A\xd1A", that is NANA with both N with tilde.

  Rules, byte by byte:
  - ASCII is copied, but control characters (0x00-0x1f, 0x7f) become blanks.
  - A valid UTF-8 character is copied as is. Its first byte gives its length: 0xc2-0xdf two bytes,
    0xe0-0xef three, 0xf0-0xf4 four; the others must be 0x80-0xbf. 0xc0, 0xc1 and 0xf5-0xff never
    start a character.
  - A UTF-8 character cut by the end of the string is dropped.
  - Any other byte is taken as ISO 8859-1, the most common legacy charset in the names, and written
    as its two-byte UTF-8 form. The C1 controls of ISO 8859-1 (0x80-0x9f) become '?'.
  - If target is full, the copy stops before a character that does not fit, never in the middle.
*/
char* string_to_utf8(char* target, size_t dim, const char* source)
{
    const unsigned char* c = (const unsigned char*)source;
    size_t used = 0, n, i;
    unsigned char b[4];

    if (dim == 0) {
        return target;
    }
    while (*c) {
        if (*c < 0x20 || *c == 0x7f) {
            b[0] = ' '; // control character
            n = 1;
            c++;
        } else if (*c < 0x80) {
            b[0] = *c++;
            n = 1;
        } else {
            // length of the UTF-8 character from its first byte, 0 if it cannot start one
            n = (*c >= 0xc2 && *c <= 0xdf) ? 2 : (*c >= 0xe0 && *c <= 0xef) ? 3 : (*c >= 0xf0 && *c <= 0xf4) ? 4 : 0;
            for (i = 1; i < n && c[i] >= 0x80 && c[i] <= 0xbf; i++)
                ;
            if (n && i == n) {
                memcpy(b, c, n); // valid UTF-8 character
                c += n;
            } else if (n && c[i] == 0) {
                break; // UTF-8 character cut at the end
            } else if (*c < 0xa0) {
                b[0] = '?'; // C1 control character of ISO 8859-1
                n = 1;
                c++;
            } else {
                b[0] = 0xc0 | (*c >> 6); // ISO 8859-1 0xa0-0xff is U+00A0-U+00FF, two bytes in UTF-8
                b[1] = 0x80 | (*c & 0x3f);
                n = 2;
                c++;
            }
        }
        if (used + n >= dim) {
            break;
        }
        memcpy(target + used, b, n);
        used += n;
    }
    target[used] = '\0';
    return target;
}

/*!
  \fn char * adjust_string(char *s)
  \brief Suppress trailing blanks of a string
  \param [in,out] s String to process (modified in place)
  \return Pointer to s
*/
char* adjust_string(char* s)
{
    size_t l;
    l = strlen(s);
    while (l && s[--l] == ' ')
        s[l] = '\0';
    return s;
}

/*! \fn size_t tokenize_string(char *tk[], size_t ntk, char *target, size_t len, char *blanks)
        \brief Split the report string into tokens
        \param [out] tk Array of strings. Memory have to be allocated previously by caller
        \param [in] ntk Max amount of elements in tk array
        \param [in,out] target String which is the report to split (modified in place)
        \param [in] len Length of target string
        \param [in] blanks String with characters considered as blanks. If NULL the default " =\n\r\v\t" is used
        \return The number of tokens target has been splitted into. Returns 0 in case of a void or too large target

        NOTE: target is changed after calling this routine. The pointers in tk[] are linking to chars in string target
*/
size_t tokenize_string(char* tk[], size_t ntk, char* target, size_t len, char* blanks)
{
    size_t i = 1, n;
    char d[] = " =\n\r\v\t", *b, *aux;

    // set the blanks array
    if (blanks == NULL)
        b = &d[0];
    else
        b = blanks;

    // check target string limits
    n = strlen(target);
    if (n == 0 || n > len)
        return 0;

    // the split loop
    tk[0] = strtok_r(target, b, &aux);
    while (i < ntk && ((tk[i] = strtok_r(NULL, b, &aux)) != NULL) && strlen(tk[i]) > 2 && strlen(tk[i]) < 10)
        i++;
    if (i < ntk)
        return i;
    else
        return ntk - 1;
}

/*!
  \fn int YYYYMMDDHHmm_to_met_datetime(struct met_datetime *t, const char *source)
  \brief Parse the string YYYYMMDDHHmm[ss] and set a struct \ref met_datetime
  \param [out] t Pointer to struct \ref met_datetime where to set the results
  \param [in] source String with date in YYYYMMDDHHmm[ss] format (12 or 14 chars)
  \return 0 on success, 1 if source length is invalid
*/
int YYYYMMDDHHmm_to_met_datetime(struct met_datetime* t, const char* source)
{
    if (strlen(source) != 12 && strlen(source) != 14)
        return 1;
    memset(&t->tim, 0, sizeof(struct tm));
    if (strlen(source) == 12) {
        strptime(source, "%Y%m%d%H%M", &t->tim);
    } else {
        strptime(source, "%Y%m%d%H%M%S", &t->tim);
    }
    strcpy(t->datime, source);
    t->t = timegm(&t->tim);
    return 0;
}

/*!
  \fn int bufr2tac_value_to_int(double v)
  \brief Converts the value of a descriptor to int
  \param [in] v The value, as given by libbufrdeco
  \return (int) v, or MISSING_INTEGER if v is missing (MISSING_REAL), not a number or out of the range of int

  A cast (int) of a double out of the range of int is undefined behaviour in C (C11 6.3.1.4), and a missing
  value is 1.7e38. Each parser sets s->ival with this function for every value, also the missing ones,
  whose handlers look at DESCRIPTOR_VALUE_MISSING before using it.
*/
int bufr2tac_value_to_int(double v)
{
    // written so that a NaN fails the test too
    if (v != MISSING_REAL && v > (double)INT_MIN - 1.0 && v < (double)INT_MAX + 1.0) {
        return (int)v;
    }
    return MISSING_INTEGER;
}

/*!
  \fn char *met_datetime_to_YYGG (char *target, size_t lmax, const struct met_datetime *t)
  \brief Get YYGG (day and hour) from a struct \ref met_datetime
  \param [out] target String with result (rounded to nearest hour)
  \param [in] lmax Maximum length of target buffer
  \param [in] t Pointer to source struct \ref met_datetime
  \return Pointer to target
*/
char* met_datetime_to_YYGG(char* target, size_t lmax, const struct met_datetime* t)
{
    time_t tx;
    struct tm tim;

    tx = ((t->t + 1800) / 3600) * 3600; // rounding to next whole hour
    memset(&tim, 0, sizeof(struct tm));
    gmtime_r(&tx, &tim);

    strftime(target, lmax, "%d%H", &tim);

    return target;
}

/*!
  \fn int round_met_datetime_to_hour(struct met_datetime* target, const struct met_datetime* source)
  \brief Round a datetime to the nearest whole hour
  \param [out] target Pointer to struct \ref met_datetime where to set the rounded result
  \param [in] source Pointer to source struct \ref met_datetime
  \return 0 on success
*/
int round_met_datetime_to_hour(struct met_datetime* target, const struct met_datetime* source)
{
    target->t = ((source->t + 1800) / 3600) * 3600; // rounding to next whole hour
    memset(&target->tim, 0, sizeof(struct tm));
    gmtime_r(&target->t, &target->tim);
    strftime(target->datime, 16, "%Y%m%d%H%M", &target->tim);
    return 0;
}

/*!
  \fn char *guess_WMO_region(char *A1, char *Reg, const char *II, const char *iii)
  \brief get WMO region A1 and Reg items from II and iii (WMO index)
  \param [out] A1 String with resulting A1 (single digit region number)
  \param [out] Reg String with resulting Reg (Roman numeral region)
  \param [in] II WMO block number (2 digits)
  \param [in] iii WMO station number (3 digits)
  \return Pointer to A1, or NULL on error
*/
char* guess_WMO_region(char* A1, char* Reg, const char* II, const char* iii)
{
    char aux[8];

    // filter bad inputs
    if (II == NULL || iii == NULL)
        return NULL;

    if (II[0] == 0 || iii[0] == 0)
        return NULL;

    // aux string
    snprintf(aux, sizeof(aux), "%s%s", II, iii);

    if ((II[0] == '0' && (strstr(aux, "042") != aux) && (strstr(aux, "043") != aux) && (strstr(aux, "044") != aux) && (strstr(aux, "0858") != aux) && (strstr(aux, "0859") != aux)) || II[0] == '1' || (strstr(aux, "201") == aux) || strcmp(II, "22") == 0 || strcmp(II, "26") == 0 || strcmp(II, "27") == 0 || strcmp(II, "33") == 0 || strcmp(II, "34") == 0 || (strstr(aux, "201") == aux)) {
        // Reg 6. Europe
        A1[0] = '6';
        strcpy(Reg, "VI");
    } else if (II[0] == '6' || (strstr(aux, "0858") == aux) || (strstr(aux, "0859") == aux)) {
        // Reg 1. Africa
        A1[0] = '1';
        strcpy(Reg, "I");
    } else if (II[0] == '5' || (strcmp(II, "49") == 0) || (strcmp(II, "21") == 0) || (strcmp(II, "23") == 0) || (strcmp(II, "24") == 0) || (strcmp(II, "25") == 0) || (strcmp(II, "28") == 0) || (strcmp(II, "29") == 0) || (strcmp(II, "30") == 0) || (strcmp(II, "31") == 0) || (strcmp(II, "32") == 0) || (strcmp(II, "38") == 0) || (strcmp(II, "35") == 0) || (strcmp(II, "36") == 0) || (strcmp(II, "39") == 0) || (strcmp(aux, "20200") >= 0 && strcmp(aux, "20999") <= 0) || (strcmp(aux, "40000") >= 0 && strcmp(aux, "48599") <= 0) || (strcmp(aux, "48800") >= 0 && strcmp(aux, "49999") <= 0)) {
        // Reg 2. Asia
        A1[0] = '2';
        strcpy(Reg, "II");
    } else if (strcmp(aux, "80000") >= 0 && strcmp(aux, "88999") <= 0) {
        // Reg 3. South america
        A1[0] = '3';
        strcpy(Reg, "III");
    } else if (II[0] == '7' || strstr(aux, "042") == aux || strstr(aux, "043") == aux || strstr(aux, "044") == aux) {
        // Reg 4. North and central america
        A1[0] = '4';
        strcpy(Reg, "IV");
    } else if ((strcmp(aux, "48600") >= 0 && strcmp(aux, "48799") <= 0) || (strcmp(aux, "90000") >= 0 && strcmp(aux, "98999") <= 0)) {
        // Reg 5. Pacific South
        A1[0] = '5';
        strcpy(Reg, "V");
    } else if (strcmp(II, "89") == 0) {
        // Reg 0. Antarctica
        A1[0] = '0';
        strcpy(Reg, "0");
    }
    return A1;
}

/*!
   \fn int check_date_from_future(const struct metreport *m)
   \brief Check a structure \ref metreport is not from future
   \param [in] m Pointer to struct metreport to check about date and time
   \return 1 if date/time is from future (likely wrong), 0 otherwise
*/
int check_date_from_future(const struct metreport* m)
{
    time_t now;

    now = time(NULL);
    if (m->t.t > (now + 1800)) // Still 1/2 hour courtesy
        return 1;
    else
        return 0;
}

/*!
  \fn int guess_gts_header(struct gts_header *h, const char *f)
  \brief Guess the WMO GTS header from filename
  \param [out] h Pointer to struct \ref gts_header where to set the results
  \param [in] f Pathname of bufr file
  \return 1 if guessed successfully, 0 otherwise

  <pre>
  This routine assume the filename format of a bufr file is

    YYYYMMDDHHmmss_BULLNN_ICAO_YYGGgg_ORD.bufr

  where

   YYYYMMDDHHmmss

  is the timestamp (UTC) of the file in GTS (as example, in NOAA gateway)

  BULLNN is the bulletin identifier in GTS. It is a six chars lenght in the form T1 T2 A1 A2 N1 N2

    For observations, T1 is 'I'
    Possible values of T2 for T1 = 'I' are
       O	 Oceanographic/limnographic (water properties)
       P	 Pictorial
       S	 Surface/sea level
       T	 Text (plain language information)
       U	 Upper air
       X	 Other data types
       Z	 Mixed data types


    For T1T2 = 'IS' Then A1:

       IS A 01–29 Routinely scheduled observations for n/a 000/006
                  distribution from automatic (fixed or mobile)
                  land stations (e.g. 0000, 0100, … or 0220, 0240,
                  0300, …, or 0715, 0745, ... UTC)
       IS A 30–59 N-minute observations from automatic (fixed n/a 000/007
                  or mobile) land stations
       IS B   Radar reports (parts A and B) RADOB 006/003
       IS C 01–45 Climatic observations from land stations CLIMAT 000/020
       IS C 46–59 Climatic observations from marine stations CLIMAT SHIP 001/0202009 edition
                  ATTACHmENT II-5 I
       IS D   Radiological observation RADREP 010/001
       IS E   Ozone measurement at surface n/a 008/000
       IS F   Source of atmospherics SFAZI, SFLOC, SFAZU 000/030
       IS I 01–45 Intermediate synoptic observations from fixed SYNOP (SIxx) 000/001
              land stations 000/051
       IS I 46–59 Intermediate synoptic observations from mobile SYNOP mOBIL 000/004
              land stations
       IS M 01–45 Main synoptic observations from fixed land SYNOP (SMxx) 000/002
              stations 000/052
       IS M 46–59 Main synoptic observations from mobile land SYNOP mOBIL 000/005
               stations
       IS N 01–45 Synoptic observations from fixed land stations SYNOP (SNxx) 000/000
              at non-standard time (i.e. 0100, 0200, 0400,   000/050
              0500, ... UTC)
       IS N 46–59 Synoptic observations from mobile land stations SYNOP mOBIL 000/003
              at non-standard time (i.e. 0100, 0200, 0400,
              0500, ... UTC)
       IS R   Hydrologic reports HYDRA 000/040
       IS S 01–19 Synoptic observations from marine stations SHIP 001/000
       IS S 20–39 One-hour observations from automatic marine n/a 001/006
             stations
       IS S 40–59 N-minute observations from automatic marine n/a 001/007
             stations
       IS T 01–19 Tide gauge observations n/a 001/030
       IS T 20–39 Observed water level time series n/a 001/031
       IS V   Special aeronautical observations (SPECI) SPECI 000/011
       IS W   Aviation routine weather observations (mETAR) mETAR 000/010
       IS X   Other surface data IAC, IAC FLEET

    For T1T2 = 'IU'  then A1:
       IU A   Single level aircraft reports (automatic) AmDAR 004/000
       IU A   Single level aircraft reports (manual) AIREP/PIREP 004/001
       IU B   Single level balloon reports n/a
       IU C   (used for single level satellite-derived SAREP/SATOB 005/000
               reports – see Note 3)
       IU D   Dropsonde/Dropwindsondes TEmP DROP 002/007
       IU E   Ozone vertical sounding n/a 008/001
       IU I   Dispersal and transport analysis n/a 009/000
       IU J 01–19 Upper wind from fixed land stations (entire PILOT (parts A, 002/001
              sounding) B, C, D)
       IU J 20–39 Upper wind from mobile land stations (entire PILOT mOBIL 002/003
              sounding) (parts A, B, C, D)
       IU J 40–59 Upper wind from marine stations (entire PILOT SHIP 002/002
             sounding) (parts A, B, C, D)
       IU K 01–19 Radio soundings from fixed land stations TEmP (parts A, B) 002/004
             (up to 100 hPa)
       IU K 20–39 Radio soundings from mobile land stations TEmP mOBIL 002/006
            (up to 100 hPa) (parts A, B)
       IU K 40–59 Radio soundings from marine stations TEmP SHIP (parts A, B) 002/005
             (up to 100 hPa)
       IU M   Model derived sondes
       IU N   Rocketsondes
       IU O   Profiles of aircraft observations in ascending/ AmDAR 002/020
              descending
       IU P   Profilers PILOT 002/010
       IU Q   RASS temperature profilers TEmP 002/011
       IU R   (used for radiance data – see Note 3)
       IU S   01–19 Radiosondes/pibal reports from fixed land TEmP (parts A, B, C, D) 002/004
               stations (entire sounding)
       IU S 20–39 Radio soundings from mobile land stations TEmP mOBIL (parts A, 002/006
               (entire sounding) B, C, D)
       IU S 40–59 Radio soundings from marine stations TEmP SHIP (parts A, 002/005
               (entire sounding) B, C, D)
       IU T   (used for satellite-derived sondes – see Note 3) SATEm, SARAD, SATOB
       IU U 01–45 Monthly statistics of data from upper-air stations CLImAT TEmP 002/025
       IU U 46–59 Monthly statistics of data from marine stations CLImAT TEmP, SHIP 002/026
       IU W 01–19 Upper wind from fixed land stations (up to PILOT (parts A, B) 002/001
               100 hPa)
       IU W 20–39 Upper wind from mobile land stations (up to PILOT mOBIL 002/003
               100 hPa) (parts A, B)
       IU W 40–59 Upper wind from marine stations (up to PILOT SHIP 002/002
               100 hPa) (parts A, B)
       IU X   Other upper-air reports

    for T1T2 = 'IO' then  A1:
       IO B   Buoy observations BUOY 001/025
       IO I   Sea ice
       IO P   Sub-surface profiling floats TESAC 031/004
       IO R   Sea surface observations TRACKOB 031/001
       IO S   Sea surface and below soundings BATHY, TESAC 031/005
       IO T   Sea surface temperature
       IO W   Sea surface waves WAVEOB 031/002
       IO X   Other sea environmental

    About A2
       A	 0 - 90W northern hemisphere
       B	 90W - 180 northern hemisphere
       C	 180 - 90E northern hemisphere
       D	 90E - 0 northern hemisphere
       E	 0 - 90W tropical belt
       F	 90W - 180 tropical belt
       G	 180 - 90E tropical belt
       H	 90E - 0 tropical belt
       I	 0 - 90W southern hemisphere
       J	 90W - 180 southern hemisphere
       K	 180 - 90E southern hemisphere
       L	 90E - 0 southern hemisphere
       M	 Lower left 10S 100E/upper right 70N 110W
       N	 Northern hemisphere
       P	 Area between 64.69N - 136.76W, 55.61N - 13.43W
       64.69N - 156.76W, 55.61N - 33.43W
       S	 Southern hemisphere
       T	 45W - 180 northern hemisphere
       U	 Area between 21.0N - 128.1W, 36.0N - 130.9W
                 21.1N - 113.0W, 36.2N - 110.5W
       V	 Area between 30.3N - 83.7W, 51.0N - 68.9W
                 19.8N - 64.5W, 33.3N - 47.1W
       X	 Global Area (area not definable)


   ICAO is the ICAO index for release center.

   YYGGgg is the nominal release time (day, hour, minute) UTC

   ORD is the order sequence as RRA, RRB, CCA .... is optional
  </pre>
*/
int guess_gts_header(struct gts_header* h, const char* f)
{
    size_t nt;
    char aux[256], *tk[16], *c;

    // parse file name
    // cp strings for safe operations
    strncpy(h->filename, f, sizeof(h->filename) - 1);
    h->filename[sizeof(h->filename) - 1] = '\0';
    strncpy(aux, h->filename, sizeof(aux) - 1);
    aux[sizeof(aux) - 1] = '\0';

    // check latest '/' in filename
    if ((c = strrchr(aux, '/')) == NULL)
        c = &aux[0];
    else
        c++;

    nt = tokenize_string(tk, 16, c, strlen(c), (char*)"_. ");
    // parse filenames with format as example 'AAAAMMDDHHmmss_ISIE06_SBBR_012100_RRB.bufr'

    // need at least 5 tokens
    if (nt < 5)
        return 0;

    // extension (last token) must be 'bufr' or 'bufr4'
    if (strcmp(tk[nt - 1], "bufr") && strcmp(tk[nt - 1], "bufr4"))
        return 0;

    // item 0 the timestamp of file in NOAA GTS gateway
    if (strlen(tk[0]) != 14 || strspn(tk[0], "0123456789") != 14)
        return 0;
    strcpy(h->timestamp, tk[0]);

    // item 1
    if (strlen(tk[1]) != 6 || strspn(&tk[1][4], "0123456789") != 2)
        return 0;
    strcpy(h->bname, tk[1]);

    // item 2
    if (strlen(tk[2]) != 4)
        return 0;
    strcpy(h->center, tk[2]);

    if (strlen(tk[3]) != 6 || strspn(tk[3], "0123456789") != 6)
        return 0;
    strcpy(h->dtrel, tk[3]);

    if (nt == 5) {
        strcpy(h->order, "BBB");
    } else {
        if (strlen(tk[4]) == 3)
            strcpy(h->order, tk[4]);
        else
            return 0;
    }

    return 1;
}

/*!
  \fn void met_geo_set_position(struct met_geo *g, const struct bufr2tac_subset_state *s)
  \brief Sets the latitude and longitude of a report from the subset state
  \param [out] g Pointer to the \ref met_geo of the report
  \param [in] s Pointer to the subset state, with the position read from 0 05 001/002 and 0 06 001/002

  A land SYNOP (AAXX) can be coded without the position of the station: the TAC does not carry it,
  the index IIiii identifies the station. Then latitude and longitude are set to \ref MET_GEO_MISSING
  and the bit \ref MET_GEO_HAVE_POSITION of g->mask is cleared, so that JSON, XML and CSV print them
  as unknown and a program reading the text output (-G) sees -999 and not a false position 0, 0.
  Both values must be known and valid, otherwise none is given.
*/
void met_geo_set_position(struct met_geo* g, const struct bufr2tac_subset_state* s)
{
    if ((s->mask & SUBSET_MASK_HAVE_LATITUDE) && (s->mask & SUBSET_MASK_HAVE_LONGITUDE) &&
        fabs(s->lat) <= 90.0 && fabs(s->lon) <= 180.0) {
        g->lat = s->lat;
        g->lon = s->lon;
        g->mask |= MET_GEO_HAVE_POSITION;
    } else {
        g->lat = MET_GEO_MISSING;
        g->lon = MET_GEO_MISSING;
        g->mask &= ~MET_GEO_HAVE_POSITION;
    }
}
