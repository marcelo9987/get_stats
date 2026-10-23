#    SPDX-License-Identifier: GPL-3.0-or-later
#    SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.
cmake_minimum_required(VERSION 3.5)
project(get_stats C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(get_stats
        src/arguments.c
        src/languages.c
        src/main.c
        src/statistics.c
        src/vectors/eventVector.c
        src/vectors/newsVector.c
        src/types/event.c
        src/types/news.c)

target_include_directories(get_stats PRIVATE . src)

enable_testing()

add_executable(data_structures_test
        tests/data_structures_test.c
        src/types/event.c
        src/types/news.c
        src/vectors/eventVector.c
        src/vectors/newsVector.c)

target_include_directories(data_structures_test PRIVATE src)
target_compile_options(data_structures_test PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME data_structures COMMAND data_structures_test)
