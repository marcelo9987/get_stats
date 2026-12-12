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
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <linux/limits.h>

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

/*
 * Date as one number (YYYYMMDD) so dates compare in calendar order.
 * A field left at 0 means "not set": FILL_MONTH and FILL_DAY replace it,
 * so a bound of "2025" covers the whole year (01-01 for a begin date,
 * 12-31 for an end date).
 */
static long date_key(const date *value, const int fill_month, const int fill_day)
{
    const int month = value->month != 0 ? value->month : fill_month;
    const int day   = value->day != 0 ? value->day : fill_day;

    return (long) value->year * 10000L + month * 100L + day;
}

/*
 * Whether FILE_DATE lies in [BEGIN, END], both inclusive. A NULL bound,
 * or one whose year is 0, does not limit the range on that side.
 */
static int check_date_in_range(const date file_date, const date *begin, const date *end)
{
    const long file_key = date_key(&file_date, 1, 1);

    if (begin != NULL && begin->year != 0 && file_key < date_key(begin, 1, 1))
    {
        return 0;
    }

    if (end != NULL && end->year != 0 && file_key > date_key(end, 12, 31))
    {
        return 0;
    }

    return 1;
}

/* Room for a path or file name plus the text of a log message */
#define MESSAGE_SIZE (PATH_MAX + 128)

/* Whether FILENAME ends in exactly ".xml" or ".xhtml". */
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

    char message[MESSAGE_SIZE];
    snprintf(message, sizeof message, "Checking if file: %s is an XML file with extension: %s", filename, dot);
    log_message(DEBUG,"extraction", message);

    return strcmp(dot, ".xml") == 0 || strcmp(dot, ".xhtml") == 0;
}

/*
 * Whether ENTRY, found at PATH, is a regular file. Some filesystems
 * (XFS, NFS, ...) leave d_type as DT_UNKNOWN: lstat tells then.
 * Symbolic links are skipped either way.
 */
static int is_regular_file(const struct dirent *entry, const char *path)
{
    if (entry->d_type != DT_UNKNOWN)
    {
        return entry->d_type == DT_REG;
    }

    struct stat info;
    return lstat(path, &info) == 0 && S_ISREG(info.st_mode);
}

/*
 * Translations share an identifier and are counted once. The English
 * version, the original on fsfe.org, replaces a translation stored
 * before it; otherwise the first file in name order is kept.
 */
static int replaces_translation(const Language candidate, const Language stored)
{
    return candidate == LANG_EN && stored != LANG_EN;
}

static void process_entry(DataArchive *archive, const char *buff, const struct dirent *file,
                          const enum_content_type type, const date *begin, const date *end)
{
    char full_path[PATH_MAX];
    const int path_length = snprintf(full_path, sizeof full_path, "%s/%s", buff, file->d_name);

    if (path_length < 0 || (size_t) path_length >= sizeof full_path)
    {
        log_message(WARNING,"extraction", "File path too long, skipping");
        return;
    }

    if (!is_regular_file(file, full_path))
    {
        return;
    }

    char name[FILENAME_MAX + 1];
    if (strlen(file->d_name) >= sizeof name)
    {
        log_message(WARNING,"extraction", "File name too long, skipping");
        return;
    }

    if (!is_xml_file(file->d_name))
    {
        char message[MESSAGE_SIZE];
        snprintf(message, sizeof message, "File %s is not an XML file, skipping", file->d_name);
        log_message(WARNING,"extraction", message);
        return;
    }

    if (file->d_name[0] == '.')
    {
        char message[MESSAGE_SIZE];
        snprintf(message, sizeof message, "File %s is a hidden file, skipping", file->d_name);
        log_message(INFO,"extraction", message);
        return;
    }

    // end of checks. Valid file name, proceed with extraction
    FileMetadata metadata = {0};

    strcpy(name, file->d_name);

    const date date_extracted = date_from_filename(name, type);
    if (date_extracted.year == 0 || date_extracted.month == 0 || date_extracted.day == 0)
    {
        fprintf(stderr, "Failed to extract date from file name: %s\n", name);
        return;
    }

    char message[MESSAGE_SIZE];
    snprintf(message, sizeof message, "Extracted date from file %s: %04d    %02d %02d", name, date_extracted.year, date_extracted.month, date_extracted.day);
    log_message(DEBUG,"extraction", message);

    if (!check_date_in_range(date_extracted, begin, end))
    {
#ifdef DEBUG
        fprintf(stdout, "[DEBUG] File %s is out of range\n", name);
#endif
        return;
    }

    char *identifier = strtok(name, ".");
    if (identifier == NULL)
    {
        fprintf(stderr, "Failed to extract base name from file: %s\n", name);
        return;
    }

    const char *code = strtok(NULL, ".");
    if (code == NULL || strlen(code) > 2)
    {
        return;
    }

    // no more data from the file name, so now we parse the XML file to extract the rest of the data

    snprintf(message, sizeof message, "Processing file: %s", full_path);
    log_message(DEBUG,"extraction", message);

    metadata.date = date_extracted;
    metadata.language = language_from_code(code);
    metadata.identifier = identifier;
    metadata.type = type;

    EVENT *ev = NULL;
    NEWS *news = NULL;
    size_t stored = 0;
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
                return;
            }
            /* Translations share the identifier: count each news item once */
            if (news_vector_find(archive->news_vector, news_get_identifier(news), &stored))
            {
                if (replaces_translation(news_get_language(news),
                                         news_get_language(news_vector_at(archive->news_vector, stored))) &&
                    news_vector_replace_at(archive->news_vector, stored, news) != 0)
                {
                    log_message(ERROR,"extraction", "Failed to replace news in vector");
                }
            }
            else if (news_vector_push(archive->news_vector, news))
            {
                log_message(ERROR,"extraction", "Failed to push news into vector");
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
                return;
            }
            /* Translations share the identifier: count each event once */
            if (event_vector_find(archive->event_vector, event_get_identifier(ev), &stored))
            {
                if (replaces_translation(event_get_language(ev),
                                         event_get_language(event_vector_at(archive->event_vector, stored))) &&
                    event_vector_replace_at(archive->event_vector, stored, ev) != 0)
                {
                    snprintf(message, sizeof message, "Failed to replace event from %s in vector", full_path);
                    log_message(WARNING, "extraction", message);
                }
            }
            else if (event_vector_push(archive->event_vector, ev, false) < 0)
            {
                snprintf(message, sizeof message, "Failed to add event from %s to vector", full_path);
                log_message(WARNING, "extraction", message);
            }
            event_destroy(ev);
            break;

        default:
            fprintf(stderr, "Unknown content type for file: %s\n", full_path);
            break;
    }
}

int analyze_dir(DataArchive *archive, char *    buff, const enum_content_type type, const date *begin, const date *end)
{
    char message[MESSAGE_SIZE];
    snprintf(message, sizeof message, "Starting processing directory: %s ", buff);
    log_message(DEBUG,"extraction", message);

    /* Sorted by name, so results never depend on the filesystem's order */
    struct dirent **entries = NULL;
    const int count = scandir(buff, &entries, NULL, alphasort);

    if (count < 0)
    {
        log_message(ERROR,"extraction", "Failed to read directory");
        return 1;
    }

    for (int i = 0; i < count; i++)
    {
        process_entry(archive, buff, entries[i], type, begin, end);
        free(entries[i]);
    }
    free(entries);

    log_message(DEBUG,"extraction", "Finished processing directory");
    return 0;
}
