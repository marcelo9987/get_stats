// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#define _POSIX_C_SOURCE 200809L

#include "test_harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "contentType.h"
#include "processing/data_extraction.h"
#include "processing/parser.h"
#include "types/complex/dataArchive.h"

static const char *EVENT_XML =
    "<?xml version=\"1.0\"?>\n"
    "<eventset>\n"
    "  <event>\n"
    "    <series>llw-2026</series>\n"
    "    <country>Belgium</country>\n"
    "    <city>Brussels</city>\n"
    "    <tags>\n"
    "      <tag key=\"privacy\"/>\n"
    "      <tag key=\"community\"/>\n"
    "    </tags>\n"
    "  </event>\n"
    "</eventset>\n";

static const char *SUMMIT_XML =
    "<?xml version=\"1.0\"?>\n"
    "<eventset>\n"
    "  <event>\n"
    "    <series>summit-2026</series>\n"
    "    <country>Germany</country>\n"
    "    <city>Berlin</city>\n"
    "    <tags>\n"
    "      <tag key=\"campaign\"/>\n"
    "    </tags>\n"
    "  </event>\n"
    "</eventset>\n";

static const char *NEWS_ANA =
    "<?xml version=\"1.0\"?>\n"
    "<html>\n"
    "  <author id=\"Ana\"/>\n"
    "  <translator id=\"Tobias\"/>\n"
    "  <tags>\n"
    "    <tag key=\"newsletter\"/>\n"
    "  </tags>\n"
    "</html>\n";

static const char *NEWS_MATTHIAS =
    "<?xml version=\"1.0\"?>\n"
    "<html>\n"
    "  <author id=\"Matthias\"/>\n"
    "  <tags>\n"
    "    <tag key=\"press_release\"/>\n"
    "    <tag key=\"community\"/>\n"
    "  </tags>\n"
    "</html>\n";

static const char *NEWS_ANONYMOUS =
    "<?xml version=\"1.0\"?>\n"
    "<html>\n"
    "  <tags>\n"
    "    <tag key=\"podcast\"/>\n"
    "  </tags>\n"
    "</html>\n";

