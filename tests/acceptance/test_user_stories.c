// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#define _POSIX_C_SOURCE 200809L

#include "test_harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static const char *LLW_EVENT =
    "<?xml version=\"1.0\"?>\n"
    "<eventset><event>\n"
    "<series>llw-2026</series>\n"
    "<country>Belgium</country>\n"
    "<city>Brussels</city>\n"
    "<tags><tag key=\"privacy\"/><tag key=\"community\"/></tags>\n"
    "</event></eventset>\n";

static const char *SUMMIT_EVENT =
    "<?xml version=\"1.0\"?>\n"
    "<eventset><event>\n"
    "<series>summit-2026</series>\n"
    "<country>Germany</country>\n"
    "<city>Berlin</city>\n"
    "<tags><tag key=\"campaign\"/></tags>\n"
    "</event></eventset>\n";

static const char *OLD_EVENT =
    "<?xml version=\"1.0\"?>\n"
    "<eventset><event>\n"
    "<series>old-2025</series>\n"
    "<country>Spain</country>\n"
    "<city>Vigo</city>\n"
    "<tags><tag key=\"community\"/></tags>\n"
    "</event></eventset>\n";

static const char *NEWS_ITEM =
    "<?xml version=\"1.0\"?>\n"
    "<html><author id=\"Ana\"/>\n"
    "<tags><tag key=\"newsletter\"/></tags></html>\n";

static const char *PODCAST_ITEM =
    "<?xml version=\"1.0\"?>\n"
    "<html>\n"
    "<tags><tag key=\"podcast\"/><tag key=\"newsletter\"/></tags></html>\n";

static const char *SFSCON_SESSION =
    "<?xml version=\"1.0\"?>\n"
    "<eventset><event>\n"
    "<series>sfscon-2026</series>\n"
    "<country>IT</country>\n"
    "<city>Bolzano</city>\n"
    "<tags><tag key=\"talk\"/></tags>\n"
    "</event></eventset>\n";

static const char *BONN_MEETING =
    "<?xml version=\"1.0\"?>\n"
    "<eventset><event>\n"
    "<series>bonn-meeting-2026</series>\n"
    "<country>DE</country>\n"
    "<city>Bonn</city>\n"
    "<tags><tag key=\"meeting\"/></tags>\n"
    "</event></eventset>\n";

/* Old event files often lack <series>, <country> and <city> */
static const char *LEGACY_EVENT =
    "<?xml version=\"1.0\"?>\n"
    "<eventset><event>\n"
    "<tags><tag key=\"community\"/></tags>\n"
    "</event></eventset>\n";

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
    return mkdir(path, 0700) == 0;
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

/*
 * Runs the tool in CWD and returns what it printed. With MERGE_STDERR the
 * result holds stderr too, so a check passes wherever the tool prints.
 */
static char *run_tool_output(char *const argv[], const char *cwd, int *exit_code,
                             const int merge_stderr)
{
    int pipe_fds[2];
    pid_t pid;
    size_t used = 0;
    size_t capacity = 4096;
    char *output = malloc(capacity);

    *exit_code = 127;
    if (output == NULL || pipe(pipe_fds) != 0)
    {
        free(output);
        return NULL;
    }

    pid = fork();
    if (pid < 0)
    {
        free(output);
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        return NULL;
    }

    if (pid == 0)
    {
        if (cwd != NULL && chdir(cwd) != 0)
        {
            _exit(126);
        }
        if (dup2(pipe_fds[1], STDOUT_FILENO) < 0)
        {
            _exit(126);
        }
        if (merge_stderr && dup2(pipe_fds[1], STDERR_FILENO) < 0)
        {
            _exit(126);
        }
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        execv(argv[0], argv);
        _exit(127);
    }

    close(pipe_fds[1]);
    for (;;)
    {
        ssize_t count;
        if (used + 1024 >= capacity)
        {
            char *grown = realloc(output, capacity * 2);
            if (grown == NULL)
            {
                break;
            }
            output = grown;
            capacity *= 2;
        }
        count = read(pipe_fds[0], output + used, capacity - used - 1);
        if (count < 0)
        {
            break;
        }
        if (count == 0)
        {
            break;
        }
        used += (size_t) count;
    }
    output[used] = '\0';
    close(pipe_fds[0]);

    {
        int status = 0;
        if (waitpid(pid, &status, 0) < 0)
        {
            *exit_code = 127;
        }
        else if (WIFEXITED(status))
        {
            *exit_code = WEXITSTATUS(status);
        }
        else
        {
            *exit_code = 127;
        }
    }

    return output;
}

