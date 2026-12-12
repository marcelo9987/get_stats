/*
    report.c - get_stats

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

#include <ctype.h>
#include <stdio.h>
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

/*
 * Group for items that lack a value for a dimension (e.g. old event
 * files without <series>). Each dimension has its own name, so the
 * missing group says which field was missing at every level.
 */
static const char *missing_value_label(GroupDimension dimension)
{
    switch (dimension)
    {
        case GROUP_YEAR:     return "no year";
        case GROUP_SERIES:   return "no series";
        case GROUP_TAG:      return "untagged";
        case GROUP_COUNTRY:  return "no country";
        case GROUP_CITY:     return "no city";
        case GROUP_AUTHOR:   return "no author";
        case GROUP_LANGUAGE: return "no language";
    }

    return "unknown";
}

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

const char *report_dimension_name(
    size_t          index,
    GroupDimension *dimension
)
{
    if (index >= DIMENSION_COUNT)
    {
        return NULL;
    }

    if (dimension != NULL)
    {
        *dimension = available_dimensions[index].dimension;
    }

    return available_dimensions[index].name;
}

int report_dimension_supported(
    GroupDimension dimension,
    ReportKind     kind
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
            return kind == REPORT_EVENTS;

        case GROUP_AUTHOR:
            return kind == REPORT_NEWS;
    }

    return 0;
}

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

/*
 * Replaces the dimensions of CONFIG with those listed in INPUT. On error
 * CONFIG is left unchanged; its news tags are never touched.
 */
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

    char *copy = string_duplicate(input);

    if (copy == NULL)
    {
        return -1;
    }

    size_t          capacity   = 4;
    size_t          count      = 0;
    GroupDimension *dimensions = malloc(capacity * sizeof(*dimensions));

    if (dimensions == NULL)
    {
        free(copy);
        return -1;
    }

    for (char *token = strtok(copy, ",");
         token != NULL;
         token = strtok(NULL, ","))
    {
        GroupDimension dimension;

        if (dimension_from_string(token, &dimension) != 0)
        {
            free(copy);
            free(dimensions);
            return -1;
        }

        /* Avoid repeated dimensions */
        for (size_t i = 0; i < count; i++)
        {
            if (dimensions[i] == dimension)
            {
                free(copy);
                free(dimensions);
                return -1;
            }
        }

        if (count == capacity)
        {
            capacity *= 2;

            GroupDimension *tmp = realloc(dimensions, capacity * sizeof(*dimensions));

            if (tmp == NULL)
            {
                free(copy);
                free(dimensions);
                return -1;
            }

            dimensions = tmp;
        }

        dimensions[count++] = dimension;
    }

    free(copy);

    if (count == 0)
    {
        free(dimensions);
        return -1;
    }

    free(config->dimensions);
    config->dimensions = dimensions;
    config->count      = count;
    return 0;
}

void report_config_free(ReportConfig *config)
{
    if (config == NULL)
    {
        return;
    }

    free(config->dimensions);
    for (size_t i = 0; i < config->news_tags_count; i++)
    {
        free(config->news_tags[i]);
    }
    free(config->news_tags);
    config->dimensions = NULL;
    config->count      = 0;
    config->news_tags = NULL;
    config->news_tags_count = 0;
}

int report_config_set_news_tags(
    ReportConfig *config,
    const char *input
)
{
    if (config == NULL)
    {
        fprintf(stderr, "Error: cannot set news tags on a NULL report configuration.\n");
        return -1;
    }

    char **tags = NULL;
    size_t tags_count = 0;
    char *copy = string_duplicate(input != NULL ? input : "");

    if (copy == NULL)
    {
        return -1;
    }

    for (char *token = strtok(copy, ",");
         token != NULL;
         token = strtok(NULL, ","))
    {
        char *tag = string_normalize(token);
        if (tag == NULL)
        {
            free(copy);
            for (size_t i = 0; i < tags_count; i++)
            {
                free(tags[i]);
            }
            free(tags);
            return -1;
        }
        if (*tag == '\0')
        {
            free(tag);
            free(copy);
            for (size_t i = 0; i < tags_count; i++)
            {
                free(tags[i]);
            }
            free(tags);
            return -1;
        }

        char **new_tags = realloc(tags, (tags_count + 1) * sizeof(*tags));
        if (new_tags == NULL)
        {
            free(tag);
            free(copy);
            for (size_t i = 0; i < tags_count; i++)
            {
                free(tags[i]);
            }
            free(tags);
            return -1;
        }
        tags = new_tags;
        tags[tags_count++] = tag;
    }

    free(copy);
    for (size_t i = 0; i < config->news_tags_count; i++)
    {
        free(config->news_tags[i]);
    }
    free(config->news_tags);
    config->news_tags = tags;
    config->news_tags_count = tags_count;
    return 0;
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
    const char *unit_key;
} ReportItem;

/* Whether the content type has the given dimension at all. */
static int item_has_dimension(
    const ReportItem *item,
    GroupDimension    dimension
)
{
    return report_dimension_supported(
        dimension,
        item->kind == ITEM_EVENT ? REPORT_EVENTS : REPORT_NEWS
    );
}

