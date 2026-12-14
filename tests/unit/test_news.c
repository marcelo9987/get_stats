// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#include "test_harness.h"

#include <stdio.h>

#include "util/languages.h"
#include "types/basic/news.h"

static NEWS *sample_news(void)
{
    NEWS *article = news_create();
    const date when = {.year = 2026, .month = 4, .day = 1};
    const Language english = LANG_EN;

    news_set_identifier(article, "news-20260401-article");
    news_set_date(article, &when);
    news_set_language(article, &english);
    news_set_author(article, "Ana");
    news_add_tag(article, "newsletter");
    news_add_tag(article, "community");
    return article;
}

static void test_null_arguments(void)
{
    const date when = {.year = 2026, .month = 4, .day = 1};
    const Language english = LANG_EN;

    CHECK(news_set_identifier(NULL, "id") == 0);
    CHECK(news_set_date(NULL, &when) == 0);
    CHECK(news_set_language(NULL, &english) == 0);
    CHECK(news_set_author(NULL, "Ana") == 0);
    CHECK(news_add_tag(NULL, "news") == 0);
    CHECK(news_get_author(NULL) == NULL);
    CHECK(news_get_tag_count(NULL) == 0);
    CHECK(news_get_tag(NULL, 0) == NULL);
    CHECK(news_print(NULL, stdout) == 0);
    CHECK(news_clone(NULL) == NULL);

    date empty = news_get_date(NULL);
    CHECK(empty.year == 0 && empty.month == 0 && empty.day == 0);

    news_clear(NULL);
    news_destroy(NULL);
}

static void test_author_tags_and_missing_author(void)
{
    NEWS *article = sample_news();
    date when = news_get_date(article);
    NEWS *anonymous = news_create();

    CHECK(when.year == 2026 && when.month == 4 && when.day == 1);
    CHECK_STREQ(news_get_identifier(article), "news-20260401-article");
    CHECK_STREQ(news_get_author(article), "Ana");
    CHECK(news_get_tag_count(article) == 2);
    CHECK_STREQ(news_get_tag(article, 0), "newsletter");
    CHECK_STREQ(news_get_tag(article, 1), "community");
    CHECK(news_get_tag(article, 2) == NULL);
    CHECK(news_add_tag(article, NULL) == 0);

    CHECK(news_add_tag(article, "newsletter") == 1);
    CHECK(news_get_tag_count(article) == 2);

    CHECK(news_set_author(anonymous, NULL) == 1);
    CHECK_STREQ(news_get_author(anonymous), NEWS_DEFAULT_AUTHOR);

    news_destroy(anonymous);
    news_destroy(article);
}

static void test_content_types_are_stored_as_tags(void)
{
    const char *types[] = {
        "newsletter", "community", "podcast", "press_release", "news"};
    NEWS *article = news_create();
    const Language english = LANG_EN;

    news_set_language(article, &english);
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++)
    {
        CHECK(news_add_tag(article, types[i]) == 1);
        CHECK_STREQ(news_get_tag(article, i), types[i]);
    }
    CHECK(news_get_tag_count(article) == 5);

    news_destroy(article);
}

static void test_clone_is_independent(void)
{
    NEWS *article = sample_news();
    NEWS *copy = news_clone(article);

    CHECK(copy != NULL);
    CHECK_STREQ(news_get_author(copy), "Ana");
    CHECK(news_get_tag_count(copy) == 2);

    news_set_author(article, "Matthias");
    news_add_tag(article, "podcast");

    CHECK_STREQ(news_get_author(copy), "Ana");
    CHECK(news_get_tag_count(copy) == 2);
    CHECK_STREQ(news_get_author(article), "Matthias");

    news_destroy(copy);
    news_destroy(article);
}

static void test_print_shows_author_and_tags(void)
{
    NEWS *article = sample_news();
    FILE *output = tmpfile();
    char buffer[512];
    size_t read_count;

    CHECK(news_print(article, output) == 1);
    rewind(output);
    read_count = fread(buffer, 1, sizeof(buffer) - 1, output);
    buffer[read_count] = '\0';

    CHECK(strstr(buffer, "Author: Ana") != NULL);
    CHECK(strstr(buffer, "Language: English") != NULL);
    CHECK(strstr(buffer, "newsletter") != NULL);
    CHECK(strstr(buffer, "community") != NULL);
    CHECK(strstr(buffer, "Date: 2026-04-01") != NULL);

    fclose(output);
    news_destroy(article);
}

static void test_missing_language_does_not_crash(void)
{
    NEWS *article = news_create();
    const date when = {.year = 2026, .month = 4, .day = 1};
    FILE *output = tmpfile();

    news_set_identifier(article, "news-20260401-nolang");
    news_set_date(article, &when);

    CHECK(news_get_language(article) == LANG_UNKNOWN);

    NEWS *copy = news_clone(article);
    CHECK(copy != NULL);
    CHECK(news_get_language(copy) == LANG_UNKNOWN);

    CHECK(output != NULL);
    if (output != NULL)
    {
        CHECK(news_print(article, output) == 1);
        fclose(output);
    }

    news_destroy(copy);
    news_destroy(article);
}

int main(void)
{
    test_null_arguments();
    test_author_tags_and_missing_author();
    test_content_types_are_stored_as_tags();
    test_clone_is_independent();
    test_print_shows_author_and_tags();
    test_missing_language_does_not_crash();
    return test_summary("unit/news");
}