static char *run_tool(char *const argv[], const char *cwd, int *exit_code)
{
    return run_tool_output(argv, cwd, exit_code, 0);
}

static char *run_tool_with_stderr(char *const argv[], const char *cwd, int *exit_code)
{
    return run_tool_output(argv, cwd, exit_code, 1);
}

static int build_site(const char *root)
{
    char path[512];

    snprintf(path, sizeof path, "%s/fsfe.org", root);
    if (!make_directory(path))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events", root);
    if (!make_directory(path))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2026", root);
    if (!make_directory(path))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2025", root);
    if (!make_directory(path))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2014", root);
    if (!make_directory(path))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/news", root);
    if (!make_directory(path))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/news/2026", root);
    if (!make_directory(path))
    {
        return 0;
    }

    snprintf(path, sizeof path, "%s/fsfe.org/events/2026/event-20260315-llw.en.xml", root);
    if (!write_file(path, LLW_EVENT))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2026/event-20260315-llw.de.xml", root);
    if (!write_file(path, LLW_EVENT))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2026/event-20260601-summit.en.xml", root);
    if (!write_file(path, SUMMIT_EVENT))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2026/event-20260801-bad.en.xml", root);
    if (!write_file(path, "<broken"))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2025/event-20250110-old.en.xml", root);
    if (!write_file(path, OLD_EVENT))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2014/event-20140110-legacy.en.xml", root);
    if (!write_file(path, LEGACY_EVENT))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2014/event-20140220-other.en.xml", root);
    if (!write_file(path, OLD_EVENT))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/news/2026/news-20260401-article.en.xhtml", root);
    if (!write_file(path, NEWS_ITEM))
    {
        return 0;
    }
    /* A translation must not be counted as another news item */
    snprintf(path, sizeof path, "%s/fsfe.org/news/2026/news-20260401-article.de.xhtml", root);
    if (!write_file(path, NEWS_ITEM))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/news/2026/news-20260502-podcast.en.xhtml", root);
    return write_file(path, PODCAST_ITEM);
}

/*
 * A second site for the grouped series:
 *   sfscon-2026: 3 sessions (one of them also translated)
 *   bonn-meeting-2026: 2 meetings
 * plus directories used as working directory:
 *   <root>/            groups.xml listing "SFSCON"
 *   <root>/other.xml   listing "bonn-meeting"
 *   <root>/broken/     malformed groups.xml
 *   <root>/wrong/      groups.xml with another root element
 */
static int build_grouped_site(const char *root)
{
    static const char *const files[][2] = {
        {"event-20261107-sfscon-a.en.xml", NULL},
        {"event-20261107-sfscon-a.de.xml", NULL},
        {"event-20261107-sfscon-b.en.xml", NULL},
        {"event-20261108-sfscon-c.en.xml", NULL},
        {"event-20260115-bonn.en.xml", "bonn"},
        {"event-20260215-bonn.en.xml", "bonn"},
    };
    const char *const directories[] = {"fsfe.org", "fsfe.org/events", "fsfe.org/events/2026",
                                       "broken", "wrong"};
    char path[512];

    for (size_t i = 0; i < sizeof directories / sizeof directories[0]; i++)
    {
        snprintf(path, sizeof path, "%s/%s", root, directories[i]);
        if (!make_directory(path))
        {
            return 0;
        }
    }

    for (size_t i = 0; i < sizeof files / sizeof files[0]; i++)
    {
        snprintf(path, sizeof path, "%s/fsfe.org/events/2026/%s", root, files[i][0]);
        if (!write_file(path, files[i][1] != NULL ? BONN_MEETING : SFSCON_SESSION))
        {
            return 0;
        }
    }

    snprintf(path, sizeof path, "%s/groups.xml", root);
    if (!write_file(path, "<serieset>\n    <series>SFSCON</series>\n</serieset>\n"))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/other.xml", root);
    if (!write_file(path, "<serieset><series>bonn-meeting</series></serieset>"))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/broken/groups.xml", root);
    if (!write_file(path, "<serieset><series>sfscon"))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/wrong/groups.xml", root);
    return write_file(path, "<eventset><series>sfscon</series></eventset>");
}

