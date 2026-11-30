#pragma once

#include <stddef.h>

#include "types/basic/news.h"

typedef struct news_vector NEWS_VECTOR;

int news_vector_create(NEWS_VECTOR **out, size_t initial_capacity);
void news_vector_destroy(NEWS_VECTOR *vector);
size_t news_vector_size(const NEWS_VECTOR *vector);
int news_vector_push(NEWS_VECTOR *vector, const NEWS *news);
const NEWS *news_vector_at(const NEWS_VECTOR *vector, size_t index);
NEWS *news_vector_clone_at(const NEWS_VECTOR *vector, size_t index);
