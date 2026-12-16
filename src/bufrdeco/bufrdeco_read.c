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
 \file bufrdeco_read.c
 \brief This file has the code to read bufr files
*/
#include "bufrdeco_internal.h"

/*!
  \fn int bufrdeco_read_bufr ( struct bufrdeco *b,  char *filename )
  \brief Read bufr file and does preliminary and first decode pass
  \param [in,out] b Pointer to struct \ref bufrdeco
  \param [in] filename Complete path of BUFR file
  \return 0 if all is OK, 1 otherwise

  This function does the folowing tasks:
  - Read the file and checks the marks at the begining and end to see wheter is a BUFR file
  - Init the structs and allocate the needed memory if not done previously
  - Splits and parse the BUFR sections (without expanding descriptors nor parsing data)
  - Reads the needed Table files and store them in memory.

 */
int bufrdeco_read_bufr(struct bufrdeco* b, char* filename)
{
    int aux, res;
    uint8_t* bufrx = NULL; /*!< pointer to a memory buffer where we write raw bufr file */
    buf_t n = 0;
    FILE* fp;
    struct stat st;

    bufrdeco_assert(b != NULL);

    /* Stat input file */
    if (stat(filename, &st) < 0) {
        snprintf(b->error, sizeof(b->error), "%s(): cannot stat file '%s'\n", __func__, filename);
        return 1;
    }

    // kept for the outputs (e.g. "BUFR File" of the json data), also when no GTS header is guessed
    strncpy_safe(b->header.filename, filename, sizeof(b->header.filename));

    /* Alloc nedeed memory for bufr */
    if (S_ISREG(st.st_mode) || S_ISLNK(st.st_mode)) {
        if ((bufrx = (uint8_t*)calloc(1, st.st_size + 4)) == NULL) {
            snprintf(b->error, sizeof(b->error), "%s(): cannot alloc memory for file '%s'\n", __func__, filename);
            return 1;
        }
    } else {
        snprintf(b->error, sizeof(b->error), "%s(): '%s' is not a regular file nor symbolic link\n", __func__, filename);
        return 1;
    }

    /* Inits bufr struct */
    if ((st.st_size + 4) >= BUFR_LEN) {
        snprintf(b->error, sizeof(b->error), "%s(): File '%s' too large. Consider increase BUFR_LEN\n", __func__, filename);
        free((void*)bufrx);
        return 1;
    }

    // Open and read the file
    if ((fp = fopen(filename, "rb")) == NULL) {
        snprintf(b->error, sizeof(b->error), "%s(): cannot open file '%s'\n", __func__, filename);
        free((void*)bufrx);
        return 1;
    }

    while ((aux = fgetc(fp)) != EOF && (int)n < st.st_size)
        bufrx[n++] = (uint8_t)aux;

    // n = fread(&bufrx[0], 1, st.st_size, fp);
    // bufrdeco_assert(n == (size_t)st.st_size);

    // close the file

    fclose(fp);

    res = bufrdeco_read_buffer(b, bufrx, n);
    free(bufrx);
    return res;
}

/*!
  \fn int bufrdeco_extract_bufr ( struct bufrdeco *b,  char *filename )
  \brief Read file and try to find a bufr report inserted in. Once found do the same that bufrdeco_read_file()
  \param [in,out] b Pointer to struct \ref bufrdeco
  \param [in] filename Complete path of BUFR file
  \param [in] bufr_xout If != NULL and strlen(bufrout) != 0 then it writes the extracted bufrfile to a file named as argument
  \return 0 if all is OK, 1 otherwise

  This function does the folowing tasks:
  - Try to find first buffer of bytes begining with 'BUFR' chars and ending with '7777'. This will be considered as a bufr file.
  - Read the file and checks the marks at the begining and end to see wheter is a BUFR file
  - Init the structs and allocate the needed memory if not done previously
  - Splits and parse the BUFR sections (without expanding descriptors nor parsing data)
  - Reads the needed Table files and store them in memory.

 */
