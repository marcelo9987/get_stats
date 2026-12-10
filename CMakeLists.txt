#    SPDX-License-Identifier: GPL-3.0-or-later
#    SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.
cmake_minimum_required(VERSION 3.31)
project(get_stats C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(LibXml2 REQUIRED)

if(NOT LIBXML2_INCLUDE_DIRS)
    message(FATAL_ERROR "LIBXML2_INCLUDE_DIRS not set. Check your installation.")
endif()

if(NOT LIBXML2_LIBRARIES)
    message(FATAL_ERROR "LIBXML2_LIBRARIES not set. Check your installation.")
endif()

set(GET_STATS_CORE_SOURCES
        src/arguments.c
        src/util/languages.c
        src/types/complex/vectors/eventVector.c
        src/types/complex/vectors/newsVector.c
        src/types/basic/event.c
        src/types/basic/news.c
        src/processing/data_extraction.c
        src/logging/logger.c
        src/processing/parser.c
        src/reporting/report.c
        src/config/cfg_parse.c
        src/config/series_set.c
        src/util/countries.c
        src/util/countries.h
)

add_library(get_stats_core STATIC ${GET_STATS_CORE_SOURCES})
target_include_directories(get_stats_core PUBLIC . src)
target_link_libraries(get_stats_core PUBLIC LibXml2::LibXml2)

add_executable(get_stats src/main.c)
target_link_libraries(get_stats PRIVATE get_stats_core)

enable_testing()

function(add_get_stats_test suite name)
    add_executable(${name} tests/${suite}/${name}.c)
    target_link_libraries(${name} PRIVATE get_stats_core)
    target_include_directories(${name} PRIVATE tests/support)
    add_test(NAME ${suite}/${name} COMMAND ${name})
endfunction()

add_get_stats_test(unit test_event)
add_get_stats_test(unit test_news)
add_get_stats_test(unit test_languages)
add_get_stats_test(unit test_vectors)
add_get_stats_test(unit test_report)
add_get_stats_test(unit test_arguments)
add_get_stats_test(unit test_series_set)

add_get_stats_test(integration test_scan_and_parse)

add_executable(test_user_stories tests/acceptance/test_user_stories.c)
target_include_directories(test_user_stories PRIVATE tests/support)
add_test(NAME acceptance/test_user_stories
        COMMAND test_user_stories $<TARGET_FILE:get_stats>)
