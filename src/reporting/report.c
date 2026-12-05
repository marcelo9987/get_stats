#include "reporting/report.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types/basic/event.h"

/* --------------------------------------------------
 * Available dimensions
 * -------------------------------------------------- */

typedef struct
{
    const char *   name;
    GroupDimension dimension;
} DimensionOption;

static const DimensionOption available_dimensions[] = {
    {"year", GROUP_YEAR},
    {"series", GROUP_SERIES},
    {.name = "tag", .dimension = GROUP_TAG},
    {.name = "country", .dimension = GROUP_COUNTRY},
    {.name = "city", .dimension = GROUP_CITY},
    // {.name = "language", .dimension = GROUP_LANGUAGE}
};

#define DIMENSION_COUNT \
    (sizeof(available_dimensions) / sizeof(available_dimensions[0]))

#define UNKNOWN_VALUE "(unknown)"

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
    char * copy   = malloc(length);

    if (copy == NULL)
    {
        return NULL;
    }

    memcpy(copy, source, length);

    return copy;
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
 * Event dimension access
 * -------------------------------------------------- */

static size_t event_dimension_count(
    const EVENT *  event,
    GroupDimension dimension
)
{
    switch (dimension)
    {
        case GROUP_TAG:
        {
            size_t ntags = event_get_tag_count(event);
            return ntags > 0 ? ntags : 1;
        }

        default:
            return 1;
    }
}

static const char *event_dimension_value(
    const EVENT *  event,
    GroupDimension dimension,
    size_t         index,
    char *         buffer,
    size_t         buffer_size
)
{
    switch (dimension)
    {
        case GROUP_YEAR:
        {
            date event_date;
            if (event_is_valid_date(event))
            {
                event_date = event_get_date(event);
            }
            else
            {
                return UNKNOWN_VALUE;
            }


            snprintf(
                buffer,
                buffer_size,
                "%d",
                event_date.year
            );
        }

            return buffer;

        case GROUP_SERIES:
        {
            const char *series = event_get_series(event);
            return series != NULL ? series : UNKNOWN_VALUE;
        }

        case GROUP_TAG:
        {
            const char *tag = event_get_tag(event, index);
            return tag != NULL ? tag : UNKNOWN_VALUE;
        }

        case GROUP_COUNTRY:
        {
            const char *country = event_get_country(event);
            return country != NULL ? country : UNKNOWN_VALUE;
        }

        case GROUP_CITY:
        {
            const char *city = event_get_city(event);
            return city != NULL ? city : UNKNOWN_VALUE;
        }

        case GROUP_LANGUAGE:
        {
            const Language language = event_get_language(event);
            return language != LANG_UNKNOWN
                       ? language_name(language)
                       : UNKNOWN_VALUE;
        }
    }

    return UNKNOWN_VALUE;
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
        if (strcmp(parent->children[i]->name, name) == 0)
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
 * Recursive event insertion
 * -------------------------------------------------- */

static int insert_event(
    GroupNode *         node,
    const struct event *event,
    const ReportConfig *config,
    size_t              level
)
{
    /*
     * Count this event at the current node.
     *
     * Each event reaches a particular node only once
     * per distinct value in the current dimension.
     */

    node->items_count++;

    /* All dimensions have been processed */
    if (level >= config->count)
    {
        return 0;
    }

    GroupDimension dimension = config->dimensions[level];

    size_t values_count = event_dimension_count(
        event,
        dimension
    );

    char current_buffer[32];
    char previous_buffer[32];

    for (size_t i = 0; i < values_count; i++)
    {
        const char *value = event_dimension_value(
            event,
            dimension,
            i,
            current_buffer,
            sizeof(current_buffer)
        );

        /*
         * Avoid counting the same event twice
         * in the same branch if a value is repeated.
         */

        int duplicate = 0;

        for (size_t j = 0; j < i; j++)
        {
            const char *previous = event_dimension_value(
                event,
                dimension,
                j,
                previous_buffer,
                sizeof(previous_buffer)
            );

            if (strcmp(value, previous) == 0)
            {
                duplicate = 1;
                break;
            }
        }

        if (duplicate)
        {
            continue;
        }

        GroupNode *child = group_find_child(node, value);

        if (child == NULL)
        {
            child = group_create(value);

            if (child == NULL)
            {
                return -1;
            }

            if (group_add_child(node, child) != 0)
            {
                report_free(child);
                return -1;
            }
        }

        if (insert_event(child, event, config, level + 1) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/* --------------------------------------------------
 * Report construction
 * -------------------------------------------------- */

GroupNode *report_build(
    const struct event *const *events,
    size_t              events_count,
    const ReportConfig *config
)
{
    if (config == NULL ||
        config->dimensions == NULL ||
        config->count == 0 ||
        (events == NULL && events_count > 0))
    {
        return NULL;
    }

    GroupNode *root = group_create("ROOT");

    if (root == NULL)
    {
        return NULL;
    }

    for (size_t i = 0; i < events_count; i++)
    {
        if (insert_event(root, events[i], config, 0) != 0)
        {
            report_free(root);
            return NULL;
        }
    }

    return root;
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
