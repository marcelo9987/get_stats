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

// statistics.c

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "statistics.h"

#define INCLUDE_XML 1
// #define DEBUG 42

static date date_from_filename(const char *filename, const enum_content_type type)
{
    date file_date = {0};

    if (filename == NULL)
    {
        return file_date;
    }
    const char *format_string = (type == CONTENT_NEWS) ? "news-%4d%2d%2d-" : "event-%4d%2d%2d-";
    if (sscanf(filename, format_string, &file_date.year, &file_date.month, &file_date.day) != 3)
    {
        file_date = (date){0};
    }

    return file_date;
}

static int check_date_in_range(const date file_date, const date *begin, const date *end)
{
    if (begin == NULL && end == NULL)
    {
        return 1;
    }

    const int is_begin_year_set  = (begin != NULL && begin->year != 0);
    const int is_begin_month_set = (begin != NULL && begin->month != 0);
    const int is_begin_day_set   = (begin != NULL && begin->day != 0);
    const int is_end_year_set    = (end != NULL && end->year != 0);
    const int is_end_month_set   = (end != NULL && end->month != 0);
    const int is_end_day_set     = (end != NULL && end->day != 0);

    if (is_begin_year_set && file_date.year < begin->year)
    {
        return 0;
    }
    if (is_begin_month_set && file_date.month < begin->month)
    {
        return file_date.year > begin->year;
    }
    if (is_begin_day_set && file_date.day < begin->day)
    {
        return file_date.year > begin->year
               || (file_date.year == begin->year
                   && file_date.month > begin->month);
    }

    if (is_end_year_set && file_date.year > end->year)
    {
        return 0;
    }
    if (is_end_month_set && file_date.month > end->month)
    {
        return file_date.year < end->year;
    }
    if (is_end_day_set && file_date.day > end->day)
    {
        return file_date.year < end->year
               || (file_date.year == end->year
                   && file_date.month < end->month);
    }

    return 1; // In range
}

static int create_year_statistics(year_statistics *stats)
{
    if (stats == NULL)
    {
        return -1;
    }

    stats->total.file_count = 0;
    for (int month = 0; month < MONTH_COUNT; month++)
    {
        stats->months[month].file_count = 0;
        for (int language = 0; language < LANG_COUNT; language++)
        {
            stats->months[month].languages[language].file_count = 0;
        }
    }
    return 0;
}

static int analyze_dir(DIR *dir, year_statistics *stats, const enum_content_type type, const date *begin, const date *end, const int verbose)
{
    errno = 0;
#ifdef DEBUG
    fprintf(stdout, "[DEBUG] Starting processing directory\n");
#endif
    struct dirent *file = NULL;
    do
    {
        file = readdir(dir);
        if (file == NULL)
        {
            if (errno != 0)
            {
                perror("readdir");
                return -1;
            }
#ifdef DEBUG
            fprintf(stderr, "[DEBUG] Finished processing directory\n");
#endif
            break;
        }
        if (file->d_type != DT_REG)
        {
            continue;
        }

        char name[FILENAME_MAX + 1];
        if (strlen(file->d_name) >= sizeof name)
        {
            continue;
        }

        strcpy(name, file->d_name);

        const date file_date = date_from_filename(name, type);
        if (file_date.year == 0 || file_date.month == 0 || file_date.day == 0)
        {
            continue;
        }

#ifdef DEBUG
        if (verbose)
        {
            fprintf(stdout, "[DEBUG] file_date: %04d-%02d-%02d\n",
                    file_date.year, file_date.month, file_date.day);
            fprintf(stdout, "[DEBUG] begin: %04d-%02d-%02d\n", begin->year,
                    begin->month, begin->day);
            fprintf(stdout, "[DEBUG] end: %04d-%02d-%02d\n\n", end->year,
                    end->month, end->day);
        }
#endif

        const int in_range = check_date_in_range(file_date, begin, end);

        if (!in_range)
        {
#ifdef DEBUG
            fprintf(stdout, "[DEBUG] File %s is out of range\n", name);
#endif
            continue;
        }

        const date date_extracted = date_from_filename(name, type);
        if (date_extracted.year == 0 || date_extracted.month == 0 || date_extracted.day == 0)
        {
            continue;
        }

        const char *base = strtok(name, ".");
        if (base == NULL)
        {
            continue;
        }

        char *code = strtok(NULL, ".");

        if (code == NULL || strlen(code) > 2)
        {
#ifdef DEBUG
            fprintf(stdout, "[DEBUG] code: %s\n", code);
#endif
            continue;
        }

        const language language_file = language_from_code(code);

        stats->months[date_extracted.month-1].languages[language_file].file_count++;
        stats->months[date_extracted.month-1].file_count++;

        if (verbose == 1)
        {
            fprintf(stdout, "name: %s, language: %s\n", file->d_name,
                    language_name(language_file));
        }
    } while (file != NULL);

    for (int month = 0; month < MONTH_COUNT; month++)
    {
        stats->total.file_count += stats->months[month].file_count;
        for (int language = 0; language < LANG_COUNT; language++)
        {
            stats->total.languages[language].file_count += stats->months[month].languages[language].file_count;
        }
    }

#ifdef DEBUG
    fprintf(stdout, "[DEBUG] total: %d files\n", stats->total.file_count);
#endif

    return 0;
}

