// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#include "test_harness.h"

#include "util/languages.h"
#include "config/series_set.h"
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

static void test_dimension_list_matches_parser(void)
{
    const char *name;
    GroupDimension dimension;
    size_t count = 0;

    /* Every listed name is accepted by the parser as that dimension */
    for (size_t i = 0; (name = report_dimension_name(i, &dimension)) != NULL; i++)
    {
        ReportConfig config = {0};

        CHECK(report_config_parse(&config, name) == 0);
        CHECK(config.count == 1);
        CHECK(config.dimensions[0] == dimension);
        report_config_free(&config);
        count++;
    }

    CHECK(count == 6);
    CHECK_STREQ(report_dimension_name(0, NULL), "year");
    CHECK(report_dimension_name(count, &dimension) == NULL);

    CHECK(report_dimension_supported(GROUP_YEAR, REPORT_EVENTS));
    CHECK(report_dimension_supported(GROUP_YEAR, REPORT_NEWS));
    CHECK(report_dimension_supported(GROUP_SERIES, REPORT_EVENTS));
    CHECK(!report_dimension_supported(GROUP_SERIES, REPORT_NEWS));
    CHECK(report_dimension_supported(GROUP_AUTHOR, REPORT_NEWS));
    CHECK(!report_dimension_supported(GROUP_AUTHOR, REPORT_EVENTS));
}

static void test_missing_fields_get_their_own_group(void)
{
    ReportConfig config = {0};
    /* An old event file without <series>, <country> or <city> */
    EVENT *old = make_event(1, 1, "event-old", NULL, NULL, NULL);
    EVENT *current = make_event(1, 2, "event-new", "sfscon-2026", "Italy", "Bolzano");
    const EVENT *events[2] = {old, current};
    GroupNode *root;
    GroupNode *no_series;

    CHECK(report_config_parse(&config, "series,country,city") == 0);
    root = report_build(events, 2, &config);
    CHECK(root != NULL && root->children_count == 2);

    /* The missing group is named after the field and sorted last */
    CHECK_STREQ(root->children[0]->name, "sfscon-2026");
    CHECK_STREQ(root->children[1]->name, "no series");

    no_series = find_child(root, "no series");
    CHECK(no_series != NULL && no_series->events_count == 1);
    CHECK(no_series != NULL && no_series->is_missing);
    CHECK(!root->children[0]->is_missing);
    CHECK(find_child(no_series, "no country") != NULL);
    CHECK(find_child(find_child(no_series, "no country"), "no city") != NULL);
    CHECK(find_child(find_child(find_child(root, "sfscon-2026"), "Italy"), "Bolzano") != NULL);

    report_free(root);
    report_config_free(&config);
    event_destroy(old);
    event_destroy(current);
}

