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
#include <stdio.h>

typedef struct event EVENT;

EVENT *event_create(void);
EVENT *event_clone(const EVENT *source);
void event_destroy(EVENT *event);
void event_clear(EVENT *event);

int event_populate(EVENT *event,
                   int year,
                   const char *series,
                   const char *country,
                   const char *city,
                   const char *const *tags,
                   size_t tags_count);
int event_set_year(EVENT *event, int year);
int event_set_city(EVENT *event, const char *city);
int event_set_country(EVENT *event, const char *country);
int event_set_series(EVENT *event, const char *series);
int event_add_tag(EVENT *event, const char *tag);

int event_get_year(const EVENT *event, int *year);
const char *event_get_series(const EVENT *event);
const char *event_get_country(const EVENT *event);
const char *event_get_city(const EVENT *event);
size_t event_get_tag_count(const EVENT *event);
const char *event_get_tag(const EVENT *event, size_t index);
int event_print(const EVENT *event, FILE *output);
