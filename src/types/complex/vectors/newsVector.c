/*
    newsVector.c - News vector structure for getStats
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
#include "newsVector.h"

#include <stdlib.h>
#include <string.h>

#include "types/basic/news.h"

// ReSharper disable once CppClassNeverUsed
struct news_vector
{
    NEWS **data;
    size_t size;
    size_t capacity;
};

static int grow(NEWS_VECTOR *vector)
{
    size_t new_capacity;
    if (vector->capacity == 0)
    {
        new_capacity = 8;
    }
    else
    {
        new_capacity = vector->capacity * 2;
    }
    if (new_capacity < vector->capacity ||
        new_capacity > ((size_t)-1) / sizeof(*vector->data))
    {
        return 0;
    }

    NEWS **new_data = realloc(vector->data,
                              new_capacity * sizeof(*new_data));
    if (new_data == NULL)
    {
        return 0;
    }

    vector->data = new_data;
    vector->capacity = new_capacity;
    return 1;
}

int news_vector_create(NEWS_VECTOR **out, size_t initial_capacity)
{
    if (out == NULL)
    {
        return 0;
    }

    NEWS_VECTOR *vector = malloc(sizeof(*vector));
    if (vector == NULL)
    {
        return 0;
    }

    vector->data = NULL;
    vector->size = 0;
    vector->capacity = 0;

    if (initial_capacity > 0)
    {
        if (initial_capacity > ((size_t)-1) / sizeof(*vector->data))
        {
            free(vector);
            return 0;
        }

        vector->data = malloc(initial_capacity * sizeof(*vector->data));
        if (vector->data == NULL)
        {
            free(vector);
            return 0;
        }
        vector->capacity = initial_capacity;
    }

    *out = vector;
    return 1;
}

void news_vector_destroy(NEWS_VECTOR *vector)
{
    if (vector == NULL)
    {
        return;
    }

    for (size_t i = 0; i < vector->size; i++)
    {
        news_destroy(vector->data[i]);
    }
    free(vector->data);
    free(vector);
}

size_t news_vector_size(const NEWS_VECTOR *vector)
{
    if (vector == NULL)
    {
        return 0;
    }
    return vector->size;
}

int news_vector_push(NEWS_VECTOR *vector, const NEWS *news)
{
    if (vector == NULL || news == NULL)
    {
        return 1;
    }

    NEWS *copy = news_clone(news);
    if (copy == NULL)
    {
        return 1;
    }

    if (vector->size == vector->capacity && !grow(vector))
    {
        news_destroy(copy);
        return 1;
    }

    vector->data[vector->size++] = copy;
    return 0;
}

bool news_vector_find(const NEWS_VECTOR *vector, const char *identifier, size_t *index)
{
    if (vector == NULL || identifier == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < vector->size; i++)
    {
        const char *stored = news_get_identifier(vector->data[i]);
        if (stored != NULL && strcmp(stored, identifier) == 0)
        {
            if (index != NULL)
            {
                *index = i;
            }
            return true;
        }
    }
    return false;
}

bool news_vector_contains(const NEWS_VECTOR *vector, const char *identifier)
{
    return news_vector_find(vector, identifier, NULL);
}

int news_vector_replace_at(NEWS_VECTOR *vector, size_t index, const NEWS *news)
{
    if (vector == NULL || news == NULL || index >= vector->size)
    {
        return 1;
    }

    NEWS *copy = news_clone(news);
    if (copy == NULL)
    {
        return 1;
    }

    news_destroy(vector->data[index]);
    vector->data[index] = copy;
    return 0;
}

const NEWS *news_vector_at(const NEWS_VECTOR *vector, size_t index)
{
    if (vector == NULL || index >= vector->size)
    {
        return NULL;
    }
    return vector->data[index];
}

NEWS *news_vector_clone_at(const NEWS_VECTOR * vector, size_t index)
{
    const NEWS *news = news_vector_at(vector, index);
    return news_clone(news);
}
