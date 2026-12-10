/***************************************************************************
 *   Copyright (C) 2004-2026 by Guillermo Ballester Valor                  *
 *   gbv@ogimet.com                                                        *
 *                                                                         *
 *   This file is part of bufr2synop                                       *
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
   \file metpilot.h
   \brief Main header file for FM 32 PILOT, FM 33 PILOT SHIP and FM 34 PILOT MOBIL reports

   A PILOT has four parts, as a TEMP, but only wind data:
   - Part A: section 1, section 2 (standard isobaric surfaces 850 to 100 hPa, groups 44nP1P1 or
     55nP1P1 followed by up to three ddfff) and section 3 (maximum wind, 77PmPmPm, 66PmPmPm,
     7HmHmHmHm or 6HmHmHmHm, or 77999 when there is none).
   - Part B: section 1 and section 4 (fixed regional and significant levels up to 100 hPa), with the
     altitudes either in geopotential units (groups 9tnu1u2u3, 1tnu1u2u3 or 8tnu1u2u3, each followed by
     up to three ddfff) or in pressure units (group 21212 followed by pairs nnPPP ddfff).
   - Part C: as Part A for the standard isobaric surfaces 70 to 10 hPa.
   - Part D: as Part B above 100 hPa.

   The data of the four parts are kept as strings ready to print, as in \ref mettemp.h. The vertical
   coordinate of the BUFR (pressure with template 3 09 050, height with 3 09 051) decides which groups
   are used.
*/
#ifndef METPILOT_H
#define METPILOT_H

#include "metcommon.h"

/*!
  \def PILOT_PART_A
  \brief mask bit meaning part A of PILOT report is solicited to or parsed with success
*/
#define PILOT_PART_A 1

/*!
  \def PILOT_PART_B
  \brief mask bit meaning part B of PILOT report is solicited to or parsed with success
*/
#define PILOT_PART_B 2

/*!
  \def PILOT_PART_C
  \brief mask bit meaning part C of PILOT report is solicited to or parsed with success
*/
#define PILOT_PART_C 4

/*!
  \def PILOT_PART_D
  \brief mask bit meaning part D of PILOT report is solicited to or parsed with success
*/
#define PILOT_PART_D 8

/*!
  \def PILOT_NIL
  \brief mask bit meaning a NIL report: the subset has station, date and time but no wind, and parts A
  and B are printed as "NIL"
*/
#define PILOT_NIL 16

/*!
  \def PILOT_SEC_1
  \brief mask bit meaning sec 1 of a part of PILOT report parsed with success
*/
#define PILOT_SEC_1 (1)

/*!
  \def PILOT_SEC_2
  \brief mask bit meaning sec 2 (standard isobaric surfaces) of a part A or C parsed with success
*/
#define PILOT_SEC_2 (2)

/*!
  \def PILOT_SEC_3
  \brief mask bit meaning sec 3 (maximum wind) of a part A or C parsed with success
*/
#define PILOT_SEC_3 (4)

/*!
  \def PILOT_SEC_4
  \brief mask bit meaning sec 4 (fixed regional and significant levels) of a part B or D parsed with success
*/
#define PILOT_SEC_4 (8)

/*!
  \def PILOT_NSTAND_MAX
  \brief Maximum number of standard levels in a part A or C of a PILOT report
*/
#define PILOT_NSTAND_MAX (16)

/*!
  \def PILOT_NMAXWIND_MAX
  \brief Maximum number of maximum wind levels in a part A or C of a PILOT report
*/
#define PILOT_NMAXWIND_MAX (16)

/*!
  \def PILOT_NMAX_POINTS
  \brief Maximum number of fixed regional and significant levels in a part B or D of a PILOT report
*/
#define PILOT_NMAX_POINTS (256)