int bufrdeco_extract_bufr(struct bufrdeco* b, char* filename, const char* bufr_xout)
{
    int aux, res;
    uint8_t *bufrx = NULL, *pbeg = NULL; /*!< pointer to a memory buffer where we write raw bufr file */
    buf_t n = 0, size = 0;
    FILE* fp;
    struct stat st;

    bufrdeco_assert(b != NULL);

    /* Stat input file */
    if (stat(filename, &st) < 0) {
        snprintf(b->error, sizeof(b->error), "%s(): cannot stat file '%s'\n", __func__, filename);
        return 1;
    }

    // kept for the outputs (e.g. "BUFR File" of the json data), also when no GTS header is guessed
    strncpy_safe(b->header.filename, filename, sizeof(b->header.filename));

    /* Alloc nedeed memory for bufr */
    if (S_ISREG(st.st_mode) || S_ISLNK(st.st_mode)) {
        if ((bufrx = (uint8_t*)calloc(1, st.st_size + 4)) == NULL) {
            snprintf(b->error, sizeof(b->error), "%s(): cannot alloc memory for file '%s'\n", __func__, filename);
            return 1;
        }
    } else {
        snprintf(b->error, sizeof(b->error), "%s(): '%s' is not a regular file nor symbolic link\n", __func__, filename);
        return 1;
    }

    /* Inits bufr struct */
    if ((st.st_size + 4) >= BUFR_LEN) {
        snprintf(b->error, sizeof(b->error), "%s(): File '%s' too large. Consider increase BUFR_LEN\n", __func__, filename);
        free((void*)bufrx);
        return 1;
    }

    // Open and read the file
    if ((fp = fopen(filename, "rb")) == NULL) {
        snprintf(b->error, sizeof(b->error), "%s(): cannot open file '%s'\n", __func__, filename);
        free((void*)bufrx);
        return 1;
    }

    buf_t beg = st.st_size;

    while ((aux = fgetc(fp)) != EOF && (int)n < st.st_size) {
        bufrx[n++] = (uint8_t)aux;

        // check if first 'BUFR' item has been found
        if (n >= 4 && bufrx[n - 4] == 'B' && bufrx[n - 3] == 'U' && bufrx[n - 2] == 'F' && bufrx[n - 1] == 'R') {
            beg = n - 4;
            pbeg = &bufrx[n - 4];
        }

        // check if first '7777' has been found after first 'BUFR'
        if (n > 4 && beg < ((size_t)st.st_size - 4) && bufrx[n - 4] == '7' && bufrx[n - 3] == '7' && bufrx[n - 2] == '7' && bufrx[n - 1] == '7') {
            size = n - beg;
        }
    }

    // close the file
    fclose(fp);

    if (size < 8) {
        snprintf(b->error, sizeof(b->error), "%s(): not found a '7777' item after 'BUFR'\n", __func__);
        if (bufrx != NULL)
            free((void*)bufrx);
        return 1;
    }

    // Shall we print the extracted BUFR to a file ?
    if (bufr_xout != NULL && bufr_xout[0] != '\0') {
        // open the file
        FILE* fpo;
        if ((fpo = fopen(bufr_xout, "wb")) == NULL) {
            snprintf(b->error, sizeof(b->error), "%s(): cannot open file '%s'\n", __func__, filename);
            free((void*)bufrx);
            return 1;
        }

        fwrite(pbeg, 1, size, fpo);
        fclose(fpo);
    }

    // read the extracted bufr buffer
    res = bufrdeco_read_buffer(b, pbeg, size);
    if (bufrx != NULL)
        free((void*)bufrx);
    return res;
}

/*!
  \fn static int check_section(struct bufrdeco* b, int sec, buf_t offset, buf_t min, const uint8_t* bufrx, buf_t size)
  \brief Check that a section of the BUFR is inside the message
  \param [in,out] b Pointer to the basic struct \ref bufrdeco
  \param [in] sec Number of the section, for the error message
  \param [in] offset Position of the section in the message
  \param [in] min Bytes that the section has at least
  \param [in] bufrx The message
  \param [in] size Bytes of the message, with the last '7777'
  \return 0 if it is inside, 1 otherwise
*/
static int check_section(struct bufrdeco* b, int sec, buf_t offset, buf_t min, const uint8_t* bufrx, buf_t size)
{
    buf_t length = 0;

    if (offset + min + 4 <= size)
        length = three_bytes_to_uint32(&bufrx[offset]);
    if (length < min || offset + length + 4 > size) {
        snprintf(b->error, sizeof(b->error), "%s(): Section %d does not fit in the message\n", __func__, sec);
        return 1;
    }
    return 0;
}

