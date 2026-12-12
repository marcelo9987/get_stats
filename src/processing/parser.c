/*
    parser.c - get_stats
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
#include "parser.h"

#include <string.h>
#include <libxml/parser.h>
#include <libxml/tree.h>

#include "logging/logger.h"
#include "types/basic/news.h"

/* Never use the network; parse errors go to the log, not to stderr */
static const int XML_OPTIONS = XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING;

static int process_tags(void *thing, xmlDocPtr filePointer, xmlNodePtr currentAttribute, enum_content_type typeOfThing)
{
    xmlNodePtr currentTag = currentAttribute->xmlChildrenNode;

    while (currentTag != NULL)
    {
        if (currentTag != NULL && !xmlStrcmp(currentTag->name, (const xmlChar *) "tag"))
        {
            xmlChar *key = xmlGetProp(currentTag, (const xmlChar *) "key");

            if (key == NULL)
            {
                char message[FILENAME_MAX + 100];
                snprintf((char *)message, sizeof message, "Tag key is NULL in file: %s",
                         filePointer->URL != NULL ? (const char *) filePointer->URL : "(unknown)");
                log_message(WARNING, "parser", message);
                // fprintf(stderr, "Tag key is NULL\n");
                return 0;
            }
            // fprintf(stdout, "[DEBUG] Tag key: %s\n", key);
            int resultTagAddition = typeOfThing == CONTENT_EVENTS
                                        ? event_add_tag(thing, (const char *) key)
                                        : news_add_tag(thing, (const char *) key);
            if (!resultTagAddition)
            {
                char message[FILENAME_MAX + 100];
                snprintf((char *)message, sizeof message, "Failed to add tag: %s", key);
                log_message(WARNING, "parser", message);
                xmlFree(key);
                return 0;
            }
            xmlFree(key);
        }
        currentTag = currentTag->next;
    }
    return 1;
}

int parse_event_file(const char *filename, FileMetadata *metadata, EVENT **evt)
{
    if (filename == NULL || metadata == NULL)
    {
        return 1; // Invalid arguments
    }

    EVENT *event = event_create();
    if (event == NULL)
    {
        char message[100];
        snprintf(message, sizeof message, "Failed to create event for file: %s", filename);
        log_message(ERROR, "parser", message);
        return 2;
    }

    xmlDocPtr filePointer = xmlReadFile(filename, NULL, XML_OPTIONS);
    if (filePointer == NULL)
    {
        // fprintf(stderr, "Failed to parse XML file: %s\n", filename);
        char message[FILENAME_MAX + 100];
        const xmlError *error = xmlGetLastError();
        const char *reason = error != NULL && error->message != NULL ? error->message : "unknown error";
        snprintf(message, sizeof message, "Failed to parse XML file: %s: line %d: %.*s", filename,
                 error != NULL ? error->line : 0, (int) strcspn(reason, "\n"), reason);
        log_message(WARNING, "parser", message);
        event_destroy(event);
        return 3;
    }

    xmlNodePtr root = xmlDocGetRootElement(filePointer);
    if (root == NULL)
    {
        char message[FILENAME_MAX + 100];
        snprintf((char *)message, sizeof message, "Empty XML document: %s", filename);
        log_message(WARNING, "parser", message);
        event_destroy(event);
        xmlFreeDoc(filePointer);
        return 3;
    }

    if (xmlStrcmp(root->name, (const xmlChar *) "eventset"))
    {
        // fprintf(stderr, "Invalid root element in XML document: %s\n", filename);
        char message[FILENAME_MAX + 100];
        snprintf((char *)message, sizeof message, "Invalid root element in XML document: %s", filename);
        log_message(WARNING, "parser", message);
        event_destroy(event);
        xmlFreeDoc(filePointer);
        return 3;
    }

    event_set_date(event, &metadata->date);
    event_set_language(event, &metadata->language);
    event_set_identifier(event, metadata->identifier);

    xmlNodePtr currentNode = root->xmlChildrenNode;
    while (currentNode != NULL)
    {
        if (!xmlStrcmp(currentNode->name, (const xmlChar *) "event"))
        {
            xmlNodePtr currentAttribute = currentNode->xmlChildrenNode;
            while (currentAttribute != NULL)
            {
                if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "tags")))
                {
                    if (!process_tags((void *) event, filePointer, currentAttribute, metadata->type))
                    {
                        event_destroy(event);
                        xmlFreeDoc(filePointer);
                        return 4;
                    }
                }
                else if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "series")))
                {
                    xmlChar *series = xmlNodeGetContent(currentAttribute);
                    if (!event_set_series(event, (const char *) series))
                    {
                        char message[FILENAME_MAX + 100];
                        snprintf((char *)message, sizeof message, "Failed to set series: %s", series);
                        log_message(WARNING, "parser", message);
                        event_destroy(event);
                        xmlFree(series);
                        xmlFreeDoc(filePointer);
                        return 4;
                    }
                    xmlFree(series);
                }
                else if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "country")))
                {
                    xmlChar *country = xmlNodeGetContent(currentAttribute);
                    if (!event_set_country(event, (const char *) country))
                    {
                        char message[FILENAME_MAX + 100];
                        snprintf((char *)message, sizeof message, "Failed to set country: %s", country);
                        log_message(WARNING, "parser", message);
                        event_destroy(event);
                        xmlFree(country);
                        xmlFreeDoc(filePointer);
                        return 4;
                    }
                    xmlFree(country);
                }
                else if ((!xmlStrcmp(currentAttribute->name, (const xmlChar *) "city")))
                {
                    xmlChar *city = xmlNodeGetContent(currentAttribute);
                    if (!event_set_city(event, (const char *) city))
                    {
                        // fprintf(stderr, "Failed to set city: %s\n", city);
                        char message[FILENAME_MAX + 100];
                        snprintf((char *)message, sizeof message, "Failed to set city: %s", city);
                        log_message(WARNING, "parser", message);
                        event_destroy(event);
                        xmlFree(city);
                        xmlFreeDoc(filePointer);
                        return 4;
                    }
                    xmlFree(city);
                }

                currentAttribute = currentAttribute->next;
            }
        }
        currentNode = currentNode->next;
    }

    *evt = event;

    xmlFreeDoc(filePointer);
    return 0;
}