/*!
  \struct pilot_sec1
  \brief Section 1 of any part of a PILOT report (the same groups in the four parts)
*/
struct pilot_sec1 {
    char MiMi[4]; /*!< MiMi item. PP (PILOT), QQ (PILOT SHIP) or EE (PILOT MOBIL). (Code table 2582) */
    char MjMj[4]; /*!< MjMj item. AA, BB, CC or DD. (Code table 2582) */
    char A1[2]; /*!< A1 item. WMO region */
    char bw[2]; /*!< bw item. WMO subregion */
    char D_D[10]; /*!< Ship signal or mobile land station identifier */
    char YYGG[8]; /*!< Day and hour (UTC) of observation. Winds are in m/s, so 50 is not added to the day */
    char a4[2]; /*!< Type of measuring equipment used. (Code table 0265) */
    char II[4]; /*!< Block number of a fixed land station */
    char iii[4]; /*!< Station number of a fixed land station */
    char Reg[4]; /*!< WMO region 'I','II','III', 'IV', 'V', ... */
    char IIIII[10]; /*!< Ship index name */
    char LaLaLa[4]; /*!< Latitude in degree tenths */
    char Qc[2]; /*!< Quadrant of the globe. (Code table 3333) */
    char LoLoLoLo[6]; /*!< Longitude in degree tenths */
    char MMM[4]; /*!< Number of Marsden square (Code table 2590) */
    char Ula[2]; /*!< Unit digit in the reported latitude */
    char Ulo[2]; /*!< Unit digit in the reported longitude */
    char h0h0h0h0[6]; /*!< Elevation of a mobile land station */
    char im[2]; /*!< Indicator for units of elevation, and confidence factor for accuracy of elevation. (Code table 1845) */
};

/*!
  \struct pilot_std_level_data
  \brief Wind at a standard isobaric surface, section 2 of parts A and C
*/
struct pilot_std_level_data {
    char PnPn[4]; /*!< Standard surface. Tens of hPa in Part A (85 = 850 hPa, 10 = 100 hPa), whole hPa in Part C */
    char ind[4]; /*!< "44" if the level was located by pressure, "55" if by an altitude approximating it */
    char dndnfnfnfn[8]; /*!< True wind direction (tens of degree) and speed (m/s), "/////" if missing */
};

/*!
  \struct pilot_ac_sec2
  \brief Section 2 of parts A and C of a PILOT report
*/
struct pilot_ac_sec2 {
    size_t n; /*!< Current number of standard levels */
    struct pilot_std_level_data std[PILOT_NSTAND_MAX]; /*!< Standard levels, in ascending order of altitude */
};

/*!
  \struct pilot_max_wind_data
  \brief A maximum wind level, section 3 of parts A and C

  When the vertical coordinate is pressure, the first group is 77PmPmPm, or 66PmPmPm if the greatest
  wind of the whole sounding is at its top (Regulations 32.2.3.4.1 and 32.2.3.4.3). When it is height,
  the first group is 7HmHmHmHm or 6HmHmHmHm (32.2.3.4.2 and 32.2.3.4.4).
*/
struct pilot_max_wind_data {
    char ind[4]; /*!< Indicator figures: "77" or "66" before PmPmPm, "7" or "6" before HmHmHmHm */
    char PmPmPm[4]; /*!< Pressure in whole hPa (Part A) or tenths of hPa (Part C). Empty if given by height */
    char HmHmHmHm[6]; /*!< Altitude in tens of standard geopotential metres. Empty if given by pressure */
    char dmdmfmfmfm[8]; /*!< True direction (tens of degree) and speed (m/s) of the maximum wind */
    char vbvb[4]; /*!< Absolute vertical wind shear in the layer 1 km below, m/s. Empty if not known */
    char vava[4]; /*!< Absolute vertical wind shear in the layer 1 km above, m/s. Empty if not known */
};

/*!
  \struct pilot_ac_sec3
  \brief Section 3 of parts A and C of a PILOT report
*/
struct pilot_ac_sec3 {
    size_t n; /*!< Current number of maximum wind levels. If 0 the section is 77999 */
    struct pilot_max_wind_data windx[PILOT_NMAXWIND_MAX]; /*!< Maximum wind levels, greatest speed first */
};

