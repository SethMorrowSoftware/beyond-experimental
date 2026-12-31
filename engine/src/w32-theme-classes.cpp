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

#include "prefix.h"

#include "w32-theme-classes.h"

////////////////////////////////////////////////////////////////////////////////

template<typename Function>
static bool OXTWin32ThemeFind(HMODULE p_module, const char *p_name, Function& r_function)
{
	r_function = reinterpret_cast<Function>(GetProcAddress(p_module, p_name));
	return r_function != nullptr;
}

const OXTWin32ThemeLibrary *OXTWin32ThemeGetLibrary(void)
{
	static OXTWin32ThemeLibrary s_library;
	static const bool s_found = []
	{
		HMODULE t_module;
		t_module = LoadLibraryW(L"UxTheme.dll");
		return t_module != NULL &&
			OXTWin32ThemeFind(t_module, "OpenThemeData", s_library . open_class) &&
			OXTWin32ThemeFind(t_module, "CloseThemeData", s_library . close_class) &&
			OXTWin32ThemeFind(t_module, "DrawThemeBackground", s_library . draw_background) &&
			OXTWin32ThemeFind(t_module, "GetThemeBackgroundContentRect", s_library . get_content_rect) &&
			OXTWin32ThemeFind(t_module, "GetThemePartSize", s_library . get_part_size) &&
			OXTWin32ThemeFind(t_module, "GetThemeBackgroundRegion", s_library . get_region);
	}();
	return s_found ? &s_library : nullptr;
}

////////////////////////////////////////////////////////////////////////////////

// (In the order of OXTWin32ThemeClass)
static const wchar_t *const s_class_names[] =
{
	L"Button",
	L"Combobox",
	L"Edit",
	L"Progress",
	L"Scrollbar",
	L"Spin",
	L"Tab",
	L"Tooltip",
	L"Trackbar",
};
static_assert(sizeof(s_class_names) / sizeof(s_class_names[0]) == kOXTWin32ThemeClassCount, "each class has a name");

OXTWin32ThemeClass OXTWin32ThemeGetClassOf(Widget_Type p_type)
{
	switch (p_type)
	{
	case WTHEME_TYPE_PUSHBUTTON:
	case WTHEME_TYPE_CHECKBOX:
	case WTHEME_TYPE_RADIOBUTTON:
	case WTHEME_TYPE_GROUP_FRAME:
	case WTHEME_TYPE_GROUP_FILL:
	case WTHEME_TYPE_SECONDARYGROUP_FRAME:
	case WTHEME_TYPE_SECONDARYGROUP_FILL:
		return kOXTWin32ThemeClassButton;

	case WTHEME_TYPE_COMBO:
	case WTHEME_TYPE_COMBOBUTTON:
	case WTHEME_TYPE_OPTIONBUTTON:
	case WTHEME_TYPE_OPTIONBUTTONTEXT:
	case WTHEME_TYPE_OPTIONBUTTONARROW:
		return kOXTWin32ThemeClassComboBox;

	case WTHEME_TYPE_TEXTFIELD_FRAME:
	case WTHEME_TYPE_TEXTFIELD_FILL:
	case WTHEME_TYPE_COMBOTEXT:
		return kOXTWin32ThemeClassEdit;

	case WTHEME_TYPE_PROGRESSBAR:
	case WTHEME_TYPE_PROGRESSBAR_HORIZONTAL:
	case WTHEME_TYPE_PROGRESSBAR_VERTICAL:
	case WTHEME_TYPE_PROGRESSBAR_CHUNK:
	case WTHEME_TYPE_PROGRESSBAR_CHUNK_VERTICAL:
		return kOXTWin32ThemeClassProgress;

	case WTHEME_TYPE_SCROLLBAR:
	case WTHEME_TYPE_SCROLLBAR_TRACK_VERTICAL:
	case WTHEME_TYPE_SCROLLBAR_TRACK_HORIZONTAL:
	case WTHEME_TYPE_SCROLLBAR_BUTTON_UP:
	case WTHEME_TYPE_SCROLLBAR_BUTTON_DOWN:
	case WTHEME_TYPE_SCROLLBAR_BUTTON_LEFT:
	case WTHEME_TYPE_SCROLLBAR_BUTTON_RIGHT:
	case WTHEME_TYPE_SCROLLBAR_THUMB_VERTICAL:
	case WTHEME_TYPE_SCROLLBAR_THUMB_HORIZONTAL:
	case WTHEME_TYPE_SCROLLBAR_GRIPPER_VERTICAL:
	case WTHEME_TYPE_SCROLLBAR_GRIPPER_HORIZONTAL:
		return kOXTWin32ThemeClassScrollbar;

	// The two arrows that a short scrollbar is
	case WTHEME_TYPE_SMALLSCROLLBAR:
	case WTHEME_TYPE_SPIN:
		return kOXTWin32ThemeClassSpin;

	case WTHEME_TYPE_TAB:
	case WTHEME_TYPE_TABPANE:
		return kOXTWin32ThemeClassTab;

	case WTHEME_TYPE_TOOLTIP:
		return kOXTWin32ThemeClassTooltip;

	case WTHEME_TYPE_SLIDER:
	case WTHEME_TYPE_SLIDER_TRACK_HORIZONTAL:
	case WTHEME_TYPE_SLIDER_TRACK_VERTICAL:
	case WTHEME_TYPE_SLIDER_THUMB_HORIZONTAL:
	case WTHEME_TYPE_SLIDER_THUMB_VERTICAL:
		return kOXTWin32ThemeClassTrackbar;

	default:
		return kOXTWin32ThemeClassNone;
	}
}

////////////////////////////////////////////////////////////////////////////////

HTHEME OXTWin32ThemeClasses::Get(OXTWin32ThemeClass p_class)
{
	if (m_library == nullptr || p_class >= kOXTWin32ThemeClassCount)
		return NULL;

	if (m_classes[p_class] == NULL)
		m_classes[p_class] = m_library -> open_class(NULL, s_class_names[p_class]);
	return m_classes[p_class];
}

void OXTWin32ThemeClasses::Close(void)
{
	for (HTHEME& x_class : m_classes)
	{
		if (x_class != NULL)
			m_library -> close_class(x_class);
		x_class = NULL;
	}
}

////////////////////////////////////////////////////////////////////////////////
