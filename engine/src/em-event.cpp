/*                                                                     -*-c++-*-

Copyright (C) 2003-2015 LiveCode Ltd.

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

#include "prefix.h"

#include "objdefs.h"

/* ----------------------------------------------------------------
 * Functions implemented in em-event.js
 * ---------------------------------------------------------------- */

extern "C" bool OXTEmscriptenEventInitializeJS(void);
extern "C" void OXTEmscriptenEventFinalizeJS(void);

/* ----------------------------------------------------------------
 * Initialisation / finalisation
 * ---------------------------------------------------------------- */

bool
OXTEmscriptenEventInitialize()
{
	return OXTEmscriptenEventInitializeJS();
}

void
OXTEmscriptenEventFinalize()
{
	OXTEmscriptenEventFinalizeJS();
}

/* ---------------------------------------------------------------- */

extern "C" OXT_DLLEXPORT_DEF uint32_t
OXTEmscriptenEventEncodeModifiers(bool p_shift,
                                 bool p_alt,
                                 bool p_ctrl,
                                 bool p_meta)
{
	uint32_t t_result = 0;

	if (p_shift) t_result |= MS_SHIFT;
	if (p_alt)   t_result |= MS_ALT;
	if (p_ctrl)  t_result |= MS_CONTROL;
	if (p_meta)  t_result |= MS_MOD2;    /* Mac "command" key */

	return t_result;
}