/* Runs the event report of the grouped site from cwd, with an optional --series-file. */
static char *run_grouped(const char *binary, const char *root, const char *cwd,
                         const char *series_file, int *exit_code)
{
    char directory[512];
    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {
        (char *) binary,
        "-d",
        directory,
        "-b",
        "2026-01-01",
        "-e",
        "2026-12-31",
        "-E",
        "-g",
        "year,series",
        series_file != NULL ? "--series-file" : NULL,
        (char *) series_file,
        NULL,
    };

    return run_tool(argv, cwd, exit_code);
}

static void test_grouped_series_from_working_directory(const char *binary, const char *root)
{
    int exit_code = -1;
    char *output = run_grouped(binary, root, root, NULL, &exit_code);

    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output != NULL)
    {
        CHECK(strstr(output, "Total events: 3 (5 sessions)\n") != NULL);
        CHECK(strstr(output, "2026: 3 events (5 sessions)\n") != NULL);
        CHECK(strstr(output, "sfscon-2026: 1 event (3 sessions)\n") != NULL);
        CHECK(strstr(output, "bonn-meeting-2026: 2 events\n") != NULL);
        free(output);
    }
}

static void test_series_file_option_replaces_default(const char *binary, const char *root)
{
    char other[512];
    int exit_code = -1;
    char *output;

    snprintf(other, sizeof other, "%s/other.xml", root);
    output = run_grouped(binary, root, root, other, &exit_code);

    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output != NULL)
    {
        CHECK(strstr(output, "Total events: 4 (5 sessions)\n") != NULL);
        CHECK(strstr(output, "bonn-meeting-2026: 1 event (2 sessions)\n") != NULL);
        CHECK(strstr(output, "sfscon-2026: 3 events\n") != NULL);
        free(output);
    }
}

static void test_missing_series_file_counts_every_event(const char *binary, const char *root)
{
    int exit_code = -1;
    char *output = run_grouped(binary, root, root, "does-not-exist.xml", &exit_code);

    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output != NULL)
    {
        CHECK(strstr(output, "Total events: 5\n") != NULL);
        CHECK(strstr(output, "sfscon-2026: 3 events\n") != NULL);
        CHECK(strstr(output, "bonn-meeting-2026: 2 events\n") != NULL);
        free(output);
    }
}

static void test_malformed_series_file_fails(const char *binary, const char *root)
{
    const char *const subdirectories[] = {"broken", "wrong"};
    char cwd[512];

    for (size_t i = 0; i < 2; i++)
    {
        int exit_code = -1;
        char *output;

        snprintf(cwd, sizeof cwd, "%s/%s", root, subdirectories[i]);
        output = run_grouped(binary, root, cwd, NULL, &exit_code);
        CHECK(exit_code != 0 && exit_code != 126 && exit_code != 127);
        if (output != NULL)
        {
            /* No report is printed with a wrong configuration */
            CHECK(strstr(output, "Event Report") == NULL);
            free(output);
        }
    }
}

static void test_event_report_follows_the_stories(const char *binary, const char *root)
{
    char directory[512];
    char *output;
    int exit_code = -1;
    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {
        (char *) binary,
        "-d",
        directory,
        "-b",
        "2026-01-01",
        "-e",
        "2026-12-31",
        "-E",
        "-g",
        "year,series,tag,country,city",
        NULL,
    };

    output = run_tool(argv, root, &exit_code);
    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output == NULL)
    {
        return;
    }

    CHECK(strstr(output, "Total events: 2\n") != NULL);
    CHECK(strstr(output, "2026: 2 events\n") != NULL);
    CHECK(strstr(output, "llw-2026: 1 event\n") != NULL);
    CHECK(strstr(output, "summit-2026: 1 event\n") != NULL);
    CHECK(strstr(output, "privacy: 1 event\n") != NULL);
    CHECK(strstr(output, "community: 1 event\n") != NULL);
    CHECK(strstr(output, "campaign: 1 event\n") != NULL);
    CHECK(strstr(output, "Belgium: 1 event\n") != NULL);
    CHECK(strstr(output, "Brussels: 1 event\n") != NULL);
    CHECK(strstr(output, "Germany: 1 event\n") != NULL);
    CHECK(strstr(output, "Berlin: 1 event\n") != NULL);
    CHECK(strstr(output, "old-2025") == NULL);
    CHECK(strstr(output, "Vigo") == NULL);

    free(output);
}

