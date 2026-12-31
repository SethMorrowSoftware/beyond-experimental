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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "filedefs.h"

#include "oxtstring.h"
#include "oxttheme.h"
#include "util.h"
#include "globals.h"
#include "interface-settings.h"
#include "osspec.h"

#include "context.h"
#include "button.h"

#include "w32dc.h"
#include "w32theme.h"
#include "w32-theme-dark.h"
#include "w32-theme-parts.h"

#include "graphics_util.h"
#include "resolution.h"
#include "theme-pixels.h"

#include <vssym32.h>

////////////////////////////////////////////////////////////////////////////////

Boolean OXTNativeTheme::load()
{
	if (m_library == nullptr)
		return False;

	loadmenucolors();

	// (Without a visual style there is no class of it)
	return getclassof(WTHEME_TYPE_PUSHBUTTON) != NULL;
}

void OXTNativeTheme::unload()
{
	for (OXTAutoStringRef& x_color : m_menu_colors)
		x_color . Reset();
	m_classes . Close();
}

HTHEME OXTNativeTheme::getclassof(Widget_Type p_type)
{
	return m_classes . Get(OXTWin32ThemeGetClassOf(p_type));
}

Boolean OXTNativeTheme::iswidgetsupported(Widget_Type wtype)
{
	return getclassof(wtype) != NULL;
}

int4 OXTNativeTheme::getmetric(Widget_Metric wmetric)
{
	switch (wmetric)
	{
	case WTHEME_METRIC_TABSTARTOFFSET:
		return 2;
	case WTHEME_METRIC_TABOVERLAP:
		return -1;
	case WTHEME_METRIC_TABNONSELECTEDOFFSET:
		return 2;
	case WTHEME_METRIC_TABRIGHTMARGIN:
		return 12;
	case WTHEME_METRIC_TABLEFTMARGIN:
		return 11;
	// MH-2007-03-16 [[ Bug 3598 ]] Adding in support for option menu button arrow size for appropriate clipping.
	case WTHEME_METRIC_OPTIONBUTTONARROWSIZE:
		return kOXTWin32ThemeOptionMenuArrowWidth;
	default:
		break;
	}
	return 0;
}

Boolean OXTNativeTheme::getthemepropbool(Widget_ThemeProps themeprop)
{
	return themeprop == WTHEME_PROP_SUPPORTHOVERING;
}

Widget_Part OXTNativeTheme::hittest(const OXTWidgetInfo &winfo, int2 mx, int2 my, const OXTRectangle &drect)
{
	switch (winfo.type)
	{
	case WTHEME_TYPE_SLIDER:
	case WTHEME_TYPE_SCROLLBAR:
	case WTHEME_TYPE_SMALLSCROLLBAR:
		return hittestscrollcontrols(winfo,mx,my,drect);
	default:
		return OXTU_point_in_rect(drect, mx, my)?WTHEME_PART_ALL:WTHEME_PART_UNDEFINED;
	}
}

Widget_Part OXTNativeTheme::hittestscrollcontrols(const OXTWidgetInfo &winfo, int2 mx,int2 my, const OXTRectangle &drect)
{
	return OXTThemeScrollbarPartAt(getscrollbarparts(winfo, drect), mx, my);
}

// OXT-Beyond: the dots per inch that the theme's sizes and pictures are for:
// 144 at 150 percent, when the engine draws in the pixels of the screen. When
// it doesn't, Windows enlarges what the engine has drawn, and they are those
// of 96. (A DC is asked, and not OXTscreen, which is a plain OXTUIDC without a
// user interface: w32dc.h.)
static int32_t OXTThemeGetScreenDPI(HDC p_dc)
{
	return OXTResGetUsePixelScaling() ? GetDeviceCaps(p_dc, LOGPIXELSX) : 96;
}