static void test_real_value_named_like_a_missing_group(void)
{
    ReportConfig config = {0};
    EVENT *named = make_event(1, 1, "event-named", NULL, NULL, "no city");
    EVENT *missing = make_event(1, 2, "event-missing", NULL, NULL, NULL);
    EVENT *zurich = make_event(1, 3, "event-zurich", NULL, NULL, "Zurich");
    const EVENT *events[3] = {missing, named, zurich};
    GroupNode *root;

    CHECK(report_config_parse(&config, "city") == 0);
    root = report_build(events, 3, &config);
    CHECK(root != NULL && root->children_count == 3);
    if (root != NULL && root->children_count == 3)
    {
        /* The real "no city" is an ordinary value, sorted with the others */
        CHECK_STREQ(root->children[0]->name, "no city");
        CHECK(!root->children[0]->is_missing);
        CHECK(root->children[0]->events_count == 1);
        CHECK_STREQ(root->children[1]->name, "Zurich");
        /* Only the event without a city is in the missing group, last */
        CHECK_STREQ(root->children[2]->name, "no city");
        CHECK(root->children[2]->is_missing);
        CHECK(root->children[2]->events_count == 1);
    }

    report_free(root);
    report_config_free(&config);
    event_destroy(named);
    event_destroy(missing);
    event_destroy(zurich);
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
    CHECK(root->events_count == 3);

    year = find_child(root, "2026");
    CHECK(year != NULL);
    CHECK(year->events_count == 3);

    llw_node = find_child(year, "llw-2026");
    CHECK(llw_node != NULL);
    CHECK(llw_node->events_count == 1);

    privacy = find_child(llw_node, "privacy");
    community = find_child(llw_node, "community");
    CHECK(privacy != NULL && privacy->events_count == 1);
    CHECK(community != NULL && community->events_count == 1);
    CHECK(privacy->events_count + community->events_count > llw_node->events_count);

    belgium = find_child(privacy, "Belgium");
    brussels = belgium != NULL ? find_child(belgium, "Brussels") : NULL;
    CHECK(belgium != NULL && belgium->events_count == 1);
    CHECK(brussels != NULL && brussels->events_count == 1);

    summit_node = find_child(year, "summit-2026");
    CHECK(summit_node != NULL && summit_node->events_count == 1);
    privacy = find_child(summit_node, "privacy");
    CHECK(privacy != NULL && privacy->events_count == 1);
    CHECK(find_child(privacy, "Germany") != NULL);
    CHECK(find_child(find_child(privacy, "Germany"), "Berlin") != NULL);

    unknown_series = find_child(year, "no series");
    CHECK(unknown_series != NULL && unknown_series->events_count == 1);
    CHECK(find_child(unknown_series, "untagged") != NULL);
    CHECK(find_child(find_child(unknown_series, "untagged"), "no country") != NULL);

    privacy = find_child(llw_node, "privacy");
    {
        GroupNode *summit_privacy = find_child(summit_node, "privacy");
        CHECK(privacy->events_count + summit_privacy->events_count == 2);
        CHECK(root->events_count == 3);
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
    CHECK(find_child(root, "GERMANY")->events_count == 3);
    /* Blank strings count as missing */
    CHECK(find_child(root, "no country") != NULL);
    /* Same tag with different spelling counts once */
    CHECK(find_child(find_child(root, "GERMANY"), "Privacy") != NULL);
    CHECK(find_child(find_child(root, "GERMANY"), "Privacy")->events_count == 1);
    CHECK(find_child(find_child(root, "GERMANY"), "untagged") != NULL);

    report_free(root);
    report_config_free(&config);
    event_destroy(a);
    event_destroy(b);
    event_destroy(c);
    event_destroy(d);
}

static void test_country_codes_are_not_grouped_as_tags(void)
{
    ReportConfig config = {0};
    EVENT *with_other_tag = make_event(1, 1, "event-country-tag", NULL, "XK", NULL);
    EVENT *country_tags_only = make_event(1, 2, "event-country-tags-only", NULL, "XK", NULL);
    EVENT *unknown_code_tag = make_event(1, 3, "event-unknown-code-tag", NULL, "XK", NULL);
    const EVENT *events[3] = {with_other_tag, country_tags_only, unknown_code_tag};
    GroupNode *root;

    event_add_tag(with_other_tag, "xk");
    event_add_tag(with_other_tag, "conference");
    event_add_tag(country_tags_only, "US");
    event_add_tag(unknown_code_tag, "zz");

    CHECK(report_config_parse(&config, "tag,country") == 0);
    root = report_build(events, 3, &config);
    CHECK(root != NULL);
    if (root != NULL)
    {
        CHECK(find_child(root, "xk") == NULL);
        CHECK(find_child(root, "US") == NULL);
        CHECK(find_child(root, "conference") != NULL);
        CHECK(find_child(root, "zz") != NULL);

        GroupNode *untagged = find_child(root, "untagged");
        CHECK(untagged != NULL && untagged->events_count == 1);
        CHECK(find_child(find_child(root, "conference"), "Republic of Kosovo") != NULL);
        CHECK(find_child(untagged, "Republic of Kosovo") != NULL);
        report_free(root);
    }

    report_config_free(&config);
    event_destroy(with_other_tag);
    event_destroy(country_tags_only);
    event_destroy(unknown_code_tag);
}

static void test_news_tag_allowlist(void)
{
    ReportConfig config = {0};
    NEWS *article = make_news(1, 1, "news-tag-filter", "Ana");
    const NEWS *news[1] = {article};
    GroupNode *root;

    news_add_tag(article, "Newsletter");
    news_add_tag(article, "staff");
    news_add_tag(article, "jobs");

    CHECK(report_config_parse(&config, "tag") == 0);
    CHECK(report_config_set_news_tags(
              &config, " newsletter, community, podcast, press_release, news ") == 0);
    root = report_build_news(news, 1, &config);
    CHECK(root != NULL);
    if (root != NULL)
    {
        CHECK(root->children_count == 2);
        CHECK(find_child(root, "Newsletter") != NULL);
        CHECK(find_child(root, "other tags") != NULL);
        CHECK(find_child(root, "other tags")->events_count == 1);
        CHECK(find_child(root, "staff") == NULL);
        CHECK(find_child(root, "jobs") == NULL);
        report_free(root);
    }

    CHECK(report_config_set_news_tags(&config, "") == 0);
    root = report_build_news(news, 1, &config);
    CHECK(root != NULL);
    if (root != NULL)
    {
        CHECK(root->children_count == 3);
        CHECK(find_child(root, "Newsletter") != NULL);
        CHECK(find_child(root, "staff") != NULL);
        CHECK(find_child(root, "jobs") != NULL);
        CHECK(find_child(root, "other tags") == NULL);
        report_free(root);
    }

    report_config_free(&config);
    news_destroy(article);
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
        CHECK_STREQ(root->children[2]->name, "no country");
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
    CHECK(root->events_count == 0);
    CHECK(root->sessions_count == 0);
    CHECK(root->children_count == 0);
    report_print(NULL, REPORT_EVENTS);
    report_print_total(NULL, REPORT_NEWS);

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
    CHECK(root->events_count == 4);
    CHECK(root->children_count == 2);
    CHECK_STREQ(root->children[0]->name, "2026");
    CHECK_STREQ(root->children[1]->name, "no year");

    year = find_child(root, "2026");
    CHECK(year != NULL && year->events_count == 3);

    /* One news item can be in several classifications */
    newsletter = find_child(year, "Newsletter");
    podcast = find_child(year, "podcast");
    CHECK(newsletter != NULL && newsletter->events_count == 2);
    CHECK(podcast != NULL && podcast->events_count == 1);
    CHECK(find_child(year, "untagged") != NULL);
    CHECK(newsletter->events_count + podcast->events_count +
          find_child(year, "untagged")->events_count > year->events_count);

    /* Authors are normalized like any other value */
    CHECK(newsletter->children_count == 1);
    CHECK(find_child(newsletter, "Ana") != NULL);
    CHECK(find_child(newsletter, "Ana")->events_count == 2);
    CHECK(find_child(find_child(year, "untagged"), NEWS_DEFAULT_AUTHOR) != NULL);

    CHECK(find_child(find_child(find_child(root, "no year"), "podcast"), "Matthias") != NULL);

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
    CHECK(root != NULL && root->events_count == 1 && root->children_count == 0);
    report_free(root);

    report_config_free(&config);
    event_destroy(event);
    news_destroy(article);
}

/* --------------------------------------------------
 * Grouped series (groups.xml)
 * -------------------------------------------------- */

static int has_counts(const GroupNode *node, size_t events, size_t sessions)
{
    return node != NULL &&
           node->events_count == events &&
           node->sessions_count == sessions;
}

static EVENT *make_session(int year, int day, const char *identifier, const char *series)
{
    EVENT *event = make_event(1, day, identifier, series, "Italy", "Bolzano");
    const date when = {.year = year, .month = 11, .day = day};

    event_set_date(event, &when);
    return event;
}

/*
 * sfscon-2026: 3 sessions (A: talk; B: talk, workshop; C: workshop)
 * sfscon-2025: 1 session (another edition)
 * bonn-meeting-2026: 2 sessions, not in the list
 * one-shot-2026: 2 events, not in the list
 */
static void test_grouped_series_count_once_per_edition(void)
{
    ReportConfig config = {0};
    SERIES_SET *grouped = series_set_create();
    EVENT *a = make_session(2026, 7, "event-sfscon-a", "sfscon-2026");
    EVENT *b = make_session(2026, 7, "event-sfscon-b", "SFSCON-2026 ");
    EVENT *c = make_session(2026, 8, "event-sfscon-c", "sfscon-2026");
    EVENT *old = make_session(2025, 8, "event-sfscon-old", "sfscon-2025");
    EVENT *bonn1 = make_session(2026, 1, "event-bonn-1", "bonn-meeting-2026");
    EVENT *bonn2 = make_session(2026, 2, "event-bonn-2", "bonn-meeting-2026");
    EVENT *shot1 = make_session(2026, 3, "event-shot-1", "one-shot-2026");
    EVENT *shot2 = make_session(2026, 4, "event-shot-2", "one-shot-2026");
    const EVENT *events[8] = {a, b, c, old, bonn1, bonn2, shot1, shot2};
    GroupNode *root;
    GroupNode *year;
    GroupNode *sfscon;

    event_add_tag(a, "talk");
    event_add_tag(b, "talk");
    event_add_tag(b, "workshop");
    event_add_tag(c, "workshop");

    CHECK(series_set_add(grouped, "sfscon") == 0);
    CHECK(report_config_parse(&config, "year,series,tag") == 0);
    config.grouped_series = grouped;

    root = report_build(events, 8, &config);
    CHECK(root != NULL);
    if (root == NULL)
    {
        return;
    }

    /* 2 sfscon editions + 2 bonn meetings + 2 one-shot events */
    CHECK(has_counts(root, 6, 8));

    year = find_child(root, "2026");
    CHECK(has_counts(year, 5, 7));
    CHECK(has_counts(find_child(root, "2025"), 1, 1));

    /* One edition, whatever the spelling of the series */
    sfscon = find_child(year, "SFSCON-2026");
    CHECK(has_counts(sfscon, 1, 3));

    /* Union: the edition counts once in every tag of its sessions */
    CHECK(has_counts(find_child(sfscon, "talk"), 1, 2));
    CHECK(has_counts(find_child(sfscon, "workshop"), 1, 2));

    /* Series outside the list count event by event */
    CHECK(has_counts(find_child(year, "bonn-meeting-2026"), 2, 2));
    CHECK(has_counts(find_child(year, "one-shot-2026"), 2, 2));

    report_free(root);

    /* Same rule when the series is not a grouping dimension */
    report_config_free(&config);
    CHECK(report_config_parse(&config, "tag,country") == 0);
    config.grouped_series = grouped;
    root = report_build(events, 8, &config);
    CHECK(root != NULL);
    if (root != NULL)
    {
        CHECK(has_counts(root, 6, 8));
        CHECK(has_counts(find_child(root, "talk"), 1, 2));
        CHECK(has_counts(find_child(root, "workshop"), 1, 2));
        CHECK(has_counts(find_child(find_child(root, "talk"), "Italy"), 1, 2));
        CHECK(has_counts(find_child(root, "untagged"), 5, 5));
        report_free(root);
    }

    report_config_free(&config);
    series_set_destroy(grouped);
    for (size_t i = 0; i < 8; i++)
    {
        event_destroy((EVENT *) events[i]);
    }
}

static void test_without_grouped_series_every_event_counts(void)
{
    ReportConfig config = {0};
    EVENT *a = make_session(2026, 7, "event-sfscon-a", "sfscon-2026");
    EVENT *b = make_session(2026, 8, "event-sfscon-b", "sfscon-2026");
    const EVENT *events[2] = {a, b};
    SERIES_SET *empty = series_set_create();
    GroupNode *root;

    CHECK(report_config_parse(&config, "series") == 0);

    /* No groups.xml */
    root = report_build(events, 2, &config);
    CHECK(has_counts(root, 2, 2));
    CHECK(has_counts(find_child(root, "sfscon-2026"), 2, 2));
    report_free(root);

    /* Empty <serieset/> */
    config.grouped_series = empty;
    root = report_build(events, 2, &config);
    CHECK(has_counts(root, 2, 2));
    report_free(root);

    report_config_free(&config);
    series_set_destroy(empty);
    event_destroy(a);
    event_destroy(b);
}

static void test_news_are_not_grouped(void)
{
    ReportConfig config = {0};
    SERIES_SET *grouped = series_set_create();
    NEWS *a = make_news(4, 1, "news-20260401-a", "Ana");
    NEWS *b = make_news(5, 2, "news-20260502-b", "Ana");
    const NEWS *news[2] = {a, b};
    GroupNode *root;

    series_set_add(grouped, "sfscon");
    CHECK(report_config_parse(&config, "year,author") == 0);
    config.grouped_series = grouped;

    root = report_build_news(news, 2, &config);
    CHECK(has_counts(root, 2, 2));
    CHECK(has_counts(find_child(find_child(root, "2026"), "Ana"), 2, 2));
    report_free(root);

    report_config_free(&config);
    series_set_destroy(grouped);
    news_destroy(a);
    news_destroy(b);
}

static void test_country_codes_are_decoded_whatever_the_case(void)
{
    ReportConfig config = {0};
    EVENT *upper = make_event(1, 1, "event-upper", NULL, "DE", NULL);
    EVENT *lower = make_event(1, 2, "event-lower", NULL, "de", NULL);
    EVENT *spaced = make_event(1, 3, "event-spaced", NULL, " De ", NULL);
    EVENT *named = make_event(1, 4, "event-named", NULL, "France", NULL);
    EVENT *blank = make_event(1, 5, "event-blank", NULL, "  ", NULL);
    const EVENT *events[5] = {upper, lower, spaced, named, blank};
    GroupNode *root;

    CHECK(report_config_parse(&config, "country") == 0);
    root = report_build(events, 5, &config);
    CHECK(root != NULL);
    CHECK(root->children_count == 3);
    CHECK(find_child(root, "Germany") != NULL);
    CHECK(find_child(root, "Germany")->events_count == 3);
    /* Full names are not looked up as codes */
    CHECK(find_child(root, "France") != NULL);
    CHECK(find_child(root, "no country") != NULL);

    report_free(root);
    report_config_free(&config);
    event_destroy(upper);
    event_destroy(lower);
    event_destroy(spaced);
    event_destroy(named);
    event_destroy(blank);
}

static void test_config_parse_replaces_and_keeps_on_error(void)
{
    ReportConfig config = {0};

    CHECK(report_config_set_news_tags(&config, "newsletter,podcast") == 0);
    CHECK(report_config_parse(&config, "year,tag") == 0);

    /* A second list replaces the first (the old one is freed) */
    CHECK(report_config_parse(&config, "series") == 0);
    CHECK(config.count == 1);
    CHECK(config.dimensions[0] == GROUP_SERIES);

    /* A rejected list leaves the dimensions and the news tags alone */
    CHECK(report_config_parse(&config, "series,not-a-dimension") == -1);
    CHECK(config.count == 1);
    CHECK(config.dimensions != NULL && config.dimensions[0] == GROUP_SERIES);
    CHECK(config.news_tags_count == 2);

    report_config_free(&config);
}

int main(void)
{
    test_config_parse();
    test_dimension_list_matches_parser();
    test_missing_fields_get_their_own_group();
    test_real_value_named_like_a_missing_group();
    test_hierarchy_matches_user_stories();
    test_values_are_normalized();
    test_country_codes_are_not_grouped_as_tags();
    test_news_tag_allowlist();
    test_output_order_is_deterministic();
    test_empty_report();
    test_news_report();
    test_dimensions_missing_for_a_type_are_skipped();
    test_grouped_series_count_once_per_edition();
    test_without_grouped_series_every_event_counts();
    test_news_are_not_grouped();
    test_country_codes_are_decoded_whatever_the_case();
    test_config_parse_replaces_and_keeps_on_error();
    return test_summary("unit/report");
}
