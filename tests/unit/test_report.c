// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#include "test_harness.h"

#include "languages.h"
#include "reporting/report.h"
#include "types/basic/event.h"
#include "types/basic/news.h"

static GroupNode *find_child(const GroupNode *parent, const char *name)
{
    if (parent == NULL)
    {
        return NULL;
    }

    for (size_t i = 0; i < parent->children_count; i++)
    {
        if (strcmp(parent->children[i]->name, name) == 0)
        {
            return parent->children[i];
        }
    }
    return NULL;
}

static EVENT *make_event(int month,
                         int day,
                         const char *identifier,
                         const char *series,
                         const char *country,
                         const char *city)
{
    EVENT *event = event_create();
    const date when = {.year = 2026, .month = month, .day = day};
    const Language english = LANG_EN;

    event_set_identifier(event, (char *) identifier);
    event_set_date(event, &when);
    event_set_language(event, &english);
    if (series != NULL)
    {
        event_set_series(event, series);
    }
    if (country != NULL)
    {
        event_set_country(event, country);
    }
    if (city != NULL)
    {
        event_set_city(event, city);
    }
    return event;
}

static NEWS *make_news(int month,
                       int day,
                       const char *identifier,
                       const char *author)
{
    NEWS *news = news_create();
    const date when = {.year = 2026, .month = month, .day = day};
    const Language english = LANG_EN;

    news_set_identifier(news, identifier);
    news_set_date(news, &when);
    news_set_language(news, &english);
    news_set_author(news, author);
    return news;
}

static void test_config_parse(void)
{
    ReportConfig config = {0};

    CHECK(report_config_parse(NULL, "year") == -1);
    CHECK(report_config_parse(&config, NULL) == -1);
    CHECK(report_config_parse(&config, "") == -1);
    CHECK(report_config_parse(&config, "year,year") == -1);
    CHECK(report_config_parse(&config, "year,not-a-dimension") == -1);
    CHECK(config.dimensions == NULL);
    CHECK(config.count == 0);

    CHECK(report_config_parse(&config, "year,series,tag,country,city") == 0);
    CHECK(config.count == 5);
    CHECK(config.dimensions[0] == GROUP_YEAR);
    CHECK(config.dimensions[1] == GROUP_SERIES);
    CHECK(config.dimensions[2] == GROUP_TAG);
    CHECK(config.dimensions[3] == GROUP_COUNTRY);
    CHECK(config.dimensions[4] == GROUP_CITY);
    report_config_free(&config);
    CHECK(config.dimensions == NULL);
    CHECK(config.count == 0);
    report_config_free(NULL);

    CHECK(report_config_parse(&config, "year,tag,author") == 0);
    CHECK(config.count == 3);
    CHECK(config.dimensions[2] == GROUP_AUTHOR);
    report_config_free(&config);
}

static void test_hierarchy_matches_user_stories(void)
{
    ReportConfig config = {0};
    EVENT *llw = make_event(3, 15, "event-20260315-llw", "llw-2026", "Belgium", "Brussels");
    EVENT *summit = make_event(6, 1, "event-20260601-summit", "summit-2026", "Germany", "Berlin");
    EVENT *untagged = make_event(7, 2, "event-20260702-bare", NULL, NULL, NULL);
    const EVENT *events[3];
    GroupNode *root;
    GroupNode *year;
    GroupNode *llw_node;
    GroupNode *privacy;
    GroupNode *community;
    GroupNode *belgium;
    GroupNode *brussels;
    GroupNode *summit_node;
    GroupNode *unknown_series;

    event_add_tag(llw, "privacy");
    event_add_tag(llw, "community");
    event_add_tag(llw, "privacy");
    event_add_tag(summit, "privacy");

    CHECK(report_config_parse(&config, "year,series,tag,country,city") == 0);
    events[0] = llw;
    events[1] = summit;
    events[2] = untagged;

    CHECK(report_build(NULL, 1, &config) == NULL);
    CHECK(report_build(events, 3, NULL) == NULL);

    root = report_build(events, 3, &config);
    CHECK(root != NULL);
    CHECK(root->items_count == 3);

    year = find_child(root, "2026");
    CHECK(year != NULL);
    CHECK(year->items_count == 3);

    llw_node = find_child(year, "llw-2026");
    CHECK(llw_node != NULL);
    CHECK(llw_node->items_count == 1);

    privacy = find_child(llw_node, "privacy");
    community = find_child(llw_node, "community");
    CHECK(privacy != NULL && privacy->items_count == 1);
    CHECK(community != NULL && community->items_count == 1);
    CHECK(privacy->items_count + community->items_count > llw_node->items_count);

    belgium = find_child(privacy, "Belgium");
    brussels = belgium != NULL ? find_child(belgium, "Brussels") : NULL;
    CHECK(belgium != NULL && belgium->items_count == 1);
    CHECK(brussels != NULL && brussels->items_count == 1);

    summit_node = find_child(year, "summit-2026");
    CHECK(summit_node != NULL && summit_node->items_count == 1);
    privacy = find_child(summit_node, "privacy");
    CHECK(privacy != NULL && privacy->items_count == 1);
    CHECK(find_child(privacy, "Germany") != NULL);
    CHECK(find_child(find_child(privacy, "Germany"), "Berlin") != NULL);

    unknown_series = find_child(year, "unknown");
    CHECK(unknown_series != NULL && unknown_series->items_count == 1);
    CHECK(find_child(unknown_series, "untagged") != NULL);
    CHECK(find_child(find_child(unknown_series, "untagged"), "unknown") != NULL);

    privacy = find_child(llw_node, "privacy");
    {
        GroupNode *summit_privacy = find_child(summit_node, "privacy");
        CHECK(privacy->items_count + summit_privacy->items_count == 2);
        CHECK(root->items_count == 3);
    }

    report_free(root);
    report_free(NULL);
    report_config_free(&config);
    event_destroy(llw);
    event_destroy(summit);
    event_destroy(untagged);
}

