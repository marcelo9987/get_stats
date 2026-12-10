// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#pragma once

#include <stdio.h>
#include <string.h>

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond)                                                         \
    do                                                                      \
    {                                                                       \
        if (cond)                                                           \
        {                                                                   \
            g_passed++;                                                     \
        }                                                                   \
        else                                                                \
        {                                                                   \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failed++;                                                     \
        }                                                                   \
    } while (0)

#define CHECK_STREQ(actual, expected)                                          \
    do                                                                         \
    {                                                                          \
        const char *_actual   = (actual);                                     \
        const char *_expected = (expected);                                   \
        if (_actual != NULL && _expected != NULL &&                           \
            strcmp(_actual, _expected) == 0)                                  \
        {                                                                      \
            g_passed++;                                                        \
        }                                                                      \
        else                                                                   \
        {                                                                      \
            fprintf(stderr,                                                    \
                    "FAIL %s:%d: got \"%s\", expected \"%s\"\n",               \
                    __FILE__,                                                  \
                    __LINE__,                                                  \
                    _actual != NULL ? _actual : "(null)",                      \
                    _expected != NULL ? _expected : "(null)");                 \
            g_failed++;                                                        \
        }                                                                      \
    } while (0)

static int test_summary(const char *suite)
{
    fprintf(stdout, "%s: %d passed, %d failed\n", suite, g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
