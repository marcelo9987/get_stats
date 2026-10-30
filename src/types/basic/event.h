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

#include "date.h"
#include "languages.h"

#define ERR_UNSET_FIELD

typedef struct event EVENT;

EVENT *event_create(void);

EVENT *event_clone(const EVENT *source);

void event_destroy(EVENT *event);

void event_clear(EVENT *event);


int event_populate(EVENT *event, const date *_date, const char *series, const char *country, const char *city,
                   const Language *language,
                   const char *const *tag, size_t tags_count, char *identifier);

int event_set_identifier(EVENT *event, char* identifier);

int event_set_date(EVENT *event, const date *date);

int event_set_city(EVENT *event, const char *city);

int event_set_language(EVENT *event, const Language *language);

int event_set_country(EVENT *event, const char *country);

int event_set_series(EVENT *event, const char *series);

int event_add_tag(EVENT *event, const char *tag);


date event_get_date(const EVENT *event);

const char *event_get_series(const EVENT *event);

const char *event_get_country(const EVENT *event);

const char *event_get_city(const EVENT *event);

size_t event_get_tag_count(const EVENT *event);

const char *event_get_tag(const EVENT *event, size_t index);

char *event_get_identifier(const EVENT *event);


int event_print(const EVENT *event, FILE *output);
