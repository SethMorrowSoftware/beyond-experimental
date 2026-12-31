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

#ifndef __OXT_W32_THEME_CLASSES__
#define __OXT_W32_THEME_CLASSES__

#include "oxttheme.h"

#include <uxtheme.h>

////////////////////////////////////////////////////////////////////////////////

// The visual style of Windows, as UxTheme.dll gives it to programs: by classes, one for
// each kind of control, and in each class by parts and by the states that they can be in.

// What is used of that library
struct OXTWin32ThemeLibrary
{
	decltype(&OpenThemeData) open_class;
	decltype(&CloseThemeData) close_class;
	decltype(&DrawThemeBackground) draw_background;
	decltype(&GetThemeBackgroundContentRect) get_content_rect;
	decltype(&GetThemePartSize) get_part_size;
	decltype(&GetThemeBackgroundRegion) get_region;
};

// Loads it when it is first asked for. It is nil on a Windows that has none
const OXTWin32ThemeLibrary *OXTWin32ThemeGetLibrary(void);

////////////////////////////////////////

enum OXTWin32ThemeClass
{
	kOXTWin32ThemeClassButton,
	kOXTWin32ThemeClassComboBox,
	kOXTWin32ThemeClassEdit,
	kOXTWin32ThemeClassProgress,
	kOXTWin32ThemeClassScrollbar,
	kOXTWin32ThemeClassSpin,
	kOXTWin32ThemeClassTab,
	kOXTWin32ThemeClassTooltip,
	kOXTWin32ThemeClassTrackbar,

	kOXTWin32ThemeClassCount,

	// What no class draws
	kOXTWin32ThemeClassNone = kOXTWin32ThemeClassCount,
};

// The class that draws a control, or a part of one
OXTWin32ThemeClass OXTWin32ThemeGetClassOf(Widget_Type p_type);

// The classes of the style that Windows has now. Each is opened when it is first asked
// for. When Windows changes its style all are closed, and then opened from the new one.
class OXTWin32ThemeClasses
{
public:
	explicit OXTWin32ThemeClasses(const OXTWin32ThemeLibrary *p_library)
		: m_library(p_library)
	{
	}
	~OXTWin32ThemeClasses(void) { Close(); }

	OXTWin32ThemeClasses(const OXTWin32ThemeClasses&) = delete;
	OXTWin32ThemeClasses& operator = (const OXTWin32ThemeClasses&) = delete;

	// (NULL while the style has none, as with a high contrast theme of an old Windows)
	HTHEME Get(OXTWin32ThemeClass p_class);
	void Close(void);

private:
	const OXTWin32ThemeLibrary *m_library;
	HTHEME m_classes[kOXTWin32ThemeClassCount] = {};
};

////////////////////////////////////////////////////////////////////////////////

#endif
