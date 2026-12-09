/*
    report.c - get_stats suite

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
#include "reporting/report.h"

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "types/basic/event.h"
#include "types/basic/news.h"
#include "util/countries.h"

/* --------------------------------------------------
 * Available dimensions
 * -------------------------------------------------- */

typedef struct
{
    const char *   name;
    GroupDimension dimension;
} DimensionOption;

static const DimensionOption available_dimensions[] = {
    {.name = "year",     .dimension = GROUP_YEAR},
    {.name = "series",   .dimension = GROUP_SERIES},
    {.name = "tag",      .dimension = GROUP_TAG},
    {.name = "country",  .dimension = GROUP_COUNTRY},
    {.name = "city",     .dimension = GROUP_CITY},
    {.name = "author",   .dimension = GROUP_AUTHOR},
    // {.name = "language", .dimension = GROUP_LANGUAGE}
};

#define DIMENSION_COUNT \
    (sizeof(available_dimensions) / sizeof(available_dimensions[0]))

#define UNKNOWN_VALUE  "unknown"
#define UNTAGGED_VALUE "untagged"

/* --------------------------------------------------
 * String utilities
 * -------------------------------------------------- */

static char *string_duplicate(const char *source)
{
    if (source == NULL)
    {
        return NULL;
    }

    const size_t length = strlen(source) + 1;
    char *       copy   = malloc(length);

    if (copy == NULL)
    {
        return NULL;
    }

    memcpy(copy, source, length);

    return copy;
}

/*
 * Returns a newly allocated copy of source with leading/trailing
 * whitespace removed and internal whitespace runs collapsed to a
 * single space. Returns NULL on allocation failure.
 */
static char *string_normalize(const char *source)
{
    const size_t length = strlen(source);
    char *       out    = malloc(length + 1);

    if (out == NULL)
    {
        return NULL;
    }

    size_t written       = 0;
    int    pending_space = 0;

    for (const unsigned char *p = (const unsigned char *) source; *p; p++)
    {
        if (isspace(*p))
        {
            pending_space = written > 0;
            continue;
        }

        if (pending_space)
        {
            out[written++] = ' ';
            pending_space  = 0;
        }

        out[written++] = (char) *p;
    }

    out[written] = '\0';
    return out;
}

/* ASCII case-insensitive comparison (locale independent). */
static int string_casecmp(const char *a, const char *b)
{
    const unsigned char *pa = (const unsigned char *) a;
    const unsigned char *pb = (const unsigned char *) b;

    while (*pa != '\0' && tolower(*pa) == tolower(*pb))
    {
        pa++;
        pb++;
    }

    return tolower(*pa) - tolower(*pb);
}

/* --------------------------------------------------
 * Configuration
 * -------------------------------------------------- */

static int dimension_from_string(
    const char *    name,
    GroupDimension *dimension
)
{
    for (size_t i = 0; i < DIMENSION_COUNT; i++)
    {
        if (strcmp(name, available_dimensions[i].name) == 0)
        {
            *dimension = available_dimensions[i].dimension;
            return 0;
        }
    }

    return -1;
}

int report_config_parse(
    ReportConfig *config,
    const char *  input
)
{
    if (config == NULL || input == NULL || *input == '\0')
    {
        fprintf(stderr, "Error: invalid configuration input, NULL or empty string.\n");
        return -1;
    }

    config->dimensions = NULL;
    config->count      = 0;

    char *copy = string_duplicate(input);

    if (copy == NULL)
    {
        return -1;
    }

    size_t capacity = 4;

    config->dimensions = malloc(
        capacity * sizeof(GroupDimension)
    );

    if (config->dimensions == NULL)
    {
        free(copy);
        return -1;
    }

    char *token = strtok(copy, ",");

    while (token != NULL)
    {
        GroupDimension dimension;

        if (dimension_from_string(token, &dimension) != 0)
        {
            free(copy);
            report_config_free(config);
            return -1;
        }

        /* Avoid repeated dimensions */
        for (size_t i = 0; i < config->count; i++)
        {
            if (config->dimensions[i] == dimension)
            {
                free(copy);
                report_config_free(config);
                return -1;
            }
        }

        if (config->count == capacity)
        {
            capacity *= 2;

            GroupDimension *tmp = realloc(
                config->dimensions,
                capacity * sizeof(GroupDimension)
            );

            if (tmp == NULL)
            {
                free(copy);
                report_config_free(config);
                return -1;
            }

            config->dimensions = tmp;
        }

        config->dimensions[config->count++] = dimension;

        token = strtok(NULL, ",");
    }

    free(copy);

    if (config->count == 0)
    {
        report_config_free(config);
        return -1;
    }

    return 0;
}

