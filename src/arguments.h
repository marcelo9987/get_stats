/*
   arguments.h - Command line arguments parsing for getStats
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

//arguments.h
#pragma once
#include "reporting/report.h"

/**
 * @brief Structure to hold command-line arguments.
 */
struct arguments
{
    const char *directory;
    int begin_year,begin_month,begin_day;
    int end_year, end_month, end_day;
    int scan_news, scan_events;
    int verbose;
    const char *series_file; /* groups.xml with the series counted once per edition */
    ReportConfig *reporting_config;
};

/**
 * Function to parse the cli arguments to the arguments struct.
 * @param argc Count of arguments.
 * @param argv User provided arguments.
 * @param arguments Struct to be filled.
 */
void parse_arguments(int argc, char **argv, struct arguments *arguments);
