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

typedef struct news NEWS;

NEWS *news_create(void);

NEWS *news_clone(const NEWS *source);

void news_destroy(NEWS *news);

void news_clear(NEWS *news);

int news_populate(NEWS *             news,
                  const date *       _date,
                  const char *       author,
                  Language *language,
                  const char *const *translators,
                  size_t             translators_count,
                  const char *const *tags,
                  size_t             tags_count,
                  char*             identifier);


int news_set_identifier(NEWS *news, char * identifier);

int news_set_date(NEWS *news, const date *date);

int news_set_language(NEWS *news, const Language *language);

int news_set_author(NEWS *news, const char *author);

int news_add_translator(NEWS *news, const char *translator);

int news_add_tag(NEWS *news, const char *tag);


char* news_get_identifier(const NEWS *news);

date news_get_date(const NEWS *news);

const char *news_get_author(const NEWS *news);

size_t news_get_translator_count(const NEWS *news);

const char *news_get_translator(const NEWS *news, size_t index);

size_t news_get_tag_count(const NEWS *news);

const char *news_get_tag(const NEWS *news, size_t index);

int news_print(const NEWS *news, FILE *output);
