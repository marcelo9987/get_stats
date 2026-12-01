#    SPDX-License-Identifier: GPL-3.0-or-later
#    SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.
cmake_minimum_required(VERSION 3.31.6)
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
        src/logging/logger.c
        src/processing/parser.c
    src/reporting/report.c)

target_include_directories(get_stats PRIVATE . src)

target_link_libraries(get_stats PRIVATE LibXml2::LibXml2)