static void test_events_with_missing_fields_are_grouped(const char *binary, const char *root)
{
    char directory[512];
    char *output;
    int exit_code = -1;
    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {
        (char *) binary,
        "-d",
        directory,
        "-b",
        "2014-01-01",
        "-e",
        "2014-12-31",
        "-E",
        "-g",
        "series,country,city",
        NULL,
    };

    output = run_tool(argv, root, &exit_code);
    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output == NULL)
    {
        return;
    }

    /* The legacy event is counted, not dropped */
    CHECK(strstr(output, "Total events: 2\n") != NULL);
    CHECK(strstr(output,
                 "old-2025: 1 event\n"
                 "    Spain: 1 event\n"
                 "        Vigo: 1 event\n"
                 "no series: 1 event\n"
                 "    no country: 1 event\n"
                 "        no city: 1 event\n") != NULL);
    free(output);
}

/*
 * A site with events on both sides of the default range limits:
 * 1984 and 1985, next year and the year after.
 */
static int build_default_range_site(const char *root, int next_year)
{
    const int years[] = {1984, 1985, next_year, next_year + 1};
    const char *days[] = {"1231", "0101", "1231", "0101"};
    char path[512];

    snprintf(path, sizeof path, "%s/fsfe.org", root);
    if (!make_directory(path))
    {
        return 0;
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events", root);
    if (!make_directory(path))
    {
        return 0;
    }

    for (size_t i = 0; i < sizeof(years) / sizeof(years[0]); i++)
    {
        snprintf(path, sizeof path, "%s/fsfe.org/events/%d", root, years[i]);
        if (!make_directory(path))
        {
            return 0;
        }
        snprintf(path, sizeof path, "%s/fsfe.org/events/%d/event-%d%s-edge.en.xml",
                 root, years[i], years[i], days[i]);
        if (!write_file(path, OLD_EVENT))
        {
            return 0;
        }
    }

    return 1;
}

static void test_default_range_is_1985_to_end_of_next_year(const char *binary)
{
    char root[] = "/tmp/get_stats_range_XXXXXX";
    char directory[512];
    char expected[64];
    int exit_code = -1;
    const time_t now = time(NULL);
    struct tm local;

    CHECK(now != (time_t) -1 && localtime_r(&now, &local) != NULL);
    const int next_year = local.tm_year + 1900 + 1;

    CHECK(mkdtemp(root) != NULL);
    CHECK(build_default_range_site(root, next_year));
    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {(char *) binary, "-d", directory, "-E", "-g", "year", NULL};
    char *output = run_tool(argv, root, &exit_code);

    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output != NULL)
    {
        CHECK(strstr(output, "Total events: 2\n") != NULL);
        CHECK(strstr(output, "1985: 1 event\n") != NULL);
        CHECK(strstr(output, "1984") == NULL);
        snprintf(expected, sizeof expected, "%d: 1 event\n", next_year);
        CHECK(strstr(output, expected) != NULL);
        snprintf(expected, sizeof expected, "%d:", next_year + 1);
        CHECK(strstr(output, expected) == NULL);
        free(output);
    }

    remove_tree(root);
}

