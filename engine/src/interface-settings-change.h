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

#ifndef __MC_INTERFACE_SETTINGS_CHANGE__
#define __MC_INTERFACE_SETTINGS_CHANGE__

#include "objdefs.h"

#include "interface-settings.h"

// The settings of interface-settings.h, to be changed. Only the functions of their properties
// (exec-interface2.cpp) include this: the rest of the engine reads them there.
struct MCInterfaceAllSettings
{
	MCPaintToolSettings paint_tools;
	MCPointerSettings pointer;
	MCRateSettings rates;
	MCWindowSettings windows;
	MCControlSettings controls;
	MCFormatSettings formats;
	MCSystemColorSettings system_colors;
	Linkatts links = {};
};

MCInterfaceAllSettings& MCInterfaceChangeSettings(void);

// As the engine ends: frees the text that these hold. (The dashes are freed with the paint tools)
void MCInterfaceFinalizeSettings(void);

#endif