void OXTNativeTheme::getwidgetrect(const OXTWidgetInfo &winfo, Widget_Metric wmetric, const OXTRectangle &srect,
                                  OXTRectangle &drect)
{
	if (wmetric == WTHEME_METRIC_PARTSIZE || wmetric == WTHEME_METRIC_CONTENTSIZE && winfo.type == WTHEME_TYPE_COMBOTEXT && winfo . part == WTHEME_PART_COMBOTEXT)
	{
		switch (winfo.type)
		{
		case WTHEME_TYPE_SCROLLBAR:
		case WTHEME_TYPE_PROGRESSBAR:
		case WTHEME_TYPE_SLIDER:
			drect = OXTThemeScrollbarPartGetRect(getscrollbarparts(winfo, srect), winfo.part);
			return;
		case WTHEME_TYPE_COMBO:
		case WTHEME_TYPE_COMBOTEXT:
			{
				// The button is square, as high as the inside of the frame
				const int4 t_frame = 1;
				int4 t_button;
				t_button = srect . height - 2 * t_frame;

				if (winfo.part == WTHEME_PART_COMBOBUTTON)
					drect = OXTU_make_rect(srect . x + srect . width - t_frame - t_button, srect . y + t_frame, t_button, t_button);
				else if (winfo.part == WTHEME_PART_COMBOTEXT)
				{
					drect = srect;
					if (wmetric == WTHEME_METRIC_CONTENTSIZE)
					{
						drect = OXTU_reduce_rect(srect, t_frame);
						drect.width -= t_button;
					}
				}
				return;
			}
		}
		OXTTheme::getwidgetrect(winfo,wmetric,srect,drect);
	}
	else
	{
		RECT trect;
		HTHEME htheme = getclassof(winfo.type);
		if (!htheme)
			return;
		int4 part, state;
		if (!OXTWin32ThemeGetPartAndState(winfo, part, state))
			return;
		SetRect(&trect,srect.x,srect.y,
		        srect.width+srect.x,srect.height+srect.y);
		// OXT-Beyond: has a DC in no-UI mode too (w32dc.h)
		HDC tdc = OXTWin32GetScreenSourceDC();
		if (!tdc)
			return;
		if (wmetric == WTHEME_METRIC_CONTENTSIZE)
		{
			RECT contentrect;
			if (m_library -> get_content_rect(htheme, tdc, part, state, &trect,&contentrect) == S_OK)
			{
				drect.x = (int2)contentrect.left;
				drect.y = (int2)contentrect.top;
				drect.width = uint2(contentrect.right - contentrect.left);
				drect.height = uint2(contentrect.bottom - contentrect.top);
			}
			return;
		}
		else
		{
			THEMESIZE themesize = TS_MIN;
			if (wmetric == WTHEME_METRIC_OPTIMUMSIZE)
				themesize = TS_TRUE;
			else if (wmetric == WTHEME_METRIC_DRAWSIZE)
				themesize = TS_DRAW;
			SIZE tsize;
			if (m_library -> get_part_size(htheme, tdc, part, state, &trect, themesize, &tsize) == S_OK)
			{
				drect.x = srect.x;
				drect.y = srect.y;
				// OXT-Beyond: the size is in pixels of the screen, and was
				// taken for points: at 150 percent a slider's knob was half
				// as large again, and its tip was cut off (theme-pixels.h)
				int32_t t_dpi;
				t_dpi = OXTThemeGetScreenDPI(tdc);
				drect.width = (uint2)OXTThemePointsForPixels(tsize.cx, t_dpi);
				drect.height = (uint2)OXTThemePointsForPixels(tsize.cy, t_dpi);
				return;
			}
		}
		OXTTheme::getwidgetrect(winfo,wmetric,srect,drect);
	}
}

uint2 OXTNativeTheme::getthemeid()
{
	return LF_NATIVEWIN; //it's a native windows theme
}

uint2 OXTNativeTheme::getthemefamilyid()
{
	return LF_WIN95; //however it belongs to the win32 theme family
}

// OXT-Beyond: which parts of the theme are pictures that have the same size in
// every place, for OXTThemeDraw (OXTThemeDrawInfo's picture)
static int32_t OXTWin32ThemePictureOf(Widget_Type p_type)
{
	switch (p_type)
	{
	case WTHEME_TYPE_CHECKBOX:
	case WTHEME_TYPE_RADIOBUTTON:
	case WTHEME_TYPE_SLIDER_THUMB_HORIZONTAL:
	case WTHEME_TYPE_SLIDER_THUMB_VERTICAL:
	case WTHEME_TYPE_SCROLLBAR_GRIPPER_VERTICAL:
	case WTHEME_TYPE_SCROLLBAR_GRIPPER_HORIZONTAL:
		return kOXTThemePictureWhole;

	// The arrow alone: the line at the edge of the button goes on along the
	// bar, which Windows draws in any size, as it does the thumb. The bar can
	// be so thin that the arrow leaves only a pixel of it at each side
	case WTHEME_TYPE_SCROLLBAR_BUTTON_UP:
	case WTHEME_TYPE_SCROLLBAR_BUTTON_DOWN:
	case WTHEME_TYPE_SCROLLBAR_BUTTON_LEFT:
	case WTHEME_TYPE_SCROLLBAR_BUTTON_RIGHT:
	// Its button shows nothing but the arrow
	case WTHEME_TYPE_OPTIONBUTTONARROW:
		return 1;

	case WTHEME_TYPE_COMBOBUTTON:
	case WTHEME_TYPE_SPIN:
		return 2;

	default:
		return kOXTThemePictureNone;
	}
}