static void test_news_scan_does_not_inflate_events(const char *binary, const char *root)
{
    char directory[512];
    char *output;
    int exit_code = -1;
    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {
        (char *) binary,
        "-d",
        directory,
        "-b",
        "2026-01-01",
        "-e",
        "2026-12-31",
        "-N",
        "-g",
        "year",
        NULL,
    };

    output = run_tool(argv, root, &exit_code);
    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output != NULL)
    {
        /* Only news were requested: no event report at all */
        CHECK(strstr(output, "Event Report") == NULL);
        CHECK(strstr(output, "Total news: 2\n") != NULL);
        free(output);
    }
}

static void test_news_report_follows_the_stories(const char *binary, const char *root)
{
    char directory[512];
    char *output;
    int exit_code = -1;
    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {
        (char *) binary,
        "-d",
        directory,
        "-b",
        "2026-01-01",
        "-e",
        "2026-12-31",
        "-g",
        "year,series,tag,author",
        NULL,
    };

    output = run_tool(argv, root, &exit_code);
    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output == NULL)
    {
        return;
    }

    /* Both reports by default, events first */
    const char *events = strstr(output, "=== Event Report ===");
    const char *news = strstr(output, "=== News Report ===");
    CHECK(events != NULL);
    CHECK(news != NULL);
    if (events == NULL || news == NULL || news < events)
    {
        free(output);
        return;
    }

    CHECK(strstr(events, "Total events: 2\n") != NULL);
    CHECK(strstr(news, "Total news: 2\n") != NULL);
    CHECK(strstr(news, "2026: 2 news\n") != NULL);
    CHECK(strstr(news, "newsletter: 2 news\n") != NULL);
    CHECK(strstr(news, "podcast: 1 news\n") != NULL);
    CHECK(strstr(news, "Ana: 1 news\n") != NULL);
    CHECK(strstr(news, "FSFE Team: 1 news\n") != NULL);
    /* Series does not exist for news and is skipped */
    CHECK(strstr(news, "no series") == NULL);
    CHECK(strstr(news, "llw-2026") == NULL);

    free(output);
}

/* Runs the 2026 event report by year from cwd; DIRECTORY NULL leaves -d out. */
static char *run_with_directory(const char *binary, const char *cwd,
                                const char *directory, int *exit_code)
{
    char *argv[] = {
        (char *) binary,
        "-b",
        "2026-01-01",
        "-e",
        "2026-12-31",
        "-E",
        "-g",
        "year",
        directory != NULL ? "-d" : NULL,
        (char *) directory,
        NULL,
    };

    return run_tool(argv, cwd, exit_code);
}

static void test_directory_defaults_to_working_directory(const char *binary, const char *root)
{
    int exit_code = -1;
    char *output = run_with_directory(binary, root, NULL, &exit_code);

    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output != NULL)
    {
        CHECK(strstr(output, "Total events: 2\n") != NULL);
        free(output);
    }
}

static void test_directory_without_trailing_slash(const char *binary, const char *root)
{
    char cwd[512];
    int exit_code = -1;
    char *output;

    /* Run from a folder without fsfe.org/ so only -d can find the site */
    snprintf(cwd, sizeof cwd, "%s/fsfe.org", root);
    output = run_with_directory(binary, cwd, root, &exit_code);

    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output != NULL)
    {
        CHECK(strstr(output, "Total events: 2\n") != NULL);
        free(output);
    }
}

static void test_directory_without_website_fails(const char *binary, const char *root)
{
    char directory[512];
    int exit_code = -1;
    char *output;

    /* fsfe.org itself has no fsfe.org folder inside */
    snprintf(directory, sizeof directory, "%s/fsfe.org", root);
    output = run_with_directory(binary, root, directory, &exit_code);

    CHECK(exit_code != 0 && exit_code != 126 && exit_code != 127);
    if (output != NULL)
    {
        CHECK(strstr(output, "Event Report") == NULL);
        free(output);
    }
}

static void test_invalid_date_fails(const char *binary, const char *root)
{
    /* Each must be refused whole, never read in part */
    const char *invalid[] = {"2026-13-01", "2025-02-31", "2025-02-29", "2026-04-31", "2025abc",
                             "", " 2025", "+2025", "99999999999", "2025-", "2025-03-",
                             "2027 -e 2012"};
    char directory[512];

    snprintf(directory, sizeof directory, "%s/", root);
    for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; i++)
    {
        int exit_code = -1;
        char *argv[] = {(char *) binary, "-d", directory, "-E", "-g", "year",
                        "-b", (char *) invalid[i], NULL};
        char *output = run_tool_with_stderr(argv, root, &exit_code);

        CHECK(exit_code != 0 && exit_code != 126 && exit_code != 127);
        if (output != NULL)
        {
            CHECK(strstr(output, "Event Report") == NULL);
            CHECK(strstr(output, "invalid date") != NULL);
            free(output);
        }
    }
}

