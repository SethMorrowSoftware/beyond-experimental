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

#ifndef __OXT_INTERFACE_SETTINGS_CHANGE__
#define __OXT_INTERFACE_SETTINGS_CHANGE__

#include "objdefs.h"

#include "interface-settings.h"

// The settings of interface-settings.h, to be changed. Only the functions of their properties
// (exec-interface2.cpp) include this: the rest of the engine reads them there.
struct OXTInterfaceAllSettings
{
	OXTPaintToolSettings paint_tools;
	OXTPointerSettings pointer;
	OXTRateSettings rates;
	OXTWindowSettings windows;
	OXTControlSettings controls;
	OXTFormatSettings formats;
	OXTSystemColorSettings system_colors;
	Linkatts links = {};
};

OXTInterfaceAllSettings& OXTInterfaceChangeSettings(void);

// As the engine ends: frees the text that these hold. (The dashes are freed with the paint tools)
void OXTInterfaceFinalizeSettings(void);

#endif
