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

#ifndef __OXT_THEME_GEOMETRY__
#define __OXT_THEME_GEOMETRY__

#include "oxttheme.h"

////////////////////////////////////////////////////////////////////////////////

// Where the parts of a scrollbar, a slider and a progress bar are. Those of GTK, of
// Windows and of the looks that the engine draws are each a little different, so each has
// a function of its own here. (A Mac says itself where the parts of its own are, and is
// told what it needs for that.) None of them asks the system or an object: they are given
// what they need to know.

struct OXTThemeScrollbarParts
{
	// The arrow to its start and the one to its end. A slider has none
	OXTRectangle less;
	OXTRectangle more;
	// What the user moves, and the track before it and after it
	OXTRectangle thumb;
	OXTRectangle before;
	OXTRectangle after;
};

// What is at a place, and where a part is
Widget_Part OXTThemeScrollbarPartAt(const OXTThemeScrollbarParts& p_parts, int2 p_x, int2 p_y);
OXTRectangle OXTThemeScrollbarPartGetRect(const OXTThemeScrollbarParts& p_parts, Widget_Part p_part);

// A thumb is as long as what it stands for, or all have this length (the
// proportionalThumbs is false)
const int32_t kOXTThemeFixedThumbLength = 17;

////////////////////////////////////////

// What a theme of GTK says of its scrollbars or of its sliders, in pixels: how thick the
// thumb and the arrows are, what is around them, and how long an arrow is
struct OXTThemeGtkScrollbarMetrics
{
	int32_t thickness;
	int32_t border;
	int32_t arrow;
};

OXTThemeScrollbarParts OXTThemeGtkScrollbarGetParts(const OXTRectangle& p_rect, bool p_vertical, const OXTThemeGtkScrollbarMetrics& p_metrics, const OXTWidgetScrollBarInfo& p_values, bool p_proportional);
OXTThemeScrollbarParts OXTThemeGtkSliderGetParts(const OXTRectangle& p_rect, bool p_vertical, const OXTThemeGtkScrollbarMetrics& p_metrics, const OXTWidgetScrollBarInfo& p_values);
// What is drawn below them: it is as long as all of them and the border at both ends
OXTRectangle OXTThemeGtkScrollbarGetTrack(const OXTRectangle& p_rect, bool p_vertical, const OXTThemeScrollbarParts& p_parts, int32_t p_border);

////////////////////////////////////////

// The shortest thumb is what the theme of Windows says. One that is off has no thumb
OXTThemeScrollbarParts OXTThemeWindowsScrollbarGetParts(const OXTRectangle& p_rect, bool p_vertical, const OXTWidgetScrollBarInfo& p_values, int32_t p_shortest_thumb, bool p_off, bool p_proportional);
// The thumb of a slider is as large as the theme says
OXTThemeScrollbarParts OXTThemeWindowsSliderGetParts(const OXTRectangle& p_rect, bool p_vertical, const OXTWidgetScrollBarInfo& p_values, uint2 p_thumb_width, uint2 p_thumb_height);

// Whether a scrollbar is so short that it is two arrows and nothing else
bool OXTThemeWindowsScrollbarIsShort(const OXTRectangle& p_rect, bool p_vertical);

////////////////////////////////////////

// What a Mac is told of a scrollbar, a slider or a progress bar, in pixels of its length: how
// far it can go, how far it has gone, and how long the thumb of a scrollbar is. With nowhere
// to go there is no thumb
struct OXTThemeMacTrack
{
	int32_t length;
	int32_t value;
	int32_t thumb;
};

OXTThemeMacTrack OXTThemeMacScrollbarGetTrack(const OXTRectangle& p_rect, const OXTWidgetScrollBarInfo& p_values);
// (Of a progress bar, too)
OXTThemeMacTrack OXTThemeMacSliderGetTrack(const OXTRectangle& p_rect, const OXTWidgetScrollBarInfo& p_values);

// Whether a scrollbar that stands is so short that it is two small arrows and nothing else
bool OXTThemeMacScrollbarIsShort(const OXTRectangle& p_rect);

////////////////////////////////////////

// The looks that the engine draws have square arrows, so only the thumb is asked for. The
// rectangle is what is inside the border
OXTRectangle OXTThemeLookScrollbarGetThumb(const OXTRectangle& p_rect, bool p_vertical, const OXTWidgetScrollBarInfo& p_values, int32_t p_shortest_thumb, bool p_proportional);
// The thumb of a scale is as large as the look says
OXTRectangle OXTThemeLookScaleGetThumb(const OXTRectangle& p_rect, bool p_vertical, const OXTWidgetScrollBarInfo& p_values, uint2 p_thumb_length, uint2 p_thumb_thickness);

////////////////////////////////////////

// How much of a progress bar is done: from the left, or from the bottom of one that
// stands. What is left out at the end is as wide as the border
OXTRectangle OXTThemeProgressBarGetDone(const OXTRectangle& p_rect, bool p_vertical, const OXTWidgetScrollBarInfo& p_values, int32_t p_border);

////////////////////////////////////////////////////////////////////////////////

#endif