/*!
  \fn int bufrdeco_read_buffer ( struct bufrdeco *b, uint8_t *bufrx, size_t size  )
  \brief Read a memory buffer and does preliminary and first decode pass
  \param [in,out] b Pointer to struct \ref bufrdeco
  \param [in] bufrx Buffer already allocated by caller
  \param [in] size Size of BUFR in buffer
  \return 0 if all is OK, 1 otherwise

  This function does the folowing tasks:
  - Splits and parse the BUFR sections (without expanding descriptors nor parsing data)
  - Reads the needed Table files and store them in memory.

 */
int bufrdeco_read_buffer(struct bufrdeco* b, uint8_t* bufrx, buf_t size)
{
    uint8_t* c;
    buf_t ix, ud;

    bufrdeco_assert(b != NULL);

    // Some fast checks
    if ((size + 4) >= BUFR_LEN) {
        snprintf(b->error, sizeof(b->error), "%s(): Buffer provided too large. Consider increase BUFR_LEN\n", __func__);
        return 1;
    }

    if (size < 8) {
        snprintf(b->error, sizeof(b->error), "%s(): Too few bytes for a bufr\n", __func__);
        return 1;
    }

    // check if begins with BUFR
    if (bufrx[0] != 'B' || bufrx[1] != 'U' || bufrx[2] != 'F' || bufrx[3] != 'R') {
        snprintf(b->error, sizeof(b->error), "%s(): bufr file does not begin with 'BUFR' chars\n", __func__);
        return 1;
    }

    // check if end with '7777'
    if (bufrx[size - 4] != '7' || bufrx[size - 3] != '7' || bufrx[size - 2] != '7' || bufrx[size - 1] != '7') {
        snprintf(b->error, sizeof(b->error), "%s(): bufe file does not end with '7777' chars\n", __func__);
        return 1;
    }

    /******************* section 0  *****************************/

    // we have already checked about begin and end

    // length of whole message
    b->sec0.bufr_length = three_bytes_to_uint32(&bufrx[4]);
    // check if length is correct
    if (b->sec0.bufr_length != (uint32_t)size) {
        snprintf(b->error, sizeof(b->error), "%s(): bufr file have %u bytes and it says %u\n", __func__,
            (uint32_t)size, b->sec0.bufr_length);
        return 1;
    }

    // set bufr edition number
    b->sec0.edition = bufrx[7];

    if (b->sec0.edition < 3) {
        snprintf(b->error, sizeof(b->error), "%s(): Bufr edition must be 3 or superior and this file is coded with version %u\n", __func__, b->sec0.edition);
        return 1;
    }

    // raw
    memcpy(&b->sec0.raw[0], &bufrx[0], 8);

    if (b->mask & BUFRDECO_OUTPUT_JSON_SEC0)
        bufrdeco_print_json_sec0(b->out, b);

    /******************* section 1 *****************************/
    c = &bufrx[8]; // pointer to begin of sec1
    if (check_section(b, 1, c - bufrx, b->sec0.edition == 4 ? 22 : 17, bufrx, size))
        return 1;
    switch (b->sec0.edition) {
    case 3:
        b->sec1.length = three_bytes_to_uint32(c);
        b->sec1.master = c[3];
        b->sec1.subcentre = c[4];
        b->sec1.centre = c[5];
        b->sec1.update = c[6];
        b->sec1.options = c[7];
        b->sec1.category = c[8];
        b->sec1.subcategory = c[9];
        b->sec1.subcategory_local = 0; // not in version 3
        b->sec1.master_version = c[10];
        b->sec1.master_local = c[11];
        if (c[12] > 80)
            b->sec1.year = 1900 + c[12];
        else
            b->sec1.year = 2000 + c[12];
        b->sec1.month = c[13];
        b->sec1.day = c[14];
        b->sec1.hour = c[15];
        b->sec1.minute = c[16];
        b->sec1.second = 0; // not in version 3
        break;
    case 4:
        b->sec1.length = three_bytes_to_uint32(c);
        b->sec1.master = c[3];
        b->sec1.centre = two_bytes_to_uint32(&c[4]);
        b->sec1.subcentre = two_bytes_to_uint32(&c[6]);
        b->sec1.update = c[8];
        b->sec1.options = c[9];
        b->sec1.category = c[10];
        b->sec1.subcategory = c[11];
        b->sec1.subcategory_local = c[12];
        b->sec1.master_version = c[13];
        b->sec1.master_local = c[14];
        b->sec1.year = two_bytes_to_uint32(&c[15]);
        b->sec1.month = c[17];
        b->sec1.day = c[18];
        b->sec1.hour = c[19];
        b->sec1.minute = c[20];
        b->sec1.second = c[21];
        break;
    default:
        snprintf(b->error, sizeof(b->error), "%s(): This file is coded with version %u and is not supported\n", __func__, b->sec0.edition);
        return 1;
    }

    if (!(b->mask & BUFRDECO_LOCAL_TABLES) && b->sec1.master_local != 0) {
        snprintf(b->error, sizeof(b->error), "%s(): This file is coded with master local %u but the option to use local tables is not set\n", __func__, b->sec1.master_local);
        return 1;
    }

    if (b->sec1.length > BUFR_LEN_SEC1) {
        snprintf(b->error, sizeof(b->error), "%s(): Sec1 length %u is over limit %u\n", __func__, b->sec1.length, BUFR_LEN_SEC1);
        return 1;
    }
    memcpy(b->sec1.raw, c, b->sec1.length); // raw data
    c += b->sec1.length;

    if (b->mask & BUFRDECO_OUTPUT_JSON_SEC1)
        bufrdeco_print_json_sec1(b->out, b);

    /******************* section 2 (Optional) ******************/
    if (b->sec1.options & 0x80) {
        if (check_section(b, 2, c - bufrx, 4, bufrx, size))
            return 1;
        b->sec2.length = three_bytes_to_uint32(c);
        if (b->sec2.length > BUFR_LEN_SEC2) {
            snprintf(b->error, sizeof(b->error), "%s(): Sec2 length %u is over limit %u \n", __func__, b->sec2.length, BUFR_LEN_SEC2);
            return 1;
        }
        memcpy(b->sec2.raw, c, b->sec2.length);
        c += b->sec2.length;
    }

    if (b->mask & BUFRDECO_OUTPUT_JSON_SEC2)
        bufrdeco_print_json_sec2(b->out, b);

    /******************* section 3 *****************************/
    if (check_section(b, 3, c - bufrx, 7, bufrx, size))
        return 1;
    b->sec3.length = three_bytes_to_uint32(c);
    if (b->sec3.length > BUFR_LEN_SEC3) {
        snprintf(b->error, sizeof(b->error), "%s(): Sec3 length %u is over limit %u\n", __func__, b->sec3.length, BUFR_LEN_SEC3);
        return 1;
    }

    b->sec3.subsets = two_bytes_to_uint32(&c[4]);
    if (c[6] & 0x80)
        b->sec3.observed = 1;
    else
        b->sec3.observed = 0;
    if (c[6] & 0x40)
        b->sec3.compressed = 1;
    else
        b->sec3.compressed = 0;

    // loop of unexpanded descriptors
    for (ix = 7, ud = 0; (ix + 1) < b->sec3.length && ud < BUFR_LEN_UNEXPANDED_DESCRIPTOR; ix += 2) {
        two_bytes_to_descriptor(&b->sec3.unexpanded[ud], &c[ix]);
        if (b->sec3.unexpanded[ud].f || b->sec3.unexpanded[ud].x || b->sec3.unexpanded[ud].y)
            ud++;
    }
    b->sec3.ndesc = ud;

    memcpy(b->sec3.raw, c, b->sec3.length);
    c += b->sec3.length;

    if (b->mask & BUFRDECO_OUTPUT_JSON_SEC3)
        bufrdeco_print_json_sec3(b->out, b);

    /******************* section 4 *****************************/
    if (check_section(b, 4, c - bufrx, 4, bufrx, size))
        return 1;
    b->sec4.length = three_bytes_to_uint32(c);

    // we copy 4 byte more without danger because of latest '7777' and to use fastest exctracting bits algorithm
    if ((b->sec4.length + 4) > BUFR_LEN) {
        snprintf(b->error, sizeof(b->error), "%s(): Sec4 length %u is over limit %u \n", __func__, b->sec3.length, BUFR_LEN);
        return 1;
    }
    memcpy(b->sec4.raw, c, b->sec4.length + 4);

    b->sec4.bit_offset = 32; // the first bit in byte 4

#ifdef DEBUG_TIME
    bufrdeco_clock_start = clock();
#endif

    if (bufr_read_tables(b)) {
        return 1;
    }
#ifdef DEBUG_TIME
    bufrdeco_clock_end = clock();
    print_timing(bufrdeco_clock_start, bufrdeco_clock_end, bufr_read_tables_wmo());
#endif

    return 0;
}

