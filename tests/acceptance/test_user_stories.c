// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.

#define _POSIX_C_SOURCE 200809L

#include "test_harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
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

static char *run_tool(char *const argv[], const char *cwd, int *exit_code)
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

    CHECK(strstr(output, "Total events scanned: 2") != NULL);
    CHECK(strstr(output, "2026: 2 items") != NULL);
    CHECK(strstr(output, "llw-2026: 1 items") != NULL);
    CHECK(strstr(output, "summit-2026: 1 items") != NULL);
    CHECK(strstr(output, "privacy: 1 items") != NULL);
    CHECK(strstr(output, "community: 1 items") != NULL);
    CHECK(strstr(output, "campaign: 1 items") != NULL);
    CHECK(strstr(output, "Belgium: 1 items") != NULL);
    CHECK(strstr(output, "Brussels: 1 items") != NULL);
    CHECK(strstr(output, "Germany: 1 items") != NULL);
    CHECK(strstr(output, "Berlin: 1 items") != NULL);
    CHECK(strstr(output, "old-2025") == NULL);
    CHECK(strstr(output, "Vigo") == NULL);

    free(output);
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
        CHECK(strstr(output, "Total news scanned: 2") != NULL);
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

    CHECK(strstr(events, "Total events scanned: 2") != NULL);
    CHECK(strstr(news, "Total news scanned: 2") != NULL);
    CHECK(strstr(news, "2026: 2 items") != NULL);
    CHECK(strstr(news, "newsletter: 2 items") != NULL);
    CHECK(strstr(news, "podcast: 1 items") != NULL);
    CHECK(strstr(news, "Ana: 1 items") != NULL);
    CHECK(strstr(news, "FSFE Team: 1 items") != NULL);
    /* Series does not exist for news and is skipped */
    CHECK(strstr(news, "unknown") == NULL);
    CHECK(strstr(news, "llw-2026") == NULL);

    free(output);
}

static void test_missing_directory_fails(const char *binary, const char *root)
{
    int exit_code = -1;
    char *argv[] = {
        (char *) binary,
        "-E",
        "-g",
        "year",
        NULL,
    };
    char *output = run_tool(argv, root, &exit_code);

    CHECK(exit_code != 0);
    free(output);
}

int main(int argc, char **argv)
{
    char root[] = "/tmp/get_stats_acceptance_XXXXXX";

    if (argc < 2)
    {
        fprintf(stderr, "usage: %s <get_stats-binary>\n", argv[0]);
        return 2;
    }

    CHECK(mkdtemp(root) != NULL);
    CHECK(build_site(root));
    test_event_report_follows_the_stories(argv[1], root);
    test_news_scan_does_not_inflate_events(argv[1], root);
    test_news_report_follows_the_stories(argv[1], root);
    test_missing_directory_fails(argv[1], root);
    remove_tree(root);
    return test_summary("acceptance/user_stories");
}
