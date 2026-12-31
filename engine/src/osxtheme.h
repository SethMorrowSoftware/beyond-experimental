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
   Seth Morrow (2026) and Tom Perry (2026); its Git history and CHANGELOG.md
   say what changed. */

#ifndef __OXT_OSX_THEME__
#define __OXT_OSX_THEME__

#ifndef __OXT_THEME__
#include "oxttheme.h"
#endif

#include "theme-geometry.h"

// What there is to draw (mac-theme-draw.mm). A printer keeps it until the page is printed, so
// it has everything that is needed, and points to nothing
struct OXTThemeDrawInfo
{
	// The picture is as large as this, and goes here
	OXTRectangle dest;
	// What is drawn within it: the box of a group is below its label, and only a part of a
	// background may have to be painted again
	OXTRectangle bounds;

	// Which control it is, and its state (WTHEME_STATE_DISABLED and the others)
	Widget_Type type;
	uint4 state;
	uint4 attributes;
	Widget_Part part;

	// Of a scrollbar, a slider and a progress bar
	OXTThemeMacTrack track;

	// OXT-Beyond: draw the control as the light appearance shows it, as one
	// printed in the dark appearance is (the dark appearance's labels are
	// left out of printing too: OXTObject::getforecolor)
	bool light_appearance;
};

class OXTNativeTheme: public OXTTheme
{
public:
	Boolean load();
	uint2 getthemeid();
	uint2 getthemefamilyid();
	Boolean iswidgetsupported(Widget_Type wtype);
	virtual int4 getmetric(Widget_Metric wmetric);
	virtual void getwidgetrect(const OXTWidgetInfo &winfo, Widget_Metric wmetric, const OXTRectangle &srect,
	                           OXTRectangle &drect);
	Boolean getthemepropbool(Widget_ThemeProps themeprop);
	Boolean drawwidget(OXTDC *dc, const OXTWidgetInfo &winfo, const OXTRectangle &d);
	Widget_Part hittest(const OXTWidgetInfo &winfo, int2 mx, int2 my, const OXTRectangle &drect);

	// MW-2011-09-14: [[ Bug 9719 ]] Override to return the actual sizeof(OXTThemeDrawInfo).
	virtual uint32_t getthemedrawinfosize(void);

	bool drawfocusborder(OXTContext *p_context, const OXTRectangle& p_dirty, const OXTRectangle& p_rect);
	bool drawmetalbackground(OXTContext *p_context, const OXTRectangle& p_dirty, const OXTRectangle& p_rect, OXTObject *p_object);
};

#endif