static void test_reversed_range_is_explained(const char *binary, const char *root)
{
    char directory[512];
    int exit_code = -1;

    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {(char *) binary, "-d", directory, "-E", "-g", "year",
                    "-b", "2027", "-e", "2012", NULL};
    char *output = run_tool_with_stderr(argv, root, &exit_code);

    CHECK(exit_code != 0 && exit_code != 126 && exit_code != 127);
    if (output != NULL)
    {
        CHECK(strstr(output, "Event Report") == NULL);
        CHECK(strstr(output, "Error: the end date (2012) is before the begin date (2027).\n") != NULL);
        free(output);
    }
}

/* The order of -b and -e does not matter; stdout holds the report alone. */
static void test_date_options_in_any_order(const char *binary, const char *root)
{
    char directory[512];
    int exit_code = -1;

    snprintf(directory, sizeof directory, "%s/", root);
    char *end_first[] = {(char *) binary, "-d", directory, "-E", "-g", "year",
                         "-e", "2026", "-b", "2025", NULL};
    char *begin_first[] = {(char *) binary, "-d", directory, "-E", "-g", "year",
                           "-b", "2025", "-e", "2026", NULL};
    char *first = run_tool(end_first, root, &exit_code);
    CHECK(exit_code == 0);
    char *second = run_tool(begin_first, root, &exit_code);
    CHECK(exit_code == 0);

    CHECK(first != NULL && second != NULL);
    if (first != NULL && second != NULL)
    {
        CHECK_STREQ(first, second);
        CHECK(strncmp(first, "\n=== Event Report ===\n", 22) == 0);
        CHECK(strstr(first, "Found fsfe.org") == NULL);
        /* 2014 is outside the range */
        CHECK(strstr(first, "2014") == NULL);
    }
    free(first);
    free(second);
}

static void test_missing_group_option_fails(const char *binary, const char *root)
{
    char directory[512];
    int exit_code = -1;

    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {(char *) binary, "-d", directory, "-E", NULL};
    char *output = run_tool(argv, root, &exit_code);

    CHECK(exit_code != 0 && exit_code != 126 && exit_code != 127);
    if (output != NULL)
    {
        CHECK(strstr(output, "Event Report") == NULL);
        free(output);
    }
}

static const char *VALID_NEWS =
    "<?xml version=\"1.0\"?>\n"
    "<html><author id=\"Ana\"/><tags><tag key=\"newsletter\"/></tags></html>\n";

static const char *OLD_FORMAT_NEWS =
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
    "<newsset><version>1</version>\n"
    "<news date=\"2026-04-02\"><title>Old format</title><body><p>Text</p></body></news>\n"
    "</newsset>\n";

/*
 * 2026: 1 valid event and 1 valid news item per format, plus files that
 * are skipped on purpose (a standalone page, a PDF). With PROBLEMS, also
 * content files that cannot be used: 2 malformed events, 1 malformed
 * news item and 1 event whose name has a mistyped date.
 */
