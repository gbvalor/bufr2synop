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
 \file bufr2tac_x20.c
 \brief decodes the descriptors with X = 20 (Observed phenomena)
 */
#include "bufr2tac_internal.h"

/*!
  \fn char * percent_to_okta ( char *target, size_t lmax, double perc )
  \brief Converts percent cloud cover into okta
  \param [out] target The resulting okta string
  \param [in] lmax Maximum length of target string
  \param [in] perc The percent cloud cover
  \return Pointer to the target string
*/
char* percent_to_okta(char* target, size_t lmax, double perc)
{
    (void)lmax;
    if (perc == 0.0) {
        strcpy(target, "0");
    } else if (perc < (25.0 - 6.25)) {
        strcpy(target, "1");
    } else if (perc < (37.5 - 6.25)) {
        strcpy(target, "2");
    } else if (perc < (50.0 - 6.25)) {
        strcpy(target, "3");
    } else if (perc < (62.5 - 6.25)) {
        strcpy(target, "4");
    } else if (perc < (75.0 - 6.25)) {
        strcpy(target, "5");
    } else if (perc < (87.5 - 6.25)) {
        strcpy(target, "6");
    } else if (perc < 100.0) {
        strcpy(target, "7");
    } else if (perc <= 112.5) {
        strcpy(target, "8");
    } else if (perc == 113.0) {
        strcpy(target, "9");
    }
    return target;
}

/*!
  \fn char * m_to_h ( char *target, size_t lmax, double h )
  \brief converts the altitude of cloud layer into h string code
  \param [out] target The resulting h coded string
  \param [in] lmax Maximum length of target string
  \param [in] h The altitude in meters
  \return Pointer to the target string
*/
char* m_to_h(char* target, size_t lmax, double h)
{
    (void)lmax;
    if (h < 50.0) {
        strcpy(target, "0");
    } else if (h < 100.0) {
        strcpy(target, "1");
    } else if (h < 200.0) {
        strcpy(target, "2");
    } else if (h < 300.0) {
        strcpy(target, "3");
    } else if (h < 600.0) {
        strcpy(target, "4");
    } else if (h < 1000.0) {
        strcpy(target, "5");
    } else if (h < 1500.0) {
        strcpy(target, "6");
    } else if (h < 2000.0) {
        strcpy(target, "7");
    } else if (h < 2500.0) {
        strcpy(target, "8");
    } else {
        strcpy(target, "9");
    }
    return target;
}

/*!
  \fn char * m_to_9h ( char *target, size_t lmax, double h )
  \brief converts the altitude of cloud layer into 9h string code
  \param [out] target The resulting 9h coded string
  \param [in] lmax Maximum length of target string
  \param [in] h The altitude in meters
  \return Pointer to the target string
*/
char* m_to_9h(char* target, size_t lmax, double h)
{
    (void)lmax;
    if (h < 50.0) {
        strcpy(target, "90");
    } else if (h < 100.0) {
        strcpy(target, "91");
    } else if (h < 200.0) {
        strcpy(target, "92");
    } else if (h < 300.0) {
        strcpy(target, "93");
    } else if (h < 600.0) {
        strcpy(target, "94");
    } else if (h < 1000.0) {
        strcpy(target, "95");
    } else if (h < 1500.0) {
        strcpy(target, "96");
    } else if (h < 2000.0) {
        strcpy(target, "97");
    } else if (h < 2500.0) {
        strcpy(target, "98");
    } else {
        strcpy(target, "99");
    }
    return target;
}

/*!
  \fn char * m_to_hh ( char *target, size_t lmax, double h )
  \brief converts the altitude of cloud layer into hh string code (code table 1677)
  \param [out] target The resulting hh coded string
  \param [in] lmax Maximum length of target string
  \param [in] h The altitude in meters
  \return Pointer to the target string

  00-50 in steps of 30 m up to 1500 m, 51-55 not used, 56-80 in steps of 300 m from
  1800 to 9000 m, 81-88 in steps of 1500 m from 10500 to 21000 m and 89 more than
  21000 m. A value between two heights of the table is coded with the lower one.
*/
char* m_to_hh(char* target, size_t lmax, double h)
{
    int ih = (int)h;

    if (ih <= 1500) {
        snprintf(target, lmax, "%02d", ih / 30);
    } else if (ih <= 9000) {
        if (ih < 1800) {
            strcpy(target, "50");
        } else {
            snprintf(target, lmax, "%02d", (ih / 300) + 50);
        }
    } else if (ih <= 21000) {
        // steps of 1500 m from 9000 m (80)
        snprintf(target, lmax, "%02d", 80 + (ih - 9000) / 1500);
    } else {
        strcpy(target, "89");
    }
    return target;
}

/*!
  \fn char * m_to_H1H1 ( char *target, size_t lmax, double h )
  \brief converts the altitude of the upper surface of clouds below the station into H'H' string code
  \param [out] target The resulting H'H' coded string
  \param [in] lmax Maximum length of target string
  \param [in] h The altitude above mean sea level in meters (0 20 014)
  \return Pointer to the target string

  H'H' is the altitude in hundreds of meters, with 99 for 9900 m or more (WMO-No. 306, FM 12,
  section 4). It is not coded with code table 1677 as hshs.
*/
char* m_to_H1H1(char* target, size_t lmax, double h)
{
    int ih = (int)(h / 100.0 + 0.5);

    if (ih > 99) {
        ih = 99;
    }
    snprintf(target, lmax, "%02d", ih);
    return target;
}

/*!
  \fn char * vism_to_VV ( char *target, size_t lmax, double V )
  \brief Convert horizontal visibilty in meters to a VV string
  \param [out] target The resulting VV string
  \param [in] lmax Maximum length of target string
  \param [in] V The visibility (m)
  \return Pointer to the target string
*/
char* vism_to_VV(char* target, size_t lmax, double V)
{
    if (V < 100.0) {
        strcpy(target, "00");
    } else if (V <= 5000.0) {
        snprintf(target, lmax, "%02d", (int)(V + 0.1) / 100);
    } else if (V < 6000.0) {
        snprintf(target, lmax, "50"); // this is to avoid 51-55 range
    } else if (V <= 30000.0) {
        snprintf(target, lmax, "%02d", (int)(V + 0.1) / 1000 + 50);
    } else if (V <= 70000.0) {
        snprintf(target, lmax, "%02d", (int)(V - 30000.0) / 5000 + 80);
    } else {
        strcpy(target, "89");
    }
    return target;
}

