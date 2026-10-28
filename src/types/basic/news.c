#include "news.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "date.h"

struct news
{
    date * date;
    char * author;
    char **translators;
    size_t translators_count;
    char **tags;
    size_t tags_count;
};

static char *duplicate_string(const char *value)
{
    if (value == NULL)
    {
        return NULL;
    }

    const size_t length = strlen(value) + 1;
    char *       copy   = malloc(length);
    if (copy != NULL)
    {
        memcpy(copy, value, length);
    }
    return copy;
}

static void free_strings(char **strings, size_t count)
{
    if (strings == NULL)
    {
        return;
    }
    for (size_t i = 0; i < count; i++)
    {
        free(strings[i]);
    }
    free(strings);
}

static int duplicate_strings(char ***           out,
                             const char *const *source,
                             size_t             count)
{
    if (out == NULL || (count > 0 && source == NULL))
    {
        return 0;
    }

    *out = NULL;
    if (count == 0)
    {
        return 1;
    }

    if (count > ((size_t) -1) / sizeof(**out))
    {
        return 0;
    }

    char **copies = malloc(count * sizeof(*copies));
    if (copies == NULL)
    {
        return 0;
    }

    for (size_t i = 0; i < count; i++)
    {
        copies[i] = duplicate_string(source[i]);
        if (copies[i] == NULL)
        {
            free_strings(copies, i);
            return 0;
        }
    }

    *out = copies;
    return 1;
}

NEWS *news_create(void)
{
    NEWS *news = malloc(sizeof(*news));
    if (news == NULL)
    {
        return NULL;
    }

    news->date              = NULL;
    news->author            = NULL;
    news->translators       = NULL;
    news->translators_count = 0;
    news->tags              = NULL;
    news->tags_count        = 0;
    return news;
}

void news_clear(NEWS *news)
{
    if (news == NULL)
    {
        return;
    }

    free(news->author);
    free(news->date);
    free_strings(news->translators, news->translators_count);
    free_strings(news->tags, news->tags_count);
    memset(news, 0, sizeof(*news));
}

void news_destroy(NEWS *news)
{
    if (news != NULL)
    {
        news_clear(news);
        free(news);
    }
}

int news_populate(NEWS *             news,
                  date *             _date,
                  const char *       author,
                  const char *const *translators,
                  size_t             translators_count,
                  const char *const *tags,
                  size_t             tags_count)
{
    if (news == NULL || _date == NULL || author == NULL)
    {
        return 0;
    }

    NEWS temporary = {0};
    temporary.date = malloc(sizeof(*temporary.date));
    if (temporary.date == NULL)
    {
        return 0;
    }
    *temporary.date  = *_date;
    temporary.author = duplicate_string(author);

    if (temporary.author == NULL)
    {
        news_clear(&temporary);
        return 0;
    }

    if (!duplicate_strings(&temporary.translators, translators,
                           translators_count))
    {
        news_clear(&temporary);
        return 0;
    }
    temporary.translators_count = translators_count;

    if (!duplicate_strings(&temporary.tags, tags, tags_count))
    {
        news_clear(&temporary);
        return 0;
    }
    temporary.tags_count = tags_count;
    news_clear(news);
    *news = temporary;
    return 1;
}

NEWS *news_clone(const NEWS *source)
{
    if (source == NULL)
    {
        return NULL;
    }

    NEWS *copy = news_create();
    if (copy == NULL)
    {
        news_destroy(copy);
        return NULL;
    }

    if (source->date != NULL)
    {
        copy->date = malloc(sizeof(*copy->date));
        if (copy->date == NULL)
        {
            news_destroy(copy);
            return NULL;
        }
        *copy->date = *source->date;
    }
    copy->author = duplicate_string(source->author);
    if ((source->author != NULL && copy->author == NULL) ||
        !duplicate_strings(&copy->translators,
                           (const char *const *) source->translators,
                           source->translators_count) ||
        !duplicate_strings(&copy->tags,
                           (const char *const *) source->tags,
                           source->tags_count))
    {
        news_destroy(copy);
        return NULL;
    }
    copy->translators_count = source->translators_count;
    copy->tags_count        = source->tags_count;
    return copy;
}

