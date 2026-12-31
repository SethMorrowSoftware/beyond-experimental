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

#ifndef __OXT_LINUX_SCREENS__
#define __OXT_LINUX_SCREENS__

// What a Linux desktop says of its screens and of the scale it draws at, and what that means
// (lnx-screens.cpp). Nothing here asks the X server.

#include "sysdefs.h"

#include <stddef.h>
#include <stdint.h>

////////////////////////////////////////////////////////////////////////////////

// A panel or a dock keeps other windows away from an edge of the X screen, which is all of the
// monitors together: p_strut is what its _NET_WM_STRUT_PARTIAL says (how much of the left,
// right, top and bottom, then from where to where along each of these edges), and p_width and
// p_height are the size of the X screen. This takes the part of a monitor's work area that is
// behind it away.
void OXTLinuxApplyStrut(const unsigned long p_strut[12], int32_t p_width, int32_t p_height, OXTRectangle& x_workarea);

////////////////////////////////////////////////////////////////////////////////

// The scale that a desktop draws at is a whole number, and one above this is not believed (GTK
// 3 has no limit; a scale of 9 on a real screen would leave a window a handful of controls
// across).
enum { kOXTLinuxLargestDesktopScale = 8 };

// The scale in a string (GDK_SCALE of the environment). False if it is none
bool OXTLinuxScaleFromString(const char *p_string, int& r_scale);

// The whole number p_name in the _XSETTINGS_SETTINGS property of a desktop's settings (the
// XSETTINGS specification, version 0.5). False when it is not there, or what is there is
// broken off or no such property
bool OXTLinuxXSettingsFindInteger(const uint8_t *p_data, size_t p_length, const char *p_name, int32_t& r_value);

// The scale that the Xft.dpi of the X server's resources gives (the text of its
// RESOURCE_MANAGER property). False if it is less than 2
bool OXTLinuxScaleFromResources(const char *p_data, size_t p_length, int& r_scale);

////////////////////////////////////////////////////////////////////////////////

#endif
