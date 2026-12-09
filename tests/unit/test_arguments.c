// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#include "test_harness.h"

#include "arguments.h"
#include "reporting/report.h"

static void test_explicit_event_scan_and_grouping(void)
{
    char arg0[] = "get_stats";
    char arg1[] = "-d";
    char arg2[] = "/data/fsfe/";
    char arg3[] = "-b";
    char arg4[] = "2026-03-01";
    char arg5[] = "-e";
    char arg6[] = "2026-12-31";
    char arg7[] = "-E";
    char arg8[] = "-g";
    char arg9[] = "year,country,city";
    char *argv[] = {arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9};
    ReportConfig config = {0};
    struct arguments arguments = {.reporting_config = &config};

    parse_arguments(10, argv, &arguments);

    CHECK_STREQ(arguments.directory, "/data/fsfe/");
    CHECK(arguments.begin_year == 2026);
    CHECK(arguments.begin_month == 3);
    CHECK(arguments.begin_day == 1);
    CHECK(arguments.end_year == 2026);
    CHECK(arguments.end_month == 12);
    CHECK(arguments.end_day == 31);
    CHECK(arguments.scan_events == 1);
    CHECK(arguments.scan_news == 0);
    CHECK(arguments.verbose == 0);
    CHECK(config.count == 3);
    CHECK(config.dimensions[0] == GROUP_YEAR);
    CHECK(config.dimensions[1] == GROUP_COUNTRY);
    CHECK(config.dimensions[2] == GROUP_CITY);

    report_config_free(&config);
}

static void test_news_and_verbose_and_year_month(void)
{
    char arg0[] = "get_stats";
    char arg1[] = "--directory";
    char arg2[] = "/site/";
    char arg3[] = "--begin";
    char arg4[] = "2024-05";
    char arg5[] = "--end";
    char arg6[] = "2025-01";
    char arg7[] = "--scan-news";
    char arg8[] = "--verbose";
    char *argv[] = {arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8};
    ReportConfig config = {0};
    struct arguments arguments = {.reporting_config = &config};

    parse_arguments(9, argv, &arguments);

    CHECK_STREQ(arguments.directory, "/site/");
    CHECK(arguments.begin_year == 2024);
    CHECK(arguments.begin_month == 5);
    CHECK(arguments.begin_day == 0);
    CHECK(arguments.end_year == 2025);
    CHECK(arguments.end_month == 1);
    CHECK(arguments.end_day == 0);
    CHECK(arguments.scan_news == 1);
    CHECK(arguments.scan_events == 0);
    CHECK(arguments.verbose == 1);
    CHECK(config.count == 0);
}

static void test_default_scans_events_and_news(void)
{
    char arg0[] = "get_stats";
    char arg1[] = "-d";
    char arg2[] = "/site/";
    char *argv[] = {arg0, arg1, arg2};
    ReportConfig config = {0};
    struct arguments arguments = {.reporting_config = &config};

    parse_arguments(3, argv, &arguments);

    CHECK(arguments.scan_events == 1);
    CHECK(arguments.scan_news == 1);
}

int main(void)
{
    test_explicit_event_scan_and_grouping();
    test_news_and_verbose_and_year_month();
    test_default_scans_events_and_news();
    return test_summary("unit/arguments");
}
