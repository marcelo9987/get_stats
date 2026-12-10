/*
   languages.h - Language utilities for get_stats
     Copyright (C) 2026  FSFE, Marcelo Fort Muñoz
     contact@fsfe.org, marcelo.fm@fsfe.org

     SPDX-License-Identifier: GPL-3.0-or-later
     SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.


     This program is free software: you can redistribute it and/or modify
     it under the terms of the GNU General Public License as published by
     the Free Software Foundation, either version 3 of the License, or
     (at your option) any later version.

     This program is distributed in the hope that it will be useful,
     but WITHOUT ANY WARRANTY; without even the implied warranty of
     MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
     GNU General Public License for more details.

     You should have received a copy of the GNU General Public License
     along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// languages.h

#pragma once

/**
 * Contains the list of all languages present.
 */
typedef enum
{
    LANG_AA,
    LANG_AB,
    LANG_AF,
    LANG_AK,
    LANG_AM,
    LANG_AR,
    LANG_AN,
    LANG_AS,
    LANG_AV,
    LANG_AE,
    LANG_AY,
    LANG_AZ,
    LANG_BA,
    LANG_BM,
    LANG_BE,
    LANG_BN,
    LANG_BI,
    LANG_BO,
    LANG_BS,
    LANG_BR,
    LANG_BG,
    LANG_CA,
    LANG_CS,
    LANG_CH,
    LANG_CE,
    LANG_CU,
    LANG_CV,
    LANG_KW,
    LANG_CO,
    LANG_CR,
    LANG_CY,
    LANG_DA,
    LANG_DE,
    LANG_DV,
    LANG_DZ,
    LANG_EL,
    LANG_EN,
    LANG_EO,
    LANG_ET,
    LANG_EU,
    LANG_EE,
    LANG_FO,
    LANG_FA,
    LANG_FJ,
    LANG_FI,
    LANG_FR,
    LANG_FY,
    LANG_FF,
    LANG_GD,
    LANG_GA,
    LANG_GL,
    LANG_GV,
    LANG_GN,
    LANG_GU,
    LANG_HT,
    LANG_HA,
    LANG_SH,
    LANG_HE,
    LANG_HZ,
    LANG_HI,
    LANG_HO,
    LANG_HR,
    LANG_HU,
    LANG_HY,
    LANG_IG,
    LANG_IO,
    LANG_II,
    LANG_IU,
    LANG_IE,
    LANG_IA,
    LANG_ID,
    LANG_IK,
    LANG_IS,
    LANG_IT,
    LANG_JV,
    LANG_JA,
    LANG_KL,
    LANG_KN,
    LANG_KS,
    LANG_KA,
    LANG_KR,
    LANG_KK,
    LANG_KM,
    LANG_KI,
    LANG_RW,
    LANG_KY,
    LANG_KV,
    LANG_KG,
    LANG_KO,
    LANG_KJ,
    LANG_KU,
    LANG_LO,
    LANG_LA,
    LANG_LV,
    LANG_LI,
    LANG_LN,
    LANG_LT,
    LANG_LB,
    LANG_LU,
    LANG_LG,
    LANG_MH,
    LANG_ML,
    LANG_MR,
    LANG_MK,
    LANG_MG,
    LANG_MT,
    LANG_MN,
    LANG_MI,
    LANG_MS,
    LANG_MY,
    LANG_NA,
    LANG_NV,
    LANG_NR,
    LANG_ND,
    LANG_NG,
    LANG_NE,
    LANG_NL,
    LANG_NN,
    LANG_NB,
    LANG_NO,
    LANG_NY,
    LANG_OC,
    LANG_OJ,
    LANG_OR,
    LANG_OM,
    LANG_OS,
    LANG_PA,
    LANG_PI,
    LANG_PL,
    LANG_PT,
    LANG_PS,
    LANG_QU,
    LANG_RM,
    LANG_RO,
    LANG_RN,
    LANG_RU,
    LANG_SG,
    LANG_SA,
    LANG_SI,
    LANG_SK,
    LANG_SL,
    LANG_SE,
    LANG_SM,
    LANG_SN,
    LANG_SD,
    LANG_SO,
    LANG_ST,
    LANG_ES,
    LANG_SQ,
    LANG_SC,
    LANG_SR,
    LANG_SS,
    LANG_SU,
    LANG_SW,
    LANG_SV,
    LANG_TY,
    LANG_TA,
    LANG_TT,
    LANG_TE,
    LANG_TG,
    LANG_TL,
    LANG_TH,
    LANG_TI,
    LANG_TO,
    LANG_TN,
    LANG_TS,
    LANG_TK,
    LANG_TR,
    LANG_TW,
    LANG_UG,
    LANG_UK,
    LANG_UR,
    LANG_UZ,
    LANG_VE,
    LANG_VI,
    LANG_VO,
    LANG_WA,
    LANG_WO,
    LANG_XH,
    LANG_YI,
    LANG_YO,
    LANG_ZA,
    LANG_ZH,
    LANG_ZU,

    LANG_COUNT,
    LANG_UNKNOWN
} Language;

/**
 * Get a language name string from a language enum.
 * @param lang language of which to get the name.
 * @return name of lang in a string or "Unknown" if lang is invalid.
 */
const char *language_name(Language lang);

/**
 * Get a language enum from a language code string.
 * @param code language code of which to get the language enum.
 * @return language enum corresponding to the code or LANG_UNKNOWN if code is invalid.
 */
Language language_from_code(const char *code);