/*!
  \struct pilot_wind_point
  \brief Wind at a fixed regional or significant level, section 4 of parts B and D

  With height as the vertical coordinate a level is given by an indicator figure (9, 1 or 8), the tens
  figure tn and the units figure u of its altitude in units of 300 m (9), 300 m over 30 000 m (1) or
  500 m (8). The printer joins up to three consecutive levels with the same indicator and tn in one
  group 9tnu1u2u3. The station level has u = "/" (Regulation 32.3.1.3.3).

  With pressure as the vertical coordinate a level is given by nnPPP after the group 21212.
*/
struct pilot_wind_point {
    char ind[2]; /*!< Height levels: indicator figure 9, 1 or 8 */
    char tn[2]; /*!< Height levels: tens figure of the altitude in units */
    char u[2]; /*!< Height levels: units figure of the altitude in units, "/" for the station level */
    char nini[4]; /*!< Pressure levels: nn, "00" for the surface and 11, 22, ... 99, 11 ... after it */
    char PnPnPn[4]; /*!< Pressure levels: whole hPa omitting thousands (Part B) or tenths of hPa (Part D) */
    char dndnfnfnfn[8]; /*!< True wind direction (tens of degree) and speed (m/s), "/////" if missing */
};

/*!
  \struct pilot_bd_sec4
  \brief Section 4 of parts B and D of a PILOT report
*/
struct pilot_bd_sec4 {
    int by_pressure; /*!< 1 if the levels are given in pressure units (21212 nnPPP), 0 if in geopotential units */
    size_t n; /*!< Current number of levels */
    struct pilot_wind_point wd[PILOT_NMAX_POINTS]; /*!< Levels in ascending order of altitude */
};

/*!
  \struct pilot_a
  \brief Part A of a PILOT report
*/
struct pilot_a {
    int mask; /*!< Bits PILOT_SEC_* of the parsed sections */
    struct report_date_ext e; /*!< Date and time of launch, not in WMO code */
    struct pilot_sec1 s1; /*!< Section 1 */
    struct pilot_ac_sec2 s2; /*!< Section 2, standard isobaric surfaces */
    struct pilot_ac_sec3 s3; /*!< Section 3, maximum wind */
};

/*!
  \struct pilot_b
  \brief Part B of a PILOT report
*/
struct pilot_b {
    int mask; /*!< Bits PILOT_SEC_* of the parsed sections */
    struct report_date_ext e; /*!< Date and time of launch, not in WMO code */
    struct pilot_sec1 s1; /*!< Section 1 */
    struct pilot_bd_sec4 s4; /*!< Section 4, fixed regional and significant levels */
};

/*!
  \struct pilot_c
  \brief Part C of a PILOT report
*/
struct pilot_c {
    int mask; /*!< Bits PILOT_SEC_* of the parsed sections */
    struct report_date_ext e; /*!< Date and time of launch, not in WMO code */
    struct pilot_sec1 s1; /*!< Section 1 */
    struct pilot_ac_sec2 s2; /*!< Section 2, standard isobaric surfaces */
    struct pilot_ac_sec3 s3; /*!< Section 3, maximum wind */
};

/*!
  \struct pilot_d
  \brief Part D of a PILOT report
*/
struct pilot_d {
    int mask; /*!< Bits PILOT_SEC_* of the parsed sections */
    struct report_date_ext e; /*!< Date and time of launch, not in WMO code */
    struct pilot_sec1 s1; /*!< Section 1 */
    struct pilot_bd_sec4 s4; /*!< Section 4, fixed regional and significant levels */
};

/*!
  \struct pilot_chunks
  \brief The whole PILOT report
*/
struct pilot_chunks {
    int mask; /*!< Bits PILOT_PART_* of the parsed parts, and PILOT_NIL for a NIL report */
    int by_height; /*!< 1 if the BUFR gives height as the vertical coordinate (3 09 051), 0 if pressure (3 09 050) */
    struct met_datetime t; /*!< Nominal report date and time (launch time rounded to the hour) */
    struct wigos_id wid; /*!< WIGOS identifier, if any */
    struct pilot_a a; /*!< Part A */
    struct pilot_b b; /*!< Part B */
    struct pilot_c c; /*!< Part C */
    struct pilot_d d; /*!< Part D */
};

#endif
