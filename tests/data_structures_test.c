#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/types/basic/event.h"
#include "../src/types/basic/news.h"
#include "../src/vectors/eventVector.h"
#include "../src/vectors/newsVector.h"

static void print_output(const char *label, FILE *output)
{
    char line[256];

    printf("  %s:\n", label);
    rewind(output);
    while (fgets(line, sizeof(line), output) != NULL)
    {
        printf("    %s", line);
    }
}

static void test_event(void)
{
    puts("[TEST] event");
    const char *tags[] = {"c", "community"};
    EVENT *event = event_create();
    assert(event != NULL);
    date date_value = {2026, 1, 1};
    assert(event_set_date(event, &date_value));
    assert(event_set_series(event, "Series"));
    assert(event_set_country(event, "Country"));
    assert(event_set_city(event, "City"));
    assert(event_add_tag(event, tags[0]));
    assert(event_populate(event, &date_value, "Series", "Country", "City",
                          tags, 2,11586985));

    date event_date = event_get_date(event);
    assert(event_date.year == 2026);
    assert(event_date.month == 1);
    assert(event_date.day == 1);
    assert(strcmp(event_get_series(event), "Series") == 0);
    assert(event_get_tag_count(event) == 2);
    assert(strcmp(event_get_tag(event, 1), "community") == 0);
    assert(event_get_tag(event, 2) == NULL);

    FILE *output = tmpfile();
    assert(output != NULL);
    assert(event_print(event, output));
    print_output("serialized event", output);
    fclose(output);

    EVENT *clone = event_clone(event);
    assert(clone != NULL);
    assert(event_set_series(event, "Changed"));
    assert(strcmp(event_get_series(clone), "Series") == 0);

    EVENT *empty = event_create();
    EVENT *empty_clone = event_clone(empty);
    assert(empty_clone != NULL);
    event_destroy(empty_clone);
    event_destroy(empty);
    event_destroy(clone);
    event_destroy(event);
    puts("[PASS] event");
}

static void test_news(void)
{
    puts("[TEST] news");
    const char *translators[] = {"Alice", "Bob"};
    const char *tags[] = {"news"};
    NEWS *news = news_create();
    assert(news != NULL);
    date date_value = {2026, 1, 1};
    assert(news_set_date(news, &date_value));
    assert(news_populate(news, &date_value, "Author", translators, 2, tags, 1));
    date news_date = news_get_date(news);
    assert(news_date.year == 2026);
    assert(news_date.month == 1);
    assert(news_date.day == 1);
    assert(strcmp(news_get_author(news), "Author") == 0);
    assert(news_get_translator_count(news) == 2);
    assert(strcmp(news_get_translator(news, 0), "Alice") == 0);
    assert(news_get_tag_count(news) == 1);

    FILE *output = tmpfile();
    assert(output != NULL);
    assert(news_print(news, output));
    print_output("serialized news", output);
    fclose(output);

    NEWS *clone = news_clone(news);
    assert(clone != NULL);
    assert(news_set_author(news, "Changed"));
    assert(strcmp(news_get_author(clone), "Author") == 0);

    news_destroy(clone);
    news_destroy(news);
    puts("[PASS] news");
}

static void test_event_vector(void)
{
    puts("[TEST] event vector");
    EVENT *event = event_create();
    EVENT_VECTOR *vector = NULL;
    assert(event != NULL);
    assert(event_set_series(event, "Original"));
    assert(event_vector_create(&vector, 0));
    assert(event_vector_size(vector) == 0);
    assert(event_vector_push(vector, event));
    assert(event_vector_size(vector) == 1);
    assert(event_vector_at(vector, 1) == NULL);
    EVENT *clone = event_vector_clone_at(vector, 0);
    assert(clone != NULL);
    event_destroy(clone);
    assert(event_set_series(event, "Changed"));
    assert(strcmp(event_get_series(event_vector_at(vector, 0)), "Original") == 0);
    event_vector_destroy(vector);
    event_destroy(event);
    puts("[PASS] event vector");
}

static void test_news_vector(void)
{
    puts("[TEST] news vector");
    NEWS *news = news_create();
    NEWS_VECTOR *vector = NULL;
    assert(news != NULL);
    assert(news_set_author(news, "Author"));
    assert(news_vector_create(&vector, 1));
    assert(news_vector_push(vector, news));
    assert(news_vector_size(vector) == 1);
    assert(news_vector_at(vector, 1) == NULL);
    assert(strcmp(news_get_author(news_vector_at(vector, 0)), "Author") == 0);
    news_vector_destroy(vector);
    news_destroy(news);
    puts("[PASS] news vector");
}

int main(void)
{
    puts("Running data structure tests...");
    test_event();
    test_news();
    test_event_vector();
    test_news_vector();
    puts("All data structure tests passed.");
    return 0;
}
