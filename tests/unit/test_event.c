// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#include "test_harness.h"

#include <stdio.h>
#include <stdlib.h>

#include "util/languages.h"
#include "types/basic/event.h"

static EVENT *sample_event(void)
{
    EVENT *event = event_create();
    const date when = {.year = 2026, .month = 3, .day = 15};
    const Language english = LANG_EN;

    event_set_identifier(event, "event-20260315-llw");
    event_set_date(event, &when);
    event_set_language(event, &english);
    event_set_series(event, "llw-2026");
    event_set_country(event, "Belgium");
    event_set_city(event, "Brussels");
    event_add_tag(event, "privacy");
    event_add_tag(event, "community");
    return event;
}

static void test_null_arguments(void)
{
    const date when = {.year = 2026, .month = 1, .day = 1};
    const Language english = LANG_EN;

    EVENT *created = event_create();
    CHECK(created != NULL);
    event_destroy(created);
    CHECK(event_set_identifier(NULL, "id") == 0);
    CHECK(event_set_date(NULL, &when) == 0);
    CHECK(event_set_language(NULL, &english) == 0);
    CHECK(event_set_series(NULL, "series") == 0);
    CHECK(event_set_country(NULL, "Belgium") == 0);
    CHECK(event_set_city(NULL, "Brussels") == 0);
    CHECK(event_add_tag(NULL, "privacy") == 0);
    CHECK(event_get_series(NULL) == NULL);
    CHECK(event_get_country(NULL) == NULL);
    CHECK(event_get_city(NULL) == NULL);
    CHECK(event_get_tag_count(NULL) == 0);
    CHECK(event_get_tag(NULL, 0) == NULL);
    CHECK(event_is_valid_date(NULL) == false);
    CHECK(event_print(NULL, stdout) == 0);

    date empty = event_get_date(NULL);
    CHECK(empty.year == 0 && empty.month == 0 && empty.day == 0);

    event_clear(NULL);
    event_destroy(NULL);
    CHECK(event_clone(NULL) == NULL);
}

static void test_fields_and_duplicate_tags(void)
{
    EVENT *event = sample_event();
    date when = event_get_date(event);

    CHECK(when.year == 2026 && when.month == 3 && when.day == 15);
    CHECK_STREQ(event_get_identifier(event), "event-20260315-llw");
    CHECK_STREQ(event_get_series(event), "llw-2026");
    CHECK_STREQ(event_get_country(event), "Belgium");
    CHECK_STREQ(event_get_city(event), "Brussels");
    CHECK(event_get_language(event) == LANG_EN);
    CHECK(event_is_valid_date(event));
    CHECK(event_get_tag_count(event) == 2);
    CHECK_STREQ(event_get_tag(event, 0), "privacy");
    CHECK_STREQ(event_get_tag(event, 1), "community");
    CHECK(event_get_tag(event, 2) == NULL);

    CHECK(event_add_tag(event, "privacy") == 1);
    CHECK(event_get_tag_count(event) == 2);
    CHECK(event_add_tag(event, NULL) == 0);

    event_destroy(event);
}

static void test_invalid_date(void)
{
    EVENT *event = event_create();
    const date broken = {.year = 2026, .month = 0, .day = 10};

    event_set_date(event, &broken);
    CHECK(event_is_valid_date(event) == false);

    event_destroy(event);
}

static void test_clone_is_independent(void)
{
    EVENT *event = sample_event();
    EVENT *copy = event_clone(event);

    CHECK(copy != NULL);
    CHECK(copy != event);
    CHECK_STREQ(event_get_series(copy), "llw-2026");
    CHECK(event_get_tag_count(copy) == 2);

    event_set_series(event, "other-2026");
    event_add_tag(event, "campaign");

    CHECK_STREQ(event_get_series(copy), "llw-2026");
    CHECK(event_get_tag_count(copy) == 2);
    CHECK_STREQ(event_get_series(event), "other-2026");

    event_destroy(copy);
    event_destroy(event);
}

static void test_clone_requires_mandatory_fields(void)
{
    EVENT *event = event_create();
    const date when = {.year = 2026, .month = 6, .day = 1};
    const Language english = LANG_EN;

    event_set_date(event, &when);
    event_set_language(event, &english);
    CHECK(event_clone(event) == NULL);

    /* Series, country and city are optional (old event files lack them) */
    event_set_identifier(event, "event-20260601-summit");
    EVENT *copy = event_clone(event);
    CHECK(copy != NULL);
    CHECK(event_get_series(copy) == NULL);
    CHECK(event_get_country(copy) == NULL);
    CHECK(event_get_city(copy) == NULL);

    event_destroy(copy);
    event_destroy(event);
}

static void test_print_includes_place_and_tags(void)
{
    EVENT *event = sample_event();
    FILE *output = tmpfile();
    char buffer[512];
    size_t read_count;

    CHECK(output != NULL);
    CHECK(event_print(event, output) == 1);
    rewind(output);
    read_count = fread(buffer, 1, sizeof(buffer) - 1, output);
    buffer[read_count] = '\0';

    CHECK(strstr(buffer, "Date: 2026-03-15") != NULL);
    CHECK(strstr(buffer, "Series: llw-2026") != NULL);
    CHECK(strstr(buffer, "Country: Belgium") != NULL);
    CHECK(strstr(buffer, "City: Brussels") != NULL);
    CHECK(strstr(buffer, "privacy") != NULL);
    CHECK(strstr(buffer, "community") != NULL);

    fclose(output);
    event_destroy(event);
}

static void test_unset_place_is_marked(void)
{
    EVENT *event = event_create();
    const date when = {.year = 2026, .month = 1, .day = 2};
    FILE *output = tmpfile();
    char buffer[256];
    size_t read_count;

    event_set_date(event, &when);
    event_set_identifier(event, "event-20260102-bare");
    CHECK(event_print(event, output) == 1);
    rewind(output);
    read_count = fread(buffer, 1, sizeof(buffer) - 1, output);
    buffer[read_count] = '\0';
    CHECK(strstr(buffer, "Series: (unset)") != NULL);
    CHECK(strstr(buffer, "Country: (unset)") != NULL);
    CHECK(strstr(buffer, "City: (unset)") != NULL);

    fclose(output);
    event_destroy(event);
}

static void test_missing_language_is_unknown(void)
{
    EVENT *event = event_create();

    CHECK(event_get_language(event) == LANG_UNKNOWN);
    event_destroy(event);
}

int main(void)
{
    EVENT *created = event_create();
    event_destroy(created);

    test_null_arguments();
    test_fields_and_duplicate_tags();
    test_invalid_date();
    test_clone_is_independent();
    test_clone_requires_mandatory_fields();
    test_print_includes_place_and_tags();
    test_unset_place_is_marked();
    test_missing_language_is_unknown();
    return test_summary("unit/event");
}
