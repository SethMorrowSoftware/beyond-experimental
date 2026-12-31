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

#ifndef __OXT_LINUX_THEME__
#define __OXT_LINUX_THEME__

#ifndef __OXT_THEME__
#include "oxttheme.h"
#endif

#include "lnx-theme-pictures.h"
#include "theme-geometry.h"

// What the theme draws, and where. (A page that is printed keeps this, and draws it later)
struct OXTThemeDrawInfo
{
	OXTThemePictureKey picture;
	// It is as large as the picture, except for a tab, which leaves out its last line
	OXTRectangle rect;
};

// To be called when the theme is another one: the pictures that are kept are of the one before
void OXTThemeGtkForgetPictures(void);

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
	void unload();

	// MW-2011-09-14: [[ Bug 9719 ]] Override to return the actual sizeof(OXTThemeDrawInfo).
	virtual uint32_t getthemedrawinfosize(void);

private:
	void drawScrollbar(OXTDC *dc, const OXTWidgetInfo &winfo, const OXTRectangle &drect);
	void drawSlider(OXTDC *dc, const OXTWidgetInfo &winfo, const OXTRectangle &drect);
	void drawprogressbar(OXTDC *dc, const OXTWidgetInfo &winfo, const OXTRectangle &drect);
	void drawpart(OXTDC *dc, const OXTWidgetInfo& winfo, Widget_Part p_part, Widget_Type p_type, const OXTRectangle& p_rect);
	void drawfieldframe(OXTDC *dc, const OXTWidgetInfo& winfo, const OXTRectangle& drect);
#ifdef _LINUX_GTK3
	void drawfieldfill(OXTDC *dc, const OXTRectangle& drect);
#endif
	OXTThemeScrollbarParts getscrollbarparts(const OXTWidgetInfo& winfo, const OXTRectangle& srect);
};

#endif
