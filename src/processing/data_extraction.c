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

#include "languages.h"
#include "libxml2/libxml/parser.h"
#include "types/basic/event.h"
#include "types/complex/dataArchive.h"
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

static int process_tags(void * thing, xmlDocPtr filePointer, xmlNodePtr currentAttribute, enum_content_type typeOfThing)
{
    xmlNodePtr currentTag = currentAttribute->xmlChildrenNode;

    while (currentTag != NULL)
    {

        if (currentTag != NULL && !xmlStrcmp(currentTag->name, (const xmlChar *) "tag"))
        {
            xmlChar *key = xmlGetProp(currentTag, (const xmlChar *) "key");

            if (key == NULL)
            {
                fprintf(stderr, "Tag key is NULL\n");
                xmlFreeDoc(filePointer);
                return 0;
            }
            // fprintf(stdout, "[DEBUG] Tag key: %s\n", key);
            int resultTagAddition = typeOfThing == CONTENT_EVENTS ? event_add_tag(thing, (const char *)key) : news_add_tag(thing, (const char *)key);
            if (!resultTagAddition)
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

static int process_xml_news(const char *filename, NEWS *news, const FileMetadata *metadata)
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

    news_set_date(news, &metadata->date);
    news_set_identifier(news, metadata->identifier);
    if (!news_set_language(news, &metadata->language))
    {
        fprintf(stderr, "Failed to set language for news: %s\n", filename);
        xmlFreeDoc(filePointer);
        return -1;
    }

    xmlNodePtr currentNode = root->xmlChildrenNode;
    while (currentNode != NULL)
    {
        // fprintf(stdout, "[DEBUG] currentNode->name: %s\n", currentNode->name);

        if (!xmlStrcmp(currentNode->name, (const xmlChar *)"news"))
        {
            xmlNodePtr currentAttribute = currentNode->xmlChildrenNode;
            while (currentAttribute != NULL)
            {
                if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "tags")))
                {

                    if (!process_tags(news, filePointer, currentAttribute, metadata->type)) return -1;
                }
                else if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "author")))
                {
                   //Author id="name"
                     xmlChar *author = xmlGetProp(currentAttribute, (const xmlChar *) "id");
                      if (!news_set_author(news, (const char *)author))
                      {
                            fprintf(stderr, "Failed to set author: %s\n", author);
                            xmlFree(author);
                            xmlFreeDoc(filePointer);
                            return -1;
                      }
                      xmlFree(author);
                }

                currentAttribute = currentAttribute->next;

            }
        }
        currentNode = currentNode->next;
    }

    if (news_get_author(news)==NULL)
    {
        news_set_author(news,"FSFE Team");
    }

    xmlFreeDoc(filePointer);
    return 1;
}

static int process_xml_event(const char *filename, EVENT *evt, const FileMetadata *metadata)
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

    event_set_date(evt, &metadata->date);
    event_set_language(evt, &metadata->language);
    event_set_identifier(evt, metadata->identifier);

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

                    if (!process_tags((void*) evt, filePointer, currentAttribute, metadata->type)) return -1;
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
    return 1;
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


    fprintf(stdout, "[DEBUG] Checking if file: %s is an XML file with extension: %s\n", filename, dot);

    return strncmp(dot, ".xml", 4) == 0;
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

    
    DataArchive *archive = (DataArchive *)malloc(sizeof(DataArchive));
    if (archive == NULL)
    {
        fprintf(stderr, "Could not allocate memory for DataArchive\n");
        closedir(directory);
        return -1;
    }

    archive->news_vector = NULL;
    archive->event_vector = NULL;

    news_vector_create(&archive->news_vector,5);
    event_vector_create(&archive->event_vector,5);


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

        if (!is_xml_file(file->d_name))
        {
            fprintf(stdout,"[DEBUG] Skipping non-XML file: %s\n", file->d_name);
            continue;
        }

        // end of checks. Valid file name, proceed with extraction
        FileMetadata metadata = {0};
        // EVENT *ev = event_create();

        strcpy(name, file->d_name);

        if (strncmp(name, ".news", 5) == 0)
        {
            // Remove only the leading dot; keep the language and XML suffix.
            memmove(name, name + 1, strlen(name));
        }


        const date date_extracted = date_from_filename(name, type);
        if (date_extracted.year == 0 || date_extracted.month == 0 || date_extracted.day == 0)
        {
            fprintf(stderr, "Failed to extract date from file name: %s\n", name);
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

        metadata.date = date_extracted;
        metadata.language = language_file;
        metadata.identifier = identifier;
        metadata.type = type;

        EVENT *ev = NULL;
        NEWS *news = NULL;
        switch (type)
        {
            case CONTENT_NEWS:
                news = news_create();
                if (news == NULL)
                {
                    fprintf(stderr, "Failed to create news for file: %s\n", full_path);
                    free(full_path);
                    continue;
                }
                if (!process_xml_news(full_path, news, &metadata))
                {
                    fprintf(stderr, "Failed to process news file: %s\n", full_path);
                    news_destroy(news);
                    free(full_path);
                    continue;
                }
                news_vector_push(archive->news_vector, news);
                news_destroy(news); // Destroy the news after pushing it to the vector
                break;
            case CONTENT_EVENTS:
                // fprintf(stdout, "[DEBUG] Processing event file: %s\n", full_path);
                ev = event_create();
                if (ev == NULL)
                {
                    fprintf(stderr, "Failed to create event for file: %s\n", full_path);
                    free(full_path);
                    continue;
                }
                if (!process_xml_event(full_path, ev, &metadata))
                {
                    fprintf(stderr, "Failed to process event file: %s\n", full_path);
                    event_destroy(ev);
                    free(full_path);
                    continue;
                }
                event_vector_push(archive->event_vector, ev);
                event_destroy(ev); // Destroy the event after pushing it to the vector
                break;
            default:
                fprintf(stderr, "Unknown content type for file: %s\n", full_path);
                free(full_path);
                event_destroy(ev);
                continue;
        }

        fprintf(stdout, "\n");
        fprintf(stdout, "\n");

        free(full_path);
    } while (file != NULL);


    for (size_t i = 0; i < event_vector_size(archive->event_vector); i++)
    {
        const EVENT *ev = event_vector_at(archive->event_vector, i);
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

    fprintf(stdout, "\n");
    for (size_t i = 0; i < news_vector_size(archive->news_vector); i++)
    {
        const NEWS *news = news_vector_at(archive->news_vector, i);
        if (news != NULL)
        {
            fprintf(stdout, "News %zu:\n", i + 1);
            news_print(news, stdout);
            if (errno==EINVAL)
            {
                // delete the news from the vector
                fprintf(stderr, "[WARNING]: news %zu has invalid data!\n", i+ 1);
                continue;
            }
            fprintf(stdout, "\n");
        }
    }

    event_vector_destroy(archive->event_vector);
    news_vector_destroy(archive->news_vector);
    free(archive);

#ifdef DEBUG
    // fprintf(stdout, "[DEBUG] total: %d files\n", stats->total.file_count);
#endif

    if (closedir(directory) == -1)
    {
        perror("closedir");
    }

    return 0;
}
