/*
   languages.c - Language utilities for getStats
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

// languages.c

#include "languages.h"

#include <string.h>


const static struct
{
    Language    language;
    const char *name;
    const char *code;
} conversion_table[] = // if you add a new language, make sure to update the Language enum in languages.h accordingly
{
    {.language = LANG_AA, .name = "Afar", .code = "aa"},
    {.language = LANG_AB, .name = "Abkhazian", .code = "ab"},
    {.language = LANG_AF, .name = "Afrikaans", .code = "af"},
    {.language = LANG_AK, .name = "Akan", .code = "ak"},
    {.language = LANG_AM, .name = "Amharic", .code = "am"},
    {.language = LANG_AR, .name = "Arabic", .code = "ar"},
    {.language = LANG_AN, .name = "Aragonese", .code = "an"},
    {.language = LANG_AS, .name = "Assamese", .code = "as"},
    {.language = LANG_AV, .name = "Avaric", .code = "av"},
    {.language = LANG_AE, .name = "Avestan", .code = "ae"},
    {.language = LANG_AY, .name = "Aymara", .code = "ay"},
    {.language = LANG_AZ, .name = "Azerbaijani", .code = "az"},
    {.language = LANG_BA, .name = "Bashkir", .code = "ba"},
    {.language = LANG_BM, .name = "Bambara", .code = "bm"},
    {.language = LANG_BE, .name = "Belarusian", .code = "be"},
    {.language = LANG_BN, .name = "Bangla", .code = "bn"},
    {.language = LANG_BI, .name = "Bislama", .code = "bi"},
    {.language = LANG_BO, .name = "Tibetan", .code = "bo"},
    {.language = LANG_BS, .name = "Bosnian", .code = "bs"},
    {.language = LANG_BR, .name = "Breton", .code = "br"},
    {.language = LANG_BG, .name = "Bulgarian", .code = "bg"},
    {.language = LANG_CA, .name = "Catalan", .code = "ca"},
    {.language = LANG_CS, .name = "Czech", .code = "cs"},
    {.language = LANG_CH, .name = "Chamorro", .code = "ch"},
    {.language = LANG_CE, .name = "Chechen", .code = "ce"},
    {.language = LANG_CU, .name = "Church Slavic", .code = "cu"},
    {.language = LANG_CV, .name = "Chuvash", .code = "cv"},
    {.language = LANG_KW, .name = "Cornish", .code = "kw"},
    {.language = LANG_CO, .name = "Corsican", .code = "co"},
    {.language = LANG_CR, .name = "Cree", .code = "cr"},
    {.language = LANG_CY, .name = "Welsh", .code = "cy"},
    {.language = LANG_DA, .name = "Danish", .code = "da"},
    {.language = LANG_DE, .name = "German", .code = "de"},
    {.language = LANG_DV, .name = "Divehi", .code = "dv"},
    {.language = LANG_DZ, .name = "Dzongkha", .code = "dz"},
    {.language = LANG_EL, .name = "Greek", .code = "el"},
    {.language = LANG_EN, .name = "English", .code = "en"},
    {.language = LANG_EO, .name = "Esperanto", .code = "eo"},
    {.language = LANG_ET, .name = "Estonian", .code = "et"},
    {.language = LANG_EU, .name = "Basque", .code = "eu"},
    {.language = LANG_EE, .name = "Ewe", .code = "ee"},
    {.language = LANG_FO, .name = "Faroese", .code = "fo"},
    {.language = LANG_FA, .name = "Persian", .code = "fa"},
    {.language = LANG_FJ, .name = "Fijian", .code = "fj"},
    {.language = LANG_FI, .name = "Finnish", .code = "fi"},
    {.language = LANG_FR, .name = "French", .code = "fr"},
    {.language = LANG_FY, .name = "Western Frisian", .code = "fy"},
    {.language = LANG_FF, .name = "Fula", .code = "ff"},
    {.language = LANG_GD, .name = "Scottish Gaelic", .code = "gd"},
    {.language = LANG_GA, .name = "Irish", .code = "ga"},
    {.language = LANG_GL, .name = "Galician", .code = "gl"},
    {.language = LANG_GV, .name = "Manx", .code = "gv"},
    {.language = LANG_GN, .name = "Guarani", .code = "gn"},
    {.language = LANG_GU, .name = "Gujarati", .code = "gu"},
    {.language = LANG_HT, .name = "Haitian Creole", .code = "ht"},
    {.language = LANG_HA, .name = "Hausa", .code = "ha"},
    {.language = LANG_SH, .name = "Serbian (Latin)", .code = "sh"},
    {.language = LANG_HE, .name = "Hebrew", .code = "he"},
    {.language = LANG_HZ, .name = "Herero", .code = "hz"},
    {.language = LANG_HI, .name = "Hindi", .code = "hi"},
    {.language = LANG_HO, .name = "Hiri Motu", .code = "ho"},
    {.language = LANG_HR, .name = "Croatian", .code = "hr"},
    {.language = LANG_HU, .name = "Hungarian", .code = "hu"},
    {.language = LANG_HY, .name = "Armenian", .code = "hy"},
    {.language = LANG_IG, .name = "Igbo", .code = "ig"},
    {.language = LANG_IO, .name = "Ido", .code = "io"},
    {.language = LANG_II, .name = "Sichuan Yi", .code = "ii"},
    {.language = LANG_IU, .name = "Inuktitut", .code = "iu"},
    {.language = LANG_IE, .name = "Interlingue", .code = "ie"},
    {.language = LANG_IA, .name = "Interlingua", .code = "ia"},
    {.language = LANG_ID, .name = "Indonesian", .code = "id"},
    {.language = LANG_IK, .name = "Inupiaq", .code = "ik"},
    {.language = LANG_IS, .name = "Icelandic", .code = "is"},
    {.language = LANG_IT, .name = "Italian", .code = "it"},
    {.language = LANG_JV, .name = "Javanese", .code = "jv"},
    {.language = LANG_JA, .name = "Japanese", .code = "ja"},
    {.language = LANG_KL, .name = "Kalaallisut", .code = "kl"},
    {.language = LANG_KN, .name = "Kannada", .code = "kn"},
    {.language = LANG_KS, .name = "Kashmiri", .code = "ks"},
    {.language = LANG_KA, .name = "Georgian", .code = "ka"},
    {.language = LANG_KR, .name = "Kanuri", .code = "kr"},
    {.language = LANG_KK, .name = "Kazakh", .code = "kk"},
    {.language = LANG_KM, .name = "Khmer", .code = "km"},
    {.language = LANG_KI, .name = "Kikuyu", .code = "ki"},
    {.language = LANG_RW, .name = "Kinyarwanda", .code = "rw"},
    {.language = LANG_KY, .name = "Kyrgyz", .code = "ky"},
    {.language = LANG_KV, .name = "Komi", .code = "kv"},
    {.language = LANG_KG, .name = "Kongo", .code = "kg"},
    {.language = LANG_KO, .name = "Korean", .code = "ko"},
    {.language = LANG_KJ, .name = "Kuanyama", .code = "kj"},
    {.language = LANG_KU, .name = "Kurdish", .code = "ku"},
    {.language = LANG_LO, .name = "Lao", .code = "lo"},
    {.language = LANG_LA, .name = "Latin", .code = "la"},
    {.language = LANG_LV, .name = "Latvian", .code = "lv"},
    {.language = LANG_LI, .name = "Limburgish", .code = "li"},
    {.language = LANG_LN, .name = "Lingala", .code = "ln"},
    {.language = LANG_LT, .name = "Lithuanian", .code = "lt"},
    {.language = LANG_LB, .name = "Luxembourgish", .code = "lb"},
    {.language = LANG_LU, .name = "Luba-Katanga", .code = "lu"},
    {.language = LANG_LG, .name = "Ganda", .code = "lg"},
    {.language = LANG_MH, .name = "Marshallese", .code = "mh"},
    {.language = LANG_ML, .name = "Malayalam", .code = "ml"},
    {.language = LANG_MR, .name = "Marathi", .code = "mr"},
    {.language = LANG_MK, .name = "Macedonian", .code = "mk"},
    {.language = LANG_MG, .name = "Malagasy", .code = "mg"},
    {.language = LANG_MT, .name = "Maltese", .code = "mt"},
    {.language = LANG_MN, .name = "Mongolian", .code = "mn"},
    {.language = LANG_MI, .name = "Māori", .code = "mi"},
    {.language = LANG_MS, .name = "Malay", .code = "ms"},
    {.language = LANG_MY, .name = "Burmese", .code = "my"},
    {.language = LANG_NA, .name = "Nauru", .code = "na"},
    {.language = LANG_NV, .name = "Navajo", .code = "nv"},
    {.language = LANG_NR, .name = "South Ndebele", .code = "nr"},
    {.language = LANG_ND, .name = "North Ndebele", .code = "nd"},
    {.language = LANG_NG, .name = "Ndonga", .code = "ng"},
    {.language = LANG_NE, .name = "Nepali", .code = "ne"},
    {.language = LANG_NL, .name = "Dutch", .code = "nl"},
    {.language = LANG_NN, .name = "Norwegian Nynorsk", .code = "nn"},
    {.language = LANG_NB, .name = "Norwegian Bokmål", .code = "nb"},
    {.language = LANG_NO, .name = "Norwegian", .code = "no"},
    {.language = LANG_NY, .name = "Nyanja", .code = "ny"},
    {.language = LANG_OC, .name = "Occitan", .code = "oc"},
    {.language = LANG_OJ, .name = "Ojibwa", .code = "oj"},
    {.language = LANG_OR, .name = "Odia", .code = "or"},
    {.language = LANG_OM, .name = "Oromo", .code = "om"},
    {.language = LANG_OS, .name = "Ossetic", .code = "os"},
    {.language = LANG_PA, .name = "Punjabi", .code = "pa"},
    {.language = LANG_PI, .name = "Pali", .code = "pi"},
    {.language = LANG_PL, .name = "Polish", .code = "pl"},
    {.language = LANG_PT, .name = "Portuguese", .code = "pt"},
    {.language = LANG_PS, .name = "Pashto", .code = "ps"},
    {.language = LANG_QU, .name = "Quechua", .code = "qu"},
    {.language = LANG_RM, .name = "Romansh", .code = "rm"},
    {.language = LANG_RO, .name = "Romanian", .code = "ro"},
    {.language = LANG_RN, .name = "Rundi", .code = "rn"},
    {.language = LANG_RU, .name = "Russian", .code = "ru"},
    {.language = LANG_SG, .name = "Sango", .code = "sg"},
    {.language = LANG_SA, .name = "Sanskrit", .code = "sa"},
    {.language = LANG_SI, .name = "Sinhala", .code = "si"},
    {.language = LANG_SK, .name = "Slovak", .code = "sk"},
    {.language = LANG_SL, .name = "Slovenian", .code = "sl"},
    {.language = LANG_SE, .name = "Northern Sami", .code = "se"},
    {.language = LANG_SM, .name = "Samoan", .code = "sm"},
    {.language = LANG_SN, .name = "Shona", .code = "sn"},
    {.language = LANG_SD, .name = "Sindhi", .code = "sd"},
    {.language = LANG_SO, .name = "Somali", .code = "so"},
    {.language = LANG_ST, .name = "Southern Sotho", .code = "st"},
    {.language = LANG_ES, .name = "Spanish", .code = "es"},
    {.language = LANG_SQ, .name = "Albanian", .code = "sq"},
    {.language = LANG_SC, .name = "Sardinian", .code = "sc"},
    {.language = LANG_SR, .name = "Serbian", .code = "sr"},
    {.language = LANG_SS, .name = "Swati", .code = "ss"},
    {.language = LANG_SU, .name = "Sundanese", .code = "su"},
    {.language = LANG_SW, .name = "Swahili", .code = "sw"},
    {.language = LANG_SV, .name = "Swedish", .code = "sv"},
    {.language = LANG_TY, .name = "Tahitian", .code = "ty"},
    {.language = LANG_TA, .name = "Tamil", .code = "ta"},
    {.language = LANG_TT, .name = "Tatar", .code = "tt"},
    {.language = LANG_TE, .name = "Telugu", .code = "te"},
    {.language = LANG_TG, .name = "Tajik", .code = "tg"},
    {.language = LANG_TL, .name = "Filipino", .code = "tl"},
    {.language = LANG_TH, .name = "Thai", .code = "th"},
    {.language = LANG_TI, .name = "Tigrinya", .code = "ti"},
    {.language = LANG_TO, .name = "Tongan", .code = "to"},
    {.language = LANG_TN, .name = "Tswana", .code = "tn"},
    {.language = LANG_TS, .name = "Tsonga", .code = "ts"},
    {.language = LANG_TK, .name = "Turkmen", .code = "tk"},
    {.language = LANG_TR, .name = "Turkish", .code = "tr"},
    {.language = LANG_TW, .name = "Akan", .code = "tw"},
    {.language = LANG_UG, .name = "Uyghur", .code = "ug"},
    {.language = LANG_UK, .name = "Ukrainian", .code = "uk"},
    {.language = LANG_UR, .name = "Urdu", .code = "ur"},
    {.language = LANG_UZ, .name = "Uzbek", .code = "uz"},
    {.language = LANG_VE, .name = "Venda", .code = "ve"},
    {.language = LANG_VI, .name = "Vietnamese", .code = "vi"},
    {.language = LANG_VO, .name = "Volapük", .code = "vo"},
    {.language = LANG_WA, .name = "Walloon", .code = "wa"},
    {.language = LANG_WO, .name = "Wolof", .code = "wo"},
    {.language = LANG_XH, .name = "Xhosa", .code = "xh"},
    {.language = LANG_YI, .name = "Yiddish", .code = "yi"},
    {.language = LANG_YO, .name = "Yoruba", .code = "yo"},
    {.language = LANG_ZA, .name = "Zhuang", .code = "za"},
    {.language = LANG_ZH, .name = "Chinese", .code = "zh"},
    {.language = LANG_ZU, .name = "Zulu", .code = "zu"},
};

const char *language_name(const Language lang)
{
    if (lang < 0 || lang >= LANG_COUNT)
    {
        return "Unknown";
    }

    return conversion_table[lang].name;
}

Language language_from_code(const char *code)
{
    if (code == NULL || strlen(code) > 2)
    {
        return LANG_UNKNOWN;
    }

    const size_t num_languages = LANG_COUNT;

    for (size_t i = 0; i < num_languages; i++)
    {
        if (strncmp(code, conversion_table[i].code, 2) == 0)
        {
            return conversion_table[i].language;
        }
    }

    return LANG_UNKNOWN;
}
