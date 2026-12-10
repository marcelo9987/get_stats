/*
   arguments.c - Command line arguments parsing for getStats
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

//arguments.c

#include "src/arguments.h"

#include <argp.h>
#include <stdlib.h>

const char *argp_program_version = "getStats 1.0.0";
const char *argp_program_bug_address = "<marcelo.fm@fsfe.org>";

static char doc[] = "getStats -- A program for getting pages stats built for the FSFE website.";

// static char *args_docs = NULL; // not needed anymore since we are not using positional arguments

static struct argp_option options[] =
{
    // {.name = "help",        .key = 'h', .arg = 0,               .flags = 0, .doc = "Show this help message"},
    {.name = "scan-news",   .key = 'N', .arg = 0,               .flags = 0, .doc = "Scan news files"},
    {.name = "scan-events", .key = 'E', .arg = 0,               .flags = 0, .doc = "Scan events files"},
    {.name = "group",       .key = 'g', .arg = "DIM[,DIM...]",  .flags = 0, .doc = "Comma-separated list of dimensions to group by"},
    {.name = "verbose",     .key = 'v', .arg = 0,               .flags = 0, .doc = "Display more detailed information on output"},
    {.name = "directory",   .key = 'd', .arg = "DIR",           .flags = 0, .doc = "Where is the folder located"},
    {.name = "begin",       .key = 'b', .arg = "BEGIN",         .flags = 0, .doc = "Year-Month-Day starting to count"},
    {.name = "end",         .key = 'e', .arg = "END",           .flags = 0, .doc = "Year-Month-Day ending to count"},
    {.name = "series-file", .key = 's', .arg = "FILE",          .flags = 0, .doc = "Series counted once per edition (default: ./groups.xml)"},
    /*
    {.name="usage",         .key='u',   .arg=0,                 .flags = 0, .doc="Display usage information"},
    */
    {0}
};

/**
 *
 * @param arg String with the date information. Format YYYY-MM(-DD)? is expected,
 * @param year
 * @param month
 * @param day
 * @return 0 on success, -1 on error
 */
static int parse_date(const char *arg, int *year, int *month, int *day)
{
    char extra;

    *month = 0;
    *day = 0;

    const int i_num_read_dates = sscanf(arg, "%d-%d-%d%c", year, month, day, &extra);

    if (i_num_read_dates == 0 || i_num_read_dates == 4)
    {
        return -1;
    }

    if (*year < 1)
    {
        return -1;
    }

    if (i_num_read_dates >= 2 && (*month < 1 || *month > 12))
    {
        return -1;
    }

    if (i_num_read_dates == 3 && (*day < 1 || *day > 31))
    {
        return -1;
    }

    return 0;
}


static error_t parse_options(const int key, char *arg,  struct argp_state *state)
{
    static bool groups_set = false;

    struct arguments *arguments = state->input;

    switch (key)
    {
        case 'N':
            arguments->scan_news = 1;
            break;
        case 'E':
            arguments->scan_events = 1;
            break;

        case 'v':
            arguments->verbose = 1;
            break;

        case 'g':
            if (report_config_parse(arguments->reporting_config, arg) != 0)
            {
                fprintf(stderr, "Error: invalid grouping configuration '%s'.\n",
                        arg);
                argp_usage(state);
                return -1;
            }
            groups_set = true;
            break;

        case 'd':
            arguments->directory = arg;
            break;

        case 's':
            arguments->series_file = arg;
            break;

        case 'h':
            argp_state_help(state, stdout, ARGP_HELP_STD_HELP);
            break;

        case 'b':
            if (parse_date(arg,
                        &arguments->begin_year,
                        &arguments->begin_month,
                        &arguments->begin_day
                        ) != 0)
            {
                fprintf(stderr, "Invalid date: %s\n", arg);
                return -1;
            }
            break;

        case 'e':
            if (parse_date(arg,
                   &arguments->end_year,
                   &arguments->end_month,
                   &arguments->end_day
                   ) != 0)
            {
                fprintf(stderr, "Invalid date: %s\n", arg);
                return -1;
            }
         break;

        // case 'u':
        //     argp_state_help(state, stdout, ARGP_HELP_STD_HELP);
        //     break;

        case ARGP_KEY_END:
            if (state->arg_num > 0 || groups_set==false)
            {
                //display help message if there are any extra arguments or if the group option was not set
                argp_state_help(state, stdout, ARGP_HELP_STD_HELP);
            }
            if (!arguments->scan_events && !arguments->scan_news)
            {
                arguments->scan_events = 1;
                arguments->scan_news = 1;
            }

#ifdef DEBUG
            fprintf(stdout,"[DEBUG] Pass though ARGP_KEY_END\n");
            fprintf(stdout,"[DEBUG] Arguments: directory: %s, begin: %d-%d-%d, end: %d-%d-%d, scan_news: %d, scan_events: %d, verbose: %d\n",
                    arguments->directory,
                    arguments->begin_year,
                    arguments->begin_month,
                    arguments->begin_day,
                    arguments->end_year,
                    arguments->end_month,
                    arguments->end_day,
                    arguments->scan_news,
                    arguments->scan_events,
                    arguments->verbose);
#endif

            break;

        default:
            return ARGP_ERR_UNKNOWN;
    }

    return 0;
}

void parse_arguments(const int argc, char **argv, struct arguments *arguments)
{
    static struct argp argp = {.options = options, .parser = parse_options,.args_doc = NULL,.doc = doc};

    argp_parse(&argp, argc, argv, 0/*OPTION_NO_USAGE*/, 0, arguments);
    if (arguments->scan_events == 0 && arguments->scan_news == 0)
    {
        arguments->scan_events = 1;
        arguments->scan_news = 1;
    }

}
