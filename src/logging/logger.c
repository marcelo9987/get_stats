/*
    logger.c - get_stats suite
     Copyright (C) 2026  Marcelo Fort Muñoz

     SPDX-License-Identifier: AGPL-3.0-or-later
     SPDX-FileCopyrightText: 2026 Marcelo F.M.


     This program is free software: you can redistribute it and/or modify
     it under the terms of the GNU General Public License as published by
     the Free Software Foundation, either version 3 of the License, or
     (at your option) any later version.

     This program is distributed in the hope that it will be useful,
     but WITHOUT ANY WARRANTY; without even the implied warranty of
     MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
     GNU General Public License for more details.

     You should have received a copy of the GNU General Public License
     along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// inspirated from : https://dev.to/scovl/creating-a-robust-logging-system-in-c-2fg6#the-need-for-logging

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "logger.h"

#define BUFFER_SIZE 256

#define MAX_MODULES 10
#define MODULE_NAME_LENGTH 20

static char enabled_modules[MAX_MODULES][MODULE_NAME_LENGTH];

static FILE *log_file = NULL;

static LogLevel current_log_level = DEBUG;

void init_logging(const char *filename)
{
    if (filename)
    {
        if (strncmp(filename, "stdout", 6) == 0)
        {
            log_file = stdout;
            return;
        }
        else if (strncmp(filename, "stderr", 6) == 0)
        {
            log_file = stderr;
            return;
        }
        log_file = fopen(filename, "w");
        if (!log_file)
        {
            fprintf(stderr, "Failed to open log file: %s\n", filename);
            exit(EXIT_FAILURE);
        }
    }
    else
    {
        log_file = stdout; // Default to standard output
    }
}

void close_logging()
{
    if (log_file && log_file != stdout)
    {
        fclose(log_file);
        log_file = NULL;
    }
}

void enable_module(const char *module)
{
    for (int i = 0; i < MAX_MODULES; i++)
    {
        if (enabled_modules[i][0] == '\0')
        {
            strncpy(enabled_modules[i], module, MODULE_NAME_LENGTH - 1);
            enabled_modules[i][MODULE_NAME_LENGTH - 1] = '\0';
            break;
        }
    }
}

void disable_module(const char *module)
{
    for (int i = 0; i < MAX_MODULES; i++)
    {
        if (strcmp(enabled_modules[i], module) == 0)
        {
            enabled_modules[i][0] = '\0';
            break;
        }
    }
}

static int is_module_enabled(const char *module)
{
    for (int i = 0; i < MAX_MODULES; i++)
    {
        if (strcmp(enabled_modules[i], module) == 0)
        {
            return 1;
        }
    }
    return 0;
}

void set_log_level(LogLevel level)
{
    current_log_level = level;
}

void log_message(LogLevel level, const char *module, const char *text)
{
    if (level < current_log_level)
    {
        return;
    }
    const char *level_strings[] = {"DEBUG", "INFO", "WARNING", "ERROR"};

    if (!is_module_enabled(module))
    {
        return;
    }

    time_t     now        = time(NULL);
    struct tm *local_time = localtime(&now);
    if (local_time == NULL)
    {
        fprintf(stderr, "Failed to get local time\n");
        return;
    }

    char buffer[BUFFER_SIZE];
    strftime(buffer, sizeof(buffer), "[%Y-%m-%d %H:%M:%S]", local_time);

    fprintf(log_file, "%s [%s] [%s] %s\n", buffer, level_strings[level], module, text);
    fflush(log_file); // Ensure the message is written immediately
}
