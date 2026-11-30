#    SPDX-License-Identifier: GPL-3.0-or-later
#    SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.
cmake_minimum_required(VERSION 3.5)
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

add_executable(get_stats
        src/arguments.c
        src/languages.c
        src/main.c
        src/types/complex/vectors/eventVector.c
        src/types/complex/vectors/newsVector.c
        src/types/basic/event.c
        src/types/basic/news.c
        src/processing/data_extraction.c
        src/processing/data_extraction.h
        src/logging/logger.c
        src/logging/logger.h
        src/types/complex/dataArchive.h
        src/processing/parser.c
        src/processing/parser.h)

target_include_directories(get_stats PRIVATE . src)

add_executable(get_stats_report
        src/main_report.c
        src/arguments.c
        src/languages.c
        src/types/complex/vectors/eventVector.c
        src/types/complex/vectors/newsVector.c
        src/types/basic/event.c
        src/types/basic/news.c
        src/processing/data_extraction.c
        src/processing/parser.c
        src/reporting/report.c
        src/logging/logger.c)

target_include_directories(get_stats_report PRIVATE . src)
target_link_libraries(get_stats_report PRIVATE LibXml2::LibXml2)
target_compile_options(get_stats_report PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()

add_executable(data_structures_test
        tests/data_structures_test.c
        src/types/basic/event.c
        src/languages.c
        src/types/basic/news.c
        src/types/complex/vectors/eventVector.c
        src/types/complex/vectors/newsVector.c
        src/processing/parser.c
        src/processing/parser.h)

target_link_libraries(get_stats PRIVATE LibXml2::LibXml2)
target_include_directories(data_structures_test PRIVATE src)
target_compile_options(data_structures_test PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME data_structures COMMAND data_structures_test)
