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
#include <errno.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

const char *argp_program_version = "getStats 1.0.0";
const char *argp_program_bug_address = "<marcelo.fm@fsfe.org>";

static char doc[] = "getStats -- A program for getting pages stats built for the FSFE website.";

// static char *args_docs = NULL; // not needed anymore since we are not using positional arguments

/*
 * --help lists the options in this order: argp sorts options alphabetically
 * within a group, so each one gets its own group, numbered in order.
 * Give a new option the next number where it should appear.
 */

/* Key of --usage, which has no short option (any value above 255) */
// #define OPTION_USAGE 0x100

static struct argp_option options[] =
{
    /*
     * Entries with only .doc and .group are section headers: argp prints
     * them as titles above the options of the same group.
     */
    {.doc = "Mandatory options:", .group = 1},
    {.name = "group",       .key = 'g', .arg = "DIM[,DIM...]",  .flags = 0, .group = 1,  .doc = "Comma-separated list of dimensions to group by (see DIMENSIONS below)"},

    {.doc = "Optional options:", .group = 2},
    {.name = "scan-news",   .key = 'N', .arg = 0,               .flags = 0, .group = 2,  .doc = "Scan news files"},
    {.name = "scan-events", .key = 'E', .arg = 0,               .flags = 0, .group = 2,  .doc = "Scan events files"},
    {.name = "begin",       .key = 'b', .arg = "BEGIN",         .flags = 0, .group = 3,  .doc = "Year-Month-Day starting to count (default: 1985-01-01)"},
    {.name = "end",         .key = 'e', .arg = "END",           .flags = 0, .group = 3,  .doc = "Year-Month-Day ending to count (default: December 31st of next year)"},
    {.name = "verbose",     .key = 'v', .arg = 0,               .flags = 0, .group = 4,  .doc = "Display more detailed information on output"},
    {.name = "directory",   .key = 'd', .arg = "DIR",           .flags = 0, .group = 5,  .doc = "Where is the folder located (default: .)"},
    {.name = "series-file", .key = 's', .arg = "FILE",          .flags = 0, .group = 6,  .doc = "Series counted once per edition (default: ./groups.xml)"},
    /*
     * Replace argp's built-in help options (disabled with ARGP_NO_HELP in
     * parse_arguments) so help is -h instead of -?. Group -1 lists them last.
     */
    {.name = "help",        .key = 'h', .arg = 0,               .flags = 0, .group = -1, .doc = "Give this help list"},
    {.name = "usage",       .key = 'u', .arg = 0,      .flags = 0, .group = -1, .doc = "Give a short usage message"},
    {.name = "version",     .key = 'V', .arg = 0,               .flags = 0, .group = -1, .doc = "Print program version"},
    {0}
};

/**
 * argp help filter: appends the list of grouping dimensions after the
 * options. The list comes from the reporting module, so it always matches
 * what --group accepts.
 * @param key Which part of the help is being printed.
 * @param text The text argp would print for that part.
 * @param input Unused.
 * @return TEXT unchanged, or a newly allocated string argp frees.
 */
static char *help_filter(const int key, const char *text, void *input)
{
    (void) input;

    if (key != ARGP_KEY_HELP_POST_DOC)
    {
        return (char *) text;
    }

    char *buffer = NULL;
    size_t size = 0;
    FILE *out = open_memstream(&buffer, &size);

    if (out == NULL)
    {
        return (char *) text;
    }

    if (text != NULL)
    {
        fprintf(out, "%s\n\n", text);
    }

    fputs("DIMENSIONS (for -g/--group, applied in the given order):\n", out);

    const char *name;
    GroupDimension dimension;

    for (size_t i = 0; (name = report_dimension_name(i, &dimension)) != NULL; i++)
    {
        const int events = report_dimension_supported(dimension, REPORT_EVENTS);
        const int news = report_dimension_supported(dimension, REPORT_NEWS);

        fprintf(out, "  %-10s %s%s%s\n",
                name,
                events ? "events" : "",
                events && news ? ", " : "",
                news ? "news" : "");
    }

    fputs("A dimension a content type does not have is skipped for it, e.g.\n"
          "'-g year,series,author' groups events by year/series and news by "
          "year/author.\n"
          "Items missing a value are grouped as 'no <dimension>' (e.g. 'no series'), "
          "or 'untagged' for tags.", out);

    if (fclose(out) != 0)
    {
        free(buffer);
        return (char *) text;
    }

    return buffer;
}

