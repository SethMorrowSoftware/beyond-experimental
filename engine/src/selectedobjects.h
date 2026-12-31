/* Copyright (C) 2003-2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#ifndef __OXT_SELECTED_OBJECTS__
#define __OXT_SELECTED_OBJECTS__

#include "object.h"

#include <vector>

// The list of what is selected, for the files with what is done with all of it (sellst.cpp,
// selectedobjects-move.cpp).
// What the others ask for is in sellst.h.

typedef std::vector<OXTObjectHandle> OXTSelectedObjectsList;

// The list itself. There can be some in it that have been deleted since
OXTSelectedObjectsList& OXTSelectedObjectsGetList(void);

// Takes out those that have been deleted
void OXTSelectedObjectsForgetDeleted(void);

// Puts them in the order of their layers
void OXTSelectedObjectsSortByLayer(void);

// Takes the first one out and gives it to the caller. It can have been deleted
OXTObjectHandle OXTSelectedObjectsTakeFirst(void);

// As OXTSelectedObjectsAdd, but the object is sent no selectedObjectChanged
void OXTSelectedObjectsAddQuietly(OXTObject *p_object);

#endif
