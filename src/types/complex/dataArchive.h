/*
    dataArchive.h - Data archive structure for getStats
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

#include "types/complex/vectors/eventVector.h"
#include "types/complex/vectors/newsVector.h"

/*
 * Why a content file (an event or news file) was left out. Files that
 * are not content (standalone pages, attachments, hidden files) are
 * skipped on purpose and are not counted here.
 */
typedef enum
{
    SKIP_BAD_DATE,        /* "event-"/"news-" name without a valid date */
    SKIP_BAD_NAME,        /* no language code, or path or name too long */
    SKIP_MALFORMED_XML,   /* not well-formed XML, or unexpected structure */
    SKIP_INVALID_CONTENT, /* well-formed, but a value could not be used */
    SKIP_INTERNAL_ERROR,  /* not the file's fault: memory, storage */
    SKIP_REASON_COUNT
} SkipReason;

/* Files kept by name for each reason, to show in the summary */
#define SKIP_EXAMPLES 5
#define SKIP_PATH_SIZE 512

typedef struct
{
    size_t count[SKIP_REASON_COUNT];
    char   examples[SKIP_REASON_COUNT][SKIP_EXAMPLES][SKIP_PATH_SIZE];
} SkipReport;

typedef struct
{
    NEWS_VECTOR *news_vector;
    EVENT_VECTOR *event_vector;
    SkipReport skipped; /* content files left out, over every directory */
} DataArchive;