/**
 * Read the decimal number at *TEXT, of 1 to MAX_DIGITS digits, and move
 * *TEXT past it. No sign or spaces are accepted.
 * @return the number, or -1 if there is none or it is too long.
 */
static int read_number(const char **text, const int max_digits)
{
    int value = 0;
    int digits = 0;

    while (isdigit((unsigned char) **text))
    {
        if (++digits > max_digits)
        {
            return -1;
        }
        value = value * 10 + (**text - '0');
        (*text)++;
    }
    return digits > 0 ? value : -1;
}

/* Days of MONTH (1-12) in YEAR, leap years included. */
static int days_in_month(const int year, const int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const int leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;

    return month == 2 && leap ? 29 : days[month - 1];
}

/**
 * Parse a date given as YYYY, YYYY-MM or YYYY-MM-DD. The whole text must
 * be the date, and the date must exist (2025-02-31 does not).
 *
 * @param arg   the text of the option
 * @param year  set to the year (1-9999)
 * @param month set to the month, or 0 when not given
 * @param day   set to the day, or 0 when not given
 * @return 0 on success, -1 on error, leaving the outputs unchanged
 */
static int parse_date(const char *arg, int *year, int *month, int *day)
{
    const char *text = arg;
    int parsed_month = 0;
    int parsed_day = 0;

    const int parsed_year = read_number(&text, 4);
    if (parsed_year < 1)
    {
        return -1;
    }

    if (*text == '-')
    {
        text++;
        parsed_month = read_number(&text, 2);
        if (parsed_month < 1 || parsed_month > 12)
        {
            return -1;
        }

        if (*text == '-')
        {
            text++;
            parsed_day = read_number(&text, 2);
            if (parsed_day < 1 || parsed_day > days_in_month(parsed_year, parsed_month))
            {
                return -1;
            }
        }
    }

    if (*text != '\0')
    {
        return -1;
    }

    *year = parsed_year;
    *month = parsed_month;
    *day = parsed_day;
    return 0;
}


static error_t parse_options(const int key, char *arg,  struct argp_state *state)
{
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
            break;

        case 'd':
            arguments->directory = arg;
            break;

        case 's':
            arguments->series_file = arg;
            break;

        case 'h':
            argp_state_help(state, state->out_stream, ARGP_HELP_STD_HELP);
            break;

        case 'u':
            argp_state_help(state, state->out_stream, ARGP_HELP_USAGE | ARGP_HELP_EXIT_OK);
            break;

        case 'V':
            fprintf(state->out_stream, "%s\n", argp_program_version);
            if (!(state->flags & ARGP_NO_EXIT))
            {
                exit(EXIT_SUCCESS);
            }
            break;

        case 'b':
            if (parse_date(arg,
                        &arguments->begin_year,
                        &arguments->begin_month,
                        &arguments->begin_day
                        ) != 0)
            {
                /* Prints the message and exits with an error status */
                argp_error(state, "invalid date '%s', expected YYYY[-MM[-DD]]", arg);
                return EINVAL;
            }
            break;

        case 'e':
            if (parse_date(arg,
                   &arguments->end_year,
                   &arguments->end_month,
                   &arguments->end_day
                   ) != 0)
            {
                /* Prints the message and exits with an error status */
                argp_error(state, "invalid date '%s', expected YYYY[-MM[-DD]]", arg);
                return EINVAL;
            }
         break;

        case ARGP_KEY_END:
            /* -g is mandatory: without it there is no report to print */
            if (arguments->reporting_config == NULL ||
                arguments->reporting_config->count == 0)
            {
                argp_error(state, "missing mandatory option -g/--group "
                                  "(see DIMENSIONS in -h)");
                return EINVAL;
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
    static struct argp argp = {.options = options, .parser = parse_options,.args_doc = NULL,.doc = doc,
                               .help_filter = help_filter};

    /* ARGP_NO_HELP: -h, --usage and -V are declared in options[] instead */
    if (argp_parse(&argp, argc, argv, ARGP_NO_HELP, 0, arguments) != 0)
    {
        /* argp has already printed the reason */
        exit(EXIT_FAILURE);
    }
    if (arguments->scan_events == 0 && arguments->scan_news == 0)
    {
        arguments->scan_events = 1;
        arguments->scan_news = 1;
    }

}
