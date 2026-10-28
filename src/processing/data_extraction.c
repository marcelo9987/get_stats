/*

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
#include "libxml2/libxml/parser.h"
#include "types/basic/event.h"
#include "types/basic/news.h"
#include "types/complex/vectors/eventVector.h"

// #undef DEBUG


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

static int process_tags(EVENT *evt, xmlDocPtr filePointer, xmlNodePtr currentAttribute)
{
    xmlNodePtr currentTag = currentAttribute->xmlChildrenNode;

    while (currentTag != NULL)
    {

        if (currentTag != NULL && !xmlStrcmp(currentTag->name, (const xmlChar *) "tag"))
        {
            xmlChar *key = xmlGetProp(currentTag, (const xmlChar *) "key");
            // fprintf(stdout, "[DEBUG] Tag key: %s\n", key);
            if (!event_add_tag(evt, (const char *)key))
            {
                fprintf(stderr, "Failed to add tag: %s\n", key);
                xmlFree(key);
                xmlFreeDoc(filePointer);
                return 0;
            }
            xmlFree(key);
        }
        currentTag = currentTag->next;
    }
    return 1;
}

static int process_xml_news(const char *filename, NEWS *news, const int verbose)
{
    if (filename == NULL)
    {
        return -1;
    }

    xmlDocPtr filePointer = xmlParseFile(filename);
    if (filePointer == NULL)
    {
        fprintf(stderr, "Failed to parse XML file: %s\n", filename);
        return -1;
    }

    xmlNodePtr root = xmlDocGetRootElement(filePointer);
    if (root == NULL)
    {
        fprintf(stderr, "Empty XML document: %s\n", filename);
        xmlFreeDoc(filePointer);
        return -1;
    }

    if (xmlStrcmp(root->name, (const xmlChar *)"newsset"))
    {
        fprintf(stderr, "Invalid root element in XML document: %s\n", filename);
        xmlFreeDoc(filePointer);
        return -1;
    }

    xmlNodePtr currentNode = root->xmlChildrenNode;
    while (currentNode != NULL)
    {
        if (!xmlStrcmp(currentNode->name, (const xmlChar *)"news"))
        {
            xmlNodePtr currentAttribute = currentNode->xmlChildrenNode;
            while (currentAttribute != NULL)
            {
                if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "tags")))
                {
                    if (!process_tags((EVENT *)news, filePointer, currentAttribute)) return -1;
                }
                else if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "translators")))
                {
                    xmlNodePtr currentTranslator = currentAttribute->xmlChildrenNode;
                    while (currentTranslator != NULL)
                    {
                        if (!xmlStrcmp(currentTranslator->name, (const xmlChar *) "translator"))
                        {
                            xmlChar *translator = xmlNodeGetContent(currentTranslator);
                            if (!news_add_translator(news, (const char *)translator))
                            {
                                fprintf(stderr, "Failed to add translator: %s\n", translator);
                                xmlFree(translator);
                                xmlFreeDoc(filePointer);
                                return -1;
                            }
                            xmlFree(translator);
                        }
                        currentTranslator = currentTranslator->next;
                    }
                }

                currentAttribute = currentAttribute->next;
            }
        }
        currentNode = currentNode->next;
    }

    xmlFreeDoc(filePointer);
    return 0;
}

static int process_xml_event(const char *filename,EVENT *evt, const int verbose)
{
    if (filename == NULL)
    {
        return -1;
    }

    xmlDocPtr filePointer = xmlParseFile(filename);
    if (filePointer == NULL)
    {
        fprintf(stderr, "Failed to parse XML file: %s\n", filename);
        return -1;
    }

    xmlNodePtr root = xmlDocGetRootElement(filePointer);
    if (root == NULL)
    {
        fprintf(stderr, "Empty XML document: %s\n", filename);
        xmlFreeDoc(filePointer);
        return -1;
    }

    if (xmlStrcmp(root->name, (const xmlChar *)"eventset"))
    {
        fprintf(stderr, "Invalid root element in XML document: %s\n", filename);
        xmlFreeDoc(filePointer);
        return -1;
    }

    xmlNodePtr currentNode = root->xmlChildrenNode;
    while (currentNode != NULL){

        // fprintf(stdout, "[DEBUG] currentNode->name: %s\n", currentNode->name);

        if (!xmlStrcmp(currentNode->name, (const xmlChar *)"event"))
        {
            xmlNodePtr currentAttribute = currentNode->xmlChildrenNode;
            while (currentAttribute != NULL)
            {
                if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "tags")))
                {

                    if (!process_tags(evt, filePointer, currentAttribute)) return -1;
                }
                else if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "series")))
                {
                    xmlChar *series = xmlNodeGetContent(currentAttribute);
                    if (!event_set_series(evt, (const char *)series))
                    {
                        fprintf(stderr, "Failed to set series: %s\n", series);
                        xmlFree(series);
                        xmlFreeDoc(filePointer);
                        return -1;
                    }
                    xmlFree(series);
                }
                else if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "country")))
                {
                    xmlChar *country = xmlNodeGetContent(currentAttribute);
                    if (!event_set_country(evt, (const char *)country))
                    {
                        fprintf(stderr, "Failed to set country: %s\n", country);
                        xmlFree(country);
                        xmlFreeDoc(filePointer);
                        return -1;
                    }
                    xmlFree(country);
                }
                else if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "city")))
                {
                    xmlChar *city = xmlNodeGetContent(currentAttribute);
                    if (!event_set_city(evt, (const char *)city))
                    {
                        fprintf(stderr, "Failed to set city: %s\n", city);
                        xmlFree(city);
                        xmlFreeDoc(filePointer);
                        return -1;
                    }
                    xmlFree(city);
                }

                currentAttribute = currentAttribute->next;

            }
        }
        currentNode = currentNode->next;
    }

    xmlFreeDoc(filePointer);
    return 0;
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


static size_t generate_identifier(const char *filename)
{
    if (filename == NULL)
    {
        return 0;
    }

    size_t identifier = 0;
    for (size_t i = 0; filename[i] != '\0'; i++)
    {
        identifier += (unsigned char) filename[i];
        identifier *= 31; // A prime number to reduce collisions
    }
    return identifier;
}

int analyze_dir(char *    buff, const enum_content_type type, const date *begin, const date *end,
                const int verbose)
{
    errno = 0;


    DIR *directory = opendir(buff);

#ifdef DEBUG
    fprintf(stdout, "\t[DEBUG]: dir: %s\n", buff);
#endif

    if (directory == NULL)
    {
        // Probably the directory does not exist, so we just skip it
        fprintf(stderr, "Could not open directory: %s\n", buff);
        return 2;
    }

#ifdef DEBUG
    fprintf(stdout, "[DEBUG] Starting processing directory\n");
#endif

    

    EVENT_VECTOR *vector = NULL;
    event_vector_create(&vector, 5);
    struct dirent *file = NULL;
    do
    {
        file = readdir(directory);
        if (file == NULL)
        {
            if (errno != 0)
            {
                perror("readdir");
                return -1;
            }
#ifdef DEBUG
            fprintf(stdout, "\t[DEBUG] Finished processing directory\n");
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
            fprintf(stderr, "File name too long: %s\n", file->d_name);
            continue;
        }



        // end of checks. Valid file name, proceed with extraction

        EVENT *ev = event_create();

        strcpy(name, file->d_name);


        const date date_extracted = date_from_filename(name, type);
        if (date_extracted.year == 0 || date_extracted.month == 0 || date_extracted.day == 0)
        {
            event_destroy(ev);
            continue;
        }

#ifdef DEBUG
        if (verbose)
        {
            fprintf(stdout, "[DEBUG] file_date: %04d-%02d-%02d\n",
                    date_extracted.year, date_extracted.month, date_extracted.day);
            fprintf(stdout, "[DEBUG] begin: %04d-%02d-%02d\n", begin->year,
                    begin->month, begin->day);
            fprintf(stdout, "[DEBUG] end: %04d-%02d-%02d\n\n", end->year,
                    end->month, end->day);
        }
#endif

        const int in_range = check_date_in_range(date_extracted, begin, end);

        if (!in_range)
        {
#ifdef DEBUG
            fprintf(stdout, "[DEBUG] File %s is out of range\n", name);
#endif
            event_destroy(ev);
            continue;
        }

        event_set_date(ev, &date_extracted);

        const char *base = strtok(name, ".");
        if (base == NULL)
        {
            event_destroy(ev);
            continue;
        }

#ifdef DEBUG
        fprintf(stdout, "[DEBUG] base: %s\n", base);
#endif
        size_t identifier = generate_identifier(base);
        // fprintf(stdout, "[DEBUG] identifier: %zu\n", identifier);

        char *code = strtok(NULL, ".");

        if (code == NULL || strlen(code) > 2)
        {
#ifdef DEBUG
            fprintf(stdout, "[DEBUG] code: %s\n", code);
#endif
            event_destroy(ev);
            continue;
        }

        const language language_file = language_from_code(code);

        // stats->months[date_extracted.month - 1].languages[language_file].file_count++;
        // stats->months[date_extracted.month - 1].file_count++;

        if (verbose == 1)
        {
            fprintf(stdout, "name: %s, language: %s\n", file->d_name,
                    language_name(language_file));
        }

        // no more data from the file name, so now we parse the XML file to extract the rest of the data

        // size_t full_path = snprintf(buff, FILENAME_MAX, "%s/%s", buff, file->d_name);
        char *full_path = malloc(strlen(buff) + strlen(file->d_name) + 2);
        snprintf(full_path, strlen(buff) + strlen(file->d_name) + 2, "%s/%s", buff, file->d_name);
        fprintf(stdout, "[DEBUG] full path: %s\n", full_path);

        switch (type)
        {
            case CONTENT_NEWS:
                // fprintf(stdout, "[DEBUG] Processing news file: %s\n", full_path);
                // process_xml_news(full_path, ev, verbose);
                break;
            case CONTENT_EVENTS:
                // fprintf(stdout, "[DEBUG] Processing event file: %s\n", full_path);
                process_xml_event(full_path, ev, verbose);
                break;
            default:
                fprintf(stderr, "Unknown content type for file: %s\n", full_path);
                free(full_path);
                event_destroy(ev);
                continue;
        }

        fprintf(stdout, "\n");
        event_vector_push(vector, ev);
        fprintf(stdout, "\n");



        free(full_path);
        event_destroy(ev);
    } while (file != NULL);


    for (size_t i = 0; i < event_vector_size(vector); i++)
    {
        const EVENT *ev = event_vector_at(vector, i);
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

    event_vector_destroy(vector);

#ifdef DEBUG
    // fprintf(stdout, "[DEBUG] total: %d files\n", stats->total.file_count);
#endif

    if (closedir(directory) == -1)
    {
        perror("closedir");
    }

    return 0;
}