int news_set_date(NEWS *news, date *new_date)
{
    if (news == NULL || new_date == NULL)
    {
        return 0;
    }
    date *date_copy = malloc(sizeof(*date_copy));
    if (date_copy == NULL)
    {
        return 0;
    }
    *date_copy = *new_date;
    free(news->date);
    news->date = date_copy;
    return 1;
}

int news_set_author(NEWS *news, const char *author)
{
    if (news == NULL)
    {
        return 0;
    }

    // if there is no author, the author will be by default FSFE team.
    if (author == NULL)
    {
        char *copy = duplicate_string("FSFE team");
        if (copy == NULL)
        {
            return 0;
        }
        free(news->author);
        news->author = copy;
        return 1;
    }

    char *copy = duplicate_string(author);
    if (copy == NULL)
    {
        return 0;
    }
    free(news->author);
    news->author = copy;
    return 1;
}

static int add_string(char ***items, size_t *count, const char *value)
{
    if (items == NULL || count == NULL || value == NULL ||
        *count == ((size_t) -1) / sizeof(**items))
    {
        return 0;
    }

    char *copy = duplicate_string(value);
    if (copy == NULL)
    {
        return 0;
    }

    char **new_items = realloc(*items, (*count + 1) * sizeof(*new_items));
    if (new_items == NULL)
    {
        free(copy);
        return 0;
    }

    new_items[*count] = copy;
    *items            = new_items;
    (*count)++;
    return 1;
}

int news_add_translator(NEWS *news, const char *translator)
{
    if (news == NULL)
    {
        return 0;
    }

    if (translator == NULL || strlen(translator) == 0)
    //Unknown on NULL or empty string, we will set the translator to "Unknown"
    {
        char *copy = duplicate_string("Unknown");
        if (copy == NULL)
        {
            return 0;
        }

        return add_string(&news->translators, &news->translators_count, copy);
    }

    return add_string(&news->translators, &news->translators_count,
                      translator);
}

int news_add_tag(NEWS *news, const char *tag)
{
    if (news == NULL)
    {
        return 0;
    }

    return add_string(&news->tags, &news->tags_count, tag);
}

date news_get_date(const NEWS *news)
{
    if (news == NULL || news->date == NULL)
    {
        return (date){.year = 0, .month = 0, .day = 0};
    }
    return *news->date;
}

const char *news_get_author(const NEWS *news)
{
    if (news == NULL)
    {
        return NULL;
    }
    return news->author;
}

size_t news_get_translator_count(const NEWS *news)
{
    if (news == NULL)
    {
        return 0;
    }
    return news->translators_count;
}

const char *news_get_translator(const NEWS *news, size_t index)
{
    if (news == NULL || index >= news->translators_count)
    {
        return NULL;
    }
    return news->translators[index];
}

size_t news_get_tag_count(const NEWS *news)
{
    if (news == NULL)
    {
        return 0;
    }
    return news->tags_count;
}

const char *news_get_tag(const NEWS *news, size_t index)
{
    if (news == NULL || index >= news->tags_count)
    {
        return NULL;
    }
    return news->tags[index];
}

int news_print(const NEWS *news, FILE *output)
{
    if (news == NULL || output == NULL)
    {
        return 0;
    }

    fprintf(output, "Date: %04d-%02d-%02d\n",
            news->date->year, news->date->month, news->date->day);
    fprintf(output, "Author: %s\n", news->author);
    fprintf(output, "Translators:");

    for (size_t i = 0; i < news->translators_count; i++)
    {
        fprintf(output, " %s", news->translators[i]);
    }
    fprintf(output, "\nTags:");

    for (size_t i = 0; i < news->tags_count; i++)
    {
        fprintf(output, " %s", news->tags[i]);
    }
    fprintf(output, "\n");

    return ferror(output) == 0;
}
