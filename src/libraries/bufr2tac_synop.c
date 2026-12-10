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
 \file bufr2tac_synop.c
 \brief file with the code to parse a sequence as a SYNOP FM-12, FM-13 and FM-14
 */
#include "bufr2tac_internal.h"

/*!
  \fn int synop_YYYYMMDDHHmm_to_YYGG(struct synop_chunks *syn)
  \brief Sets YYGG from YYYYMMDDHHmm extended group
  \param [in,out] syn Pointer to the target struct \ref synop_chunks
  \return 0 on success, 1 on error
*/
int synop_YYYYMMDDHHmm_to_YYGG(struct synop_chunks* syn)
{
    char aux[20];
  
    aux[0] = '\0';
    if (strlen(syn->e.YYYY) && strlen(syn->e.MM) && strlen(syn->e.DD) && strlen(syn->e.HH) && strlen(syn->e.mm)) {
        snprintf(aux, sizeof(aux), "%s%s%s%s%s", syn->e.YYYY, syn->e.MM, syn->e.DD, syn->e.HH, syn->e.mm);
    }

    if (strlen(aux) != 12) {
        return 1;
    }

    time_t t;
    struct tm tim;
    memset(&tim, 0, sizeof(struct tm));
    strptime(aux, "%Y%m%d%H%M", &tim);
    t = timegm(&tim); // Get the unix timestamp in UTC
    t += 1799; // rounding trick to get the next hour if minute is > 30
    memset(&tim, 0, sizeof(struct tm)); // clean the struct tm
    gmtime_r(&t, &tim); // Get the time in UTC again, with the rounding applied
    snprintf(syn->s0.YY, sizeof(syn->s0.YY), "%02d", tim.tm_mday); // Set the day (YY)
    snprintf(syn->s0.GG, sizeof(syn->s0.GG), "%02d", tim.tm_hour); // Set the hour (GG)

    return 0;
}

/*!
  \fn char *guess_WMO_region_synop(struct synop_chunks *syn)
  \brief Try to find WMO region if it is not already set and WMO Block and number index are known
  \param [in,out] syn Pointer to the struct \ref synop_chunks with all known data for a synop
  \return Pointer to the string with WMO region
*/
char* guess_WMO_region_synop(struct synop_chunks* syn)
{
    if (syn->s0.A1[0]) {
        return syn->s0.A1;
    }

    if (syn->s0.II[0] == 0 || syn->s0.iii[0] == 0) {
        return syn->s0.A1;
    }

    return guess_WMO_region(syn->s0.A1, syn->s0.Reg, syn->s0.II, syn->s0.iii);
}

/*!
  \fn int synop_omit_7wwW1W2 ( struct synop_chunks *syn )
  \brief Omits the group 7wwW1W2 or 7wawaWa1Wa2 of a SYNOP if the weather has no significance
  \param [in,out] syn Pointer to struct \ref synop_chunks with the parsed results
  \return 1 if the group is omitted, 0 otherwise

  ww 00-03 and W1, W2 0-2 represent phenomena without significance (Regulation 12.2.6.2). The same is
  taken for wawa 00-03 (code table 4680), but of Wa1, Wa2 (code table 4531, ix = 7) only 0 has no
  significance, as 1 and 2 are reduced visibility and blowing phenomena, not states of the sky as in code
  table 4561. When the group is omitted ix is set to 2 for a manned station and to 5 for an automatic one
  (code table 1860).
*/
int synop_omit_7wwW1W2(struct synop_chunks* syn)
{
    // highest W1, W2 without significance. Wa1, Wa2 = 1 and 2 are significant (code table 4531)
    const char* wmax = (syn->s1.ix[0] == '7') ? "0" : "2";

    if ((syn->s1.ww[0] || syn->s1.W1[0] || syn->s1.W2[0]) &&
        (syn->s1.ww[0] == 0 || syn->s1.ww[0] == '/' || (strcmp(syn->s1.ww, "04") < 0)) &&
        (syn->s1.W1[0] == 0 || syn->s1.W1[0] == '/' || (strcmp(syn->s1.W1, wmax) <= 0)) &&
        (syn->s1.W2[0] == 0 || syn->s1.W2[0] == '/' || (strcmp(syn->s1.W2, wmax) <= 0))) {
        syn->s1.ww[0] = 0;
        syn->s1.W1[0] = 0;
        syn->s1.W2[0] = 0;
        // An automatic station with ix = 4 or 7 gets ix = 5, "omitted, no significant phenomenon"
        if (syn->s1.ix[0] == '1') {
            syn->s1.ix[0] = '2';
        } else if (syn->s1.ix[0] == '4' || syn->s1.ix[0] == '7') {
            syn->s1.ix[0] = '5';
        }
        return 1;
    }
    return 0;
}