static void test_values_are_normalized(void)
{
    ReportConfig config = {0};
    EVENT *a = make_event(1, 1, "event-a", NULL, "germany", NULL);
    EVENT *b = make_event(1, 2, "event-b", NULL, "  Germany ", NULL);
    EVENT *c = make_event(1, 3, "event-c", NULL, "GERMANY", NULL);
    EVENT *d = make_event(1, 4, "event-d", NULL, "   ", NULL);
    const EVENT *events[4] = {a, b, c, d};
    GroupNode *root;

    event_add_tag(a, "Privacy");
    event_add_tag(a, "privacy ");

    CHECK(report_config_parse(&config, "country,tag") == 0);
    root = report_build(events, 4, &config);
    CHECK(root != NULL);
    CHECK(root->children_count == 2);
    /* Smallest spelling wins, regardless of insertion order */
    CHECK(find_child(root, "GERMANY") != NULL);
    CHECK(find_child(root, "GERMANY")->items_count == 3);
    /* Blank strings count as unknown */
    CHECK(find_child(root, "unknown") != NULL);
    /* Same tag with different spelling counts once */
    CHECK(find_child(find_child(root, "GERMANY"), "Privacy") != NULL);
    CHECK(find_child(find_child(root, "GERMANY"), "Privacy")->items_count == 1);
    CHECK(find_child(find_child(root, "GERMANY"), "untagged") != NULL);

    report_free(root);
    report_config_free(&config);
    event_destroy(a);
    event_destroy(b);
    event_destroy(c);
    event_destroy(d);
}

static void test_output_order_is_deterministic(void)
{
    ReportConfig config = {0};
    EVENT *x = make_event(1, 1, "event-x", NULL, NULL, NULL);
    EVENT *y = make_event(1, 2, "event-y", NULL, "spain", NULL);
    EVENT *z = make_event(1, 3, "event-z", NULL, "Belgium", NULL);
    const EVENT *forward[3] = {x, y, z};
    const EVENT *backward[3] = {z, y, x};

    CHECK(report_config_parse(&config, "country") == 0);
    for (int pass = 0; pass < 2; pass++)
    {
        GroupNode *root = report_build(pass == 0 ? forward : backward, 3, &config);
        CHECK(root != NULL && root->children_count == 3);
        CHECK_STREQ(root->children[0]->name, "Belgium");
        CHECK_STREQ(root->children[1]->name, "spain");
        CHECK_STREQ(root->children[2]->name, "unknown");
        report_free(root);
    }

    report_config_free(&config);
    event_destroy(x);
    event_destroy(y);
    event_destroy(z);
}

static void test_empty_report(void)
{
    ReportConfig config = {0};
    GroupNode *root;

    CHECK(report_config_parse(&config, "year") == 0);
    root = report_build(NULL, 0, &config);
    CHECK(root != NULL);
    CHECK(root->items_count == 0);
    CHECK(root->children_count == 0);
    report_print(NULL);

    report_free(root);
    report_config_free(&config);
}