/*! \fn int bufrdeco_fast_read_sec_0_1_3(struct bufr_sec0* s0, struct bufr_sec1* s1, struct bufr_sec3* s3, char* filename, char* error, size_t error_size)
  \brief Read sec0, sec1, and sec3 of a bufr file without parsing anything further
  \param [out] s0 Pointer to struct \ref bufr_sec0 where the data will be stored
  \param [out] s1 Pointer to struct \ref bufr_sec1 where the data will be stored
  \param [out] s3 Pointer to struct \ref bufr_sec3 where the data will be stored
  \param [in] filename Complete path of BUFR file
  \param [out] error Pointer to a char array where the error message will be written in case of error. It must be allocated by caller.
  \param [in] error_size Size of error buffer
  \return 0 if all is OK, 1 otherwise

   This function is useful when we want to know the edition number and some metadata of the file before doing any parsing. 
   It only reads secs 0, 1, and 3 of from file without parsing anything further.   
*/
int bufrdeco_fast_read_sec_0_1_3(struct bufr_sec0* s0, struct bufr_sec1* s1, struct bufr_sec3* s3, char* filename, char* error, size_t error_size)
{
    if (s0 == NULL || s1 == NULL || s3 == NULL || filename == NULL) {
        if (error != NULL && error_size > 0)
            snprintf(error, error_size, "%s(): invalid arguments\n", __func__);
        return 1;
    }

    // Open the file
    FILE* fp;

    if ((fp = fopen(filename, "rb")) == NULL) {
        snprintf(error, error_size, "%s(): Cannot open file %s\n", __func__, filename);
        return 1;
    }

    uint8_t sec0_1[30];
    if (fread(sec0_1, 1, sizeof(sec0_1), fp) != sizeof(sec0_1)) {
        snprintf(error, error_size, "%s(): Cannot read sec0/sec1 from file %s\n", __func__, filename);
        fclose(fp);
        return 1;
    }

    fclose(fp);
    return bufrdeco_get_sec_0_1_3_from_buffer(s0, s1, s3, (const uint8_t*)sec0_1, sizeof(sec0_1), error, error_size);
}

