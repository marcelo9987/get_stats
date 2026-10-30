/*
   get_stats
     Copyright (C) 2026  FSFE, Marcelo Fort Muñoz

     SPDX-License-Identifier: GPL-3.0-or-later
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
#pragma once

typedef enum { DEBUG, INFO, WARNING, ERROR } LogLevel;


void init_logging(const char* filename);

void close_logging();

void enable_module(const char* module);

void disable_module(const char* module);

void set_log_level(LogLevel level);

void log_message(LogLevel level, const char* module, const char* text);