void report_config_free(ReportConfig *config)
{
    if (config == NULL)
    {
        return;
    }

    free(config->dimensions);

    config->dimensions = NULL;
    config->count      = 0;
}

/* --------------------------------------------------
 * Item dimension access
 *
 * A report item is either an event or a news item. Every
 * dimension lookup goes through these helpers, so the tree
 * construction below does not depend on the content type.
 * -------------------------------------------------- */

typedef enum
{
    ITEM_EVENT,
    ITEM_NEWS
} ItemKind;

typedef struct
{
    ItemKind kind;

    union
    {
        const EVENT *event;
        const NEWS * news;
    };
} ReportItem;

/* Whether the content type has the given dimension at all. */
static int item_has_dimension(
    const ReportItem *item,
    GroupDimension    dimension
)
{
    switch (dimension)
    {
        case GROUP_YEAR:
        case GROUP_TAG:
        case GROUP_LANGUAGE:
            return 1;

        case GROUP_SERIES:
        case GROUP_COUNTRY:
        case GROUP_CITY:
            return item->kind == ITEM_EVENT;

        case GROUP_AUTHOR:
            return item->kind == ITEM_NEWS;
    }

    return 0;
}

static size_t item_tag_count(const ReportItem *item)
{
    return item->kind == ITEM_EVENT
               ? event_get_tag_count(item->event)
               : news_get_tag_count(item->news);
}

static size_t item_dimension_count(
    const ReportItem *item,
    GroupDimension    dimension
)
{
    if (dimension == GROUP_TAG)
    {
        const size_t ntags = item_tag_count(item);
        return ntags > 0 ? ntags : 1;
    }

    return 1;
}

static const char *item_dimension_raw_value(
    const ReportItem *item,
    GroupDimension    dimension,
    size_t            index,
    char *            buffer,
    size_t            buffer_size
)
{
    const int is_event = item->kind == ITEM_EVENT;

    switch (dimension)
    {
        case GROUP_YEAR:
        {
            const date when = is_event
                                  ? event_get_date(item->event)
                                  : news_get_date(item->news);

            if ((is_event && !event_is_valid_date(item->event)) || when.year <= 0)
            {
                return NULL;
            }
            snprintf(buffer, buffer_size, "%d", when.year);
            return buffer;
        }

        case GROUP_SERIES:
            return is_event ? event_get_series(item->event) : NULL;

        case GROUP_TAG:
            return is_event
                       ? event_get_tag(item->event, index)
                       : news_get_tag(item->news, index);

        case GROUP_COUNTRY:
            return is_event ? event_get_country(item->event) : NULL;

        case GROUP_CITY:
            return is_event ? event_get_city(item->event) : NULL;

        case GROUP_AUTHOR:
            return is_event ? NULL : news_get_author(item->news);

        case GROUP_LANGUAGE:
        {
            const Language language = is_event
                                          ? event_get_language(item->event)
                                          : news_get_language(item->news);
            return language != LANG_UNKNOWN ? language_name(language) : NULL;
        }
    }

    return NULL;
}

