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

#define NEWS_STRING "fsfe.org/news/"
#define EVENTS_STRING "fsfe.org/events/"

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

int main(int argc, char *argv[])
{
    struct arguments arguments = {
        .directory = NULL,
        .begin_year = 2001,
        .end_year = 2026,
        .end_month = 12,
        .end_day = 30,
        .scan_events = 0,
        .scan_news = 0,
        .verbose = 0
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
        return EXIT_FAILURE;
    }

    if (!date_range_is_valid(&arguments))
    {
        // fprintf(stderr, "End date must not be before begin date\n");
        log_message(ERROR, "main", "End date must not be before begin date");
        return EXIT_FAILURE;
    }

    const int verbose = arguments.verbose;

#ifdef DEBUG
    fprintf(stdout, "[DEBUG] start: %d-%02d-%02d, end: %d-%02d-%02d \n",
            arguments.begin_year, arguments.begin_month, arguments.begin_day,
            arguments.end_year, arguments.end_month, arguments.end_day);
#endif

    char buf[PATH_MAX];

    const int number_of_years = arguments.end_year - arguments.begin_year + 1;
    DataArchive *archive = (DataArchive *) malloc(sizeof(DataArchive));
    archive->news_vector  = NULL;
    archive->event_vector = NULL;

    news_vector_create(&archive->news_vector, 5);
    event_vector_create(&archive->event_vector, 5);
    /*
     year_data *year_stats      = malloc(sizeof(year_data) * number_of_years);
    if (year_stats == NULL)
    {
    fprintf(stderr, "CRITICAL: Could not allocate statistics\n");
    return EXIT_FAILURE;
    }


    for (int i = 0; i < number_of_years; i++)
    {
        if (create_statistics(&year_stats[i]) ==-1)
        {
            fprintf(stderr, "CRITICAL: Could not create statistics\n");
            free(year_stats);
            return EXIT_FAILURE;
        }
    }
    */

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
