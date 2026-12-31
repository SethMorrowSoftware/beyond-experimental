/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#ifndef __OXT_POINTER_SETTINGS__
#define __OXT_POINTER_SETTINGS__

#include "typedefs.h"

// What counts as a double click and as a drag. (These are a part of the settings of
// interface-settings.h, in a header that needs no other of the engine's:
// mac-core.mm, which reads the mouse on macOS, has none of those.)
struct OXTPointerSettings
{
	// How far apart the two clicks of a double click can be, in pixels, and how long
	// the second comes after the first, in milliseconds
	uint2 double_delta = 4;
	uint2 double_time = 250;
	// How far the mouse is moved with its button down before that is a drag
	uint2 drag_delta = 4;
};

const OXTPointerSettings& OXTInterfacePointerSettings(void);

#endif