static int build_skip_site(const char *root, const int problems)
{
    const char *directories[] = {"fsfe.org", "fsfe.org/events", "fsfe.org/events/2026",
                                 "fsfe.org/news", "fsfe.org/news/2026"};
    const struct
    {
        const char *name;
        const char *contents;
        int         problem;
    } files[] = {
        {"events/2026/event-20260315-llw.en.xml", LLW_EVENT, 0},
        {"events/2026/picnic.en.xhtml", "<?xml version=\"1.0\"?>\n<html/>\n", 0},
        {"events/2026/flyer.pdf", "%PDF-1.4\n", 0},
        {"events/2026/event-20260316-root.en.xml", "<?xml version=\"1.0\"?>\n<wrongroot/>\n", 1},
        {"events/2026/event-20260317-text.en.xml", "this is not xml\n", 1},
        {"events/2026/event-2026030-typo.en.xml", SUMMIT_EVENT, 1},
        {"news/2026/news-20260401-current.en.xhtml", VALID_NEWS, 0},
        {"news/2026/news-20260402-old.en.xml", OLD_FORMAT_NEWS, 0},
        {"news/2026/news-20260403-root.en.xhtml", "<?xml version=\"1.0\"?>\n<htm/>\n", 1},
    };
    char path[512];

    for (size_t i = 0; i < sizeof directories / sizeof directories[0]; i++)
    {
        snprintf(path, sizeof path, "%s/%s", root, directories[i]);
        if (!make_directory(path))
        {
            return 0;
        }
    }
    for (size_t i = 0; i < sizeof files / sizeof files[0]; i++)
    {
        if (files[i].problem && !problems)
        {
            continue;
        }
        snprintf(path, sizeof path, "%s/fsfe.org/%s", root, files[i].name);
        if (!write_file(path, files[i].contents))
        {
            return 0;
        }
    }
    return 1;
}

static void test_unreadable_content_is_summarised(const char *binary)
{
    char root[] = "/tmp/get_stats_skipped_XXXXXX";
    char directory[512];
    int exit_code = -1;

    CHECK(mkdtemp(root) != NULL);
    CHECK(build_skip_site(root, 1));
    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {(char *) binary, "-d", directory, "-E", "-N", "-g", "year",
                    "-b", "2026", "-e", "2026", NULL};

    /* stdout: the report only, never the summary */
    char *report = run_tool(argv, root, &exit_code);
    CHECK(report != NULL);
    /* Unreadable files are left out, not fatal */
    CHECK(exit_code == 0);
    if (report != NULL)
    {
        CHECK(strstr(report, "Total events: 1\n") != NULL);
        /* Old <newsset> news count like current ones */
        CHECK(strstr(report, "Total news: 2\n") != NULL);
        CHECK(strstr(report, "could not be read") == NULL);
        free(report);
    }

    /* stderr: one summary for the run, by reason, with the files named */
    char *output = run_tool_with_stderr(argv, root, &exit_code);
    CHECK(output != NULL);
    if (output != NULL)
    {
        CHECK(strstr(output, "4 content files could not be read") != NULL);
        CHECK(strstr(output, "no valid date in the file name (1):\n"
                             "    fsfe.org/events/2026/event-2026030-typo.en.xml\n") != NULL);
        CHECK(strstr(output, "malformed XML or unexpected structure (3):\n") != NULL);
        CHECK(strstr(output, "    fsfe.org/events/2026/event-20260316-root.en.xml\n") != NULL);
        CHECK(strstr(output, "    fsfe.org/events/2026/event-20260317-text.en.xml\n") != NULL);
        CHECK(strstr(output, "    fsfe.org/news/2026/news-20260403-root.en.xhtml\n") != NULL);
        CHECK(strstr(output, "Details in ") != NULL);
        /* Expected skips stay out of the summary */
        CHECK(strstr(output, "picnic") == NULL);
        CHECK(strstr(output, "flyer.pdf") == NULL);
        /* Not a terminal: no colour codes */
        CHECK(strchr(output, '\033') == NULL);
        free(output);
    }

    remove_tree(root);
}

/* Returns the contents of PATH (caller frees), or NULL if it cannot be read. */
static char *read_text_file(const char *path)
{
    FILE *file = fopen(path, "r");
    char *text = NULL;
    size_t size = 0;
    FILE *buffer;

    if (file == NULL)
    {
        return NULL;
    }
    buffer = open_memstream(&text, &size);
    if (buffer != NULL)
    {
        int c;
        while ((c = fgetc(file)) != EOF)
        {
            fputc(c, buffer);
        }
        fclose(buffer);
    }
    fclose(file);
    return text;
}