/*
 * Returns a newly allocated, normalized value for the given dimension.
 * Missing or blank values become "unknown" ("untagged" for tags).
 * Returns NULL only on allocation failure.
 */
static char *item_dimension_value(
    const ReportItem *item,
    GroupDimension    dimension,
    size_t            index
)
{
    char        buffer[32];
    const char *raw = item_dimension_raw_value(
        item, dimension, index, buffer, sizeof(buffer));
    const char *fallback = dimension == GROUP_TAG ? UNTAGGED_VALUE : UNKNOWN_VALUE;

    if (raw == NULL)
    {
        return string_duplicate(fallback);
    }

    if (dimension == GROUP_COUNTRY && strlen(raw) == 2)
    {
        return decode_country_name(raw);
    }

    char *value = string_normalize(raw);

    if (value != NULL && *value == '\0')
    {
        free(value);
        return string_duplicate(fallback);
    }

    return value;
}

/* --------------------------------------------------
 * Tree management
 * -------------------------------------------------- */

static GroupNode *group_create(const char *name)
{
    GroupNode *node = calloc(1, sizeof(GroupNode));

    if (node == NULL)
    {
        return NULL;
    }

    node->name = string_duplicate(name);

    if (node->name == NULL)
    {
        free(node);
        return NULL;
    }

    return node;
}

static GroupNode *group_find_child(
    GroupNode * parent,
    const char *name
)
{
    for (size_t i = 0; i < parent->children_count; i++)
    {
        if (string_casecmp(parent->children[i]->name, name) == 0)
        {
            return parent->children[i];
        }
    }

    return NULL;
}

static int group_add_child(
    GroupNode *parent,
    GroupNode *child
)
{
    if (parent->children_count == parent->children_capacity)
    {
        size_t new_capacity = parent->children_capacity == 0
                                  ? 4
                                  : parent->children_capacity * 2;

        GroupNode **tmp = realloc(
            parent->children,
            new_capacity * sizeof(GroupNode *)
        );

        if (tmp == NULL)
        {
            return -1;
        }

        parent->children          = tmp;
        parent->children_capacity = new_capacity;
    }

    parent->children[parent->children_count++] = child;

    return 0;
}

void report_free(GroupNode *root)
{
    if (root == NULL)
    {
        return;
    }

    for (size_t i = 0; i < root->children_count; i++)
    {
        report_free(root->children[i]);
    }

    free(root->children);
    free(root->name);
    free(root);
}

/* --------------------------------------------------
 * Recursive item insertion
 * -------------------------------------------------- */

