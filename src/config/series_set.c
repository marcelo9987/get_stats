/*
    series_set.c - get_stats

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
#include "config/series_set.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <libxml/parser.h>
#include <libxml/tree.h>

#define YEAR_SUFFIX_LENGTH 5 /* "-YYYY" */

struct series_set
{
    char **names;
    size_t count;
    size_t capacity;
};

/* --------------------------------------------------
 * Name normalization
 * -------------------------------------------------- */

static bool has_year_suffix(const char *name, size_t length)
{
    if (length <= YEAR_SUFFIX_LENGTH)
    {
        return false;
    }

    const char *suffix = name + length - YEAR_SUFFIX_LENGTH;

    if (suffix[0] != '-')
    {
        return false;
    }

    for (size_t i = 1; i < YEAR_SUFFIX_LENGTH; i++)
    {
        if (!isdigit((unsigned char) suffix[i]))
        {
            return false;
        }
    }

    return true;
}

/*
 * Returns a newly allocated copy of name without surrounding
 * whitespace, in lower case and without a trailing "-YYYY".
 * Returns NULL on allocation failure.
 */
static char *normalize_name(const char *name)
{
    while (isspace((unsigned char) *name))
    {
        name++;
    }

    size_t length = strlen(name);

    while (length > 0 && isspace((unsigned char) name[length - 1]))
    {
        length--;
    }

    if (has_year_suffix(name, length))
    {
        length -= YEAR_SUFFIX_LENGTH;
    }

    char *normalized = malloc(length + 1);

    if (normalized == NULL)
    {
        return NULL;
    }

    for (size_t i = 0; i < length; i++)
    {
        normalized[i] = (char) tolower((unsigned char) name[i]);
    }
    normalized[length] = '\0';

    return normalized;
}

/* --------------------------------------------------
 * Set management
 * -------------------------------------------------- */

SERIES_SET *series_set_create(void)
{
    return calloc(1, sizeof(SERIES_SET));
}

void series_set_destroy(SERIES_SET *set)
{
    if (set == NULL)
    {
        return;
    }

    for (size_t i = 0; i < set->count; i++)
    {
        free(set->names[i]);
    }

    free(set->names);
    free(set);
}

size_t series_set_size(const SERIES_SET *set)
{
    return set != NULL ? set->count : 0;
}

static bool contains_normalized(const SERIES_SET *set, const char *normalized)
{
    for (size_t i = 0; i < set->count; i++)
    {
        if (strcmp(set->names[i], normalized) == 0)
        {
            return true;
        }
    }

    return false;
}

int series_set_add(SERIES_SET *set, const char *name)
{
    if (set == NULL || name == NULL)
    {
        return -1;
    }

    char *normalized = normalize_name(name);

    if (normalized == NULL)
    {
        return -1;
    }

    if (*normalized == '\0' || contains_normalized(set, normalized))
    {
        free(normalized);
        return 0;
    }

    if (set->count == set->capacity)
    {
        const size_t capacity = set->capacity == 0 ? 8 : set->capacity * 2;
        char **      names    = realloc(set->names, capacity * sizeof(*names));

        if (names == NULL)
        {
            free(normalized);
            return -1;
        }

        set->names    = names;
        set->capacity = capacity;
    }

    set->names[set->count++] = normalized;
    return 0;
}

bool series_set_contains(const SERIES_SET *set, const char *series)
{
    if (set == NULL || series == NULL || set->count == 0)
    {
        return false;
    }

    char *normalized = normalize_name(series);

    if (normalized == NULL)
    {
        return false;
    }

    const bool found = *normalized != '\0' && contains_normalized(set, normalized);

    free(normalized);
    return found;
}

/* --------------------------------------------------
 * Loading from XML
 * -------------------------------------------------- */

static bool file_exists(const char *path)
{
    struct stat info;
    return stat(path, &info) == 0;
}

static SeriesSetStatus read_serieset(xmlNodePtr root, SERIES_SET *set)
{
    for (xmlNodePtr node = root->children; node != NULL; node = node->next)
    {
        if (node->type != XML_ELEMENT_NODE ||
            xmlStrcmp(node->name, (const xmlChar *) "series") != 0)
        {
            continue;
        }

        xmlChar *content = xmlNodeGetContent(node);

        if (content == NULL)
        {
            continue;
        }

        const int added = series_set_add(set, (const char *) content);
        xmlFree(content);

        if (added != 0)
        {
            return SERIES_SET_NO_MEMORY;
        }
    }

    return SERIES_SET_OK;
}

SeriesSetStatus series_set_load(const char *path, SERIES_SET **set)
{
    if (set == NULL)
    {
        return SERIES_SET_INVALID;
    }

    *set = NULL;

    if (path == NULL || !file_exists(path))
    {
        return SERIES_SET_MISSING;
    }

    xmlDocPtr document = xmlReadFile(path, NULL, XML_PARSE_NONET);

    if (document == NULL)
    {
        return SERIES_SET_INVALID;
    }

    xmlNodePtr root = xmlDocGetRootElement(document);

    if (root == NULL || xmlStrcmp(root->name, (const xmlChar *) "serieset") != 0)
    {
        xmlFreeDoc(document);
        return SERIES_SET_INVALID;
    }

    SERIES_SET *loaded = series_set_create();

    if (loaded == NULL)
    {
        xmlFreeDoc(document);
        return SERIES_SET_NO_MEMORY;
    }

    const SeriesSetStatus status = read_serieset(root, loaded);
    xmlFreeDoc(document);

    if (status != SERIES_SET_OK)
    {
        series_set_destroy(loaded);
        return status;
    }

    *set = loaded;
    return SERIES_SET_OK;
}