int create_statistics(year_data *stats)
{
    if (stats == NULL)
    {
        return -1;
    }

    for (int type = 0; type < CONTENT_TYPE_COUNT; type++)
    {
        if (create_year_statistics(&stats->types[type])==-1)
        {
            return -1;
        }
    }
    return 0;
}

void print_stats(const int begin_year, const int print_news, const int print_events, const int number_of_years, const year_data *year_stats)
{
    statistics total_stats[CONTENT_TYPE_COUNT] = {0};

    for (int i = 0; i < number_of_years; i++)
    {
        const int year = begin_year + i;

        fprintf(stdout, "\nYear: %d\n", year);

        if (print_news && year_stats[i].types[CONTENT_NEWS].total.file_count > 0)
        {
            fprintf(stdout, "\tNews: %d files\n",
                    year_stats[i].types[CONTENT_NEWS].total.file_count);
            for (int language = 0; language < LANG_COUNT; language++)
            {
                const int count = year_stats[i].types[CONTENT_NEWS].total.languages[language].file_count;

                total_stats[CONTENT_NEWS].file_count                     += count;
                total_stats[CONTENT_NEWS].languages[language].file_count += count;
                if (count == 0)
                {
                    continue;
                }

                fprintf(stdout, "\t\t%-12s %d\n", language_name(language), count);
            }
        }

        if (print_events && year_stats[i].types[CONTENT_EVENTS].total.file_count > 0)
        {
            fprintf(stdout, "\tEvents: %d files\n",
                    year_stats[i].types[CONTENT_EVENTS].total.file_count);
            for (int language = 0; language < LANG_COUNT; language++)
            {
                const int count = year_stats[i].types[CONTENT_EVENTS].total.languages[language].file_count;

                total_stats[CONTENT_EVENTS].file_count                     += count;
                total_stats[CONTENT_EVENTS].languages[language].file_count += count;
                if (count == 0)
                {
                    continue;
                }

                fprintf(stdout, "\t\t%-12s %d\n", language_name(language), count);
            }
        }
    }

    // print total statistics
    if (print_news && total_stats[CONTENT_NEWS].file_count > 0)
    {
        fprintf(stdout, "\nTotal News: %d files\n", total_stats[CONTENT_NEWS].file_count);
        for (int language = 0; language < LANG_COUNT; language++)
        {
            const int count = total_stats[CONTENT_NEWS].languages[language].file_count;
            if (count == 0)
            {
                continue;
            }
            fprintf(stdout, "\t%-12s %d\n", language_name(language), count);
        }
    }

    if (print_events && total_stats[CONTENT_EVENTS].file_count > 0)
    {
        fprintf(stdout, "\nTotal Events: %d files\n", total_stats[CONTENT_EVENTS].file_count);
        for (int language = 0; language < LANG_COUNT; language++)
        {
            const int count = total_stats[CONTENT_EVENTS].languages[language].file_count;
            if (count == 0)
            {
                continue;
            }
            fprintf(stdout, "\t%-12s %d\n", language_name(language), count);
        }
    }

    fprintf(stdout, "total: %d files\n", total_stats[CONTENT_NEWS].file_count + total_stats[CONTENT_EVENTS].file_count);
}
