/*
    data_extraction.c - Data extraction from XML files for getStats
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

#include "data_extraction.h"

#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "../util/languages.h"
#include "parser.h"
#include "libxml2/libxml/parser.h"
#include "logging/logger.h"
#include "types/basic/event.h"
#include "types/complex/dataArchive.h"
#include "types/complex/vectors/eventVector.h"


static date date_from_filename(const char *filename, const enum_content_type type)
{
    date file_date = {0};

    if (filename == NULL)
    {
        fprintf(stderr, "Error: filename is NULL\n");
        return file_date;
    }

    const char *format_string =((type == CONTENT_EVENTS)?"event-%4d%2d%2d-":"news-%4d%2d%2d-");

    int elems_read = sscanf(filename, format_string, &file_date.year, &file_date.month, &file_date.day);
    if (elems_read!= 3)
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

static int is_xml_file(const char *filename)
{
    if (filename == NULL)
    {
        return 0;
    }

    const char *dot = strrchr(filename, '.');
    if (!dot || dot == filename)
    {
        return 0;
    }


    char *message = (char *)malloc(strlen(filename) + 50);
    snprintf(message, strlen(filename) + 50, "Checking if file: %s is an XML file with extension: %s", filename, dot);
    log_message(DEBUG,"extraction", message);
    free(message);

    return (strncmp(dot, ".xml\0", 5) == 0) || (strncmp(dot, ".xhtml\0", 6) == 0);
}


int analyze_dir(DataArchive *archive, char *    buff, const enum_content_type type, const date *begin, const date *end)
{
    errno = 0;


    DIR *directory = opendir(buff);

    char *full_message = (char *)malloc(strlen(buff) + 50);
    snprintf(full_message, strlen(buff) + 50, "Starting processing directory: %s ", buff);
    log_message(DEBUG,"extraction", full_message);
    free(full_message);

    if (directory == NULL)
    {
        log_message(ERROR,"extraction", "Failed to open directory");
        return 1;
    }


    struct dirent *file = NULL;
    do
    {
        file = readdir(directory);
        if (file == NULL)
        {
            if (errno != 0)
            {
                log_message(ERROR,"extraction", "Error reading directory");
                perror("readdir");
                return 2;
            }
            log_message(DEBUG,"extraction", "Finished processing directory");
            break;
        }
        if (file->d_type != DT_REG)
        {
            continue;
        }

        char name[FILENAME_MAX + 1];
        if (strlen(file->d_name) >= sizeof name)
        {
            log_message(WARNING,"extraction", "File name too long, skipping");
            continue;
        }

        if (!is_xml_file(file->d_name))
        {
            char message[100];
            snprintf(message, sizeof message, "File %s is not an XML file, skipping", file->d_name);
            log_message(WARNING,"extraction", message);
            continue;
        }

        if (file->d_name[0] == '.')
        {
            char message[100];
            snprintf(message, sizeof message, "File %s is a hidden file, skipping", file->d_name);
            log_message(INFO,"extraction", message);
            continue;
        }

        // end of checks. Valid file name, proceed with extraction
        FileMetadata metadata = {0};
        // EVENT *ev = event_create();

        strcpy(name, file->d_name);


        const date date_extracted = date_from_filename(name, type);
        if (date_extracted.year == 0 || date_extracted.month == 0 || date_extracted.day == 0)
        {
            fprintf(stderr, "Failed to extract date from file name: %s\n", name);
            continue;
        }

        char message[100];
        snprintf(message, sizeof message, "Extracted date from file %s: %04d    %02d %02d", name, date_extracted.year, date_extracted.month, date_extracted.day);
        log_message(DEBUG,"extraction", message);

        const int in_range = check_date_in_range(date_extracted, begin, end);

        if (!in_range)
        {
#ifdef DEBUG
            fprintf(stdout, "[DEBUG] File %s is out of range\n", name);
#endif
            continue;
        }


        const char *base = strtok(name, ".");
        if (base == NULL)
        {
            fprintf(stderr, "Failed to extract base name from file: %s\n", name);
            continue;
        }

#ifdef DEBUG
        fprintf(stdout, "[DEBUG] base: %s\n", base);
#endif
        char * identifier = base;
        char *code = NULL;
        // fprintf(stdout, "[DEBUG] identifier: %zu\n", identifier);

        code = strtok(NULL, ".");

        if (code == NULL || strlen(code) > 2)
        {
#ifdef DEBUG
            fprintf(stdout, "[DEBUG] code: %s\n", code);
#endif
            continue;
        }

        const Language language_file = language_from_code(code);


        // no more data from the file name, so now we parse the XML file to extract the rest of the data

        char *full_path = malloc(strlen(buff) + strlen(file->d_name) + 2);
        snprintf(full_path, strlen(buff) + strlen(file->d_name) + 2, "%s/%s", buff, file->d_name);

        char *message_full_path = (char *)malloc(strlen(full_path) + 50);
        snprintf(message_full_path, strlen(full_path) + 50, "Processing file: %s", full_path);
        log_message(DEBUG,"extraction", message_full_path);
        free(message_full_path);

        metadata.date = date_extracted;
        metadata.language = language_file;
        metadata.identifier = identifier;
        metadata.type = type;

        EVENT *ev = NULL;
        NEWS *news = NULL;
        int op_result = 9;
        switch (type)
        {
            case CONTENT_NEWS:
                op_result = parse_news_file(full_path, &metadata, &news);
                if (op_result != 0)
                {
                    if (op_result == 1)
                    {
                        fprintf(stderr, "Invalid arguments for parsing news file: %s\n", full_path);
                    }
                    else if (op_result == 2)
                    {
                        fprintf(stderr, "Failed to create news object for file: %s\n", full_path);
                    }
                    else if (op_result == 3)
                    {
                        fprintf(stderr, "XML related error: %s\n", full_path);
                    }
                    else if (op_result == 4)
                    {
                        fprintf(stderr, "Failed when manipulating news object: %s\n", full_path);
                    }
                    else
                    {
                        fprintf(stderr, "Unknown error occurred while processing news file: %s\n", full_path);
                    }
                    fprintf(stderr, "Failed to process news file: %s\n", full_path);
                    news_destroy(news);
                    free(full_path);
                    continue;
                }
                // news_print(news, stdout);
                /* Translations share the identifier: count each news item once */
                if (news_vector_contains(archive->news_vector, news_get_identifier(news)))
                {
                    news_destroy(news);
                    break;
                }
                if (news_vector_push(archive->news_vector, news))
                {
                    log_message(ERROR,"extraction", "Failed to push news into vector");
                    news_destroy(news);
                    free(full_path);
                    continue;
                }
                news_destroy(news);
                break;
            case CONTENT_EVENTS:


                op_result = parse_event_file(full_path, &metadata, &ev);
                if (op_result != 0)
                {
                    if (op_result == 1)
                    {
                        fprintf(stderr, "Invalid arguments for parsing event file: %s\n", full_path);
                    }
                    else if (op_result == 2)
                    {
                        fprintf(stderr, "Failed to create event object for file: %s\n", full_path);
                    }
                    else if (op_result == 3)
                    {
                        fprintf(stderr, "XML related error: %s\n", full_path);
                    }
                    else if (op_result == 4)
                    {
                        fprintf(stderr, "Failed when manipulating event object: %s\n", full_path);
                    }
                    else
                    {
                        fprintf(stderr, "Unknown error occurred while processing event file: %s\n", full_path);
                    }
                    fprintf(stderr, "Failed to process event file: %s\n", full_path);
                    event_destroy(ev);
                    free(full_path);
                    continue;
                }
                const int push_result = event_vector_push(archive->event_vector, ev, true);
                if (push_result < 0)
                {
                    char warning[512];
                    snprintf(warning, sizeof warning,
                             "Failed to add event from %s to vector",
                             full_path);
                    log_message(WARNING, "extraction", warning);
                }
                event_destroy(ev);
                break;
            default:
                fprintf(stderr, "Unknown content type for file: %s\n", full_path);
                free(full_path);
                continue;
        }

        free(full_path);
    } while (file != NULL);

    if (closedir(directory) == -1)
    {
        perror("closedir");
    }

    return 0;
}
