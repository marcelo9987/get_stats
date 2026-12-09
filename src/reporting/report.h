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
#pragma once

#include <stddef.h>
#include "types/basic/event.h"
#include "types/basic/news.h"

typedef enum {
    GROUP_YEAR,
    GROUP_SERIES,
    GROUP_TAG,
    GROUP_COUNTRY,
    GROUP_CITY,
    GROUP_AUTHOR,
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

/* Tree construction
 *
 * Values are trimmed and compared case-insensitively, so "Germany " and
 * "germany" share one group. Missing values go to "unknown" ("untagged"
 * for items without tags). Children are sorted alphabetically, with
 * "unknown"/"untagged" last, so output does not depend on input order.
 *
 * Dimensions that do not exist for a content type are skipped for it, so
 * one configuration can be used for both reports:
 *   events: year, series, tag, country, city
 *   news:   year, tag, author
 * e.g. "year,series,tag,author" groups events by year/series/tag and
 * news by year/tag/author.
 */
GroupNode *report_build(
    const struct event *const *events,
    size_t events_count,
    const ReportConfig *config
);

GroupNode *report_build_news(
    const struct news *const *news,
    size_t news_count,
    const ReportConfig *config
);

/* Output */
void report_print(const GroupNode *root);

/* Memory management */
void report_free(GroupNode *root);