Boolean OXTNativeTheme::drawwidget(OXTDC *dc, const OXTWidgetInfo &winfo, const OXTRectangle &drect)
{
	if (OXTWin32ThemeDrawDark(dc, winfo, drect))
		return True;

	HTHEME htheme = getclassof(winfo.type);
	if (!htheme)
		return False;
	int4 part, state;
	if (!OXTWin32ThemeGetPartAndState(winfo, part, state))
		return False;

	OXTRectangle crect = drect;
	OXTRectangle trect = drect;
	bool t_clip_interior = false;
	OXTRectangle t_interior;

	switch (winfo.type)
	{
	case WTHEME_TYPE_COMBO:
		{
			OXTWidgetInfo twinfo = winfo;
			OXTRectangle comboentryrect,combobuttonrect;
			//draw text box
			twinfo.part = WTHEME_PART_COMBOTEXT;
			getwidgetrect(twinfo, WTHEME_METRIC_PARTSIZE,drect,comboentryrect);
			twinfo.part = WTHEME_PART_COMBOBUTTON;
			getwidgetrect(twinfo, WTHEME_METRIC_PARTSIZE,drect,combobuttonrect);

			twinfo.type = WTHEME_TYPE_COMBOBUTTON;
			drawwidget(dc, twinfo, combobuttonrect);
			
			twinfo.type = WTHEME_TYPE_COMBOTEXT;

			drawwidget(dc, twinfo, comboentryrect);
			return True;
		}

	case WTHEME_TYPE_OPTIONBUTTON:
		{
			OXTWidgetInfo twinfo = winfo;
			OXTRectangle arrowrect;
			
			OXTU_set_rect(arrowrect, trect . x + trect . width - 4 - 7 - 4 - 2, trect . y, 4 + 7 + 4, trect . height);

			twinfo.type = WTHEME_TYPE_OPTIONBUTTONTEXT;
			drawwidget(dc, twinfo, trect);

			twinfo.type = WTHEME_TYPE_OPTIONBUTTONARROW;
			drawwidget(dc, twinfo, arrowrect);
			return True;
		}

	case WTHEME_TYPE_TAB:
		{
			if (winfo.attributes & WTHEME_ATT_TABFIRSTSELECTED &&
			        winfo.state & WTHEME_STATE_HILITED)
			{
				//align to edge of pane
				trect.x -= 2;
				trect.height++;
				trect.width +=2;
				crect = trect;
				crect.height--;
			}
			if (!(winfo.state & WTHEME_STATE_HILITED))
				crect.height--; //make sure non hilited tab doesn't draw over tab pane
			if (winfo.attributes & WTHEME_ATT_TABRIGHTEDGE ||
			        winfo.attributes & WTHEME_ATT_TABLEFTEDGE)
			{
				//hardcoded to make it draw correctly
				uint1 edgeSize = 2;
				// Armed with the size of the edge, we now need to either shift to the left or to the
				// right.  The clip rect won't include this extra area, so we know that we're
				// effectively shifting the edge out of view (such that it won't be painted).
				if (winfo.attributes & WTHEME_ATT_TABLEFTEDGE)
					// The right edge should not be drawn.  Extend our rect by the edge size.
					trect.width += edgeSize;
				else
				{
					// The left edge should not be drawn.  Move the widget rect's left coord back.
					trect.x -= edgeSize;
					trect.width += edgeSize;
				}
			}
			break;
		}
	case WTHEME_TYPE_SCROLLBAR:
	case WTHEME_TYPE_SMALLSCROLLBAR:
		return drawscrollcontrols(dc, winfo, drect);
	case WTHEME_TYPE_PROGRESSBAR:
		return drawprogressbar(dc, winfo, drect);
	case WTHEME_TYPE_SLIDER:
		return drawslider(dc, winfo, drect);
	case WTHEME_TYPE_COMBOTEXT:
	case WTHEME_TYPE_TEXTFIELD_FRAME:
	case WTHEME_TYPE_TEXTFIELD_FILL:
		//this is used to draw border of text fields and not contents..
		//there is a drawthemebackex call which can do this, but only in win2000!.
		OXTRectangle tfcontentrect;
		getwidgetrect(winfo,WTHEME_METRIC_CONTENTSIZE,crect,tfcontentrect);
		if (winfo . type == WTHEME_TYPE_TEXTFIELD_FRAME || winfo . type == WTHEME_TYPE_COMBOTEXT)
		{
			t_clip_interior = true;
			t_interior = tfcontentrect;

			// MW-2007-07-05: [[ Bug 2508 ]] - Missing single pixel border on XP fields
			t_interior = OXTU_reduce_rect(t_interior, 1);
		}
		else
			crect = tfcontentrect;
		break;
	case WTHEME_TYPE_SECONDARYGROUP_FRAME:
	case WTHEME_TYPE_GROUP_FRAME:
	case WTHEME_TYPE_GROUP_FILL:
	case WTHEME_TYPE_SECONDARYGROUP_FILL:
		if (winfo . datatype == WTHEME_DATA_RECT)
		{
			t_clip_interior = true;
			t_interior = *(OXTRectangle *)winfo . data;
		}
		break;
	}

	OXTThemeDrawInfo t_info;
	t_info . theme = (OXTWinSysHandle)htheme;
	t_info . part = part;
	t_info . state = state;
	t_info . bounds = trect;
	t_info . clip = crect;
	t_info . clip_interior = t_clip_interior;
	if (t_clip_interior)
		t_info . interior = t_interior;
	t_info . picture = OXTWin32ThemePictureOf(winfo . type);
	dc -> drawtheme(THEME_DRAW_TYPE_BACKGROUND, &t_info);

	return True;
}


