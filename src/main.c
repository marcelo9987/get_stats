/*
   get_stats - get_stats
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

// main.c
// #define DEBUG 42 // Enable debug mode

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <linux/limits.h>

#include "arguments.h"
#include "config/cfg_parse.h"
#include "config/series_set.h"
#include "logging/logger.h"
#include "processing/data_extraction.h"
#include "reporting/report.h"

#define NEWS_STRING   "fsfe.org/news/"
#define EVENTS_STRING "fsfe.org/events/"

/* ------------------------------------------------------------------ */
/* CLI helpers                                                        */
/* ------------------------------------------------------------------ */


/* Folder holding fsfe.org/ when -d is not given: the working directory */
#define DEFAULT_DIRECTORY "."

/* First year scanned when neither config.ini nor -b sets one */
#define DEFAULT_BEGIN_YEAR 1985

/**
 * Year after the current one, so the default range ends on December 31st
 * of next year and includes events already announced for it. Uses the
 * POSIX clock (time) and the thread-safe localtime_r.
 * @return The year, or 0 if the current date cannot be read.
 */
static int default_end_year(void)
{
    const time_t now = time(NULL);
    struct tm    local;

    if (now == (time_t) -1 || localtime_r(&now, &local) == NULL)
    {
        return 0;
    }

    return local.tm_year + 1900 + 1;
}

/* "/" when DIRECTORY needs one before a sub path is appended, else "". */
static const char *path_separator(const char *directory)
{
    const size_t length = strlen(directory);

    return length > 0 && directory[length - 1] == '/' ? "" : "/";
}

