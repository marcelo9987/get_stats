/*
   get_stats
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
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <linux/limits.h>

#include "arguments.h"
#include "logging/logger.h"
#include "processing/data_extraction.h"
#include "reporting/report.h"

#define NEWS_STRING "fsfe.org/news/"
#define EVENTS_STRING "fsfe.org/events/"

/* ------------------------------------------------------------------ */
/* CLI helpers                                                        */
/* ------------------------------------------------------------------ */

static void print_report_usage(const char *program)
{
    fprintf(stderr,
        "Usage: %s -d DIR [-E] [-N] [-b BEGIN] [-e END] --group DIM[,DIM...]\n\n"
        "Scans the data directory and produces a grouped report for events.\n\n"
        "Available grouping dimensions:\n"
        "  year      Group by event year\n"
        "  series    Group by event series\n"
        "  tag       Group by event tag (overlapping)\n"
        "  country   Group by country\n"
        "  city      Group by city\n"
        "  language  Group by language\n\n"
        "Example:\n"
        "  %s -d /path/to/data -E --group year,series,country\n",
        program, program);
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

/**
 * Find "--group VALUE" in argv and return VALUE.
 * Returns NULL if not found.
 */
static const char *find_group_arg(int argc, char *argv[])
{
    for (int i = 1; i < argc - 1; i++)
    {
        if (strcmp(argv[i], "--group") == 0)
        {
            return argv[i + 1];
        }
    }

    return NULL;
}

/**
 * Remove "--group VALUE" from argv so that argp does not complain
 * about unknown options.  Returns the new argc.
 */
static int strip_group_arg(int argc, char *argv[])
{
    for (int i = 1; i < argc - 1; i++)
    {
        if (strcmp(argv[i], "--group") == 0)
        {
            /* Shift everything after the two consumed slots */
            int new_argc = argc - 2;
            for (int j = i; j < new_argc; j++)
            {
                argv[j] = argv[j + 2];
            }
            argv[new_argc] = NULL;
            return new_argc;
        }
    }

    return argc;
}

/* ------------------------------------------------------------------ */
/* main                                                               */
/* ------------------------------------------------------------------ */

int main(int argc, char *argv[])
{
    /* ---- Extract --group before argp sees it ---- */

    const char *group_spec = find_group_arg(argc, argv);

    if (group_spec == NULL)
    {
        print_report_usage(argv[0]);
        fprintf(stderr, "\nError: --group is required.\n");
        return EXIT_FAILURE;
    }

    /* We need a copy because strip_group_arg mutates argv */
    char *group_copy = strdup(group_spec);

    if (group_copy == NULL)
    {
        fprintf(stderr, "Error: out of memory.\n");
        return EXIT_FAILURE;
    }

    argc = strip_group_arg(argc, argv);

    /* ---- Parse standard arguments ---- */

    struct arguments arguments = {
        .directory    = NULL,
        .begin_year   = 2001,
        .end_year     = 2026,
        .end_month    = 12,
        .end_day      = 30,
        .scan_events  = 0,
        .scan_news    = 0,
        .verbose      = 0
    };

    init_logging("data.log");
    set_log_level(DEBUG);
    enable_module("main");
    enable_module("extraction");
    enable_module("parser");


    parse_arguments(argc, argv, &arguments);

    if (arguments.directory == NULL)
    {
        log_message(ERROR, "main", "A directory is required");
        free(group_copy);
        return EXIT_FAILURE;
    }

    if (!date_range_is_valid(&arguments))
    {
        log_message(ERROR, "main", "End date must not be before begin date");
        free(group_copy);
        return EXIT_FAILURE;
    }

    //--

    /* For the reporting binary, default to scanning events only */
    if (!arguments.scan_events && !arguments.scan_news)
    {
        arguments.scan_events = 1;
    }

    /* ---- Parse the grouping configuration ---- */

    ReportConfig config = {0};

    if (report_config_parse(&config, group_copy) != 0)
    {
        fprintf(stderr, "Error: invalid grouping configuration '%s'.\n",
                group_copy);
        print_report_usage(argv[0]);
        free(group_copy);
        return EXIT_FAILURE;
    }

    free(group_copy);

    /* ---- Scan the data directory ---- */

    char buf[PATH_MAX];

    DataArchive *archive = malloc(sizeof(DataArchive));

    if (archive == NULL)
    {
        log_message(ERROR, "main", "Failed to allocate memory for DataArchive");
        report_config_free(&config);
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

            const int n = snprintf(buf, sizeof buf, "%s%s%d", arguments.directory, subdirs[type], year);



#ifdef DEBUG
            fprintf(stdout, "[DEBUG] Scanning directory: %s\n", buf);
#endif

            if (n < 0 || (size_t) n >= sizeof buf)
            {

                log_message(ERROR, "main", "Directory path is too long");
                return EXIT_FAILURE;
            }


            if (archive == NULL)
            {
                log_message(ERROR, "main", "Failed to allocate memory for DataArchive");
                return EXIT_FAILURE;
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
                            }) == -1)
            {
                fprintf(stderr, "CRITICAL: Could not analyze the directory\n");
                return EXIT_FAILURE;
            }
        }
    }

    for (size_t i = 0; i < event_vector_size(archive->event_vector); i++)
    {
        const EVENT *ev = event_vector_at(archive->event_vector, i);
        if (ev != NULL)
        {

            fprintf(stdout, "Event %zu:\n", i + 1);
            event_print(ev, stdout);
            if (errno==EINVAL)
            {
                // delete the event from the vector
                fprintf(stderr, "[WARNING]: event %zu has invalid data!\n", i+ 1);
                continue;
            }
            fprintf(stdout, "\n");
        }
    }

    fprintf(stdout, "\n");
    for (size_t i = 0; i < news_vector_size(archive->news_vector); i++)
    {
        const NEWS *news = news_vector_at(archive->news_vector, i);
        if (news != NULL)
        {
            fprintf(stdout, "News %zu:\n", i + 1);
            news_print(news, stdout);
            if (errno==EINVAL)
            {
                // delete the news from the vector
                fprintf(stderr, "[WARNING]: news %zu has invalid data!\n", i+ 1);
                continue;
            }
            fprintf(stdout, "\n");
        }
    }

    event_vector_destroy(archive->event_vector);
    news_vector_destroy(archive->news_vector);
    free(archive);

    // print_stats(arguments.begin_year, arguments.scan_news, arguments.scan_events, number_of_years, year_stats);

    // free(year_stats);

    return EXIT_SUCCESS;
}