static void test_tag_without_key_names_the_file(const char *binary)
{
    char root[] = "/tmp/get_stats_tagkey_XXXXXX";
    char path[576];
    char directory[512];
    int exit_code = -1;

    CHECK(mkdtemp(root) != NULL);
    const char *directories[] = {"fsfe.org", "fsfe.org/events", "fsfe.org/events/2026"};
    for (size_t i = 0; i < sizeof directories / sizeof directories[0]; i++)
    {
        snprintf(path, sizeof path, "%s/%s", root, directories[i]);
        CHECK(make_directory(path));
    }
    snprintf(path, sizeof path, "%s/fsfe.org/events/2026/event-20260102-nokey.en.xml", root);
    CHECK(write_file(path, "<?xml version=\"1.0\"?>\n"
                           "<eventset><event><tags><tag/></tags></event></eventset>\n"));

    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {(char *) binary, "-d", directory, "-E", "-g", "year",
                    "-b", "2026", "-e", "2026", NULL};
    free(run_tool_with_stderr(argv, root, &exit_code));
    CHECK(exit_code == 0);

    snprintf(path, sizeof path, "%s/data.log", root);
    char *log = read_text_file(path);
    CHECK(log != NULL);
    if (log != NULL)
    {
        CHECK(strstr(log, "Tag key is NULL in file: ") != NULL);
        CHECK(strstr(log, "/event-20260102-nokey.en.xml\n") != NULL);
        CHECK(strstr(log, "(null)") == NULL);
        free(log);
    }

    remove_tree(root);
}

static void test_expected_skips_give_no_summary(const char *binary)
{
    char root[] = "/tmp/get_stats_wellformed_XXXXXX";
    char directory[512];
    int exit_code = -1;

    CHECK(mkdtemp(root) != NULL);
    CHECK(build_skip_site(root, 0));
    snprintf(directory, sizeof directory, "%s/", root);
    char *argv[] = {(char *) binary, "-d", directory, "-E", "-N", "-g", "year",
                    "-b", "2026", "-e", "2026", NULL};
    char *output = run_tool_with_stderr(argv, root, &exit_code);

    CHECK(output != NULL);
    CHECK(exit_code == 0);
    if (output != NULL)
    {
        CHECK(strstr(output, "Total events: 1\n") != NULL);
        CHECK(strstr(output, "Total news: 2\n") != NULL);
        /* A standalone page and a PDF are not problems */
        CHECK(strstr(output, "could not be read") == NULL);
        CHECK(strstr(output, "Warning") == NULL);
        free(output);
    }

    remove_tree(root);
}

int main(int argc, char **argv)
{
    char root[] = "/tmp/get_stats_acceptance_XXXXXX";
    char grouped_root[] = "/tmp/get_stats_grouped_XXXXXX";

    if (argc < 2)
    {
        fprintf(stderr, "usage: %s <get_stats-binary>\n", argv[0]);
        return 2;
    }

    CHECK(mkdtemp(root) != NULL);
    CHECK(build_site(root));
    test_event_report_follows_the_stories(argv[1], root);
    test_events_with_missing_fields_are_grouped(argv[1], root);
    test_news_scan_does_not_inflate_events(argv[1], root);
    test_news_report_follows_the_stories(argv[1], root);
    test_directory_defaults_to_working_directory(argv[1], root);
    test_directory_without_trailing_slash(argv[1], root);
    test_directory_without_website_fails(argv[1], root);
    test_default_range_is_1985_to_end_of_next_year(argv[1]);
    test_invalid_date_fails(argv[1], root);
    test_reversed_range_is_explained(argv[1], root);
    test_date_options_in_any_order(argv[1], root);
    test_missing_group_option_fails(argv[1], root);
    test_expected_skips_give_no_summary(argv[1]);
    test_tag_without_key_names_the_file(argv[1]);
    test_unreadable_content_is_summarised(argv[1]);
    remove_tree(root);

    CHECK(mkdtemp(grouped_root) != NULL);
    CHECK(build_grouped_site(grouped_root));
    test_grouped_series_from_working_directory(argv[1], grouped_root);
    test_series_file_option_replaces_default(argv[1], grouped_root);
    test_missing_series_file_counts_every_event(argv[1], grouped_root);
    test_malformed_series_file_fails(argv[1], grouped_root);
    remove_tree(grouped_root);
    return test_summary("acceptance/user_stories");
}