Boolean OXTNativeTheme::drawprogressbar(OXTDC *dc, const OXTWidgetInfo &winfo, const OXTRectangle &drect)
{
	if (winfo.datatype != WTHEME_DATA_SCROLLBAR)
		return False;

	bool t_vertical;
	t_vertical = (winfo.attributes & WTHEME_ATT_SBVERTICAL) != 0;

	OXTWidgetInfo twinfo = winfo;
	twinfo.type = t_vertical ? WTHEME_TYPE_PROGRESSBAR_VERTICAL : WTHEME_TYPE_PROGRESSBAR_HORIZONTAL;
	twinfo.state = winfo.state & WTHEME_STATE_DISABLED;
	drawwidget(dc, twinfo, drect);

	OXTRectangle t_inside;
	getwidgetrect(twinfo,WTHEME_METRIC_CONTENTSIZE,drect,t_inside);
	if (t_inside.width == 0 || t_inside.height == 0)
		return True;

	twinfo.type = t_vertical ? WTHEME_TYPE_PROGRESSBAR_CHUNK_VERTICAL : WTHEME_TYPE_PROGRESSBAR_CHUNK;
	drawwidget(dc, twinfo, OXTThemeProgressBarGetDone(t_inside, t_vertical, *(const OXTWidgetScrollBarInfo *)winfo.data, 0));
	return True;
}

Boolean OXTNativeTheme::drawslider(OXTDC *dc, const OXTWidgetInfo &winfo, const OXTRectangle &drect)
{
	if (winfo.datatype != WTHEME_DATA_SCROLLBAR)
		return False;

	bool t_vertical;
	t_vertical = (winfo.attributes & WTHEME_ATT_SBVERTICAL) != 0;

	OXTRectangle t_thumb;
	t_thumb = getscrollbarparts(winfo, drect) . thumb;

	uint4 t_default_state;
	t_default_state = winfo.state & WTHEME_STATE_DISABLED;

	OXTWidgetInfo twinfo;
	memset(&twinfo,0,sizeof(OXTWidgetInfo)); //clear widget info

	// The track is as thick as the theme says, and behind the middle of the thumb
	twinfo.type = t_vertical ? WTHEME_TYPE_SLIDER_TRACK_VERTICAL : WTHEME_TYPE_SLIDER_TRACK_HORIZONTAL;
	twinfo.state = winfo.part == WTHEME_PART_TRACK_DEC || winfo.part == WTHEME_PART_TRACK_INC ? winfo.state : t_default_state;
	OXTRectangle t_track;
	t_track = getoptimumsize(twinfo, drect);
	if (t_vertical)
	{
		t_track.height = drect.height;
		t_track.x += (t_thumb.width - t_track.width) >> 1;
	}
	else
	{
		t_track.width = drect.width;
		t_track.y += (t_thumb.height - t_track.height) >> 1;
	}
	drawwidget(dc, twinfo, t_track);

	twinfo.type = t_vertical ? WTHEME_TYPE_SLIDER_THUMB_VERTICAL : WTHEME_TYPE_SLIDER_THUMB_HORIZONTAL;
	twinfo.state = winfo.part == WTHEME_PART_THUMB ? winfo.state : t_default_state;
	drawwidget(dc, twinfo, t_thumb);
	return True;
}

Boolean OXTNativeTheme::drawscrollcontrols(OXTDC *dc, const OXTWidgetInfo &winfo, const OXTRectangle &drect)
{
	if (winfo.datatype != WTHEME_DATA_SCROLLBAR)
		return False;

	bool t_vertical;
	t_vertical = (winfo . attributes & WTHEME_ATT_SBVERTICAL) != 0;

	OXTThemeScrollbarParts t_parts;
	t_parts = getscrollbarparts(winfo, drect);

	uint4 t_default_state;
	t_default_state = winfo.state & WTHEME_STATE_DISABLED;
	t_default_state |= winfo . state & WTHEME_STATE_CONTROL_HOVER;

	OXTWidgetInfo twinfo;
	memset(&twinfo,0,sizeof(OXTWidgetInfo)); //clear widget info

	if (OXTThemeWindowsScrollbarIsShort(drect, t_vertical))
	{
		twinfo . type = WTHEME_TYPE_SPIN;
		twinfo . part = t_vertical ? WTHEME_PART_SPIN_ARROW_UP : WTHEME_PART_SPIN_ARROW_LEFT;
		twinfo . state = winfo . part == WTHEME_PART_ARROW_DEC ? winfo . state : t_default_state;
		drawwidget(dc, twinfo, t_parts . less);

		twinfo . part = t_vertical ? WTHEME_PART_SPIN_ARROW_DOWN : WTHEME_PART_SPIN_ARROW_RIGHT;
		twinfo . state = winfo . part == WTHEME_PART_ARROW_INC ? winfo . state : t_default_state;
		drawwidget(dc, twinfo, t_parts . more);
		return True;
	}

	twinfo . type = t_vertical ? WTHEME_TYPE_SCROLLBAR_BUTTON_UP : WTHEME_TYPE_SCROLLBAR_BUTTON_LEFT;
	twinfo . state = winfo . part == WTHEME_PART_ARROW_DEC ? winfo . state : t_default_state;
	drawwidget(dc, twinfo, t_parts . less);

	twinfo . type = t_vertical ? WTHEME_TYPE_SCROLLBAR_TRACK_VERTICAL : WTHEME_TYPE_SCROLLBAR_TRACK_HORIZONTAL;
	twinfo . part = WTHEME_PART_TRACK_DEC;
	twinfo . state = winfo . part == WTHEME_PART_TRACK_DEC ? winfo . state : t_default_state;
	drawwidget(dc, twinfo, t_parts . before);

	if ((t_parts . thumb . height != 0 && t_parts . thumb . width != 0) || (winfo . state & WTHEME_STATE_DISABLED) == 0)
	{
		twinfo . type =  t_vertical ? WTHEME_TYPE_SCROLLBAR_THUMB_VERTICAL : WTHEME_TYPE_SCROLLBAR_THUMB_HORIZONTAL;
		twinfo . state = winfo . part == WTHEME_PART_THUMB ? winfo . state : t_default_state;
		drawwidget(dc, twinfo, t_parts . thumb);

		// The gripper is in its middle, where there is place for it
		twinfo.type = t_vertical ? WTHEME_TYPE_SCROLLBAR_GRIPPER_VERTICAL : WTHEME_TYPE_SCROLLBAR_GRIPPER_HORIZONTAL;
		twinfo.state = t_default_state;

		OXTRectangle t_gripper;
		t_gripper = getoptimumsize(twinfo, t_parts . thumb);
		t_gripper . x += (t_parts . thumb . width - t_gripper . width) / 2;
		t_gripper . y += (t_parts . thumb . height - t_gripper . height) / 2;
		if (t_vertical ? t_gripper . y > t_parts . thumb . y : t_gripper . x > t_parts . thumb . x)
			drawwidget(dc, twinfo, t_gripper);
	}

	twinfo . type = t_vertical ? WTHEME_TYPE_SCROLLBAR_TRACK_VERTICAL : WTHEME_TYPE_SCROLLBAR_TRACK_HORIZONTAL;
	twinfo . part = WTHEME_PART_TRACK_INC;
	twinfo . state = winfo . part == WTHEME_PART_TRACK_INC ? winfo . state : t_default_state;
	drawwidget(dc, twinfo, t_parts . after);

	twinfo . type = t_vertical ? WTHEME_TYPE_SCROLLBAR_BUTTON_DOWN : WTHEME_TYPE_SCROLLBAR_BUTTON_RIGHT;
	twinfo . state = winfo . part == WTHEME_PART_ARROW_INC ? winfo . state : t_default_state;
	drawwidget(dc, twinfo, t_parts . more);
	return True;
}