static int insert_item(
    GroupNode *         node,
    const ReportItem *  item,
    const ReportConfig *config,
    size_t              level
)
{
    /*
     * Count this item at the current node.
     *
     * Each item reaches a particular node only once
     * per distinct value in the current dimension.
     */

    node->items_count++;

    /* Skip dimensions this content type does not have */
    while (level < config->count &&
           !item_has_dimension(item, config->dimensions[level]))
    {
        level++;
    }

    /* All dimensions have been processed */
    if (level >= config->count)
    {
        return 0;
    }

    GroupDimension dimension = config->dimensions[level];

    size_t values_count = item_dimension_count(
        item,
        dimension
    );

    for (size_t i = 0; i < values_count; i++)
    {
        char *value = item_dimension_value(item, dimension, i);

        if (value == NULL)
        {
            return -1;
        }

        /*
         * Avoid counting the same item twice
         * in the same branch if a value is repeated
         * (after normalization).
         */

        int duplicate = 0;

        for (size_t j = 0; j < i && !duplicate; j++)
        {
            char *previous = item_dimension_value(item, dimension, j);

            if (previous == NULL)
            {
                free(value);
                return -1;
            }

            duplicate = string_casecmp(value, previous) == 0;
            free(previous);
        }

        if (duplicate)
        {
            free(value);
            continue;
        }

        GroupNode *child = group_find_child(node, value);

        if (child == NULL)
        {
            child = group_create(value);

            if (child == NULL)
            {
                free(value);
                return -1;
            }

            if (group_add_child(node, child) != 0)
            {
                free(value);
                report_free(child);
                return -1;
            }
        }
        else if (strcmp(value, child->name) < 0)
        {
            /*
             * Several spellings map to this group: keep the smallest
             * one so the displayed name does not depend on input order
             * (e.g. "Germany" wins over "germany").
             */
            free(child->name);
            child->name = value;
            value       = NULL;
        }

        free(value);

        if (insert_item(child, item, config, level + 1) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/* --------------------------------------------------
 * Deterministic ordering
 * -------------------------------------------------- */

static int is_placeholder(const char *name)
{
    return strcmp(name, UNKNOWN_VALUE) == 0 ||
           strcmp(name, UNTAGGED_VALUE) == 0;
}

static int group_compare(const void *a, const void *b)
{
    const GroupNode *left  = *(const GroupNode *const *) a;
    const GroupNode *right = *(const GroupNode *const *) b;

    /* Placeholders ("unknown", "untagged") always go last */
    const int left_placeholder  = is_placeholder(left->name);
    const int right_placeholder = is_placeholder(right->name);

    if (left_placeholder != right_placeholder)
    {
        return left_placeholder - right_placeholder;
    }

    const int cmp = string_casecmp(left->name, right->name);
    return cmp != 0 ? cmp : strcmp(left->name, right->name);
}

static void group_sort(GroupNode *node)
{
    if (node->children_count > 1)
    {
        qsort(node->children, node->children_count,
              sizeof(*node->children), group_compare);
    }

    for (size_t i = 0; i < node->children_count; i++)
    {
        group_sort(node->children[i]);
    }
}

/* --------------------------------------------------
 * Report construction
 * -------------------------------------------------- */

static int config_is_valid(const ReportConfig *config)
{
    return config != NULL &&
           config->dimensions != NULL &&
           config->count > 0;
}

/*
 * Builds the tree for items[0..count). Each element is
 * wrapped into a ReportItem of the given kind.
 */
static GroupNode *report_build_items(
    ItemKind            kind,
    const void *const * items,
    size_t              count,
    const ReportConfig *config
)
{
    if (!config_is_valid(config) || (items == NULL && count > 0))
    {
        return NULL;
    }

    GroupNode *root = group_create("ROOT");

    if (root == NULL)
    {
        return NULL;
    }

    for (size_t i = 0; i < count; i++)
    {
        ReportItem item = {.kind = kind};

        if (kind == ITEM_EVENT)
        {
            item.event = items[i];
        }
        else
        {
            item.news = items[i];
        }

        if (insert_item(root, &item, config, 0) != 0)
        {
            report_free(root);
            return NULL;
        }
    }

    group_sort(root);

    return root;
}

GroupNode *report_build(
    const struct event *const *events,
    size_t                     events_count,
    const ReportConfig *       config
)
{
    return report_build_items(
        ITEM_EVENT, (const void *const *) events, events_count, config);
}

GroupNode *report_build_news(
    const struct news *const *news,
    size_t                    news_count,
    const ReportConfig *      config
)
{
    return report_build_items(
        ITEM_NEWS, (const void *const *) news, news_count, config);
}

/* --------------------------------------------------
 * Tree output
 * -------------------------------------------------- */

static void group_print_recursive(
    const GroupNode *node,
    size_t           depth
)
{
    if (node == NULL)
    {
        return;
    }

    if (depth > 0)
    {
        for (size_t i = 0; i < depth - 1; i++)
        {
            printf("    ");
        }

        printf("%s: %zu items\n",
               node->name,
               node->items_count);
    }

    for (size_t i = 0; i < node->children_count; i++)
    {
        group_print_recursive(
            node->children[i],
            depth + 1
        );
    }
}

void report_print(const GroupNode *root)
{
    if (root == NULL)
    {
        return;
    }

    group_print_recursive(root, 0);
}
