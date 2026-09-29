cmake_minimum_required(VERSION 4.3)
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
        contentType.c
        contentType.h)
