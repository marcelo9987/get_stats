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

#include "event.h"

#include <stdlib.h>
#include <string.h>

struct event
{
    int year;
    char *series;
    char *country;
    char *city;
    char **tags;
    size_t tags_count;
};

static char *duplicate_string(const char *value)
{
    if (value == NULL)
    {
        return NULL;
    }

    const size_t length = strlen(value) + 1;
    char *copy = (char *) malloc(length);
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

static int duplicate_strings(char ***out,
                              const char *const *source,
                              size_t count)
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

    if (count > ((size_t)-1) / sizeof(**out))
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

    event->year = 0;
    event->series = NULL;
    event->country = NULL;
    event->city = NULL;
    event->tags = NULL;
    event->tags_count = 0;
    return event;
}

void event_clear(EVENT *event)
{
    if (event == NULL)
    {
        return;
    }

    free(event->series);
    free(event->country);
    free(event->city);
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

int event_populate(EVENT *event,
                   int year,
                   const char *series,
                   const char *country,
                   const char *city,
                   const char *const *tags,
                   size_t tags_count)
{
    if (event == NULL || series == NULL || country == NULL || city == NULL)
    {
        return 0;
    }

    EVENT temporary = {0};
    temporary.year = year;
    temporary.series = duplicate_string(series);
    temporary.country = duplicate_string(country);
    temporary.city = duplicate_string(city);

    if (temporary.series == NULL || temporary.country == NULL ||
        temporary.city == NULL)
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

    copy->year = source->year;
    copy->series = duplicate_string(source->series);
    copy->country = duplicate_string(source->country);
    copy->city = duplicate_string(source->city);
    if ((source->series != NULL && copy->series == NULL) ||
        (source->country != NULL && copy->country == NULL) ||
        (source->city != NULL && copy->city == NULL) ||
        !duplicate_strings(&copy->tags,
                           (const char *const *)source->tags,
                           source->tags_count))
    {
        event_destroy(copy);
        return NULL;
    }
    copy->tags_count = source->tags_count;
    return copy;
}

int event_set_year(EVENT *event, int year)
{
    if (event == NULL)
    {
        return 0;
    }

    event->year = year;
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

    free(*target);
    *target = copy;
    return 1;
}

static const char *display_string(const char *value)
{
    if (value == NULL)
    {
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

int event_add_tag(EVENT *event, const char *tag)
{
    if (event == NULL || tag == NULL ||
        event->tags_count == ((size_t)-1) / sizeof(*event->tags))
    {
        return 0;
    }

    char *copy = duplicate_string(tag);
    if (copy == NULL)
    {
        return 0;
    }

    char **new_tags = realloc(event->tags,
                              (event->tags_count + 1) * sizeof(*new_tags));
    if (new_tags == NULL)
    {
        free(copy);
        return 0;
    }

    new_tags[event->tags_count] = copy;
    event->tags = new_tags;
    event->tags_count++;
    return 1;
}

int event_get_year(const EVENT *event, int *year)
{
    if (event == NULL || year == NULL)
    {
        return 0;
    }
    *year = event->year;
    return 1;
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

int event_print(const EVENT *event, FILE *output)
{
    if (event == NULL || output == NULL)
    {
        return 0;
    }

    fprintf(output, "Year: %d\n", event->year);
    fprintf(output, "Series: %s\n", display_string(event->series));
    fprintf(output, "Country: %s\n", display_string(event->country));
    fprintf(output, "City: %s\n", display_string(event->city));
    fprintf(output, "Tags:");

    for (size_t i = 0; i < event->tags_count; i++)
    {
        fprintf(output, " %s", display_string(event->tags[i]));
    }
    fprintf(output, "\n");

    return ferror(output) == 0;
}
