// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#include "test_harness.h"

#include "util/languages.h"

int main(void)
{
    CHECK(language_from_code("en") == LANG_EN);
    CHECK(language_from_code("de") == LANG_DE);
    CHECK(language_from_code("es") == LANG_ES);
    CHECK(language_from_code(NULL) == LANG_UNKNOWN);
    CHECK(language_from_code("english") == LANG_UNKNOWN);
    CHECK(language_from_code("zz") == LANG_UNKNOWN);

    CHECK_STREQ(language_name(LANG_EN), "English");
    CHECK_STREQ(language_name(LANG_DE), "German");
    CHECK_STREQ(language_name(LANG_UNKNOWN), "Unknown");

    return test_summary("unit/languages");
}