// How large the theme says that this is
OXTRectangle OXTNativeTheme::getoptimumsize(const OXTWidgetInfo& winfo, const OXTRectangle& srect)
{
	OXTRectangle t_rect;
	t_rect = kOXTEmptyRectangle;
	getwidgetrect(winfo, WTHEME_METRIC_OPTIMUMSIZE, srect, t_rect);
	return t_rect;
}

OXTThemeScrollbarParts OXTNativeTheme::getscrollbarparts(const OXTWidgetInfo& winfo, const OXTRectangle& srect)
{
	// (What has no values has no parts)
	if (winfo.datatype != WTHEME_DATA_SCROLLBAR)
		return OXTThemeScrollbarParts();

	const OXTWidgetScrollBarInfo& t_values = *(const OXTWidgetScrollBarInfo *)winfo.data;

	bool t_vertical;
	t_vertical = (winfo . attributes & WTHEME_ATT_SBVERTICAL) != 0;

	OXTWidgetInfo t_thumb_info;
	memset(&t_thumb_info, 0, sizeof(OXTWidgetInfo));

	OXTRectangle t_thumb;
	if (winfo.type == WTHEME_TYPE_SLIDER)
	{
		t_thumb_info . type = t_vertical ? WTHEME_TYPE_SLIDER_THUMB_VERTICAL : WTHEME_TYPE_SLIDER_THUMB_HORIZONTAL;
		t_thumb = getoptimumsize(t_thumb_info, srect);
		return OXTThemeWindowsSliderGetParts(srect, t_vertical, t_values, t_thumb . width, t_thumb . height);
	}

	// (The theme is asked for the thumb of one that is off. It is as long as the others)
	t_thumb_info . type = t_vertical ? WTHEME_TYPE_SCROLLBAR_THUMB_VERTICAL : WTHEME_TYPE_SCROLLBAR_THUMB_HORIZONTAL;
	t_thumb_info . state = WTHEME_STATE_DISABLED;
	t_thumb = getoptimumsize(t_thumb_info, srect);
	return OXTThemeWindowsScrollbarGetParts(srect, t_vertical, t_values, t_vertical ? t_thumb . height : t_thumb . width, (winfo . state & WTHEME_STATE_DISABLED) != 0, OXTInterfaceControlSettings() . proportional_thumbs);
}

////////////////////////////////////////////////////////////////////////////////

// MW-2011-09-14: [[ Bug 9719 ]] Override to return the actual sizeof(OXTThemeDrawInfo).
uint32_t OXTNativeTheme::getthemedrawinfosize(void)
{
	return sizeof(OXTThemeDrawInfo);
}

int32_t OXTNativeTheme::fetchtooltipstartingheight(void)
{
	return 3;
}

bool OXTNativeTheme::applythemetotooltipwindow(Window p_window, const OXTRectangle& p_rect)
{
	// IM-2014-04-21: [[ Bug 12235 ]] Scale themed tooltip rect to screen coords
	OXTRectangle t_screen_rect;
	t_screen_rect = OXTscreen->logicaltoscreenrect(p_rect);

	RECT t_win_rect;
	SetRect(&t_win_rect, 0, 0, t_screen_rect . width, t_screen_rect . height);

	HDC t_dc;
	t_dc = GetDC(NULL);

	// A tooltip can have round corners. (Its window owns the region then)
	HRGN t_region;
	t_region = NULL;
	if (m_library -> get_region(getclassof(WTHEME_TYPE_TOOLTIP), t_dc, TTP_STANDARD, TTSS_NORMAL, &t_win_rect, &t_region) == S_OK &&
		!SetWindowRgn((HWND)p_window -> handle . window, t_region, TRUE))
		DeleteObject(t_region);

	ReleaseDC(NULL, t_dc);

	return true;
}