int parse_news_file(const char *filename, FileMetadata *metadata, NEWS **news)
{
    if (filename == NULL || metadata == NULL)
    {
        return 1; // Invalid arguments
    }

    NEWS *dest = news_create();
    if (dest == NULL)
    {
        char message[100];
        snprintf(message, sizeof message, "Failed to create event for file: %s", filename);
        log_message(ERROR, "parser", message);
        return 2;
    }

    xmlDocPtr filePointer = xmlReadFile(filename, NULL, XML_OPTIONS);
    if (filePointer == NULL)
    {
        char message[FILENAME_MAX + 100];
        const xmlError *error = xmlGetLastError();
        const char *reason = error != NULL && error->message != NULL ? error->message : "unknown error";
        snprintf(message, sizeof message, "Failed to parse XML file: %s: line %d: %.*s", filename,
                 error != NULL ? error->line : 0, (int) strcspn(reason, "\n"), reason);
        log_message(ERROR, "parser", message);
        // fprintf(stderr, "Failed to parse XML file: %s\n", filename);
        news_destroy(dest);
        return 3;
    }

    xmlNodePtr root = xmlDocGetRootElement(filePointer);
    if (root == NULL)
    {
        // fprintf(stderr, "Empty XML document: %s\n", filename);
        char message[FILENAME_MAX + 100];
        snprintf((char *)message, sizeof message, "Empty XML document: %s", filename);
        log_message(ERROR, "parser", message);
        // fprintf(stderr, "Empty XML document: %s\n", filename);
        news_destroy(dest);
        xmlFreeDoc(filePointer);
        return 3;
    }

    if (xmlStrcmp(root->name, (const xmlChar *) "html") &&
        xmlStrcmp(root->name, (const xmlChar *) "newsset"))
    {
        // fprintf(stderr, "Invalid root element in XML document: %s\n", filename);
        char message[FILENAME_MAX + 100];
        snprintf((char *)message, sizeof message, "Invalid root element in XML document: %s", filename);
        log_message(ERROR, "parser", message);
        news_destroy(dest);
        xmlFreeDoc(filePointer);
        return 3;
    }

    news_set_date(dest, &metadata->date);
    news_set_identifier(dest, metadata->identifier);
    if (!news_set_language(dest, &metadata->language))
    {
        // fprintf(stderr, "Failed to set language for news: %s\n", filename);
        char message[FILENAME_MAX + 100];
        snprintf((char *)message, sizeof message, "Failed to set language for news: %s", filename);
        log_message(ERROR, "parser", message);
        news_destroy(dest);
        xmlFreeDoc(filePointer);
        return 4;
    }

    xmlNodePtr currentNode = root->xmlChildrenNode;
    while (currentNode != NULL)
    {
        // fprintf(stdout, "[DEBUG] currentNode->name: %s\n", currentNode->name);


                if ((!xmlStrcmp(currentNode->name, (const xmlChar *) "tags")))
                {
                    if (!process_tags(dest, filePointer, currentNode, metadata->type))
                    {
                        // fprintf(stderr, "Failed to process tags for news: %s\n", filename);
                        char message[FILENAME_MAX + 100];
                        snprintf((char *)message, sizeof message, "Failed to process tags for news: %s", filename);
                        log_message(ERROR, "parser", message);
                        news_destroy(dest);
                        xmlFreeDoc(filePointer);
                        return 3;
                    }
                }
                else if ((!xmlStrcmp(currentNode->name, (const xmlChar *) "author")))
                {
                    //Author id="name"
                    xmlChar *author = xmlGetProp(currentNode, (const xmlChar *) "id");
                    if (!news_set_author(dest, (const char *) author))
                    {
                        char message[FILENAME_MAX + 100];
                        snprintf((char *)message, sizeof message, "Failed to set author: %s", author);
                        log_message(WARNING, "parser", message);
                        xmlFree(author);
                        xmlFreeDoc(filePointer);
                        news_destroy(dest);
                        return 4;
                    }
                    xmlFree(author);
                }



        currentNode = currentNode->next;
    }

    if (news_get_author(dest) == NULL)
    {
        news_set_author(dest, NEWS_DEFAULT_AUTHOR);
    }



    *news = dest;

    xmlFreeDoc(filePointer);
    return 0;
}
