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

// statistics.h

#pragma once


#include <dirent.h>

#include "contentType.h"
#include "languages.h"

// #define DEBUG 42
#define MONTH_COUNT 12

typedef struct
{
    int file_count;
} language_data;

typedef struct
{
    int year, month, day;
} date;

typedef struct
{
    int           file_count;
    language_data languages[LANG_COUNT];
} statistics;

typedef struct
{
    statistics months[MONTH_COUNT];
    statistics total;
} year_statistics;

typedef struct
{
    year_statistics types[CONTENT_TYPE_COUNT];
} year_data;

/**
 * Analyze a directory and update the statistics.
 * @param dir Directory to analyze.
 * @param stats Statistics to update.
 * @param type Content type to analyze.
 * @param begin Start date.
 * @param end End date.
 * @param verbose Verbose output.
 *
 * @return 0 on success, -1 on error.
 */
int analyze_dir(DIR *dir, year_statistics *stats, enum_content_type type, const date *begin, const date *end, int  verbose);

/**
 * Create statistics empty structure for a year.
 * @param stats Pointer to year_data structure to initialize.
 * @return 0 on success, -1 on error.
 */
int create_statistics(year_data *stats);

/**
 * Prints formated the stats for each year and the total statistics.
 * @param begin_year First year of the statistics to print.
 * @param print_news Option to print news statistics.
 * @param print_events Option to print events statistics.
 * @param number_of_years Number of years to print statistics for.
 * @param year_stats Pointer to the year_data structure containing the statistics.
 */
void print_stats(int begin_year, int print_news, int print_events, int number_of_years, const year_data *year_stats);