static int write_file(const char *path, const char *contents)
{
    FILE *file = fopen(path, "w");
    if (file == NULL)
    {
        return 0;
    }
    if (fputs(contents, file) == EOF)
    {
        fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

static int make_directory(const char *path)
{
    return mkdir(path, 0700) == 0 || access(path, F_OK) == 0;
}

static void remove_tree(const char *path)
{
    char command[512];
    snprintf(command, sizeof command, "rm -rf '%s'", path);
    if (system(command) != 0)
    {
        fprintf(stderr, "warning: could not remove %s\n", path);
    }
}

static void test_parser_reads_event_and_news(const char *directory)
{
    char event_path[512];
    char news_path[512];
    FileMetadata metadata = {
        .type = CONTENT_EVENTS,
        .date = {.year = 2026, .month = 3, .day = 15},
        .language = LANG_EN,
        .identifier = "event-20260315-llw",
    };
    EVENT *event = NULL;
    NEWS *article = NULL;

    snprintf(event_path, sizeof event_path, "%s/event-direct.xml", directory);
    snprintf(news_path, sizeof news_path, "%s/news-direct.xhtml", directory);
    CHECK(write_file(event_path, EVENT_XML));
    CHECK(write_file(news_path, NEWS_ANA));

    CHECK(parse_event_file(NULL, &metadata, &event) == 1);
    CHECK(parse_event_file(event_path, NULL, &event) == 1);
    CHECK(parse_event_file(event_path, &metadata, &event) == 0);
    CHECK_STREQ(event_get_series(event), "llw-2026");
    CHECK_STREQ(event_get_country(event), "Belgium");
    CHECK_STREQ(event_get_city(event), "Brussels");
    CHECK_STREQ(event_get_identifier(event), "event-20260315-llw");
    CHECK(event_get_language(event) == LANG_EN);
    CHECK(event_get_tag_count(event) == 2);
    CHECK_STREQ(event_get_tag(event, 0), "privacy");
    CHECK_STREQ(event_get_tag(event, 1), "community");
    event_destroy(event);

    metadata.type = CONTENT_NEWS;
    metadata.identifier = "news-20260401-article";
    metadata.date = (date){.year = 2026, .month = 4, .day = 1};
    CHECK(parse_news_file(news_path, &metadata, &article) == 0);
    CHECK_STREQ(news_get_author(article), "Ana");
    CHECK_STREQ(news_get_tag(article, 0), "newsletter");
    CHECK(news_get_tag_count(article) == 1);
    news_destroy(article);

    CHECK(write_file(event_path, "<not-an-event/>"));
    CHECK(parse_event_file(event_path, &metadata, &event) != 0);
}

static void test_directory_scan_deduplicates_and_filters(const char *directory)
{
    char events_dir[512];
    char news_dir[512];
    char path[576];
    DataArchive archive = {0};
    const date begin = {.year = 2026, .month = 1, .day = 1};
    const date end = {.year = 2026, .month = 12, .day = 31};
    const EVENT *kept;
    const NEWS *first;
    const NEWS *second;
    const NEWS *third;

    snprintf(events_dir, sizeof events_dir, "%s/events", directory);
    snprintf(news_dir, sizeof news_dir, "%s/news", directory);
    CHECK(make_directory(events_dir));
    CHECK(make_directory(news_dir));

    snprintf(path, sizeof path, "%s/event-20260315-llw.en.xml", events_dir);
    CHECK(write_file(path, EVENT_XML));
    snprintf(path, sizeof path, "%s/event-20260315-llw.de.xml", events_dir);
    CHECK(write_file(path, EVENT_XML));
    snprintf(path, sizeof path, "%s/event-20260601-summit.en.xml", events_dir);
    CHECK(write_file(path, SUMMIT_XML));
    snprintf(path, sizeof path, "%s/event-20250110-old.en.xml", events_dir);
    CHECK(write_file(path, SUMMIT_XML));
    snprintf(path, sizeof path, "%s/event-20260801-bad.en.xml", events_dir);
    CHECK(write_file(path, "this is not xml"));
    snprintf(path, sizeof path, "%s/notes.txt", events_dir);
    CHECK(write_file(path, "ignore me"));
    snprintf(path, sizeof path, "%s/.event-20260320-hidden.en.xml", events_dir);
    CHECK(write_file(path, EVENT_XML));

    snprintf(path, sizeof path, "%s/news-20260401-article.en.xhtml", news_dir);
    CHECK(write_file(path, NEWS_ANA));
    snprintf(path, sizeof path, "%s/news-20260502-release.en.xhtml", news_dir);
    CHECK(write_file(path, NEWS_MATTHIAS));
    snprintf(path, sizeof path, "%s/news-20260603-audio.de.xhtml", news_dir);
    CHECK(write_file(path, NEWS_ANONYMOUS));

    CHECK(event_vector_create(&archive.event_vector, 4) == 1);
    CHECK(news_vector_create(&archive.news_vector, 4) == 1);

    CHECK(analyze_dir(&archive, "/no/such/get_stats_dir", CONTENT_EVENTS, &begin, &end) != 0);

    CHECK(analyze_dir(&archive, events_dir, CONTENT_EVENTS, &begin, &end) == 0);
    CHECK(event_vector_size(archive.event_vector) == 2);

    kept = event_vector_at(archive.event_vector, 0);
    CHECK(strcmp(event_get_identifier(kept), "event-20260315-llw") == 0 ||
          strcmp(event_get_identifier(kept), "event-20260601-summit") == 0);

    {
        int saw_llw = 0;
        int saw_summit = 0;
        for (size_t i = 0; i < event_vector_size(archive.event_vector); i++)
        {
            const char *identifier = event_get_identifier(event_vector_at(archive.event_vector, i));
            if (strcmp(identifier, "event-20260315-llw") == 0)
            {
                saw_llw = 1;
                CHECK_STREQ(event_get_series(event_vector_at(archive.event_vector, i)), "llw-2026");
                CHECK_STREQ(event_get_city(event_vector_at(archive.event_vector, i)), "Brussels");
            }
            if (strcmp(identifier, "event-20260601-summit") == 0)
            {
                saw_summit = 1;
                CHECK_STREQ(event_get_country(event_vector_at(archive.event_vector, i)), "Germany");
            }
            CHECK(strcmp(identifier, "event-20250110-old") != 0);
        }
        CHECK(saw_llw == 1);
        CHECK(saw_summit == 1);
    }

    CHECK(analyze_dir(&archive, news_dir, CONTENT_NEWS, &begin, &end) == 0);
    CHECK(news_vector_size(archive.news_vector) == 3);

    first = news_vector_at(archive.news_vector, 0);
    second = news_vector_at(archive.news_vector, 1);
    third = news_vector_at(archive.news_vector, 2);
    CHECK(first != NULL && second != NULL && third != NULL);

    {
        int saw_ana = 0;
        int saw_matthias = 0;
        int saw_team = 0;
        for (size_t i = 0; i < news_vector_size(archive.news_vector); i++)
        {
            const NEWS *article = news_vector_at(archive.news_vector, i);
            const char *author = news_get_author(article);
            if (strcmp(author, "Ana") == 0)
            {
                saw_ana = 1;
                CHECK_STREQ(news_get_tag(article, 0), "newsletter");
            }
            else if (strcmp(author, "Matthias") == 0)
            {
                saw_matthias = 1;
                CHECK(news_get_tag_count(article) == 2);
            }
            else if (strcmp(author, NEWS_DEFAULT_AUTHOR) == 0)
            {
                saw_team = 1;
                CHECK_STREQ(news_get_tag(article, 0), "podcast");
            }
        }
        CHECK(saw_ana == 1);
        CHECK(saw_matthias == 1);
        CHECK(saw_team == 1);
    }

    event_vector_destroy(archive.event_vector);
    news_vector_destroy(archive.news_vector);
}

static void test_date_range_checks_both_bounds(const char *directory)
{
    char range_dir[512];
    char path[576];
    DataArchive archive = {0};
    /* Begin day after the file days of later months, end before June */
    const date begin = {.year = 2026, .month = 1, .day = 15};
    const date end = {.year = 2026, .month = 3, .day = 10};

    snprintf(range_dir, sizeof range_dir, "%s/range", directory);
    CHECK(make_directory(range_dir));

    snprintf(path, sizeof path, "%s/event-20260110-before.en.xml", range_dir);
    CHECK(write_file(path, EVENT_XML));
    snprintf(path, sizeof path, "%s/event-20260115-first.en.xml", range_dir);
    CHECK(write_file(path, EVENT_XML));
    snprintf(path, sizeof path, "%s/event-20260201-inside.en.xml", range_dir);
    CHECK(write_file(path, EVENT_XML));
    snprintf(path, sizeof path, "%s/event-20260310-last.en.xml", range_dir);
    CHECK(write_file(path, EVENT_XML));
    snprintf(path, sizeof path, "%s/event-20260311-after.en.xml", range_dir);
    CHECK(write_file(path, EVENT_XML));
    snprintf(path, sizeof path, "%s/event-20260605-june.en.xml", range_dir);
    CHECK(write_file(path, EVENT_XML));

    CHECK(event_vector_create(&archive.event_vector, 4) == 1);
    CHECK(analyze_dir(&archive, range_dir, CONTENT_EVENTS, &begin, &end) == 0);
    CHECK(event_vector_size(archive.event_vector) == 3);

    for (size_t i = 0; i < event_vector_size(archive.event_vector); i++)
    {
        const char *id = event_get_identifier(event_vector_at(archive.event_vector, i));
        CHECK(strcmp(id, "event-20260115-first") == 0 ||
              strcmp(id, "event-20260201-inside") == 0 ||
              strcmp(id, "event-20260310-last") == 0);
    }

    event_vector_destroy(archive.event_vector);
}

static void test_news_tag_without_key_is_rejected(const char *directory)
{
    char path[512];
    FileMetadata metadata = {
        .type = CONTENT_NEWS,
        .date = {.year = 2026, .month = 4, .day = 1},
        .language = LANG_EN,
        .identifier = "news-20260401-nokey",
    };
    NEWS *article = NULL;

    snprintf(path, sizeof path, "%s/news-nokey.xhtml", directory);
    CHECK(write_file(path,
                     "<?xml version=\"1.0\"?>\n"
                     "<html><tags><tag>no key</tag></tags></html>\n"));
    /* Error path frees the XML document too (checked by sanitizer builds) */
    CHECK(parse_news_file(path, &metadata, &article) == 3);
    CHECK(article == NULL);
}

static void test_scan_skips_lookalike_extensions_and_prefers_english(const char *directory)
{
    char scan_dir[512];
    char path[576];
    DataArchive archive = {0};
    const date begin = {.year = 2026, .month = 1, .day = 1};
    const date end = {.year = 2026, .month = 12, .day = 31};

    snprintf(scan_dir, sizeof scan_dir, "%s/translations", directory);
    CHECK(make_directory(scan_dir));

    /* Not an XML file, even though it starts with ".xhtml" */
    snprintf(path, sizeof path, "%s/news-20260101-fake.en.xhtmlx", scan_dir);
    CHECK(write_file(path, NEWS_ANA));

    /* "de" sorts before "en": the English version must still win */
    snprintf(path, sizeof path, "%s/news-20260402-multi.de.xhtml", scan_dir);
    CHECK(write_file(path, NEWS_MATTHIAS));
    snprintf(path, sizeof path, "%s/news-20260402-multi.en.xhtml", scan_dir);
    CHECK(write_file(path, NEWS_ANA));
    snprintf(path, sizeof path, "%s/news-20260402-multi.fr.xhtml", scan_dir);
    CHECK(write_file(path, NEWS_MATTHIAS));

    /* Without English, the first in name order is kept */
    snprintf(path, sizeof path, "%s/news-20260403-noen.fr.xhtml", scan_dir);
    CHECK(write_file(path, NEWS_MATTHIAS));
    snprintf(path, sizeof path, "%s/news-20260403-noen.de.xhtml", scan_dir);
    CHECK(write_file(path, NEWS_ANA));

    CHECK(news_vector_create(&archive.news_vector, 4) == 1);
    CHECK(analyze_dir(&archive, scan_dir, CONTENT_NEWS, &begin, &end) == 0);
    CHECK(news_vector_size(archive.news_vector) == 2);

    for (size_t i = 0; i < news_vector_size(archive.news_vector); i++)
    {
        const NEWS *article = news_vector_at(archive.news_vector, i);
        const char *id = news_get_identifier(article);

        CHECK(strcmp(id, "news-20260101-fake") != 0);
        if (strcmp(id, "news-20260402-multi") == 0)
        {
            CHECK(news_get_language(article) == LANG_EN);
            CHECK_STREQ(news_get_author(article), "Ana");
        }
        else
        {
            CHECK_STREQ(id, "news-20260403-noen");
            CHECK(news_get_language(article) == LANG_DE);
        }
    }

    news_vector_destroy(archive.news_vector);

    /* Events follow the same rule */
    snprintf(path, sizeof path, "%s/event-20260501-talk.de.xml", scan_dir);
    CHECK(write_file(path, SUMMIT_XML));
    snprintf(path, sizeof path, "%s/event-20260501-talk.en.xml", scan_dir);
    CHECK(write_file(path, EVENT_XML));

    CHECK(event_vector_create(&archive.event_vector, 4) == 1);
    CHECK(analyze_dir(&archive, scan_dir, CONTENT_EVENTS, &begin, &end) == 0);
    CHECK(event_vector_size(archive.event_vector) == 1);
    CHECK(event_get_language(event_vector_at(archive.event_vector, 0)) == LANG_EN);
    CHECK_STREQ(event_get_city(event_vector_at(archive.event_vector, 0)), "Brussels");
    event_vector_destroy(archive.event_vector);
}

int main(void)
{
    char directory[] = "/tmp/get_stats_integration_XXXXXX";

    CHECK(mkdtemp(directory) != NULL);
    test_parser_reads_event_and_news(directory);
    test_directory_scan_deduplicates_and_filters(directory);
    test_date_range_checks_both_bounds(directory);
    test_news_tag_without_key_is_rejected(directory);
    test_scan_skips_lookalike_extensions_and_prefers_english(directory);
    remove_tree(directory);
    return test_summary("integration/scan_and_parse");
}