/*! \fn int bufrdeco_get_sec_0_1_3_from_buffer(struct bufr_sec0* s0, struct bufr_sec1* s1, struct bufr_sec3* s3, const uint8_t* buff, size_t size, char* error, size_t error_size)
  \brief Read sec0, sec1, and sec3 of a bufr file without parsing anything further
  \param [out] s0 Pointer to struct \ref bufr_sec0 where the data will be stored
  \param [out] s1 Pointer to struct \ref bufr_sec1 where the data will be stored
  \param [out] s3 Pointer to struct \ref bufr_sec3 where the data will be stored
  \param [in] buff Pointer to the buffer containing the BUFR data
  \param [in] size Size of the buffer
  \param [out] error Pointer to a char array where the error message will be written in case of error. It must be allocated by caller.
  \param [in] error_size Size of error buffer
  \return 0 if all is OK, 1 otherwise

    This function is useful when we want to know the edition number and some metadata of the file before doing any parsing. 
    It only reads the first 30 bytes of the buffer to do it. It is used by bufrdeco_fast_read_sec_0_1_3() but can be also used 
    when we already have the data in a buffer and we want just to read sec0, sec1, and sec3.   
*/
int bufrdeco_get_sec_0_1_3_from_buffer(struct bufr_sec0* s0, struct bufr_sec1* s1, struct bufr_sec3* s3, const uint8_t* buff, size_t size, char* error, size_t error_size)
{
    // Some fast checks
    if (s0 == NULL || s1 == NULL || s3 == NULL || buff == NULL || size < 30) {
        if (error != NULL && error_size > 0)
            snprintf(error, error_size, "%s(): invalid arguments\n", __func__);
        return 1;
    }

    // Use the buffer instead of opening the file
    const uint8_t* sec0 = (const uint8_t*)buff;
    const uint8_t* sec1 = (const uint8_t*)(buff + 8);

    // check if begins with BUFR
    if (sec0[0] != 'B' || sec0[1] != 'U' || sec0[2] != 'F' || sec0[3] != 'R') {
        snprintf(error, error_size, "%s(): bufr file does not begin with 'BUFR' chars\n", __func__);
        return 1;
    }
    

    // length of whole message
    s0->bufr_length = three_bytes_to_uint32(&sec0[4]);
 
    // get bufr edition number
    s0->edition = sec0[7]; 


    switch (s0->edition) {
    case 3:
        s1->length = three_bytes_to_uint32(sec1);
        s1->master = sec1[3];
        s1->subcentre = sec1[4];
        s1->centre = sec1[5];
        s1->update = sec1[6];
        s1->options = sec1[7];
        s1->category = sec1[8];
        s1->subcategory = sec1[9];
        s1->subcategory_local = 0; // not in version 3
        s1->master_version = sec1[10];
        s1->master_local = sec1[11];
        if (sec1[12] > 80)
            s1->year = 1900 + sec1[12];
        else
            s1->year = 2000 + sec1[12];
        s1->month = sec1[13];
        s1->day = sec1[14];
        s1->hour = sec1[15];
        s1->minute = sec1[16];
        s1->second = 0; // not in version 3
        break;
    case 4:
        s1->length = three_bytes_to_uint32(sec1);
        s1->master = sec1[3];
        s1->centre = two_bytes_to_uint32(&sec1[4]);
        s1->subcentre = two_bytes_to_uint32(&sec1[6]);
        s1->update = sec1[8];
        s1->options = sec1[9];
        s1->category = sec1[10];
        s1->subcategory = sec1[11];
        s1->subcategory_local = sec1[12];
        s1->master_version = sec1[13];
        s1->master_local = sec1[14];
        s1->year = two_bytes_to_uint32(&sec1[15]);
        s1->month = sec1[17];
        s1->day = sec1[18];
        s1->hour = sec1[19];
        s1->minute = sec1[20];
        s1->second = sec1[21];
        break;
    default:
        snprintf(error, error_size, "%s(): This file is coded with version %u and is not supported\n", __func__, s0->edition);
        return 1;
    }

    // now we read sec3, but be in mind it can be a sec2 amnog the sec1 and sec3, so we need to check the options bit in sec1
    uint32_t sec2_length = 0;
    if (s1->options & 0x80) {
        // sec2 is present, so we need to jump the length of sec2 to get to sec3
        const uint8_t* sec2 = (const uint8_t*)(buff + 8 + s1->length); // pointer to begin of sec2 (or sec3 if sec2 is not present)
        sec2_length = three_bytes_to_uint32(sec2);
    } 
    const uint8_t* sec3 = (const uint8_t*)(buff + 8 + s1->length + sec2_length); // pointer to begin of sec3
    s3->length = three_bytes_to_uint32(sec3);
    s3->subsets = two_bytes_to_uint32(&sec3[4]);
    if (sec3[6] & 0x80)
        s3->observed = 1;
    else
        s3->observed = 0;
    if (sec3[6] & 0x40)        
        s3->compressed = 1;
    else
        s3->compressed = 0;

    // loop of unexpanded descriptors
    buf_t ix, ud;
    for (ix = 7, ud = 0; (ix + 1) < s3->length && ud < BUFR_LEN_UNEXPANDED_DESCRIPTOR; ix += 2) {
        two_bytes_to_descriptor(&s3->unexpanded[ud], &sec3[ix]);
        if (s3->unexpanded[ud].f || s3->unexpanded[ud].x || s3->unexpanded[ud].y)
            ud++;
    }
    s3->ndesc = ud;
    memcpy(s3->raw, sec3, s3->length); // raw data
    return 0;
}




