#include <stdio.h>
#include <stdlib.h>

#include "types/event.h"
#include "types/news.h"
#include "vectors/eventVector.h"
#include "vectors/newsVector.h"

typedef struct
{
    int year;
    const char *series;
    const char *country;
    const char *city;
    const char *const *tags;
    size_t tags_count;
} simulated_event_data;

typedef struct
{
    int year;
    const char *author;
    const char *const *translators;
    size_t translators_count;
    const char *const *tags;
    size_t tags_count;
} simulated_news_data;

static int process_simulated_event(EVENT_VECTOR *events,
                                    const simulated_event_data *data)
{
    EVENT *event = NULL;
    int result = 0;

    if (events == NULL || data == NULL)
    {
        return 0;
    }

    event = event_create();
    if (event == NULL)
    {
        return 0;
    }

    if (!event_populate(event,
                        data->year,
                        data->series,
                        data->country,
                        data->city,
                        data->tags,
                        data->tags_count))
    {
        event_destroy(event);
        return 0;
    }

    result = event_vector_push(events, event);
    event_destroy(event);
    return result;
}

static int process_simulated_news(NEWS_VECTOR *news_items,
                                  const simulated_news_data *data)
{
    NEWS *news = NULL;
    int result = 0;

    if (news_items == NULL || data == NULL)
    {
        return 0;
    }

    news = news_create();
    if (news == NULL)
    {
        return 0;
    }

    if (!news_populate(news,
                       data->year,
                       data->author,
                       data->translators,
                       data->translators_count,
                       data->tags,
                       data->tags_count))
    {
        news_destroy(news);
        return 0;
    }

    result = news_vector_push(news_items, news);
    news_destroy(news);
    return result;
}

int main(void)
{
    const char *first_tags[] = {"conference", "free-software"};
    const char *second_tags[] = {"workshop", "community"};
    const char *third_tags[] = {"meeting"};
    const char *first_translators[] = {"Alice"};
    const char *second_translators[] = {"Bob", "Carol"};
    const char *third_translators[] = {"Diana"};
    const simulated_event_data input[] = {
        {
            .year = 2026,
            .series = "FOSDEM",
            .country = "Belgium",
            .city = "Brussels",
            .tags = first_tags,
            .tags_count = 2
        },
        {
            .year = 2025,
            .series = "Libre Software Meeting",
            .country = "France",
            .city = "Paris",
            .tags = second_tags,
            .tags_count = 2
        },
        {
            .year = 2024,
            .series = "Community meeting",
            .country = "Germany",
            .city = "Berlin",
            .tags = third_tags,
            .tags_count = 1
        }
    };
    const simulated_news_data news_input[] = {
        {
            .year = 2026,
            .author = "Alice",
            .translators = first_translators,
            .translators_count = 1,
            .tags = first_tags,
            .tags_count = 2
        },
        {
            .year = 2025,
            .author = "Bob",
            .translators = second_translators,
            .translators_count = 2,
            .tags = second_tags,
            .tags_count = 2
        },
        {
            .year = 2024,
            .author = "Carol",
            .translators = third_translators,
            .translators_count = 1,
            .tags = third_tags,
            .tags_count = 1
        }
    };
    const size_t input_count = sizeof(input) / sizeof(input[0]);
    const size_t news_input_count = sizeof(news_input) / sizeof(news_input[0]);
    EVENT_VECTOR *events = NULL;
    NEWS_VECTOR *news_items = NULL;

    if (!event_vector_create(&events, 0) ||
        !news_vector_create(&news_items, 0))
    {
        fprintf(stderr, "Could not create data vectors\n");
        event_vector_destroy(events);
        news_vector_destroy(news_items);
        return EXIT_FAILURE;
    }

    for (size_t input_index = 0; input_index < input_count; input_index++)
    {
        if (!process_simulated_event(events, &input[input_index]))
        {
            fprintf(stderr, "Could not process simulated event %zu\n",
                    input_index + 1);
            event_vector_destroy(events);
            news_vector_destroy(news_items);
            return EXIT_FAILURE;
        }
    }

    for (size_t input_index = 0;
         input_index < news_input_count;
         input_index++)
    {
        if (!process_simulated_news(news_items, &news_input[input_index]))
        {
            fprintf(stderr, "Could not process simulated news %zu\n",
                    input_index + 1);
            event_vector_destroy(events);
            news_vector_destroy(news_items);
            return EXIT_FAILURE;
        }
    }

    printf("Processed events: %zu\n\n", event_vector_size(events));

    for (size_t event_index = 0;
         event_index < event_vector_size(events);
         event_index++)
    {
        printf("Event %zu:\n", event_index + 1);
        if (!event_print(event_vector_at(events, event_index), stdout))
        {
            fprintf(stderr, "Could not print event %zu\n", event_index + 1);
            event_vector_destroy(events);
            news_vector_destroy(news_items);
            return EXIT_FAILURE;
        }
        printf("\n");
    }

    printf("Processed news: %zu\n\n", news_vector_size(news_items));

    for (size_t news_index = 0;
         news_index < news_vector_size(news_items);
         news_index++)
    {
        printf("News %zu:\n", news_index + 1);
        if (!news_print(news_vector_at(news_items, news_index), stdout))
        {
            fprintf(stderr, "Could not print news %zu\n", news_index + 1);
            event_vector_destroy(events);
            news_vector_destroy(news_items);
            return EXIT_FAILURE;
        }
        printf("\n");
    }

    event_vector_destroy(events);
    news_vector_destroy(news_items);
    return EXIT_SUCCESS;
}
