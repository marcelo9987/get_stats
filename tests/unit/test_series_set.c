// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#define _POSIX_C_SOURCE 200809L

#include "test_harness.h"

#include <stdlib.h>
#include <unistd.h>

#include "config/series_set.h"

/* Writes contents to a new temporary file; returns its path (static buffer). */
static const char *write_temp(const char *contents)
{
    static char path[64];
    FILE *file;
    int fd;

    snprintf(path, sizeof path, "/tmp/get_stats_series_XXXXXX");
    fd = mkstemp(path);
    if (fd < 0)
    {
        return NULL;
    }
    file = fdopen(fd, "w");
    if (file == NULL)
    {
        close(fd);
        return NULL;
    }
    fputs(contents, file);
    fclose(file);
    return path;
}

static void test_matching_ignores_year_and_case(void)
{
    SERIES_SET *set = series_set_create();

    CHECK(set != NULL);
    CHECK(series_set_add(set, "sfscon") == 0);

    CHECK(series_set_contains(set, "sfscon-2026"));
    CHECK(series_set_contains(set, "SFSCON-2025"));
    CHECK(series_set_contains(set, "  sfscon-2026 "));
    CHECK(series_set_contains(set, "sfscon"));

    /* Only a trailing "-YYYY" is removed: no prefix matching */
    CHECK(!series_set_contains(set, "sfscon-extra-2026"));
    CHECK(!series_set_contains(set, "sfscon2026"));
    CHECK(!series_set_contains(set, "sfscon-26"));
    CHECK(!series_set_contains(set, "one-shot-2026"));
    CHECK(!series_set_contains(set, ""));
    CHECK(!series_set_contains(set, NULL));
    CHECK(!series_set_contains(NULL, "sfscon-2026"));

    series_set_destroy(set);
    series_set_destroy(NULL);
}

static void test_names_in_the_list_are_normalized(void)
{
    SERIES_SET *set = series_set_create();

    CHECK(series_set_add(set, "  LibrePlanet-2024 ") == 0);
    CHECK(series_set_add(set, "libreplanet") == 0);
    CHECK(series_set_add(set, "   ") == 0);
    CHECK(series_set_add(set, "") == 0);
    CHECK(series_set_add(set, NULL) == -1);
    CHECK(series_set_add(NULL, "x") == -1);

    /* Duplicates and blank names are not stored */
    CHECK(series_set_size(set) == 1);
    /* A year in the list does not pin the edition */
    CHECK(series_set_contains(set, "libreplanet-2026"));
    CHECK(series_set_size(NULL) == 0);

    series_set_destroy(set);
}

static void test_load_valid_file(void)
{
    SERIES_SET *set = NULL;
    const char *path = write_temp(
        "<?xml version=\"1.0\"?>\n"
        "<!-- comment -->\n"
        "<serieset>\n"
        "    <series>Table-Tenis-International</series>\n"
        "    <series> Cineuropa </series>\n"
        "    <series/>\n"
        "    <other>ignored</other>\n"
        "    <series>sfscon</series>\n"
        "</serieset>\n");

    CHECK(path != NULL);
    CHECK(series_set_load(path, &set) == SERIES_SET_OK);
    CHECK(set != NULL);
    CHECK(series_set_size(set) == 3);
    CHECK(series_set_contains(set, "table-tenis-international-2026"));
    CHECK(series_set_contains(set, "cineuropa-2025"));
    CHECK(series_set_contains(set, "sfscon-2026"));
    CHECK(!series_set_contains(set, "ignored"));

    series_set_destroy(set);
    unlink(path);
}

static void test_load_empty_serieset(void)
{
    SERIES_SET *set = NULL;
    const char *path = write_temp("<serieset/>");

    CHECK(series_set_load(path, &set) == SERIES_SET_OK);
    CHECK(set != NULL && series_set_size(set) == 0);
    CHECK(!series_set_contains(set, "sfscon-2026"));

    series_set_destroy(set);
    unlink(path);
}

static void test_load_errors(void)
{
    SERIES_SET *set = (SERIES_SET *) 1;
    const char *path;

    CHECK(series_set_load("/nonexistent/get_stats/groups.xml", &set) == SERIES_SET_MISSING);
    CHECK(set == NULL);
    CHECK(series_set_load(NULL, &set) == SERIES_SET_MISSING);
    CHECK(series_set_load("groups.xml", NULL) == SERIES_SET_INVALID);

    path = write_temp("<serieset><series>broken");
    set  = (SERIES_SET *) 1;
    CHECK(series_set_load(path, &set) == SERIES_SET_INVALID);
    CHECK(set == NULL);
    unlink(path);

    path = write_temp("<eventset><series>sfscon</series></eventset>");
    CHECK(series_set_load(path, &set) == SERIES_SET_INVALID);
    CHECK(set == NULL);
    unlink(path);
}

int main(void)
{
    test_matching_ignores_year_and_case();
    test_names_in_the_list_are_normalized();
    test_load_valid_file();
    test_load_empty_serieset();
    test_load_errors();
    return test_summary("unit/series_set");
}