bool OXTNativeTheme::drawtooltipbackground(OXTContext *p_context, const OXTRectangle& p_rect)
{
	OXTWidgetInfo t_info;
	memset(&t_info, 0, sizeof(OXTWidgetInfo));
	t_info . type = WTHEME_TYPE_TOOLTIP;
	t_info . part = WTHEME_PART_ALL;
	drawwidget(p_context, t_info, p_rect);
	return true;
}

bool OXTNativeTheme::settooltiptextcolor(OXTContext *p_context)
{
	OXTColor t_color;
	t_color . red = 64;
	t_color . green = 64;
	t_color . blue = 64;
	p_context -> setforeground(t_color);

	return true;
}

////////////////////////////////////////////////////////////////////////////////

OXTTheme *OXTThemeCreateNative(void)
{
	return new OXTNativeTheme;
}

////////////////////////////////////////////////////////////////////////////////

typedef void (*OXTGDIDrawFunc)(HDC p_hdc, void *p_context);
bool OXTGDIDrawAlpha(uint32_t p_width, uint32_t p_height, OXTGDIDrawFunc p_draw, void *p_context, OXTImageBitmap *&r_bitmap);
void OXTGDIDrawTheme(HDC p_dc, void *p_context);

typedef struct
{
	OXTThemeDrawType type;
	OXTThemeDrawInfo *info;
	OXTPoint origin;
} OXTGDIThemeDrawContext;

// OXT-Beyond: whether Windows itself enlarges a part that is a picture as a
// whole, p_width by p_height pixels on the screen, for p_place. At 100 percent
// it leaves a check box, a radio button or a knob in its own size. From 125
// percent on it enlarges them, and draws them sharper than the picture of the
// screen would be in that size.
static bool OXTThemePictureIsEnlarged(const OXTThemeDrawInfo &p_info, uint32_t p_width, uint32_t p_height, const OXTRectangle &p_place)
{
	HDC t_dc;
	t_dc = OXTWin32GetScreenSourceDC();
	if (t_dc == NULL)
		return false;

	const OXTWin32ThemeLibrary *t_library;
	t_library = OXTWin32ThemeGetLibrary();

	RECT t_usual_place, t_place;
	SetRect(&t_usual_place, 0, 0, p_width, p_height);
	SetRect(&t_place, 0, 0, p_place.width, p_place.height);

	SIZE t_usual, t_size;
	return t_library->get_part_size(p_info.theme, t_dc, p_info.part, p_info.state, &t_usual_place, TS_DRAW, &t_usual) == S_OK &&
		t_library->get_part_size(p_info.theme, t_dc, p_info.part, p_info.state, &t_place, TS_DRAW, &t_size) == S_OK &&
		OXTThemePictureGrows(t_usual.cx, p_width, t_size.cx, p_place.width) &&
		OXTThemePictureGrows(t_usual.cy, p_height, t_size.cy, p_place.height);
}

// OXT-Beyond: draws a part of the theme as the screen has it, p_width by
// p_height pixels, and fits it into p_dst without the p_frame pixels at each of
// its sides.
static bool OXTThemeDrawPicture(OXTGContextRef p_context, OXTThemeDrawType p_type, const OXTThemeDrawInfo &p_info, uint32_t p_width, uint32_t p_height, uint32_t p_frame, OXTGRectangle p_dst)
{
	OXTThemeDrawInfo t_info;
	t_info = p_info;
	t_info.bounds = OXTRectangleMake(0, 0, p_width, p_height);
	t_info.clip = t_info.bounds;
	t_info.clip_interior = false;

	OXTGDIThemeDrawContext t_context;
	t_context.type = p_type;
	t_context.info = &t_info;
	t_context.origin = OXTPointMake(0, 0);

	OXTImageBitmap *t_bitmap = nil;
	if (!OXTGDIDrawAlpha(p_width, p_height, OXTGDIDrawTheme, &t_context, t_bitmap))
		return false;

	OXTGRaster t_raster;
	t_raster = OXTImageBitmapGetOXTGRaster(t_bitmap, true);
	t_raster.format = kOXTGRasterFormat_ARGB;
	t_raster.pixels = (uint8_t *)t_raster.pixels + p_frame * t_raster.stride + p_frame * sizeof(uint32_t);
	t_raster.width -= 2 * p_frame;
	t_raster.height -= 2 * p_frame;

	OXTGContextDrawPixels(p_context, t_raster, p_dst, kOXTGImageFilterHigh);

	OXTImageFreeBitmap(t_bitmap);

	return true;
}