static size_t item_tag_count(const ReportItem *item)
{
    return item->kind == ITEM_EVENT
               ? event_get_tag_count(item->event)
               : news_get_tag_count(item->news);
}

/*
 * If VALUE, without surrounding whitespace, is two letters, stores them
 * upper-cased in CODE ("de " -> "DE") and returns 1; otherwise returns 0.
 */
static int country_code_of(const char *value, char code[3])
{
    const char *start = value;
    const char *end = value + strlen(value);

    while (start < end && isspace((unsigned char) *start))
    {
        start++;
    }
    while (end > start && isspace((unsigned char) end[-1]))
    {
        end--;
    }
    if (end - start != 2 ||
        !isalpha((unsigned char) start[0]) ||
        !isalpha((unsigned char) start[1]))
    {
        return 0;
    }

    code[0] = (char) toupper((unsigned char) start[0]);
    code[1] = (char) toupper((unsigned char) start[1]);
    code[2] = '\0';
    return 1;
}

static int is_country_code_tag(const char *tag)
{
    char code[3];

    if (!country_code_of(tag, code))
    {
        return 0;
    }

    char *country_name = decode_country_name(code);

    if (country_name == NULL)
    {
        return 0;
    }

    const int is_country = strncmp(
        country_name,
        "Unknown country code: ",
        strlen("Unknown country code: ")) != 0;
    free(country_name);
    return is_country;
}

static int is_allowed_tag(const ReportConfig *config, const char *tag)
{
    if (config->news_tags_count == 0)
    {
        return 1;
    }

    for (size_t i = 0; i < config->news_tags_count; i++)
    {
        if (string_casecmp(tag, config->news_tags[i]) == 0)
        {
            return 1;
        }
    }
    return 0;
}

static size_t item_non_country_tag_count(const ReportItem *item)
{
    const size_t count = item_tag_count(item);
    size_t       kept  = 0;

    for (size_t i = 0; i < count; i++)
    {
        const char *tag = item->kind == ITEM_EVENT
                              ? event_get_tag(item->event, i)
                              : news_get_tag(item->news, i);
        if (tag != NULL && !is_country_code_tag(tag))
        {
            kept++;
        }
    }

    return kept;
}

static size_t item_dimension_count(
    const ReportItem *item,
    GroupDimension    dimension
)
{
    if (dimension == GROUP_TAG)
    {
        const size_t ntags = item_non_country_tag_count(item);
        return ntags > 0 ? ntags : 1;
    }

    return 1;
}

static const char *item_dimension_raw_value(
    const ReportItem *item,
    const ReportConfig *config,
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
        {
            const size_t count = item_tag_count(item);
            size_t       visible_index = 0;

            for (size_t i = 0; i < count; i++)
            {
                const char *tag = is_event
                                      ? event_get_tag(item->event, i)
                                      : news_get_tag(item->news, i);
                if (tag == NULL || is_country_code_tag(tag))
                {
                    continue;
                }
                if (visible_index++ == index)
                {
                    if (!is_event && !is_allowed_tag(config, tag))
                    {
                        return "other tags";
                    }
                    return tag;
                }
            }
            return NULL;
        }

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
 * Missing or blank values become the dimension's missing-value label
 * ("no series", "no country", "untagged", ...) and set *IS_MISSING.
 * Returns NULL only on allocation failure.
 */
static char *item_dimension_value(
    const ReportItem *item,
    const ReportConfig *config,
    GroupDimension    dimension,
    size_t            index,
    int *             is_missing
)
{
    char        buffer[32];
    const char *raw = item_dimension_raw_value(
        item, config, dimension, index, buffer, sizeof(buffer));
    const char *fallback = missing_value_label(dimension);

    *is_missing = 0;

    if (raw == NULL)
    {
        *is_missing = 1;
        return string_duplicate(fallback);
    }

    char code[3];

    /* Two-letter values are ISO codes ("de", " DE"); full names are kept */
    if (dimension == GROUP_COUNTRY && country_code_of(raw, code))
    {
        return decode_country_name(code);
    }

    char *value = string_normalize(raw);

    if (value != NULL && *value == '\0')
    {
        free(value);
        *is_missing = 1;
        return string_duplicate(fallback);
    }

    return value;
}

static int item_unit_key(
    const ReportItem *item,
    const ReportConfig *config,
    char **key
)
{
    const char *prefix;
    const char *value;
    char *normalized = NULL;

    *key = NULL;

    if (item->kind == ITEM_EVENT && config->grouped_series != NULL &&
        series_set_contains(
            config->grouped_series, event_get_series(item->event)))
    {
        normalized = string_normalize(event_get_series(item->event));

        if (normalized == NULL)
        {
            return -1;
        }

        prefix = "series:";
        value  = normalized;
    }
    else
    {
        prefix = "item:";
        value = item->kind == ITEM_EVENT
                    ? event_get_identifier(item->event)
                    : news_get_identifier(item->news);

        if (value == NULL)
        {
            return 0;
        }
    }

    const size_t key_length = strlen(prefix) + strlen(value) + 1;
    *key = malloc(key_length);

    if (*key == NULL)
    {
        free(normalized);
        return -1;
    }

    snprintf(*key, key_length, "%s%s", prefix, value);
    free(normalized);
    return 0;
}

/* --------------------------------------------------
 * Tree management
 * -------------------------------------------------- */

static GroupNode *group_create(const char *name, int is_missing)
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

    node->is_missing = is_missing;
    return node;
}