static void test_news_report(void)
{
    ReportConfig config = {0};
    NEWS *a = make_news(4, 1, "news-20260401-a", "Ana");
    NEWS *b = make_news(5, 2, "news-20260502-b", "  ana ");
    NEWS *c = make_news(6, 3, "news-20260603-c", NULL);
    NEWS *d = make_news(0, 0, "news-bad-date", "Matthias");
    const NEWS *news[4] = {a, b, c, d};
    const date no_date = {0};
    GroupNode *root;
    GroupNode *year;
    GroupNode *newsletter;
    GroupNode *podcast;

    news_set_date(d, &no_date);
    news_add_tag(a, "newsletter");
    news_add_tag(a, "podcast");
    news_add_tag(b, "Newsletter ");
    news_add_tag(d, "podcast");

    CHECK(report_build_news(NULL, 1, &config) == NULL);
    CHECK(report_build_news(news, 4, NULL) == NULL);

    CHECK(report_config_parse(&config, "year,tag,author") == 0);
    root = report_build_news(news, 4, &config);
    CHECK(root != NULL);
    CHECK(root->items_count == 4);
    CHECK(root->children_count == 2);
    CHECK_STREQ(root->children[0]->name, "2026");
    CHECK_STREQ(root->children[1]->name, "unknown");

    year = find_child(root, "2026");
    CHECK(year != NULL && year->items_count == 3);

    /* One news item can be in several classifications */
    newsletter = find_child(year, "Newsletter");
    podcast = find_child(year, "podcast");
    CHECK(newsletter != NULL && newsletter->items_count == 2);
    CHECK(podcast != NULL && podcast->items_count == 1);
    CHECK(find_child(year, "untagged") != NULL);
    CHECK(newsletter->items_count + podcast->items_count +
          find_child(year, "untagged")->items_count > year->items_count);

    /* Authors are normalized like any other value */
    CHECK(newsletter->children_count == 1);
    CHECK(find_child(newsletter, "Ana") != NULL);
    CHECK(find_child(newsletter, "Ana")->items_count == 2);
    CHECK(find_child(find_child(year, "untagged"), NEWS_DEFAULT_AUTHOR) != NULL);

    CHECK(find_child(find_child(find_child(root, "unknown"), "podcast"), "Matthias") != NULL);

    report_free(root);
    report_config_free(&config);
    news_destroy(a);
    news_destroy(b);
    news_destroy(c);
    news_destroy(d);
}

static void test_dimensions_missing_for_a_type_are_skipped(void)
{
    ReportConfig config = {0};
    EVENT *event = make_event(3, 15, "event-20260315-llw", "llw-2026", "Belgium", "Brussels");
    NEWS *article = make_news(4, 1, "news-20260401-a", "Ana");
    const EVENT *events[1] = {event};
    const NEWS *news[1] = {article};
    GroupNode *root;

    event_add_tag(event, "privacy");
    news_add_tag(article, "newsletter");

    CHECK(report_config_parse(&config, "series,tag,country,author") == 0);

    /* News have no series nor country: tag -> author */
    root = report_build_news(news, 1, &config);
    CHECK(root != NULL && root->children_count == 1);
    CHECK_STREQ(root->children[0]->name, "newsletter");
    CHECK(find_child(root->children[0], "Ana") != NULL);
    CHECK(find_child(root->children[0], "Ana")->children_count == 0);
    report_free(root);

    /* Events have no author: series -> tag -> country */
    root = report_build(events, 1, &config);
    CHECK(root != NULL && root->children_count == 1);
    CHECK_STREQ(root->children[0]->name, "llw-2026");
    CHECK(find_child(find_child(root->children[0], "privacy"), "Belgium") != NULL);
    CHECK(find_child(find_child(root->children[0], "privacy"), "Belgium")->children_count == 0);
    report_free(root);

    /* Nothing applicable: only the total is counted */
    report_config_free(&config);
    CHECK(report_config_parse(&config, "author") == 0);
    root = report_build(events, 1, &config);
    CHECK(root != NULL && root->items_count == 1 && root->children_count == 0);
    report_free(root);

    report_config_free(&config);
    event_destroy(event);
    news_destroy(article);
}

int main(void)
{
    test_config_parse();
    test_hierarchy_matches_user_stories();
    test_values_are_normalized();
    test_output_order_is_deterministic();
    test_empty_report();
    test_news_report();
    test_dimensions_missing_for_a_type_are_skipped();
    return test_summary("unit/report");
}