bool OXTThemeDraw(OXTGContextRef p_context, OXTThemeDrawType p_type, OXTThemeDrawInfo *p_info_ptr)
{
	bool t_success = true;

	OXTImageBitmap *t_bitmap = nil;
	int32_t t_x, t_y;
	uint32_t t_width, t_height;

	OXTGRectangle t_dst;

	OXTRectangle t_old_bounds, t_old_interior, t_old_clip;
	t_old_bounds = p_info_ptr->bounds;
	t_old_clip = p_info_ptr->clip;
	t_old_interior = p_info_ptr->interior;

	OXTGAffineTransform t_transform;
	t_transform = OXTGContextGetDeviceTransform(p_context);

	// OXT-Beyond: the theme has a check mark, the arrow of a menu or a slider's
	// knob as a picture for the screen's scale, and leaves it that small in a
	// larger place. A printed page is drawn at four times the card's size, so
	// they were a quarter of their size there, and half of it in a stack whose
	// scaleFactor is 2. (LiveCode's own code did that.) In a larger place such
	// a part is drawn as the screen has it, and that is fitted into the place
	// (theme-pixels.h), unless Windows does it.
	int32_t t_picture;
	t_picture = kOXTThemePictureNone;
	uint32_t t_picture_width, t_picture_height, t_picture_frame;
	t_picture_width = t_picture_height = t_picture_frame = 0;
	OXTRectangle t_picture_place;
	t_picture_place = OXTRectangleMake(0, 0, 0, 0);
	// The scale at which every stack is drawn on the screen, 1.5 at 150 percent.
	// (OXTResGetPixelScale is 1 on Windows, whatever the screen's scale is)
	OXTGFloat t_screen_scale;
	t_screen_scale = OXTThemeGetScreenDPI(OXTWin32GetScreenSourceDC()) / 96.0f;
	if (OXTGAffineTransformIsRectangular(t_transform) && !OXTU_empty_rect(p_info_ptr->bounds) &&
		OXTThemePictureNeedsFitting(OXTMax(t_transform.a, t_transform.d), t_screen_scale))
		t_picture = p_info_ptr->picture;
	if (t_picture != kOXTThemePictureNone)
	{
		t_picture_width = OXTThemePicturePixels(p_info_ptr->bounds.width, t_screen_scale);
		t_picture_height = OXTThemePicturePixels(p_info_ptr->bounds.height, t_screen_scale);
		t_picture_place = OXTGRectangleGetIntegerRect(OXTGRectangleApplyAffineTransform(OXTRectangleToOXTGRectangle(p_info_ptr->bounds), t_transform));
		if (t_picture == kOXTThemePictureWhole && OXTThemePictureIsEnlarged(*p_info_ptr, t_picture_width, t_picture_height, t_picture_place))
			t_picture = kOXTThemePictureNone;
	}
	if (t_picture != kOXTThemePictureNone)
	{
		t_picture_frame = OXTThemePictureFrame(t_picture_width, t_picture_height, t_picture, t_screen_scale);
		if (t_picture_frame == 0)
			return OXTThemeDrawPicture(p_context, p_type, *p_info_ptr, t_picture_width, t_picture_height, 0,
				OXTGRectangleApplyAffineTransform(OXTRectangleToOXTGRectangle(t_picture_place), OXTGAffineTransformInvert(t_transform)));
	}

	// IM-2013-12-13: [[ HiDPI ]] Improve scaled UI appearance by rendering at transformed size.
	if (OXTGAffineTransformIsRectangular(t_transform))
	{
		// render theme elements at scaled size

		OXTGRectangle t_scaled_bounds;
		t_scaled_bounds = OXTGRectangleApplyAffineTransform(OXTRectangleToOXTGRectangle(p_info_ptr->bounds), t_transform);

		OXTGRectangle t_scaled_interior;
		t_scaled_interior = OXTGRectangleApplyAffineTransform(OXTRectangleToOXTGRectangle(p_info_ptr->interior), t_transform);

		OXTGRectangle t_scaled_clip;
		t_scaled_clip = OXTGRectangleApplyAffineTransform(OXTRectangleToOXTGRectangle(p_info_ptr->clip), t_transform);

		OXTRectangle t_int_bounds;
		t_int_bounds = OXTGRectangleGetIntegerInterior(t_scaled_bounds);

		OXTRectangle t_int_interior;
		t_int_interior = OXTGRectangleGetIntegerBounds(t_scaled_interior);

		OXTRectangle t_int_clip;
		t_int_clip = OXTGRectangleGetIntegerBounds(t_scaled_clip);
		t_int_clip = OXTU_intersect_rect(t_int_clip, t_int_bounds);


		t_width = t_int_clip.width;
		t_height = t_int_clip.height;

		p_info_ptr->bounds = t_int_bounds;
		p_info_ptr->interior = t_int_interior;
		p_info_ptr->clip = t_int_clip;

		t_x = t_int_clip.x;
		t_y = t_int_clip.y;

		t_dst = OXTGRectangleApplyAffineTransform(OXTRectangleToOXTGRectangle(t_int_clip), OXTGAffineTransformInvert(t_transform));

		// OXT-Beyond: where the picture inside the frame goes
		if (t_picture_frame != 0)
		{
			int32_t t_left, t_top, t_right, t_bottom;
			t_left = OXTThemePictureLine(t_picture_frame, t_picture_width, t_int_bounds.width);
			t_top = OXTThemePictureLine(t_picture_frame, t_picture_height, t_int_bounds.height);
			t_right = OXTThemePictureLine(t_picture_width - t_picture_frame, t_picture_width, t_int_bounds.width);
			t_bottom = OXTThemePictureLine(t_picture_height - t_picture_frame, t_picture_height, t_int_bounds.height);
			t_picture_place = OXTRectangleMake(t_int_bounds.x + t_left, t_int_bounds.y + t_top, t_right - t_left, t_bottom - t_top);
		}
	}
	else
	{
		// render at normalsize & draw into target rect
	t_x = p_info_ptr->bounds.x;
	t_y = p_info_ptr->bounds.y;

	t_width = p_info_ptr->bounds.width;
	t_height = p_info_ptr->bounds.height;

		t_dst = OXTGRectangleMake(t_x, t_y, t_width, t_height);
	}

	OXTGDIThemeDrawContext t_context;
	t_context.type = p_type;
	t_context.info = p_info_ptr;
	t_context.origin = OXTPointMake(t_x, t_y);


	// render theme to bitmap
	t_success = OXTGDIDrawAlpha(t_width, t_height, OXTGDIDrawTheme, &t_context, t_bitmap);
	if (t_success)
	{
		// OXT-Beyond: the theme's own small picture is taken out of the frame
		if (t_picture_frame != 0)
		{
			OXTRectangle t_hole;
			t_hole = OXTU_intersect_rect(t_picture_place, OXTRectangleMake(t_x, t_y, t_width, t_height));
			for (int32_t y = t_hole.y - t_y; y < t_hole.y - t_y + t_hole.height; y++)
				OXTMemoryClear((uint8_t *)t_bitmap->data + y * t_bitmap->stride + (t_hole.x - t_x) * sizeof(uint32_t), t_hole.width * sizeof(uint32_t));
		}

		OXTGRaster t_raster;
		t_raster = OXTImageBitmapGetOXTGRaster(t_bitmap, true);
		t_raster.format = kOXTGRasterFormat_ARGB;

		
		// MM-2013-12-16: [[ Bug 11567 ]] Use bilinear filter when drawing theme elements.
        // MM-2014-01-27: [[ UpdateImageFilters ]] Updated to use new libgraphics image filter types (was bilinear).
		OXTGContextDrawPixels(p_context, t_raster, t_dst, kOXTGImageFilterMedium);

		if (t_picture_frame != 0)
			t_success = OXTThemeDrawPicture(p_context, p_type, *p_info_ptr, t_picture_width, t_picture_height, t_picture_frame,
				OXTGRectangleApplyAffineTransform(OXTRectangleToOXTGRectangle(t_picture_place), OXTGAffineTransformInvert(t_transform)));
	}

	p_info_ptr->bounds = t_old_bounds;
	p_info_ptr->interior = t_old_interior;
	p_info_ptr->clip = t_old_clip;

	OXTImageFreeBitmap(t_bitmap);

	return t_success;
}

