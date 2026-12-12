// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#include "test_harness.h"

#include "util/languages.h"
#include "types/basic/event.h"
#include "types/basic/news.h"
#include "types/complex/vectors/eventVector.h"
#include "types/complex/vectors/newsVector.h"

static EVENT *make_event(const char *identifier, const char *series)
{
    EVENT *event = event_create();
    const date when = {.year = 2026, .month = 3, .day = 15};
    const Language english = LANG_EN;

    event_set_identifier(event, (char *) identifier);
    event_set_date(event, &when);
    event_set_language(event, &english);
    event_set_series(event, series);
    event_set_country(event, "Belgium");
    event_set_city(event, "Brussels");
    return event;
}

static void test_event_vector_counts_one_identifier_once(void)
{
    EVENT_VECTOR *vector = NULL;
    EVENT *english = make_event("event-20260315-llw", "llw-2026");
    EVENT *german = make_event("event-20260315-llw", "llw-2026");
    EVENT *other = make_event("event-20260601-summit", "summit-2026");

    CHECK(event_vector_create(&vector, 1) == 1);
    CHECK(event_vector_push(NULL, english, true) == -1);
    CHECK(event_vector_push(vector, NULL, true) == -1);

    CHECK(event_vector_push(vector, english, true) == 1);
    CHECK(event_vector_push(vector, german, true) == 0);
    CHECK(event_vector_size(vector) == 1);
    CHECK_STREQ(event_get_identifier(event_vector_at(vector, 0)),
                "event-20260315-llw");

    CHECK(event_vector_push(vector, other, true) == 1);
    CHECK(event_vector_size(vector) == 2);
    CHECK(event_vector_at(vector, 2) == NULL);

    event_set_series(english, "changed-2026");
    CHECK_STREQ(event_get_series(event_vector_at(vector, 0)), "llw-2026");

    EVENT *cloned = event_vector_clone_at(vector, 1);
    CHECK_STREQ(event_get_series(cloned), "summit-2026");
    event_destroy(cloned);

    event_destroy(english);
    event_destroy(german);
    event_destroy(other);
    event_vector_destroy(vector);
    event_vector_destroy(NULL);
    CHECK(event_vector_size(NULL) == 0);
    CHECK(event_vector_create(NULL, 1) == 0);
}

static void test_event_vector_keeps_duplicates_when_asked(void)
{
    EVENT_VECTOR *vector = NULL;
    EVENT *first = make_event("event-20260315-llw", "llw-2026");
    EVENT *second = make_event("event-20260315-llw", "llw-2026");

    CHECK(event_vector_create(&vector, 0) == 1);
    CHECK(event_vector_push(vector, first, false) == 1);
    CHECK(event_vector_push(vector, second, false) == 1);
    CHECK(event_vector_size(vector) == 2);

    event_destroy(first);
    event_destroy(second);
    event_vector_destroy(vector);
}

static NEWS *make_news(const char *identifier, const char *author)
{
    NEWS *article = news_create();
    const date when = {.year = 2026, .month = 4, .day = 1};
    const Language english = LANG_EN;

    news_set_identifier(article, identifier);
    news_set_date(article, &when);
    news_set_language(article, &english);
    news_set_author(article, author);
    news_add_tag(article, "news");
    return article;
}

static void test_news_vector_stores_independent_copies(void)
{
    NEWS_VECTOR *vector = NULL;
    NEWS *first = make_news("news-20260401-one", "Ana");
    NEWS *second = make_news("news-20260402-two", "Matthias");

    CHECK(news_vector_create(&vector, 1) == 1);
    CHECK(news_vector_push(NULL, first) == 1);
    CHECK(news_vector_push(vector, NULL) == 1);
    CHECK(news_vector_push(vector, first) == 0);
    CHECK(news_vector_push(vector, second) == 0);
    CHECK(news_vector_size(vector) == 2);
    CHECK_STREQ(news_get_author(news_vector_at(vector, 0)), "Ana");
    CHECK_STREQ(news_get_author(news_vector_at(vector, 1)), "Matthias");
    CHECK(news_vector_at(vector, 2) == NULL);

    news_set_author(first, "Changed");
    CHECK_STREQ(news_get_author(news_vector_at(vector, 0)), "Ana");

    NEWS *cloned = news_vector_clone_at(vector, 0);
    CHECK_STREQ(news_get_author(cloned), "Ana");
    news_destroy(cloned);

    news_destroy(first);
    news_destroy(second);
    news_vector_destroy(vector);
    news_vector_destroy(NULL);
    CHECK(news_vector_size(NULL) == 0);
}

static void test_find_and_replace_by_identifier(void)
{
    EVENT_VECTOR *events = NULL;
    NEWS_VECTOR *news = NULL;
    EVENT *event = make_event("event-20260315-llw", "llw-2026");
    EVENT *replacement = make_event("event-20260315-llw", "llw-2026-renamed");
    NEWS *article = make_news("news-20260401-one", "Ana");
    NEWS *article_replacement = make_news("news-20260401-one", "Matthias");
    size_t index = 99;

    CHECK(event_vector_create(&events, 1) == 1);
    CHECK(event_vector_find(events, "event-20260315-llw", &index) == false);
    CHECK(event_vector_push(events, event, false) == 1);
    CHECK(event_vector_find(events, "event-20260315-llw", &index) == true);
    CHECK(index == 0);
    CHECK(event_vector_find(events, NULL, &index) == false);
    CHECK(event_vector_replace_at(events, 1, replacement) == -1);
    CHECK(event_vector_replace_at(events, 0, replacement) == 0);
    CHECK(event_vector_size(events) == 1);
    CHECK_STREQ(event_get_series(event_vector_at(events, 0)), "llw-2026-renamed");

    CHECK(news_vector_create(&news, 1) == 1);
    CHECK(news_vector_push(news, article) == 0);
    CHECK(news_vector_find(news, "news-20260401-one", &index) == true);
    CHECK(index == 0);
    CHECK(news_vector_find(news, "news-missing", NULL) == false);
    CHECK(news_vector_replace_at(news, 1, article_replacement) == 1);
    CHECK(news_vector_replace_at(news, 0, article_replacement) == 0);
    CHECK(news_vector_size(news) == 1);
    CHECK_STREQ(news_get_author(news_vector_at(news, 0)), "Matthias");

    event_destroy(event);
    event_destroy(replacement);
    news_destroy(article);
    news_destroy(article_replacement);
    event_vector_destroy(events);
    news_vector_destroy(news);
}

int main(void)
{
    test_event_vector_counts_one_identifier_once();
    test_event_vector_keeps_duplicates_when_asked();
    test_news_vector_stores_independent_copies();
    test_find_and_replace_by_identifier();
    return test_summary("unit/vectors");
}
