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

#include "types/basic/event.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "languages.h"


// ReSharper disable once CppClassNeverUsed
struct event
{
    char *    identifier;
    date *    date;
    char *    series;
    char *    country;
    char *    city;
    Language *language;
    char **   tags;
    size_t    tags_count;
};

static char *duplicate_string(const char *value)
{
    if (value == NULL)
    {
        return NULL;
    }

    const size_t length = strlen(value) + 1;
    char *       copy   = (char *) malloc(length);
    if (copy != NULL)
    {
        memcpy(copy, value, length);
    }
    return copy;
}

static void free_strings(char **strings, size_t count)
{
    if (strings == NULL)
    {
        return;
    }

    for (size_t i = 0; i < count; i++)
    {
        free(strings[i]);
    }
    free(strings);
}

static int duplicate_strings(char ***out, const char *const *source, size_t count)
{
    if (out == NULL || (count > 0 && source == NULL))
    {
        return 0;
    }

    *out = NULL;
    if (count == 0)
    {
        return 1;
    }

    if (count > ((size_t) -1) / sizeof(**out))
    {
        return 0;
    }

    char **copies = malloc(count * sizeof(*copies));
    if (copies == NULL)
    {
        return 0;
    }

    for (size_t i = 0; i < count; i++)
    {
        copies[i] = duplicate_string(source[i]);
        if (copies[i] == NULL)
        {
            free_strings(copies, i);
            return 0;
        }
    }

    *out = copies;
    return 1;
}

EVENT *event_create(void)
{
    EVENT *event = malloc(sizeof(*event));
    if (event == NULL)
    {
        return NULL;
    }

    event->identifier = NULL;
    event->date       = NULL;
    event->series     = NULL;
    event->country    = NULL;
    event->city       = NULL;
    event->language   = NULL;
    event->tags       = NULL;
    event->tags_count = 0;
    return event;
}

/*
 * Precondition: event is not NULL and has been initialized with event_create + event_populate.
 */
void event_clear(EVENT *event)
{
    if (event == NULL)
    {
        return;
    }

    free(event->date);
    free(event->series);
    free(event->country);
    free(event->city);
    free(event->language);
    free(event->identifier);
    free_strings(event->tags, event->tags_count);
    memset(event, 0, sizeof(*event));
}

void event_destroy(EVENT *event)
{
    if (event != NULL)
    {
        event_clear(event);
        free(event);
    }
}

int event_populate(EVENT *            event,
                   const date *       _date,
                   const char *       series,
                   const char *       country,
                   const char *       city,
                   const Language *   language,
                   const char *const *tags,
                   size_t             tags_count,
                   char *             identifier)
{
    if (event == NULL || series == NULL || _date == NULL || language == NULL ||
        identifier == NULL)
    {
        return 0;
    }

    date *date_copy = malloc(sizeof(*date_copy));
    if (date_copy == NULL)
    {
        return 0;
    }
    *date_copy = *_date;


    EVENT temporary      = {0};
    temporary.date       = date_copy;
    temporary.series     = duplicate_string(series);
    temporary.country    = country == NULL ? duplicate_string("Unknown") : duplicate_string(country);
    /*duplicate_string(country);*/
    temporary.city       = city == NULL ? duplicate_string("Unknown") : duplicate_string(city);
    temporary.identifier = duplicate_string(identifier);

    Language *language_copy = malloc(sizeof(*language_copy));
    if (language_copy == NULL)
    {
        event_clear(&temporary);
        return 0;
    }

    *language_copy = *language;

    temporary.language = language_copy;

    if (temporary.series == NULL || temporary.country == NULL || temporary.city == NULL ||
        temporary.identifier == NULL)
    {
        event_clear(&temporary);
        return 0;
    }

    if (!duplicate_strings(&temporary.tags, tags, tags_count))
    {
        event_clear(&temporary);
        return 0;
    }
    temporary.tags_count = tags_count;

    event_clear(event);
    *event = temporary;
    return 1;
}


EVENT *event_clone(const EVENT *source)
{
    if (source == NULL)
    {
        return NULL;
    }

    EVENT *copy = event_create();
    if (copy == NULL)
    {
        event_destroy(copy);
        return NULL;
    }

    if (source->date == NULL || source->language == NULL || source->series == NULL || source->identifier == NULL)
    {
        event_destroy(copy);
        return NULL;
    }
    date *date_copy = NULL;
    if (source->date != NULL)
    {
        date_copy = malloc(sizeof(*date_copy));
        if (date_copy == NULL)
        {
            event_destroy(copy);
            return NULL;
        }
        *date_copy = *source->date;
    }

    copy->date    = date_copy;
    copy->series  = duplicate_string(source->series);
    copy->country = duplicate_string(source->country);
    copy->city    = duplicate_string(source->city);
    if ((source->series != NULL && copy->series == NULL) ||
        (source->country != NULL && copy->country == NULL) ||
        (source->city != NULL && copy->city == NULL) ||
        !duplicate_strings(&copy->tags,
                           (const char *const *) source->tags,
                           source->tags_count))
    {
        event_destroy(copy);
        return NULL;
    }
    Language *language_copy = NULL;
    if (source->language != NULL)
    {
        language_copy = malloc(sizeof(*language_copy));
        if (language_copy == NULL)
        {
            event_destroy(copy);
            return NULL;
        }
        *language_copy = *source->language;
    }
    copy->language   = language_copy;
    copy->tags_count = source->tags_count;
    copy->identifier = duplicate_string(source->identifier);

    return copy;
}