void OXTGDIDrawTheme(HDC p_dc, void *p_context)
{
	OXTGDIThemeDrawContext *t_context = (OXTGDIThemeDrawContext*)p_context;

	OXTThemeDrawInfo& p_info = *t_context->info;

	HRGN t_clip_region = NULL;

	// IM-2013-12-13: [[ HiDPI ]] Use context origin to offset drawing rects
	int32_t t_xoff, t_yoff;
	t_xoff = t_context->origin.x;
	t_yoff = t_context->origin.y;

	OXTRectangle t_bounds, t_interior, t_clip;
	t_bounds = OXTU_offset_rect(p_info.bounds, -t_xoff, -t_yoff);
	t_interior = OXTU_offset_rect(p_info.interior, -t_xoff, -t_yoff);
	t_clip = OXTU_offset_rect(p_info.clip, -t_xoff, -t_yoff);

	if (p_info . clip_interior)
	{
		HRGN t_outside_region;
		t_outside_region = CreateRectRgn(t_bounds.x, t_bounds.y, t_bounds.x + t_bounds.width, t_bounds.y + t_bounds.height);

		HRGN t_inside_region;
		t_inside_region = CreateRectRgn(t_interior.x, t_interior.y, t_interior.x + t_interior.width, t_interior.y + t_interior.height);

		CombineRgn(t_inside_region, t_outside_region, t_inside_region, RGN_DIFF);
		DeleteObject(t_outside_region);

		t_clip_region = t_inside_region;
	}

	SaveDC(p_dc);

	if (t_clip_region != NULL)
		SelectClipRgn(p_dc, t_clip_region);

	RECT t_widget_rect;
	RECT t_clip_rect;
	SetRect(&t_widget_rect, t_bounds.x, t_bounds.y, t_bounds.x + t_bounds.width, t_bounds.y + t_bounds.height);
	SetRect(&t_clip_rect, t_clip.x, t_clip.y, t_clip.x + t_clip.width, t_clip.y + t_clip.height);
	OXTWin32ThemeGetLibrary() -> draw_background(p_info . theme, p_dc, p_info . part, p_info . state, &t_widget_rect, &t_clip_rect);

	RestoreDC(p_dc, -1);

	if (t_clip_region != NULL)
		DeleteObject(t_clip_region);
}

////////////////////////////////////////////////////////////////////////////////
