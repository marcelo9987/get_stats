/*
    series_set.h - get_stats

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

#include <stdbool.h>
#include <stddef.h>

/**
 * Set of series whose events are counted once per edition
 * @see groups.xml:
 *
 *   <serieset>
 *       <series>sfscon</series>
 *       ...
 *   </serieset>
 *
 * Names are stored without the edition year and compared
 * case-insensitively, so "sfscon" in the file matches the
 * event series "sfscon-2026", "SFSCON-2025", ...
 */
typedef struct series_set SERIES_SET;

#define SERIES_SET_DEFAULT_PATH "groups.xml"

typedef enum
{
    SERIES_SET_OK = 0,
    SERIES_SET_MISSING,     /* File does not exist */
    SERIES_SET_INVALID,     /* Not well-formed XML or root is not <serieset> */
    SERIES_SET_NO_MEMORY
} SeriesSetStatus;

/* Create an empty set. Returns NULL on allocation failure. */
SERIES_SET *series_set_create(void);

/*
 * Load the set from an XML file. On SERIES_SET_OK *set receives a new
 * set owned by the caller; on any other status *set is NULL.
 */
SeriesSetStatus series_set_load(const char *path, SERIES_SET **set);

/*
 * Add a series name (normalized: trimmed, lower-case, without a
 * trailing "-YYYY"). Blank names are ignored.
 * Returns 0 on success, -1 on error.
 */
int series_set_add(SERIES_SET *set, const char *name);

/*
 * Whether the series of an event (e.g. "sfscon-2026") belongs to
 * the set. A NULL set or series never matches.
 */
bool series_set_contains(const SERIES_SET *set, const char *series);

size_t series_set_size(const SERIES_SET *set);

void series_set_destroy(SERIES_SET *set);