/*
 * A missing-value group never matches a real value, even one spelled
 * like its label (e.g. a city actually called "no city").
 */
static GroupNode *group_find_child(
    GroupNode * parent,
    const char *name,
    int         is_missing
)
{
    for (size_t i = 0; i < parent->children_count; i++)
    {
        if (parent->children[i]->is_missing == is_missing &&
            string_casecmp(parent->children[i]->name, name) == 0)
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

static int node_has_unit(const GroupNode *node, const char *key)
{
    for (size_t i = 0; i < node->seen_units_count; i++)
    {
        if (string_casecmp(node->seen_units[i], key) == 0)
        {
            return 1;
        }
    }

    return 0;
}

static int node_add_unit(GroupNode *node, const char *key)
{
    if (node->seen_units_count == node->seen_units_capacity)
    {
        const size_t new_capacity = node->seen_units_capacity == 0
                                        ? 4
                                        : node->seen_units_capacity * 2;
        char **tmp = realloc(
            node->seen_units,
            new_capacity * sizeof(char *)
        );

        if (tmp == NULL)
        {
            return -1;
        }

        node->seen_units          = tmp;
        node->seen_units_capacity = new_capacity;
    }

    char *copy = string_duplicate(key);

    if (copy == NULL)
    {
        return -1;
    }

    node->seen_units[node->seen_units_count++] = copy;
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

    for (size_t i = 0; i < root->seen_units_count; i++)
    {
        free(root->seen_units[i]);
    }

    free(root->seen_units);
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
    /* Sessions count every item; events count each unit once per node. */
    node->sessions_count++;

    if (item->unit_key == NULL)
    {
        node->events_count++;
    }
    else if (!node_has_unit(node, item->unit_key))
    {
        if (node_add_unit(node, item->unit_key) != 0)
        {
            return -1;
        }

        node->events_count++;
    }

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
        int   is_missing;
        char *value = item_dimension_value(item, config, dimension, i, &is_missing);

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
            int   previous_missing;
            char *previous = item_dimension_value(
                item, config, dimension, j, &previous_missing);

            if (previous == NULL)
            {
                free(value);
                return -1;
            }

            duplicate = previous_missing == is_missing &&
                        string_casecmp(value, previous) == 0;
            free(previous);
        }

        if (duplicate)
        {
            free(value);
            continue;
        }

        GroupNode *child = group_find_child(node, value, is_missing);

        if (child == NULL)
        {
            child = group_create(value, is_missing);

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

static int group_compare(const void *a, const void *b)
{
    const GroupNode *left  = *(const GroupNode *const *) a;
    const GroupNode *right = *(const GroupNode *const *) b;

    /* Missing-value groups ("no series", "untagged", ...) always go last */
    if (left->is_missing != right->is_missing)
    {
        return left->is_missing - right->is_missing;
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

    GroupNode *root = group_create("ROOT", 0);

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

        char *key = NULL;

        if (item_unit_key(&item, config, &key) != 0)
        {
            report_free(root);
            return NULL;
        }

        item.unit_key = key;
        int insert_result = insert_item(root, &item, config, 0);
        free(key);

        if (insert_result != 0)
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

static void print_counts(
    size_t     events,
    size_t     sessions,
    ReportKind kind
)
{
    if (kind == REPORT_NEWS)
    {
        printf("%zu news", events);
        return;
    }

    printf("%zu %s", events, events == 1 ? "event" : "events");

    if (sessions != events)
    {
        printf(" (%zu %s)", sessions, sessions == 1 ? "session" : "sessions");
    }
}

static void group_print_recursive(
    const GroupNode *node,
    size_t           depth,
    ReportKind       kind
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

        printf("%s: ", node->name);
        print_counts(node->events_count, node->sessions_count, kind);
        printf("\n");
    }

    for (size_t i = 0; i < node->children_count; i++)
    {
        group_print_recursive(
            node->children[i],
            depth + 1,
            kind
        );
    }
}

void report_print(const GroupNode *root, ReportKind kind)
{
    if (root == NULL)
    {
        return;
    }

    group_print_recursive(root, 0, kind);
}

void report_print_total(const GroupNode *root, ReportKind kind)
{
    if (root == NULL)
    {
        return;
    }

    printf("Total %s: %zu", kind == REPORT_NEWS ? "news" : "events", root->events_count);

    if (kind == REPORT_EVENTS && root->sessions_count != root->events_count)
    {
        printf(" (%zu %s)", root->sessions_count,
               root->sessions_count == 1 ? "session" : "sessions");
    }

    printf("\n");
}