/*!
  \fn char * vism_to_VV_sea ( char *target, size_t lmax, double V )
  \brief Convert horizontal visibilty in meters to a VV string of the decile 90-99, for sea stations
  \param [out] target The resulting VV string
  \param [in] lmax Maximum length of target string
  \param [in] V The visibility (m)
  \return Pointer to the target string

  Regulation 12.2.1.3.2. A visibility between two distances of code table 4377 is coded with the lower one.
*/
char* vism_to_VV_sea(char* target, size_t lmax, double V)
{
    static const double lim[] = { 50.0, 200.0, 500.0, 1000.0, 2000.0, 4000.0, 10000.0, 20000.0, 50000.0 };
    int i;

    for (i = 0; i < 9 && V >= lim[i]; i++)
        ;
    snprintf(target, lmax, "%02d", 90 + i);
    return target;
}

/*!
  \fn char * m_to_RR ( char *target, size_t lmax, double m )
  \brief Convert distance (m) in RR code (3570)
  \param [out] target The resulting RR string
  \param [in] lmax Maximum length of target string
  \param [in] m The distance/diameter (m)
  \return Pointer to the target string

  00-55 for 0 to 55 mm, 56-90 in steps of 10 mm from 60 to 400 mm, 91-96 for 0.1 to 0.6 mm and 98 more
  than 400 mm. A value between two values of the table is coded with the nearest one.
*/
char* m_to_RR(char* target, size_t lmax, double m)
{
    int ix;
    ix = (int)(m * 1000.0 + 0.5); // mm

    // code table 3570: 0.1-0.6 mm are 91-96, 1-55 mm 01-55, 60-400 mm 56-90 in steps of 10 mm, more than 400 mm 98
    if (m > 0.4) {
        strcpy(target, "98");
    } else if (m > 0.0 && m < 0.00065) {
        ix = (int)(m * 10000.0 + 0.5); // tenths of mm
        snprintf(target, lmax, "%02d", 90 + (ix < 1 ? 1 : ix));
    } else if (ix <= 0) {
        strcpy(target, "00");
    } else if (ix < 58) {
        snprintf(target, lmax, "%02d", ix > 55 ? 55 : ix);
    } else {
        snprintf(target, lmax, "%02d", 50 + (ix + 5) / 10);
    }
    return target;
}

/*!
  \fn struct synop_cloud4 * synop_cloud4_layer ( struct synop_chunks *syn, const struct bufr2tac_subset_state *s )
  \brief Returns the group N'C'H'H'Ct of the current cloud layer with base below station level
  \param [in,out] syn Pointer to a struct \ref synop_chunks
  \param [in] s Pointer to a struct \ref bufr2tac_subset_state with the number of these layers found
  \return Pointer to the group, or NULL if there is no room for it

  Each layer has its own group (Regulation 12.5.5).
*/
struct synop_cloud4* synop_cloud4_layer(struct synop_chunks* syn, const struct bufr2tac_subset_state* s)
{
    if (s->n4layer < 1 || s->n4layer > SYNOP_NCLOUD4) {
        return NULL;
    }
    if (syn->s4.n < (size_t)s->n4layer) {
        syn->s4.n = s->n4layer;
    }
    return &syn->s4.l[s->n4layer - 1];
}

/*!
  \fn int synop_have_icing(const struct synop_chunks *syn)
  \brief Checks if group 6IsEsEsRs of a SHIP reports ice accretion: Is known, EsEs over 0 or Rs 1-4
  \param [in] syn Pointer to struct \ref synop_chunks with s2.ICING already set
  \return 1 if the group must be printed, 0 otherwise
*/
int synop_have_icing(const struct synop_chunks* syn)
{
    const char* g = syn->s2.ICING;

    if (strlen(g) != 5) {
        return 0;
    }
    return g[1] != '/' || (g[2] != '/' && (g[2] != '0' || g[3] != '0')) || (g[4] >= '1' && g[4] <= '4');
}

/*!
  \fn int synop_have_ice(const struct synop_chunks *syn)
  \brief Checks if group ciSibiDizi of a SHIP must be printed: sea ice (ci 1-9) or ice of land origin (bi 1-9)
  are observed (Regulation 12.3.7.2)
  \param [in] syn Pointer to struct \ref synop_chunks with s2.ICE already set
  \return 1 if the group must be printed, 0 otherwise
*/
int synop_have_ice(const struct synop_chunks* syn)
{
    const char* g = syn->s2.ICE;

    if (strlen(g) != 5) {
        return 0;
    }
    return (g[0] >= '1' && g[0] <= '9') || (g[2] >= '1' && g[2] <= '9');
}

