/*
    NewsVector.h - News vector structure for getStats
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

#include "types/basic/news.h"

typedef struct news_vector NEWS_VECTOR;

int news_vector_create(NEWS_VECTOR **out, size_t initial_capacity);
void news_vector_destroy(NEWS_VECTOR *vector);
size_t news_vector_size(const NEWS_VECTOR *vector);
int news_vector_push(NEWS_VECTOR *vector, const NEWS *news);
/** True if a news item with the same identifier is already stored. */
bool news_vector_contains(const NEWS_VECTOR *vector, const char *identifier);
/**
 * Looks up the news item with IDENTIFIER. When found, stores its position
 * in *INDEX (if INDEX is not NULL) and returns true.
 */
bool news_vector_find(const NEWS_VECTOR *vector, const char *identifier, size_t *index);
/**
 * Replaces the item at INDEX with a copy of NEWS.
 * @return 0 on success, 1 on error (the stored item is then unchanged).
 */
int news_vector_replace_at(NEWS_VECTOR *vector, size_t index, const NEWS *news);
const NEWS *news_vector_at(const NEWS_VECTOR *vector, size_t index);
NEWS *news_vector_clone_at(const NEWS_VECTOR *vector, size_t index);
