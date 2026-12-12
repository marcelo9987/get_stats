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
#include <unistd.h>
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

static const char *const SKIP_REASON_TEXT[SKIP_REASON_COUNT] = {
    [SKIP_BAD_DATE]        = "no valid date in the file name",
    [SKIP_BAD_NAME]        = "unusable file name (no language code, or too long)",
    [SKIP_MALFORMED_XML]   = "malformed XML or unexpected structure",
    [SKIP_INVALID_CONTENT] = "invalid content",
    [SKIP_INTERNAL_ERROR]  = "internal error (memory)",
};

/*
 * Note that the content file at PATH is left out for REASON: count it,
 * keep its name for the summary and log DETAIL (or the reason).
 */
static void record_skip(DataArchive *archive, const SkipReason reason, const char *path,
                        const char *detail)
{
    SkipReport *report = &archive->skipped;
    char message[MESSAGE_SIZE];

    if (report->count[reason] < SKIP_EXAMPLES)
    {
        snprintf(report->examples[reason][report->count[reason]], SKIP_PATH_SIZE, "%s", path);
    }
    report->count[reason]++;

    snprintf(message, sizeof message, "Skipped, %s: %s",
             detail != NULL ? detail : SKIP_REASON_TEXT[reason], path);
    log_message(WARNING, "extraction", message);
}

/* The reason for a non-zero result of parse_event_file or parse_news_file. */
static SkipReason skip_reason_of(const int parse_result)
{
    switch (parse_result)
    {
        case 3:
            return SKIP_MALFORMED_XML;
        case 4:
            return SKIP_INVALID_CONTENT;
        default: /* 1: invalid arguments, 2: allocation */
            return SKIP_INTERNAL_ERROR;
    }
}

/* Whether NAME is meant to be a content file of TYPE ("event-..." or "news-..."). */
static int has_content_prefix(const char *name, const enum_content_type type)
{
    const char *prefix = type == CONTENT_EVENTS ? "event-" : "news-";
    return strncmp(name, prefix, strlen(prefix)) == 0;
}

static void process_entry(DataArchive *archive, const char *buff, const struct dirent *file,
                          const enum_content_type type, const date *begin, const date *end)
{
    char full_path[PATH_MAX];
    const int path_length = snprintf(full_path, sizeof full_path, "%s/%s", buff, file->d_name);

    if (path_length < 0 || (size_t) path_length >= sizeof full_path)
    {
        if (has_content_prefix(file->d_name, type))
        {
            record_skip(archive, SKIP_BAD_NAME, file->d_name, "path too long");
        }
        return;
    }

    if (!is_regular_file(file, full_path))
    {
        return;
    }

    char name[FILENAME_MAX + 1];
    if (strlen(file->d_name) >= sizeof name)
    {
        if (has_content_prefix(file->d_name, type))
        {
            record_skip(archive, SKIP_BAD_NAME, full_path, "file name too long");
        }
        return;
    }

    /* Attachments (PDF, images...) are expected: logged only */
    if (!is_xml_file(file->d_name))
    {
        char message[MESSAGE_SIZE];
        snprintf(message, sizeof message, "File %s is not an XML file, skipping", file->d_name);
        log_message(INFO,"extraction", message);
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
        /* "event-2008030-01" was meant as an event: a lost one. A name
         * without the prefix is a standalone page: expected. */
        if (has_content_prefix(name, type))
        {
            record_skip(archive, SKIP_BAD_DATE, full_path, NULL);
        }
        else
        {
            char message[MESSAGE_SIZE];
            snprintf(message, sizeof message, "File %s is not a content file, skipping", name);
            log_message(INFO,"extraction", message);
        }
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
        record_skip(archive, SKIP_BAD_NAME, full_path, "no base name in the file name");
        return;
    }

    const char *code = strtok(NULL, ".");
    if (code == NULL || strlen(code) > 2)
    {
        record_skip(archive, SKIP_BAD_NAME, full_path, "no language code in the file name");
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
    int op_result;
    switch (type)
    {
        case CONTENT_NEWS:
            op_result = parse_news_file(full_path, &metadata, &news);
            if (op_result != 0)
            {
                record_skip(archive, skip_reason_of(op_result), full_path, NULL);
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
                    record_skip(archive, SKIP_INTERNAL_ERROR, full_path, "failed to replace news in vector");
                }
            }
            else if (news_vector_push(archive->news_vector, news))
            {
                record_skip(archive, SKIP_INTERNAL_ERROR, full_path, "failed to push news into vector");
            }
            news_destroy(news);
            break;

        case CONTENT_EVENTS:
            op_result = parse_event_file(full_path, &metadata, &ev);
            if (op_result != 0)
            {
                record_skip(archive, skip_reason_of(op_result), full_path, NULL);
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
                    record_skip(archive, SKIP_INTERNAL_ERROR, full_path, "failed to replace event in vector");
                }
            }
            else if (event_vector_push(archive->event_vector, ev, false) < 0)
            {
                record_skip(archive, SKIP_INTERNAL_ERROR, full_path, "failed to add event to vector");
            }
            event_destroy(ev);
            break;

        default:
            log_message(ERROR, "extraction", "Unknown content type");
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

size_t skipped_total(const DataArchive *archive)
{
    size_t total = 0;

    for (int reason = 0; reason < SKIP_REASON_COUNT; reason++)
    {
        total += archive->skipped.count[reason];
    }
    return total;
}

/* PATH without the DATA_DIR prefix and its separators, when it has it. */
static const char *relative_path(const char *path, const char *data_dir)
{
    const size_t length = data_dir != NULL ? strlen(data_dir) : 0;

    if (length > 0 && strncmp(path, data_dir, length) == 0)
    {
        path += length;
        while (*path == '/')
        {
            path++;
        }
    }
    return path;
}

void print_skip_summary(const DataArchive *archive, FILE *out, const char *data_dir, const char *log_path)
{
    const size_t total = skipped_total(archive);

    if (total == 0)
    {
        return;
    }

    /* Colour only on a terminal: a redirected stream gets plain text */
    const int colour = isatty(fileno(out));
    fprintf(out, "%sWarning:%s %zu content file%s could not be read and %s not in the statistics:\n",
            colour ? "\033[1;33m" : "", colour ? "\033[0m" : "",
            total, total == 1 ? "" : "s", total == 1 ? "is" : "are");

    for (int reason = 0; reason < SKIP_REASON_COUNT; reason++)
    {
        const size_t count = archive->skipped.count[reason];
        if (count == 0)
        {
            continue;
        }
        fprintf(out, "  %s (%zu):\n", SKIP_REASON_TEXT[reason], count);
        const size_t shown = count < SKIP_EXAMPLES ? count : SKIP_EXAMPLES;
        for (size_t i = 0; i < shown; i++)
        {
            fprintf(out, "    %s\n", relative_path(archive->skipped.examples[reason][i], data_dir));
        }
        if (count > shown)
        {
            fprintf(out, "    ... and %zu more\n", count - shown);
        }
    }

    if (log_path != NULL)
    {
        char absolute[PATH_MAX];
        fprintf(out, "Details in %s\n", realpath(log_path, absolute) != NULL ? absolute : log_path);
    }
}
