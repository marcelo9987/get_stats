#pragma once

#include <stddef.h>
#include "types/basic/event.h"

typedef enum {
    GROUP_YEAR,
    GROUP_SERIES,
    GROUP_TAG,
    GROUP_COUNTRY,
    GROUP_CITY,
    GROUP_LANGUAGE
} GroupDimension;

typedef struct {
    GroupDimension *dimensions;
    size_t count;
} ReportConfig;

typedef struct GroupNode {
    char *name;

    size_t items_count;

    struct GroupNode **children;
    size_t children_count;
    size_t children_capacity;
} GroupNode;

/* Configuration */
int report_config_parse(
    ReportConfig *config,
    const char *input
);

void report_config_free(ReportConfig *config);

/* Tree construction */
GroupNode *report_build(
    const struct event *const *events,
    size_t events_count,
    const ReportConfig *config
);

/* Output */
void report_print(const GroupNode *root);

/* Memory management */
void report_free(GroupNode *root);