/*!
  \fn int parse_subset_as_synop (struct metreport *m, struct bufr2tac_subset_state *s, struct bufr_subset_sequence_data *sq, char *err )
  \brief parses a subset sequence as an Land fixed SYNOP FM-12, SHIP FM-13 or SYNOP-mobil FM-14 report
  \param [in,out] m Pointer to a struct \ref metreport where set some results
  \param [in,out] s Pointer to a struct \ref bufr2tac_subset_state
  \param [in] sq Pointer to a struct \ref bufr_subset_sequence_data with the parsed sequence on input
  \param [out] err String with detected errors, if any
  \return 0 if all is OK, 1 otherwise (also fills the \a err string)
*/
int parse_subset_as_synop(struct metreport* m, struct bufr2tac_subset_state* s, struct bufr_subset_sequence_data* sq, char* err)
{
    size_t is;
    char aux[32];
    struct synop_chunks* syn;

    // An auxiliar pointer
    syn = &m->synop;

    // clean data
    bufr2tac_clean_synop_chunks(syn);

    // reject if still not coded type
    if (strcmp(s->type_report, "AAXX") && strcmp(s->type_report, "BBXX") && strcmp(s->type_report, "OOXX")) {
        snprintf(err, ERR_SIZE, "bufr2tac: parse_subset_as_synop(): '%s' reports still not decoded in this software", s->type_report);
        return 1;
    }

    syn->s0.MiMi[0] = s->type_report[0];
    syn->s0.MiMi[1] = s->type_report[1];
    syn->s0.MjMj[0] = s->type_report[2];
    syn->s0.MjMj[1] = s->type_report[3];

    //strcpy(m->type, s->type_report);
    m->type[0] = s->type_report[0];
    m->type[1] = s->type_report[1];
    m->type[2] = s->type_report[2];
    m->type[3] = s->type_report[3];
    m->type[4] = 0;

    syn->mask = SYNOP_SEC0;

    /**** First pass, sequential analysis *****/
    for (is = 0; is < sq->nd; is++) {
        // Check if associated
        if (sq->sequence[is].associated_to)
            continue;

        // check if is a significance qualifier
        if (sq->sequence[is].desc.x == 8) {
            s->i = is;
            s->a = &sq->sequence[is];
            s->ival = bufr2tac_value_to_int(sq->sequence[is].val);
            s->val = sq->sequence[is].val;
            syn_parse_x08(syn, s);
        }
        if (s->isq) // case of a significance qualifier
        {
            continue;
        }

        s->i = is;
        s->ival = bufr2tac_value_to_int(sq->sequence[is].val);
        s->val = sq->sequence[is].val;
        s->a = &sq->sequence[is];
        if (is > 0) {
            s->a1 = &sq->sequence[is - 1];
        }

        switch (sq->sequence[is].desc.x) {
        case 1: // localization descriptors
            syn_parse_x01(syn, s);
            break;

        case 2: // Type of station descriptors
            syn_parse_x02(syn, s);
            break;

        case 4: // Date and time descriptors
            syn_parse_x04(syn, s);
            break;

        case 5: // Horizontal position. Latitude
            syn_parse_x05(syn, s);
            break;

        case 6: // Horizontal position. Longitude
            syn_parse_x06(syn, s);
            break;

        case 7: // Vertical position
            syn_parse_x07(syn, s);
            break;

        case 10: // Air Pressure descriptors
            syn_parse_x10(syn, s);
            break;

        case 11: // wind  data
            syn_parse_x11(syn, s);
            break;

        case 12: // Temperature descriptors
            syn_parse_x12(syn, s);
            break;

        case 13: // Humidity and precipitation data
            syn_parse_x13(syn, s);
            break;

        case 14: // Radiation
            syn_parse_x14(syn, s);
            break;

        case 20: // Cloud data
            syn_parse_x20(syn, s);
            break;

        case 22: // Oceanographic data
            syn_parse_x22(syn, s);
            break;

        case 31: // Replicators
            syn_parse_x31(syn, s);
            break;

        default:
            break;
        }
    }

    if (BUFR2TAC_STRICT_MODE) {
        if (bufr2tac_error_severity_count(&s->e, 2) > 0) {
            if (BUFR2TAC_DEBUG_LEVEL > 0) {
                snprintf(err, ERR_SIZE, "bufr2tac: %s(): strict mode enabled and errors present", __func__);
            }
            return 1;
        }
    }

    /* Check about needed descriptors */
    // Station identifier is mandatory, either WMO or WIGOS
    if (((s->mask & SUBSET_MASK_HAVE_WMO_ID) == 0) && ((s->mask & SUBSET_MASK_HAVE_WIGOS_ID) == 0)) {
        snprintf(err, ERR_SIZE, "bufr2tac: %s(): lack of mandatory WMO or WIGOS station identifier", __func__);
        return 1;
    }

    // Station coordinates are mandatory, but for a land station (AAXX) with index IIiii: its TAC does
    // not carry them (OOXX and BBXX do, in 99LaLaLa QcLoLoLoLo). Some centres send land SYNOP without
    // them; met_geo_set_position() then marks the position as unknown
    if (!(strcmp(s->type_report, "AAXX") == 0 && (s->mask & SUBSET_MASK_HAVE_WMO_ID)) &&
        (((s->mask & SUBSET_MASK_HAVE_LATITUDE) == 0) || ((s->mask & SUBSET_MASK_HAVE_LONGITUDE) == 0)))
    {
        snprintf(err, ERR_SIZE, "bufr2tac: %s(): lack of mandatory station coordinates", __func__);
        return 1;
    }

    // Date and hour are mandatory. The minute is not: YYGG needs only the hour, and a missing minute
    // is taken as 00 in the final adjust below
    if (((s->mask & SUBSET_MASK_HAVE_YEAR) == 0) || 
        ((s->mask & SUBSET_MASK_HAVE_MONTH) == 0) || 
        ((s->mask & SUBSET_MASK_HAVE_DAY) == 0) || 
        ((s->mask & SUBSET_MASK_HAVE_HOUR) == 0)) {
        snprintf(err, ERR_SIZE, "bufr2tac: %s(): lack of mandatory date/time descriptor in sequence", __func__);
        return 1;
    }

    // copy WIGOS ID
    memcpy(&m->g.wid, &m->synop.wid, sizeof(struct wigos_id));

    // For synops from fixed land stations with no IIiii identifiers but WIGOS id, we make IIiii = '00000'
    if (strcmp(s->type_report, "AAXX") == 0 && (s->mask & SUBSET_MASK_HAVE_WMO_ID) == 0) {
        if (s->mask & SUBSET_MASK_HAVE_WIGOS_ID) {
            s->mask |= SUBSET_MASK_HAVE_WMO_ID;
            syn->s0.II[0] = '0';
            syn->s0.II[1] = '0';
            syn->s0.II[2] = 0;
            syn->s0.iii[0] = '0';
            syn->s0.iii[1] = '0';
            syn->s0.iii[2] = '0';
            syn->s0.iii[3] = 0;
        } else {
            snprintf(err, ERR_SIZE, "bufr2tac: %s(): lack of mandatory index station for AAXX report", __func__);
            return 1;
        }
    }

    // A ship or mobile station needs its call sign D....D (0 01 010/011): the WIGOS id alone cannot be
    // put in the TAC
    if ((strcmp(s->type_report, "BBXX") == 0 || strcmp(s->type_report, "OOXX") == 0) && syn->s0.D_D[0] == '\0') {
        snprintf(err, ERR_SIZE, "bufr2tac: %s(): lack of mandatory ship or mobile station identifier", __func__);
        return 1;
    }

    /****** Second pass. Global results and consistence analysis ************/
    // ss and sw say the sign and the method of measurement (code tables 3850 and 3855). Until now they
    // have only the sign
    if (syn->s2.ss[0] == '0' || syn->s2.ss[0] == '1') {
        syn->s2.ss[0] = '0' + sea_temperature_method_to_ss(syn->s2.ss[0] - '0', s->sst_method - 1);
    }
    if (syn->s2.sw[0] == '0' || syn->s2.sw[0] == '1') {
        syn->s2.sw[0] = '0' + wet_bulb_method_to_sw(syn->s2.sw[0] - '0', s->wet_bulb_method - 1);
    }

    // set ir. It only tells where the groups 6RRRtR are (code table 1819), 7R24R24R24R24 does not count
    if (syn->s1.RRR[0] == 0 && syn->s3.RRR[0] == 0) {
        // no prec data case
        syn->s1.ir[0] = '4';
    } else if (syn->s1.RRR[0] == 0 && syn->s3.RRR[0] != 0) {
        syn->s1.ir[0] = '2';
    } else if (syn->s1.RRR[0] != 0 && syn->s3.RRR[0] == 0) {
        syn->s1.ir[0] = '1';
    } else {
        syn->s1.ir[0] = '0';
    }

    // Supress 7wwW1W2 if no significant weather. Not in SHIP reports, where all present and past weather,
    // including phenomena without significance, shall be reported (Note to Regulation 12.2.6.2)
    if (s->mask & SUBSET_MASK_HAVE_WEATHER_OMITTED) {
        // 0 20 003 = 508 or 509: the BUFR states that present and past weather are omitted
        syn->s1.ww[0] = 0;
        syn->s1.W1[0] = 0;
        syn->s1.W2[0] = 0;
    } else if (strcmp(s->type_report, "BBXX") && synop_omit_7wwW1W2(syn)) {
        s->mask |= (SUBSET_MASK_HAVE_NO_SIGNIFICANT_WW | SUBSET_MASK_HAVE_NO_SIGNIFICANT_W1 | SUBSET_MASK_HAVE_NO_SIGNIFICANT_W2);
    }
    // ix must say that the group is included when it is (code table 1860), not keep ix = 2 or 5
    // ("omitted, no significant phenomenon") from wawa or Wa = 0
    if (syn->s1.ww[0] || syn->s1.W1[0] || syn->s1.W2[0]) {
        if (syn->s1.ix[0] == '2' || syn->s1.ix[0] == '3') {
            syn->s1.ix[0] = '1';
        } else if (syn->s1.ix[0] == '5' || syn->s1.ix[0] == '6') {
            syn->s1.ix[0] = '7';
        }
    }

    // adjust iw
    if (syn->s0.iw[0] == '/' && syn->s1.ff[0] != '/') {
        syn->s0.iw[0] = '1';
    }

    // vs of group 222Dsvs, in the units of iw
    if (s->mask & SUBSET_MASK_HAVE_SHIP_SPEED) {
        ms_to_vs(syn->s2.vs, sizeof(syn->s2.vs), s->ship_speed, syn->s0.iw);
    }

    // adjust ix
    if (syn->s1.ix[0] == '/' /*&& syn->s1.ww[0] == 0*/) {
        if ((s->mask & SUBSET_MASK_HAVE_NO_SIGNIFICANT_WW) && (s->mask & SUBSET_MASK_HAVE_NO_SIGNIFICANT_W1) && (s->mask & SUBSET_MASK_HAVE_NO_SIGNIFICANT_W2)) {
            if (s->mask & SUBSET_MASK_HAVE_TYPE_STATION) {
                if (s->type == 1 || s->type == 2) {
                    strcpy(syn->s1.ix, "2");
                } else if (s->type == 0) {
                    strcpy(syn->s1.ix, "5");
                }
            } else {
                strcpy(syn->s1.ix, "6"); // NOTE: here we assume an automatic station without W data
            }
        } else if (s->mask & SUBSET_MASK_HAVE_TYPE_STATION) {
            // no observation (code table 1860). A hybrid station (2) is taken as manned, as above
            if (s->type == 1 || s->type == 2) {
                strcpy(syn->s1.ix, "3");
            } else if (s->type == 0) {
                strcpy(syn->s1.ix, "6");
            }
        } else {
            strcpy(syn->s1.ix, "6"); // NOTE: here we assume an automatic station without W data
        }
    }

    // adjust radiation
    if ((syn->mask & SYNOP_SEC3) && 
        (syn->s3.SS[0] == '\0') && 
        (syn->s3.j5[0][0] || syn->s3.j5[1][0] || syn->s3.j5[2][0] || syn->s3.j5[3][0] || syn->s3.j5[4][0] || syn->s3.j5[5][0] || syn->s3.j5[6][0])) {
            snprintf(syn->s3.SS, sizeof(syn->s3.SS), "//");
    }

    if ((syn->mask & SYNOP_SEC3) && 
        (syn->s3.SSS[0] == '\0') && 
        (syn->s3.j524[0][0] || syn->s3.j524[1][0] || syn->s3.j524[2][0] || syn->s3.j524[3][0] || syn->s3.j524[4][0] || syn->s3.j524[5][0] || syn->s3.j524[6][0])) {
            snprintf(syn->s3.SSS, sizeof(syn->s3.SSS), "///");
    }

    /****** Final Adjust ***********/

    // fix YYGG according with YYYYMMDDHHmm
    if (syn->e.mm[0] == 0)
        snprintf(syn->e.mm, sizeof(syn->e.mm), "00");
    synop_YYYYMMDDHHmm_to_YYGG(syn);
    if (strcmp(syn->e.mm, "00")) {
        //strcpy(syn->s1.GG, syn->e.HH);
        //strcpy(syn->s1.gg, syn->e.mm);
        syn->s1.GG[0] = syn->e.HH[0];
        syn->s1.GG[1] = syn->e.HH[1];
        syn->s1.GG[2] = 0;
        syn->s1.gg[0] = syn->e.mm[0];
        syn->s1.gg[1] = syn->e.mm[1];
        syn->s1.gg[2] = 0;
    }
    syn->mask |= SYNOP_EXT;

    // Marc as a synop from bufr
    syn->mask |= SYNOP_BUFR;

    // Fill some metreport fields
    if (syn->s0.D_D[0]) {
        strcpy(m->g.index, syn->s0.D_D);
    } else if (syn->s0.IIIII[0]) {
        strcpy(m->g.index, syn->s0.IIIII);
    } else if (syn->s0.A1[0] && syn->s0.bw[0] && syn->s0.nbnbnb[0]) {
        m->g.index[0] = syn->s0.A1[0]; // Initialize the index to an empty string before concatenation
        m->g.index[1] = syn->s0.bw[0];
        m->g.index[2] = syn->s0.nbnbnb[0];
        m->g.index[3] = syn->s0.nbnbnb[1];
        m->g.index[4] = syn->s0.nbnbnb[2];
        m->g.index[5] = 0;
    } else if (syn->s0.II[0] && syn->s0.iii[0]) {
        m->g.index[0] = syn->s0.II[0];
        m->g.index[1] = syn->s0.II[1];
        m->g.index[2] = syn->s0.iii[0];
        m->g.index[3] = syn->s0.iii[1];
        m->g.index[4] = syn->s0.iii[2];
        m->g.index[5] = 0;
    } 

    met_geo_set_position(&m->g, s);
    if (s->mask & SUBSET_MASK_HAVE_ALTITUDE) {
        m->g.alt = s->alt;
        if (strcmp(s->type_report, "AAXX") == 0) {
            // case of fixed land station, if altitude of barometer is available and is consistent with station altitude, 
            // we use it instead of station altitude, because it is more relevant for the pressure value in the report,
            // and also more consistent with legacy reports where station altitude is not given but barometer altitude is used instead
            if (s->altb != 0.0 && fabs(s->alt - s->altb) < 30.0) {
                m->g.alt = s->altb;
            }
        }     
    }
    if (s->mask & SUBSET_MASK_HAVE_NAME) {
        memcpy(m->g.name, s->name, sizeof(m->g.name));
    }
    if (s->mask & SUBSET_MASK_HAVE_COUNTRY) {
        memcpy(m->g.country, s->country, sizeof(m->g.country));
    }

    snprintf(aux, sizeof(aux), "%s%s%s%s%s", syn->e.YYYY, syn->e.MM, syn->e.DD, syn->e.HH, syn->e.mm);
    YYYYMMDDHHmm_to_met_datetime(&m->t, aux);

    if (check_date_from_future(m)) {
        return 1; // Bad date/time . Is a report from future!
    }

    // If finally we arrive here, It succeded
    return 0;
}