int event_set_date(EVENT *event, const date *new_date)
{
    if (event == NULL || new_date == NULL)
    {
        return 0;
    }

    date *date_copy = malloc(sizeof(*date_copy));
    if (date_copy == NULL)
    {
        return 0;
    }

    *date_copy = *new_date;
    free(event->date);
    event->date = date_copy;
    return 1;
}

static int replace_string(char **target, const char *value)
{
    if (target == NULL)
    {
        return 0;
    }

    char *copy = duplicate_string(value);
    if (copy == NULL)
    {
        return 0;
    }

    if (*target != NULL)
    {
        free(*target);
    }
    *target = copy;
    return 1;
}

int event_set_identifier(EVENT *event, char *identifier)
{
    if (event == NULL || identifier == NULL)
    {
        return 0;
    }

    return replace_string(&event->identifier, identifier);
}

static const char *display_string(const char *value)
{
    if (value == NULL)
    {
        errno = EINVAL;
        return "(unset)";
    }
    return value;
}

int event_set_series(EVENT *event, const char *series)
{
    if (event == NULL)
    {
        return 0;
    }

    return replace_string(&event->series, series);
}

int event_set_country(EVENT *event, const char *country)
{
    if (event == NULL)
    {
        return 0;
    }

    return replace_string(&event->country, country);
}

int event_set_city(EVENT *event, const char *city)
{
    if (event == NULL)
    {
        return 0;
    }

    return replace_string(&event->city, city);
}

int event_set_language(EVENT *event, const Language *_language)
{
    if (event == NULL || _language == NULL)
    {
        return 0;
    }
    Language *language_copy = malloc(sizeof(Language));
    if (language_copy == NULL)
    {
        return 0;
    }

    *language_copy = *_language;
    free(event->language);
    event->language = language_copy;
    return 1;
}

int event_add_tag(EVENT *event, const char *tag)
{
    if (event == NULL || tag == NULL ||
        event->tags_count == ((size_t) -1) / sizeof(*event->tags))
    {
        return 0;
    }

    char *copy = duplicate_string(tag);
    if (copy == NULL)
    {
        return 0;
    }

    for (size_t i = 0; i < event->tags_count; i++)
    {
        if (strcmp(event->tags[i], tag) == 0)
        {
            free(copy);
            return 1;
        }
    }

    char **new_tags = realloc(event->tags,
                              (event->tags_count + 1) * sizeof(*new_tags));
    if (new_tags == NULL)
    {
        free(copy);
        return 0;
    }

    new_tags[event->tags_count] = copy;
    event->tags                 = new_tags;
    event->tags_count++;
    return 1;
}

date event_get_date(const EVENT *event)
{
    if (event == NULL || event->date == NULL)
    {
        return (date){.year = 0, .month = 0, .day = 0};
    }

    return *(event->date);
}

const char *event_get_series(const EVENT *event)
{
    if (event == NULL)
    {
        return NULL;
    }
    return event->series;
}

const char *event_get_country(const EVENT *event)
{
    if (event == NULL)
    {
        return NULL;
    }
    return event->country;
}

const char *event_get_city(const EVENT *event)
{
    if (event == NULL)
    {
        return NULL;
    }
    return event->city;
}

size_t event_get_tag_count(const EVENT *event)
{
    if (event == NULL)
    {
        return 0;
    }
    return event->tags_count;
}

const char *event_get_tag(const EVENT *event, size_t index)
{
    if (event == NULL || index >= event->tags_count)
    {
        return NULL;
    }
    return event->tags[index];
}

char *event_get_identifier(const EVENT *event)
{
    if (event == NULL)
    {
        return 0;
    }
    return event->identifier;
}

int event_print(const EVENT *event, FILE *output)
{
    if (event == NULL || output == NULL || event->date == NULL)
    {
        return 0;
    }
    fprintf(output, "Date: %04d-%02d-%02d\n", event->date->year, event->date->month, event->date->day);
    fprintf(output, "Identifier: %zu\n", event->identifier);
    fprintf(output, "Series: %s\n", display_string(event->series));
    fprintf(output, "Country: %s\n", display_string(event->country));
    fprintf(output, "City: %s\n", display_string(event->city));
    fprintf(output, "Tags:");

    for (size_t i = 0; i < event->tags_count; i++)
    {
        fprintf(output, " %s", display_string(event->tags[i]));
        if (i < event->tags_count - 1)
        {
            fprintf(output, ",");
        }
    }
    fprintf(output, "\n");

    return ferror(output) == 0;
}
