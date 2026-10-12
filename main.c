// main.c
/*
      Scans and reports statistics about the FSFE news and events content.
    Copyright (C) 2026  FSFE, Marcelo F.M.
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

// #define DEBUG 42 // Enable debug mode

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <linux/limits.h>

#include "arguments.h"
#include "statistics.h"

#define NEWS_STRING "fsfe.org/news/"
#define EVENTS_STRING "fsfe.org/events/"

int main(int argc, char *argv[])
{
    struct arguments arguments = {
        .directory = NULL,
        .begin_year = 2001,
        .end_year = 2026,
        .scan_events = 0,
        .scan_news = 0,
        .verbose = 0
    };

    parse_arguments(argc, argv, &arguments);

    const int verbose = arguments.verbose;

#ifdef DEBUG
    fprintf(stdout, "[DEBUG] start: %d-%02d-%02d, end: %d-%02d-%02d \n",
            arguments.begin_year, arguments.begin_month, arguments.begin_day,
            arguments.end_year, arguments.end_month, arguments.end_day);
#endif

    char buf[PATH_MAX];

    const int  number_of_years = arguments.end_year - arguments.begin_year + 1;
    year_data *year_stats      = malloc(sizeof(year_data) * number_of_years);

    for (int i = 0; i < number_of_years; i++)
    {
        if (create_statistics(&year_stats[i]) ==-1)
        {
            fprintf(stderr, "CRITICAL: Could not create statistics\n");
            free(year_stats);
            return EXIT_FAILURE;
        }
    }

    for (int year = arguments.begin_year; year <= arguments.end_year; year++)
    {
        for (int type = 0; type < CONTENT_TYPE_COUNT; type++)
        {
            const char *subdirs[CONTENT_TYPE_COUNT] = {NEWS_STRING, EVENTS_STRING};
            if ((type == NEWS && !arguments.scan_news) || (type == EVENTS && !arguments.scan_events))
            {
                continue;
            }

            const int n = snprintf(buf, sizeof buf, "%s%s%d", arguments.directory, subdirs[type], year);

#ifdef DEBUG
            fprintf(stdout, "[DEBUG] Scanning directory: %s\n", buf);
#endif
            if (n < 0 || (size_t) n >= sizeof buf)
            {
                fprintf(stderr, "Pathname too long\n");
                return EXIT_FAILURE;
            }

            DIR *directory = opendir(buf);

#ifdef DEBUG
            fprintf(stdout, "[DEBUG]: dir: %s\n", buf);
#endif

            if (directory == NULL)
            {
                // Probably the directory does not exist, so we just skip it
                continue;
            }

            if (analyze_dir(directory,
                        &year_stats[year - arguments.begin_year].types[type],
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
                        },
                        verbose) == -1)
            {
                fprintf(stderr, "CRITICAL: Could not analyze the directory\n");
                return EXIT_FAILURE;
            }
            if (closedir(directory) == -1)
            {
                perror("closedir");
            }
        }
    }

    print_stats(arguments.begin_year, arguments.scan_news, arguments.scan_events, number_of_years, year_stats);

    free(year_stats);

    return EXIT_SUCCESS;
}