/* Whether PATH exists and is a directory. */
static int is_directory(const char *path)
{
    struct stat info;

    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* Whether DIRECTORY contains the fsfe.org folder of the website. */
static int has_website_folder(const char *directory)
{
    char      path[PATH_MAX];
    const int n = snprintf(path, sizeof path, "%s%sfsfe.org",
                           directory, path_separator(directory));

    return n >= 0 && (size_t) n < sizeof path && is_directory(path);
}

/* Write YEAR[-MONTH[-DAY]] to BUFFER, leaving out the fields at 0. */
static void format_date(char *buffer, const size_t size, const int year, const int month, const int day)
{
    if (month == 0)
    {
        snprintf(buffer, size, "%04d", year);
    }
    else if (day == 0)
    {
        snprintf(buffer, size, "%04d-%02d", year, month);
    }
    else
    {
        snprintf(buffer, size, "%04d-%02d-%02d", year, month, day);
    }
}

static int date_range_is_valid(const struct arguments *arguments)
{
    if (arguments->end_year < arguments->begin_year)
    {
        return 0;
    }

    if (arguments->end_year == arguments->begin_year
        && arguments->begin_month != 0
        && arguments->end_month != 0
        && arguments->end_month < arguments->begin_month)
    {
        return 0;
    }

    if (arguments->end_year == arguments->begin_year
        && arguments->begin_month != 0
        && arguments->end_month == arguments->begin_month
        && arguments->begin_day != 0
        && arguments->end_day != 0
        && arguments->end_day < arguments->begin_day)
    {
        return 0;
    }

    return 1;
}

/*
 * Load the series counted once per edition. A missing file only
 * disables the grouping; a malformed one is an error, so wrong
 * statistics are never printed silently.
 * Returns 0 on success (*set may be NULL), -1 on error.
 */
static int load_grouped_series(const char *path, SERIES_SET **set)
{
    char message[PATH_MAX + 128];

    switch (series_set_load(path, set))
    {
        case SERIES_SET_OK:
            snprintf(message, sizeof message, "Loaded %zu grouped series from %s",
                     series_set_size(*set), path);
            log_message(INFO, "main", message);
            return 0;

        case SERIES_SET_MISSING:
            snprintf(message, sizeof message,
                     "Could not find %s, every event is counted individually", path);
            log_message(WARNING, "main", message);
            return 0;

        case SERIES_SET_INVALID:
            snprintf(message, sizeof message,
                     "Invalid series file %s: expected a <serieset> XML document", path);
            log_message(ERROR, "main", message);
            fprintf(stderr, "Error: %s\n", message);
            return -1;

        case SERIES_SET_NO_MEMORY:
        default:
            log_message(ERROR, "main", "Out of memory while loading the series file");
            fprintf(stderr, "Error: out of memory.\n");
            return -1;
    }
}

/* ------------------------------------------------------------------ */
/* Reports                                                            */
/* ------------------------------------------------------------------ */

static int print_event_report(const EVENT_VECTOR *vector, const ReportConfig *config)
{
    const size_t  count = event_vector_size(vector);
    const EVENT **items = malloc((count > 0 ? count : 1) * sizeof(*items));

    if (items == NULL)
    {
        fprintf(stderr, "Error: out of memory.\n");
        return -1;
    }

    for (size_t i = 0; i < count; i++)
    {
        items[i] = event_vector_at(vector, i);
    }

    GroupNode *root = report_build(items, count, config);
    free(items);

    if (root == NULL)
    {
        fprintf(stderr, "Error: could not build event report.\n");
        return -1;
    }

    fprintf(stdout, "\n=== Event Report ===\n");
    report_print_total(root, REPORT_EVENTS);
    fprintf(stdout, "\n");
    report_print(root, REPORT_EVENTS);
    report_free(root);
    return 0;
}

static int print_news_report(const NEWS_VECTOR *vector, const ReportConfig *config)
{
    const size_t count = news_vector_size(vector);
    const NEWS **items = malloc((count > 0 ? count : 1) * sizeof(*items));

    if (items == NULL)
    {
        fprintf(stderr, "Error: out of memory.\n");
        return -1;
    }

    for (size_t i = 0; i < count; i++)
    {
        items[i] = news_vector_at(vector, i);
    }

    GroupNode *root = report_build_news(items, count, config);
    free(items);

    if (root == NULL)
    {
        fprintf(stderr, "Error: could not build news report.\n");
        return -1;
    }

    fprintf(stdout, "\n=== News Report ===\n");
    report_print_total(root, REPORT_NEWS);
    fprintf(stdout, "\n");
    report_print(root, REPORT_NEWS);
    report_free(root);
    return 0;
}

/* ------------------------------------------------------------------ */
/* main                                                               */
/* ------------------------------------------------------------------ */

/* Log of every run, in the working directory */
static const char LOG_FILE[] = "data.log";

int main(int argc, char *argv[])
{
    init_logging(LOG_FILE);
    set_log_level(INFO);
    enable_module("main");
    enable_module("extraction");
    enable_module("parser");
    enable_module("report");

    ReportConfig reporting_config = {0};
    struct cfg_struct *config      = cfg_init();
    int                begin_year  = 0;
    int                begin_month = 0;
    int                begin_day   = 0;
    int                end_year    = 0;
    int                end_month   = 0;
    int                end_day     = 0;

    if (cfg_load(config, "config.ini") != 0)
    {
        log_message(WARNING, "main", "Could not load config.ini, using default values");
        cfg_free(config);
    }
    else
    {
        log_message(INFO, "main", "Loaded config.ini successfully");

        const char *read_value = NULL;
        read_value       = (char *) cfg_get(config, "START_YEAR");
        if (read_value != NULL)
        {
            begin_year = atoi(read_value);
        }

        read_value = (char *) cfg_get(config, "START_MONTH");
        if (read_value != NULL)
        {
            begin_month = atoi(read_value);
        }

        read_value = (char *) cfg_get(config, "START_DAY");
        if (read_value != NULL)
        {
            begin_day = atoi(read_value);
        }

        read_value = (char *) cfg_get(config, "END_YEAR");
        if (read_value != NULL)
        {
            end_year = atoi(read_value);
        }

        read_value = (char *) cfg_get(config, "END_MONTH");
        if (read_value != NULL)
        {
            end_month = atoi(read_value);
        }

        read_value = (char *) cfg_get(config, "END_DAY");
        if (read_value != NULL)
        {
            end_day = atoi(read_value);
        }

        read_value = cfg_get(config, "NEWS_TAGS");
        if (read_value != NULL &&
            report_config_set_news_tags(&reporting_config, read_value) != 0)
        {
            log_message(ERROR, "main", "Could not parse NEWS_TAGS from config.ini");
            cfg_free(config);
            report_config_free(&reporting_config);
            return EXIT_FAILURE;
        }
        cfg_free(config);
    }
    /* ---- Parse standard arguments ---- */

    if (end_year == 0)
    {
        end_year = default_end_year();
        if (end_year == 0)
        {
            log_message(ERROR, "main", "Could not read the current date, pass an end date with -e");
            fprintf(stderr, "Error: could not read the current date, pass an end date with -e.\n");
            report_config_free(&reporting_config);
            return EXIT_FAILURE;
        }
    }

    struct arguments arguments = {
        .directory = DEFAULT_DIRECTORY,
        .begin_year = begin_year!=0 ? begin_year : DEFAULT_BEGIN_YEAR,
        .begin_month = begin_month!=0 ? begin_month : 1,
        .begin_day = begin_day!=0 ? begin_day : 1,
        .end_year = end_year,
        .end_month = end_month!=0 ? end_month : 12,
        .end_day = end_day!=0 ? end_day : 31,
        .scan_events = 0,
        .scan_news = 0,
        .verbose = 0,
        .series_file = SERIES_SET_DEFAULT_PATH,
        .reporting_config = &reporting_config,
    };


    parse_arguments(argc, argv, &arguments);

    /* Without this check, a wrong -d (or running from the wrong folder
     * with the default) would silently print empty reports. */
    if (!has_website_folder(arguments.directory))
    {
        log_message(ERROR, "main", "No fsfe.org folder in the requested directory");
        fprintf(stderr,
                "Error: no fsfe.org folder in '%s'. Run from the fsfe-website "
                "checkout or pass it with -d.\n",
                arguments.directory);
        report_config_free(arguments.reporting_config);
        return EXIT_FAILURE;
    }
    else
    {
        /* Only to the log: stdout holds the report alone */
        log_message(INFO, "main", "Found fsfe.org folder in the requested directory");
    }

    if (!date_range_is_valid(&arguments))
    {
        char begin[16];
        char end[16];
        format_date(begin, sizeof begin, arguments.begin_year, arguments.begin_month, arguments.begin_day);
        format_date(end, sizeof end, arguments.end_year, arguments.end_month, arguments.end_day);
        fprintf(stderr, "Error: the end date (%s) is before the begin date (%s).\n", end, begin);
        log_message(ERROR, "main", "End date must not be before begin date");
        report_config_free(arguments.reporting_config);
        return EXIT_FAILURE;
    }

    SERIES_SET *grouped_series = NULL;

    if (load_grouped_series(arguments.series_file, &grouped_series) != 0)
    {
        report_config_free(arguments.reporting_config);
        return EXIT_FAILURE;
    }

    reporting_config.grouped_series = grouped_series;

    //--

    /* For the reporting binary, default to scanning events only */
    if (!arguments.scan_events && !arguments.scan_news)
    {
        arguments.scan_events = 1;
    }

    /* ---- Scan the data directory ---- */

    char buf[PATH_MAX];

    DataArchive *archive = calloc(1, sizeof(DataArchive));

    if (archive == NULL)
    {
        log_message(ERROR, "main", "Failed to allocate memory for DataArchive");
        report_config_free(arguments.reporting_config);
        series_set_destroy(grouped_series);
        return EXIT_FAILURE;
    }

    archive->news_vector  = NULL;
    archive->event_vector = NULL;

    news_vector_create(&archive->news_vector, 5);
    event_vector_create(&archive->event_vector, 5);


    for (int year = arguments.begin_year; year <= arguments.end_year; year++)
    {
        for (int type = 0; type < CONTENT_TYPE_COUNT; type++)
        {
            const char *subdirs[CONTENT_TYPE_COUNT] = {NEWS_STRING, EVENTS_STRING};
            if ((type == CONTENT_NEWS && !arguments.scan_news) || (type == CONTENT_EVENTS && !arguments.scan_events))
            {
                continue;
            }

            const int n = snprintf(buf, sizeof buf, "%s%s%s%d", arguments.directory,
                                   path_separator(arguments.directory), subdirs[type], year);

            char *message = (char *)malloc(strnlen(buf, sizeof buf) + 50);
            if (message == NULL)
            {
                log_message(ERROR, "main", "Failed to allocate memory for message");
                event_vector_destroy(archive->event_vector);
                news_vector_destroy(archive->news_vector);
                free(archive);
                report_config_free(arguments.reporting_config);
                series_set_destroy(grouped_series);
                return EXIT_FAILURE;
            }
            snprintf(message, strnlen(buf, sizeof buf) + 50, "Scanning directory: %s", buf);
            log_message(DEBUG, "main", message);
            free(message);

            if (n < 0 || (size_t) n >= sizeof buf)
            {
                log_message(ERROR, "main", "Directory path is too long");
                event_vector_destroy(archive->event_vector);
                news_vector_destroy(archive->news_vector);
                free(archive);
                report_config_free(arguments.reporting_config);
                series_set_destroy(grouped_series);
                return EXIT_FAILURE;
            }


            /* Most years of the default range have no folder: skip them.
             * Any other failure stops the program, so a folder that cannot
             * be read never gives silently incomplete statistics. */
            if (!is_directory(buf))
            {
                continue;
            }

            if (analyze_dir(archive, buf,
                            type,
                            &(date){
                                .year = arguments.begin_year,
                                .month = arguments.begin_month,
                                .day = arguments.begin_day
                            },
                            &(date){
                                .year = arguments.end_year,
                                .month = arguments.end_month,
                                .day = arguments.end_day
                            }) != 0)
            {
                log_message(ERROR, "main", "Could not read a content directory");
                fprintf(stderr, "Error: could not read directory '%s'.\n", buf);
                event_vector_destroy(archive->event_vector);
                news_vector_destroy(archive->news_vector);
                free(archive);
                report_config_free(arguments.reporting_config);
                series_set_destroy(grouped_series);
                return EXIT_FAILURE;
            }
        }
    }


    /* Content files that could not be used: one summary for the whole run */
    print_skip_summary(archive, stderr, arguments.directory, LOG_FILE);

    int status = EXIT_SUCCESS;

    if (arguments.scan_events &&
        print_event_report(archive->event_vector, arguments.reporting_config) != 0)
    {
        status = EXIT_FAILURE;
    }

    if (status == EXIT_SUCCESS && arguments.scan_news &&
        print_news_report(archive->news_vector, arguments.reporting_config) != 0)
    {
        status = EXIT_FAILURE;
    }

    event_vector_destroy(archive->event_vector);
    news_vector_destroy(archive->news_vector);
    free(archive);
    report_config_free(arguments.reporting_config);
    series_set_destroy(grouped_series);

    return status;
}
