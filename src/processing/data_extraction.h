/*
     SPDX-FileCopyrightText: 2026 FSFE, Marcelo F.M.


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
#pragma once
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "date.h"
#include "contentType.h"
#include "languages.h"


#define DEBUG 42

typedef struct
{
    enum_content_type type;
    date date;
    Language language;
    char* identifier;

}FileMetadata;


int analyze_dir(char *buff, const enum_content_type type, const date *begin, const date *end,
                const int verbose);
