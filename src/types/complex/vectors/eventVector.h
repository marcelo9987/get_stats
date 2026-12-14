/*
   EventVector.h - Event vector structure for getStats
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

#include <stddef.h>

#include "types/basic/event.h"


typedef struct event_vector EVENT_VECTOR;

int event_vector_create(EVENT_VECTOR **out, size_t initial_capacity);
void event_vector_destroy(EVENT_VECTOR *vector);
size_t event_vector_size(const EVENT_VECTOR *vector);
int event_vector_push(EVENT_VECTOR *vector, const EVENT *event, bool deduplicate);
/**
 * Looks up the event with IDENTIFIER. When found, stores its position
 * in *INDEX (if INDEX is not NULL) and returns true.
 */
bool event_vector_find(const EVENT_VECTOR *vector, const char *identifier, size_t *index);
/**
 * Replaces the event at INDEX with a copy of EVENT.
 * @return 0 on success, -1 on error (the stored event is then unchanged).
 */
int event_vector_replace_at(EVENT_VECTOR *vector, size_t index, const EVENT *event);
const EVENT *event_vector_at(const EVENT_VECTOR *vector, size_t index);
EVENT *event_vector_clone_at(const EVENT_VECTOR *vector, size_t index);
