/*
    data_extraction.h - Data extraction from XML files for getStats
     Copyright (C) 2026  FSFE, Marcelo Fort Muñoz
     contact@fsfe.org, marcelo.fm@fsfe.org

     SPDX-License-Identifier: GPL-3.0-or-later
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

#include <stdio.h>


#include "contentType.h"
#include "date.h"
#include "../util/languages.h"
#include "types/complex/dataArchive.h"


typedef struct
{
    enum_content_type type;
    date              date;
    Language          language;
    char *            identifier;
} FileMetadata;


/**
 * Parse every event or news file of one directory into ARCHIVE, keeping
 * the files dated in [BEGIN, END].
 * Files are read in name order. Translations of one item share its
 * identifier and are stored once, as the English version when there is one.
 * @return 0 on success, 1 if the directory cannot be read.
 */
int analyze_dir(DataArchive *archive, char *buff, const enum_content_type type, const date *begin, const date *end);

/** Number of content files left out of ARCHIVE, for any reason. */
size_t skipped_total(const DataArchive *archive);

/**
 * Print to OUT, when content files were left out, how many, why and the
 * first of them, with paths relative to DATA_DIR. LOG_PATH names the log
 * that holds every detail. Prints nothing when no file was left out.
 */
void print_skip_summary(const DataArchive *archive, FILE *out, const char *data_dir, const char *log_path);