/*!
  \fn int syn_parse_x20 ( struct synop_chunks *syn, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 20 (observed phenomena)
  \param [in,out] syn Pointer to struct \ref synop_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int syn_parse_x20(struct synop_chunks* syn, struct bufr2tac_subset_state* s)
{
    char aux[16];
    struct synop_cloud4* l4; // group N'C'H'H'Ct of the current cloud layer below station level

    switch (s->a->desc.y) {
    case 1: // 0 20 001 . Horizontal visibility
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(s->type_report, "BBXX") == 0) {
            vism_to_VV_sea(syn->s1.VV, sizeof(syn->s1.VV), s->val); // decile 90-99 at sea (Regulation 12.2.1.3.2)
        } else {
            vism_to_VV(syn->s1.VV, sizeof(syn->s1.VV), s->val);
        }
        break;

    case 3: // 0 20 003 . Present weather
        // there are some cases
        // Case 1)
        // On current templates, sec1 WW is NOT preceeded by a time displacament descriptor
        // In some national cases, a further complementary info about weather conditions is
        // precedeed by two time displacament descriptors giving the time interval from where
        // significant weather is described. In such cases we will use 902tt and 903tt, or
        // 964.. if the period macthes with W1W2 period
        // If WW = 20-29 and period matches last hour we then use 962.. group
        // as the indication of period and 966WW as weather
        if ((s->i - 1) == s->k_itval && (s->i - 2) == s->k_jtval) {
            // check missing value
            if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
                return 0;
            }
            // check no significan weather.
            if (s->ival == 100 || s->ival == 508) {
                return 0;
            }

            // parse period
            if (s->itval == 0 && s->jtval == s->tw1w2) {
                // Case of W1W2 interval
                if (syn->s3.d9.n == SYNOP_NMISC) {
                    return 0;
                }
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "964");
                s->SnSn = 964;
            } else if (s->itval == 0 && s->jtval == -3600 && syn->s1.ww[0] == '2') {
                // case of ww 20-29 and period equal to last hour. We will use 962...
                if (syn->s3.d9.n == SYNOP_NMISC) {
                    return 0;
                }
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "962");
                s->SnSn = 962;
            } else {
                if ((syn->s3.d9.n + 2) >= SYNOP_NMISC) {
                    return 0;
                }
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "902");
                secs_to_tt(syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), s->jtval);
                syn->s3.d9.n++;
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "903");
                secs_to_tt(syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), s->itval);
                syn->s3.d9.n++;
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "966");
                s->SnSn = 966;
            }

            // now set the value
            if (s->ival < 100) {
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", s->ival);
                syn->mask |= SYNOP_SEC3;
            } else if (s->ival < 200) {
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", s->ival % 100);
                syn->mask |= SYNOP_SEC3;
            }
            syn->s3.d9.n++;
        }

        //  Case 2)
        // Complementary present weather after 7wwW1W1 has been set.
        // If last itval == 0 the we assume that the info should be set on 960.. groups
        else if (syn->s1.ww[0] && s->itval == 0) {
            // check if overflowed 9 struct
            if (syn->s3.d9.n == SYNOP_NMISC) {
                return 0;
            }
            snprintf(syn->s3.d9.misc[syn->s3.d9.n].SpSp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].SpSp), "960");
            s->SnSn = 960;

            if (s->ival < 0) {
                return 0;
            }
            if (s->ival < 100) {
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", s->ival);
                syn->mask |= SYNOP_SEC3;
            } else if (s->ival < 200) {
                snprintf(syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), "%02d", s->ival % 100);
                syn->mask |= SYNOP_SEC3;
            }
            syn->s3.d9.n++;
        } else {
            // 7wwW1W2 group
            // A missing value is no observation (ix = 3 or 6, code table 1860), not a phenomenon without
            // significance (ix = 2 or 5), which BUFR gives as 508 (Regulation B/C 1.10.1.3 and 1.10.1.4)
            if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
                return 0;
            }
            if (s->ival < 100) {
                if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                    strcpy(syn->s1.ix, "1");
                } else if (s->type == 1 || s->type == 2) {
                    strcpy(syn->s1.ix, "1");
                } else if (s->type == 0) {
                    strcpy(syn->s1.ix, "4");
                }
                snprintf(syn->s1.ww, sizeof(syn->s1.ww), "%02d", s->ival);
                syn->mask |= SYNOP_SEC1;
            } else if (s->ival == 100) {
                strcpy(syn->s1.ix, "5");
                // wawa = 00 (code table 4680), for when the group 7wawaWa1Wa2 is included because of Wa1Wa2 or
                // in a SHIP. It does not overwrite a ww already set, as some national sequences give the present
                // weather of every minute
                if (syn->s1.ww[0] == 0) {
                    strcpy(syn->s1.ww, "00");
                }
                syn->mask |= SYNOP_SEC1;
                s->mask |= SUBSET_MASK_HAVE_NO_SIGNIFICANT_WW;
            } else if (s->ival < 200) {
                if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                    strcpy(syn->s1.ix, "7");
                } else if (s->type == 0 || s->type == 2) {
                    strcpy(syn->s1.ix, "7");
                }
                snprintf(syn->s1.ww, sizeof(syn->s1.ww), "%02d", s->ival % 100);
                syn->mask |= SYNOP_SEC1;
            } else if (s->ival == 508) {
                // present and past weather omitted as stated by the BUFR, even if W1, W2 are given
                s->mask |= SUBSET_MASK_HAVE_WEATHER_OMITTED;
                if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                    strcpy(syn->s1.ix, "5");
                } else if (s->type == 0 || s->type == 2) {
                    strcpy(syn->s1.ix, "5");
                } else if (s->type == 1) {
                    // manned station: ix = 2 (omitted, no significant phenomenon, code table 1860).
                    strcpy(syn->s1.ix, "2");
                }
                s->mask |= (SUBSET_MASK_HAVE_NO_SIGNIFICANT_WW | SUBSET_MASK_HAVE_NO_SIGNIFICANT_W1 | SUBSET_MASK_HAVE_NO_SIGNIFICANT_W2);
            } else if (s->ival == 509) {
                // present and past weather omitted as stated by the BUFR, even if W1, W2 are given
                s->mask |= SUBSET_MASK_HAVE_WEATHER_OMITTED;
                if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                    strcpy(syn->s1.ix, "6");
                } else if (s->type == 0 || s->type == 2) {
                    strcpy(syn->s1.ix, "6");
                } else if (s->type == 1) {
                    // manned station: ix = 3 (omitted, no observation, code table 1860), not 2 as for 508
                    strcpy(syn->s1.ix, "3");
                }
                s->mask |= (SUBSET_MASK_HAVE_NO_SIGNIFICANT_WW | SUBSET_MASK_HAVE_NO_SIGNIFICANT_W1 | SUBSET_MASK_HAVE_NO_SIGNIFICANT_W2);
            }

            // printf("%s%s* %s\n", syn->s0.II, syn->s0.iii, syn->s1.ww);
        }
        break;

    case 4: // 0 20 004 . Past weather (1)
        // missing is unknown past weather (Regulation B/C 1.10.1.1), not without significance (10)
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }

        // stores w1w2 period
        s->tw1w2 = s->itval;
        if (s->ival < 10) {
            if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                strcpy(syn->s1.ix, "1");
            } else if (syn->s1.ix[0] == '/') {
                if (s->type == 1 || s->type == 2) {
                    strcpy(syn->s1.ix, "1");
                } else if (s->type == 0) {
                    strcpy(syn->s1.ix, "4");
                }
            }
            snprintf(syn->s1.W1, sizeof(syn->s1.W1), "%d", s->ival);
            syn->mask |= SYNOP_SEC1;
        } else if (s->ival == 10) {
            if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                if (s->type == 1 || s->type == 2) {
                    strcpy(syn->s1.ix, "2");
                } else if (s->type == 0) {
                    strcpy(syn->s1.ix, "5");
                }
            }
            // Wa = 0 (code table 4531), for when the group 7wawaWa1Wa2 is included
            if (syn->s1.W1[0] == 0) {
                strcpy(syn->s1.W1, "0");
            }
            s->mask |= SUBSET_MASK_HAVE_NO_SIGNIFICANT_W1;
        } else {
            if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                strcpy(syn->s1.ix, "7");
            } else if (s->type == 0 || s->type == 2) {
                strcpy(syn->s1.ix, "7");
            }
            snprintf(syn->s1.W1, sizeof(syn->s1.W1), "%d", abs(s->ival) % 10);
            syn->mask |= SYNOP_SEC1;
        }
        break;

    case 5: // 0 20 005 . Past weather (2)
        // missing is unknown past weather (Regulation B/C 1.10.1.1), not without significance (10)
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (s->ival < 10) {
            if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                strcpy(syn->s1.ix, "1");
            } else if (syn->s1.ix[0] == '/') {
                if (s->type == 1 || s->type == 2) {
                    strcpy(syn->s1.ix, "1");
                } else if (s->type == 0) {
                    strcpy(syn->s1.ix, "4");
                }
            }
            snprintf(syn->s1.W2, sizeof(syn->s1.W2), "%d", s->ival);
            syn->mask |= SYNOP_SEC1;
        } else if (s->ival == 10) {
            if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                if (s->type == 1 || s->type == 2) {
                    strcpy(syn->s1.ix, "2");
                } else if (s->type == 0) {
                    strcpy(syn->s1.ix, "5");
                }
            }
            // Wa = 0 (code table 4531), for when the group 7wawaWa1Wa2 is included
            if (syn->s1.W2[0] == 0) {
                strcpy(syn->s1.W2, "0");
            }
            s->mask |= SUBSET_MASK_HAVE_NO_SIGNIFICANT_W2;
        } else {
            if (syn->s1.ix[0] == '/' && ((s->mask & SUBSET_MASK_HAVE_TYPE_STATION) == 0)) {
                strcpy(syn->s1.ix, "7");
            } else if (s->type == 0 || s->type == 2) {
                strcpy(syn->s1.ix, "7");
            }
            snprintf(syn->s1.W2, sizeof(syn->s1.W2), "%d", abs(s->ival) % 10);
            syn->mask |= SYNOP_SEC1;
        }
        break;

    case 10: // 0 20 010 . Cloud cover (total)
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        percent_to_okta(syn->s1.N, sizeof(syn->s1.N), s->val);
        break;

    case 11: // 0 20 011 . Cloud amount
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            // A missing Nh of sequence 3 02 004 is kept as unknown, so that later layers do not fill it
            if ((s->clayer == 0 || s->clayer == 5 || s->clayer == 7 || s->clayer == 8 || s->clayer == 62) &&
                syn->s1.Nh[0] == 0) {
                strcpy(syn->s1.Nh, "/");
            }
            return 0;
        }
        if (s->clayer == 0 || s->clayer == 5 || s->clayer == 7 || s->clayer == 8 || s->clayer == 62) {
            // Only the first one, from sequence 3 02 004: some centres code later layers with 0 08 002 = 7 or 8
            if (syn->s1.Nh[0]) {
                return 0;
            }
            if (s->ival <= 8) {
                snprintf(syn->s1.Nh, sizeof(syn->s1.Nh), "%1d", abs(s->ival) % 10);
            } else if (s->ival == 9) {
                snprintf(syn->s1.Nh, sizeof(syn->s1.Nh), "9");
            } else {
                // 10 (sky partially obscured), 11-13 (scattered, broken, few), 14 and 15 have no figure in code table 2700
                snprintf(syn->s1.Nh, sizeof(syn->s1.Nh), "/");
            }
            syn->mask |= SYNOP_SEC1;
        } else if (s->clayer < 0) {
            if ((l4 = synop_cloud4_layer(syn, s)) == NULL) {
                return 0; // no room for more groups N'C'H'H'Ct
            }
            if (s->ival <= 8) {
                snprintf(l4->N1, sizeof(l4->N1), "%1d", abs(s->ival) % 10);
            } else if (s->ival == 9) {
                snprintf(l4->N1, sizeof(l4->N1), "9");
            } else {
                // 10 (sky partially obscured), 11-13 (scattered, broken, few), 14 and 15 have no figure in code table 2700
                snprintf(l4->N1, sizeof(l4->N1), "/");
            }
            syn->mask |= SYNOP_SEC4;
        } else if (s->clayer < 5) {
            if (s->ival <= 8) {
                snprintf(syn->s3.nub[s->clayer - 1].Ns, sizeof(syn->s3.nub[s->clayer - 1].Ns), "%1d", s->ival);
            } else if (s->ival == 9) {
                snprintf(syn->s3.nub[s->clayer - 1].Ns, sizeof(syn->s3.nub[s->clayer - 1].Ns), "9");
            } else {
                // 10 (sky partially obscured), 11-13 (scattered, broken, few), 14 and 15 have no figure in code table 2700
                snprintf(syn->s3.nub[s->clayer - 1].Ns, sizeof(syn->s3.nub[s->clayer - 1].Ns), "/");
            }
            syn->mask |= SYNOP_SEC3;
        }
        break;

    case 12: // 0 20 012 . Cloud type
        if (s->clayer == 0 || s->clayer == 5 || s->clayer == 7 || s->clayer == 8 || s->clayer == 62) {
            if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
                return 0;
            }
            if (s->ival < 10) {
                snprintf(syn->s3.C, sizeof(syn->s3.C), "%d", abs(s->ival) % 10);
                syn->mask |= SYNOP_SEC3;
            } else if (s->ival < 20) {
                snprintf(syn->s1.Ch, sizeof(syn->s1.Ch), "%1d", s->ival % 10);
                syn->mask |= SYNOP_SEC1;
            } else if (s->ival < 30) {
                snprintf(syn->s1.Cm, sizeof(syn->s1.Cm), "%1d", s->ival % 10);
                syn->mask |= SYNOP_SEC1;
            } else if (s->ival < 40) {
                snprintf(syn->s1.Cl, sizeof(syn->s1.Cl), "%1d", s->ival % 10);
                syn->mask |= SYNOP_SEC1;
            } else if (s->ival == 59) {
                snprintf(syn->s1.Nh, sizeof(syn->s1.Nh), "/");
                syn->mask |= SYNOP_SEC1;
            } else if (s->ival == 60) {
                snprintf(syn->s1.Ch, sizeof(syn->s1.Ch), "/");
                syn->mask |= SYNOP_SEC1;
            } else if (s->ival == 61) {
                snprintf(syn->s1.Cm, sizeof(syn->s1.Cm), "/");
                syn->mask |= SYNOP_SEC1;
            } else if (s->ival == 62) {
                snprintf(syn->s1.Cl, sizeof(syn->s1.Cl), "/");
                syn->mask |= SYNOP_SEC1;
            }
        } else if (s->clayer < 0) {
            if ((l4 = synop_cloud4_layer(syn, s)) == NULL) {
                return 0; // no room for more groups N'C'H'H'Ct
            }
            // case of base of clouds below station level
            if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
                return 0;
            }
            if (s->ival == 59) {
                snprintf(l4->C1, sizeof(l4->C1), "/");
                syn->mask |= SYNOP_SEC4;
            } else if (s->ival < 10) {
                snprintf(l4->C1, sizeof(l4->C1), "%1d", abs(s->ival) % 10);
                syn->mask |= SYNOP_SEC4;
            }
        } else if (s->clayer > 0 && s->clayer < 5) {
            if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
                snprintf(syn->s3.nub[s->clayer - 1].C, sizeof(syn->s3.nub[s->clayer - 1].C), "/");
                return 0;
            }
            if (s->ival >= 10) {
                snprintf(syn->s3.nub[s->clayer - 1].C, sizeof(syn->s3.nub[s->clayer - 1].C), "/");
            } else {
                // C clouds for 8 groups SEC 3
                snprintf(syn->s3.nub[s->clayer - 1].C, sizeof(syn->s3.nub[s->clayer - 1].C), "%1d", s->ival % 10);
            }
            syn->mask |= SYNOP_SEC3;
        }
        break;

    case 13: // 0 20 013 . Height of base of cloud
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
        if (s->val < 0) {
            bufr2tac_set_error(s, 2, "syn_parse_x20()", "Bad height of base of cloud");
            return 1;
        }
#endif
        // Height of the lowest cloud for h, also when it is a middle cloud, 0 08 002 = 8 (B/C1.4.4.2 and B/C1.4.4.4).
        // Only the first one, from sequence 3 02 004: some centres code later layers with 0 08 002 = 7 or 8
        if (s->clayer == 0 || s->clayer == 7 || s->clayer == 8 || s->clayer == 5 || s->clayer == 62)
        {
            if (syn->s1.h[0] == 0 || syn->s1.h[0] == '/')
                m_to_h(syn->s1.h, sizeof(syn->s1.h), s->val);
        } else if (s->clayer > 0 && s->clayer < 5) {
            if (syn->s3.nub[s->clayer - 1].Ns[0]) {
                m_to_hh(syn->s3.nub[s->clayer - 1].hshs, sizeof(syn->s3.nub[s->clayer - 1].hshs), s->val);
            } else {
                m_to_9h(syn->s3.nub[s->clayer - 1].hshs, sizeof(syn->s3.nub[s->clayer - 1].hshs), s->val);
            }
        }
        break;

    case 14: // 0 20 014 . Height of Top of cloud
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
#ifdef BUFR2TAC_CHECK_LIMITS
        if (s->val < 0) {
            bufr2tac_set_error(s, 2, "syn_parse_x20()", "Bad height of top of cloud");
            return 1;
        }
#endif
        if (s->clayer < 0 && (l4 = synop_cloud4_layer(syn, s)) != NULL) // base below station level
        {
            // H'H' is in hundreds of meters, not in code table 1677
            m_to_H1H1(l4->H1H1, sizeof(l4->H1H1), s->val);
            syn->mask |= SYNOP_SEC4;
        }
        break;

    case 17:
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (s->clayer < 0 && s->ival < 10 && (l4 = synop_cloud4_layer(syn, s)) != NULL) // base below station level
        {
            snprintf(l4->Ct, sizeof(l4->Ct), "%d", abs(s->ival) % 10);
            syn->mask |= SYNOP_SEC4;
        }
        break;

    case 21: // 0 20 021 . Type of precipitation
        // A new group of 3 02 066 starts here, so that 0 20 067 and 0 20 027 do not change a previous group
        // which is not a frozen deposit
        s->SnSn = 0;
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }

        if (syn->s0.A1[0] == '6' && syn->s3.d9.n < SYNOP_NMISC) // for Reg VI, if there is room for a group
        {
            // flag table width = 30 bits
            if (s->ival & (1 << (30 - 15)) && (s->ival & (1 << (30 - 16))) == 0 && (s->ival & (1 << (30 - 20))) == 0) {
                // Only Glaze
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "934");
                s->SnSn = 934;
                // here we increase counter
                syn->s3.d9.n++;
            } else if (s->ival & (1 << (30 - 16)) && (s->ival & (1 << (30 - 15))) == 0 && (s->ival & (1 << (30 - 20))) == 0) {
                // Only Rime
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "935");
                s->SnSn = 935;
                // here we increase counter
                syn->s3.d9.n++;
            } else if (s->ival & (1 << (30 - 20)) && (s->ival & (1 << (30 - 15))) == 0 && (s->ival & (1 << (30 - 16))) == 0) {
                // Only Wet snow
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "937");
                s->SnSn = 937;
                // here we increase counter
                syn->s3.d9.n++;
            } else if (s->ival & (1 << (30 - 15)) || s->ival & (1 << (30 - 16)) || s->ival & (1 << (30 - 20))) {
                // Compound deposit
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "936");
                s->SnSn = 936;
                // here we increase counter
                syn->s3.d9.n++;
            }
        }
        break;

    case 23: // 0 20 023 . Other weather phenomena
        s->SnSn = 0; // A new group of 3 02 066 starts here
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }

        if (syn->s0.A1[0] == '6' && syn->s3.d9.n < SYNOP_NMISC) // for Reg VI, if there is room for a group
        {
            // flag table width = 18 bits
            if (s->ival & (1 << (18 - 1))) {
                // Dust/sand whirl
                syn->s3.d9.misc[syn->s3.d9.n].spsp[0] = '5'; // moderate intensity
                syn->s3.d9.misc[syn->s3.d9.n].spsp[1] = '/'; // at the moment
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "919");
                s->SnSn = 919;
                // here we increase counter
                syn->s3.d9.n++;
            } else if ((s->ival & (1 << (18 - 9))) || (s->ival & (1 << (18 - 10)))) {
                // Funnel clouds
                syn->s3.d9.misc[syn->s3.d9.n].spsp[0] = '3'; // assumed less than 3 Km from station
                syn->s3.d9.misc[syn->s3.d9.n].spsp[1] = '/'; // at the moment
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "919");
                s->SnSn = 919;
                // here we increase counter
                syn->s3.d9.n++;
            } else if (s->ival & (1 << (18 - 12))) {
                syn->s3.d9.misc[syn->s3.d9.n].spsp[0] = '0'; // assumed less than 3 Km from station
                syn->s3.d9.misc[syn->s3.d9.n].spsp[1] = '/'; // at the moment
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "919");
                s->SnSn = 919;
                // here we increase counter
                syn->s3.d9.n++;
            } else if (s->ival & (1 << (18 - 2))) {
                syn->s3.d9.misc[syn->s3.d9.n].spsp[0] = '2'; // FIXME What kind of squall ?
                syn->s3.d9.misc[syn->s3.d9.n].spsp[1] = '/'; // at the moment
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "918");
                s->SnSn = 918;
                // here we increase counter
                syn->s3.d9.n++;
            }
        }
        break;

    case 24: // 0 20 024 . Intensity of phenomena
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (syn->s0.A1[0] == '6') // for Reg VI
        {
            if (s->SnSn == 919) {
                if (syn->s3.d9.misc[syn->s3.d9.n - 1].spsp[0] == '5') {
                    if (s->ival == 1) {
                        syn->s3.d9.misc[syn->s3.d9.n - 1].spsp[0] = '4';
                    } else if (s->ival == 3 || s->ival == 4) {
                        syn->s3.d9.misc[syn->s3.d9.n - 1].spsp[0] = '6';
                    }
                }
            }
        }
        break;

    case 25: // 0 20 025 . Obscuration
        s->SnSn = 0; // A new group of 3 02 066 starts here
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }

        if (syn->s0.A1[0] == '6' && syn->s3.d9.n < SYNOP_NMISC) // for Reg VI, if there is room for a group
        {
            // flag table width = 21 bits
            if (s->ival & (1 << (21 - 1))) {
                // Dust/sand whirl
                syn->s3.d9.misc[syn->s3.d9.n].spsp[0] = '1'; // We next willl modify
                strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "929");
                s->SnSn = 929;
                // here we increase counter
                syn->s3.d9.n++;
            }
        }
        break;

    case 26: // 9 29 026 . Character of obscuration
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (syn->s0.A1[0] == '6') // for Reg VI
        {
            if (s->SnSn == 929) {
                if (s->ival == 6) {
                    syn->s3.d9.misc[syn->s3.d9.n - 1].spsp[0] = '6';
                }
            }
        }
        break;

    case 27: // 0 20 027 . Phenomenon occurrence
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            if (syn->s0.A1[0] == '6') // for Reg VI
            {
                // flag table width = 9 bits
                if (s->SnSn == 919 || s->SnSn == 918) {
                    syn->s3.d9.misc[syn->s3.d9.n - 1].SpSp[0] = 0;
                }
            }
            // Hailstones or frozen deposit not reported as observed: no group
            if (s->SnSn == 932 || (s->SnSn >= 934 && s->SnSn <= 937)) {
                syn->s3.d9.misc[syn->s3.d9.n - 1].SpSp[0] = 0;
            }
            return 0;
        }
        if (syn->s0.A1[0] == '6') // for Reg VI
        {
            // flag table width = 9 bits
            if (s->SnSn == 919 || s->SnSn == 918) {
                if ((s->ival & (1 << (9 - 3))) == 0) {
                    syn->s3.d9.misc[syn->s3.d9.n - 1].SpSp[0] = 0; // No valid group
                }
            }
        }
        // Hailstones and frozen deposit are observed at the time of observation (bit 1) or in the period of
        // past weather (bit 3), B/C1.9.6.1.4 and B/C1.9.6.1.5. With neither of them there is no group, not
        // a 93200 when the phenomenon did not occur
        if (s->SnSn == 932 || (s->SnSn >= 934 && s->SnSn <= 937)) {
            if ((s->ival & ((1 << (9 - 1)) | (1 << (9 - 3)))) == 0) {
                syn->s3.d9.misc[syn->s3.d9.n - 1].SpSp[0] = 0; // No valid group
            }
        }
        break;

    // Icing and ice <3 02 055> of SHIP go to section 2 (Regulations 12.3.5 and 12.3.7). The groups are
    // kept, already coded, in s2.ICING (6IsEsEsRs) and s2.ICE (ciSibiDizi). Land templates (3 07 091)
    // also carry 0 20 031 and 0 20 032, but there they are ice deposits on land, not icing on ships
    case 31: // 0 20 031 . Ice deposit (thickness), in m -> EsEs in cm
    case 32: // 0 20 032 . Rate of ice accretion (estimated) -> Rs, code table 3551
    case 33: // 0 20 033 . Cause of ice accretion (flag table) -> Is, code table 1751
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) || strcmp(s->type_report, "BBXX")) {
            return 0;
        }
        if (syn->s2.ICING[0] == '\0') {
            strcpy(syn->s2.ICING, "6////");
        }
        if (s->a->desc.y == 31) {
            int cm = (int)(s->val * 100.0 + 0.5);
            if (cm < 0) {
                return 0;
            }
            snprintf(aux, sizeof(aux), "%02d", cm > 99 ? 99 : cm);
            syn->s2.ICING[2] = aux[0];
            syn->s2.ICING[3] = aux[1];
        } else if (s->a->desc.y == 32) {
            if (s->ival >= 0 && s->ival <= 4) {
                syn->s2.ICING[4] = '0' + s->ival;
            }
        } else {
            // flag table 0 20 033 (4 bits): bit 1 (8) spray, bit 2 (4) fog, bit 3 (2) rain
            switch (s->ival) {
            case 8: syn->s2.ICING[1] = '1'; break; // icing from ocean spray
            case 4: syn->s2.ICING[1] = '2'; break; // icing from fog
            case 12: syn->s2.ICING[1] = '3'; break; // icing from spray and fog
            case 2: syn->s2.ICING[1] = '4'; break; // icing from rain
            case 10: syn->s2.ICING[1] = '5'; break; // icing from spray and rain
            default: break; // no figure in code table 1751
            }
        }
        if (synop_have_icing(syn)) {
            syn->mask |= SYNOP_SEC2;
        }
        break;

    case 34: // 0 20 034 . Sea ice concentration -> ci, code table 0639
    case 35: // 0 20 035 . Amount and type of ice -> bi, code table 0439
    case 36: // 0 20 036 . Ice situation -> zi, code table 5239
    case 37: // 0 20 037 . Ice development -> Si, code table 3739
    case 38: // 0 20 038 . Bearing of ice edge -> Di, code table 0739 (0 is ship in shore or flaw lead)
        if ((s->a->mask & DESCRIPTOR_VALUE_MISSING) || strcmp(s->type_report, "BBXX")) {
            return 0;
        }
        if (syn->s2.ICE[0] == '\0') {
            strcpy(syn->s2.ICE, "/////");
        }
        if (s->a->desc.y == 38) {
            grad_to_D(aux, sizeof(aux), s->val);
            syn->s2.ICE[3] = aux[0];
        } else if (s->ival >= 0 && s->ival <= 9) {
            // 14 and 30 are 'unable to report', coded as '/'
            const int pos[] = { 0, 2, 4, 1 }; // ci, bi, zi, Si in ciSibiDizi
            syn->s2.ICE[pos[s->a->desc.y - 34]] = '0' + s->ival;
        }
        if (synop_have_ice(syn)) {
            syn->mask |= SYNOP_SEC2;
        }
        break;

    case 40: // 9 29 040 . Evolution of drift of snow
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (syn->s0.A1[0] == '6') // for Reg VI
        {
            if (s->SnSn == 929) {
                snprintf(aux, sizeof(aux), "%d", s->ival % 10);
                syn->s3.d9.misc[syn->s3.d9.n - 1].spsp[1] = aux[0]; // S8'
            }
        }
        break;

    case 54: // 0 20 054 . True direction from which clouds are moving
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (syn->s0.A1[0] == '6') // for Reg VI
        {
            grad_to_D(aux, sizeof(aux), s->val);
            if (s->SnSn == 919 || s->SnSn == 918) {
                syn->s3.d9.misc[syn->s3.d9.n - 1].spsp[1] = aux[0];
            } else if (s->clayer == 7) {
                grad_to_D(syn->s3.Dl, sizeof(syn->s3.Dl), s->val);
            } else if (s->clayer == 8) {
                grad_to_D(syn->s3.Dm, sizeof(syn->s3.Dm), s->val);
            } else if (s->clayer == 9) {
                grad_to_D(syn->s3.Dh, sizeof(syn->s3.Dh), s->val);
            }
            syn->mask |= SYNOP_SEC3;
        } else if (syn->s0.A1[0] == '4') // for Reg IV
        {
            grad_to_D(aux, sizeof(aux), s->val);
            if (s->clayer == 7) {
                syn->s3.XoXoXoXo[1] = aux[0];
            } else if (s->clayer == 8) {
                syn->s3.XoXoXoXo[2] = aux[0];
            } else if (s->clayer == 9) {
                syn->s3.XoXoXoXo[3] = aux[0];
            }
            syn->mask |= SYNOP_SEC3;
        } else // other Regions
        {
            if (s->clayer == 7) {
                grad_to_D(syn->s3.Dl, sizeof(syn->s3.Dl), s->val);
            } else if (s->clayer == 8) {
                grad_to_D(syn->s3.Dm, sizeof(syn->s3.Dm), s->val);
            } else if (s->clayer == 9) {
                grad_to_D(syn->s3.Dh, sizeof(syn->s3.Dh), s->val);
            }
            syn->mask |= SYNOP_SEC3;
        }
        break;

    case 55: // 0 20 055 . State of sky in tropics
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "4") == 0) {
            // For REG IV
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.XoXoXoXo[0] = aux[0];
            } else {
                syn->s3.XoXoXoXo[0] = '/';
            }
            // then copy data direction of cloud drift from 3 02 047 if any, in group 0CsDLDMDH, each in its place
            if (syn->s3.Dl[0]) {
                syn->s3.XoXoXoXo[1] = syn->s3.Dl[0];
            }
            if (syn->s3.Dm[0]) {
                syn->s3.XoXoXoXo[2] = syn->s3.Dm[0];
            }
            if (syn->s3.Dh[0]) {
                syn->s3.XoXoXoXo[3] = syn->s3.Dh[0];
            }
            syn->mask |= SYNOP_SEC3;
        }
        break;

    case 62: // 0 20 062 . State of the ground (with or without snow)
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "2") == 0) {
            // For REG II
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                snprintf(syn->s3.E, sizeof(syn->s3.E), "%d", s->ival);
                syn->s3.XoXoXoXo[0] = aux[0];
            } else if (s->ival < 20) {
                syn->s3.XoXoXoXo[0] = '/';
                snprintf(syn->s3.E1, sizeof(syn->s3.E1), "%d", s->ival % 10);
            }
            if (syn->s3.XoXoXoXo[1] == 0) {
                // In case of still no snTgTg
                syn->s3.XoXoXoXo[1] = '/';
                syn->s3.XoXoXoXo[2] = '/';
                syn->s3.XoXoXoXo[3] = '/';
            }
        } else {
            // The Other regs
            if (s->ival < 10) {
                snprintf(syn->s3.E, sizeof(syn->s3.E), "%d", abs(s->ival) % 10);
            } else if (s->ival < 20) {
                snprintf(syn->s3.E1, sizeof(syn->s3.E1), "%d", s->ival % 10);
            }
        }
        syn->mask |= SYNOP_SEC3;
        break;

    case 66: // 0 20 066 . Max diameter of hailstones
        s->SnSn = 0; // A new group of 3 02 066 starts here
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        // Region I, and Region VI with 3 02 066 (B/C1, TM 307086)
        if ((syn->s0.A1[0] == '1' || syn->s0.A1[0] == '6') && syn->s3.d9.n < SYNOP_NMISC) {
            m_to_RR(syn->s3.d9.misc[syn->s3.d9.n].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n].spsp), s->val);
            strcpy(syn->s3.d9.misc[syn->s3.d9.n].SpSp, "932");
            s->SnSn = 932;
            // here we increase counter
            syn->s3.d9.n++;
            syn->mask |= SYNOP_SEC3;
        }
        break;

    case 67: // 0 20 067 . Diameter of deposit
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        // RR of the group 934RR-937RR just set by 0 20 021, not of any other last group
        if (s->SnSn >= 934 && s->SnSn <= 937) {
            m_to_RR(syn->s3.d9.misc[syn->s3.d9.n - 1].spsp, sizeof(syn->s3.d9.misc[syn->s3.d9.n - 1].spsp), s->val);
            syn->mask |= SYNOP_SEC3;
        }
        break;

    case 101: // 0 20 101. Locust (acridian) name
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "1") == 0) // Only for Region I
        {
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.R8[0][0] = aux[0]; // Ln
                syn->mask |= (SYNOP_SEC3 | SYNOP_SEC3_8);
            }
        }
        break;

    case 102: // 0 20 102. Locust (maturity) color
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "1") == 0) // Only for Region I
        {
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.R8[0][1] = aux[0]; // Lc
                syn->mask |= (SYNOP_SEC3 | SYNOP_SEC3_8);
            }
        }
        break;

    case 103: // 0 20 103. Stage of development of locusts
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "1") == 0) // Only for Region I
        {
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.R8[0][2] = aux[0]; // Ld
                syn->mask |= (SYNOP_SEC3 | SYNOP_SEC3_8);
            }
        }
        break;

    case 104: // 0 20 104. Organization state of swarm or band of locusts
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "1") == 0) // Only for Region I
        {
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.R8[0][3] = aux[0]; // Lg
                syn->mask |= (SYNOP_SEC3 | SYNOP_SEC3_8);
            }
        }
        break;

    case 105: // 0 20 105. Size of swarm or band of locusts and duration of
        // passage of swarm
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "1") == 0) // Only for Region I
        {
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.R8[1][0] = aux[0]; // Sl
                syn->mask |= (SYNOP_SEC3 | SYNOP_SEC3_8);
            }
        }
        break;

    case 106: // 0 20 106. Locust population density
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "1") == 0) // Only for Region I
        {
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.R8[1][1] = aux[0]; // dl
                syn->mask |= (SYNOP_SEC3 | SYNOP_SEC3_8);
            }
        }
        break;

    case 107: // 0 20 107. Direction of movements of locust swarm
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "1") == 0) // Only for Region I
        {
            if (s->ival < 10) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.R8[1][1] = aux[0]; // Dl
                syn->mask |= (SYNOP_SEC3 | SYNOP_SEC3_8);
            }
        }
        break;

    case 108: // 0 20 108. Extent of vegetation
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (strcmp(syn->s0.A1, "1") == 0) // Only for Region I
        {
            if (s->ival < 8) {
                snprintf(aux, sizeof(aux), "%d", s->ival);
                syn->s3.R8[1][1] = aux[0]; // Dl
                syn->mask |= (SYNOP_SEC3 | SYNOP_SEC3_8);
            }
        }
        break;

    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "syn_parse_x20()", "Descriptor not parsed");
        break;
    }

    // check about h
    if (syn->s1.h[0] == '/' && syn->s1.N[0] == '0') {
        syn->s1.h[0] = '9';
    }

    return 0;
}

/*!
  \fn int buoy_parse_x20 ( const struct buoy_chunks *b, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 20 (observed phenomena)
  \param [in] b Pointer to struct \ref buoy_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int buoy_parse_x20(const struct buoy_chunks* b, struct bufr2tac_subset_state* s)
{
    if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
        return 0;
    }

    if (b == NULL) {
        return 1;
    }

    switch (s->a->desc.y) {
    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "buoy_parse_x20()", "Descriptor not parsed");
        break;
    }
    return 0;
}

/*!
  \fn int temp_parse_x20 ( struct temp_chunks *t, struct bufr2tac_subset_state *s )
  \brief Parse a expanded descriptor with X = 20 (observed phenomena)
  \param [in,out] t Pointer to struct \ref temp_chunks where to set the results
  \param [in,out] s Pointer to struct \ref bufr2tac_subset_state where is stored needed information in sequential analysis
  \return 0 if success, 1 if problems when processing. If a descriptor is not processed returns 0 anyway
*/
int temp_parse_x20(struct temp_chunks* t, struct bufr2tac_subset_state* s)
{

    switch (s->a->desc.y) {
    case 11: // 0 20 011 . Cloud amount
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (s->ival <= 8) {
            snprintf(t->b.s8.Nh, sizeof(t->b.s8.Nh), "%1d", abs(s->ival) % 10);
        } else if (s->ival == 9) {
            snprintf(t->b.s8.Nh, sizeof(t->b.s8.Nh), "9");
        } else {
            // 10 (sky partially obscured), 11-13 (scattered, broken, few), 14 and 15 have no figure in code table 2700
            snprintf(t->b.s8.Nh, sizeof(t->b.s8.Nh), "/");
        }
        t->b.mask |= TEMP_SEC_8;
        break;

    case 12: // 0 20 012 . Cloud type
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        if (s->ival >= 10 && s->ival < 20) {
            snprintf(t->b.s8.Ch, sizeof(t->b.s8.Ch), "%1d", s->ival % 10);
        } else if (s->ival >= 20 && s->ival < 30) {
            snprintf(t->b.s8.Cm, sizeof(t->b.s8.Cm), "%1d", s->ival % 10);
        } else if (s->ival >= 30 && s->ival < 40) {
            snprintf(t->b.s8.Cl, sizeof(t->b.s8.Cl), "%1d", s->ival % 10);
        } else if (s->ival == 59) {
            snprintf(t->b.s8.Nh, sizeof(t->b.s8.Nh), "/");
        } else if (s->ival == 60) {
            snprintf(t->b.s8.Ch, sizeof(t->b.s8.Ch), "/");
        } else if (s->ival == 61) {
            snprintf(t->b.s8.Cm, sizeof(t->b.s8.Cm), "/");
        } else if (s->ival == 62) {
            snprintf(t->b.s8.Cl, sizeof(t->b.s8.Cl), "/");
        }
        t->b.mask |= TEMP_SEC_8;
        break;

    case 13: // 0 20 013 . Height of base of cloud
        if (s->a->mask & DESCRIPTOR_VALUE_MISSING) {
            return 0;
        }
        m_to_h(t->b.s8.h, sizeof(t->b.s8.h), s->val);
        break;

    default:
        if ( (s->a->mask & DESCRIPTOR_VALUE_MISSING) == 0)
            bufr2tac_set_error(s, 0, "temp_parse_x20()", "Descriptor not parsed");
        break;
    }
    return 0;
}
