#    SPDX-License-Identifier: GPL-3.0-or-later
#    SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.
cmake_minimum_required(VERSION 3.0)
project(get_stats C)

set(CMAKE_C_STANDARD 11)

include_directories(.)

add_executable(get_stats
        arguments.c
        arguments.h
        languages.c
        languages.h
        main.c
        statistics.c
        statistics.h
        contentType.h
        arguments.c)
