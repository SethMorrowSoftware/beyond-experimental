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
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "button.h"
#include "context.h"
#include "dispatch.h"
#include "graphic.h"
#include "oxttheme.h"
#include "platform.h"
#include "uidc.h"
#include "util.h"

#include "globals.h"

////////////////////////////////////////////////////////////////////////////////

// What the words of a control can be on, where that is not simply a color of its own: the face that
// the theme draws for a button, and the fill of a graphic.

/* OXT-Beyond: the web engine has no theme that draws controls: its
 * OXTWebTheme (em-theme.cpp) does not load, so OXTThemeGetCurrent() is NULL there, and
 * a push button or a tab panel with no colour of its own was filled with the
 * colour it inherits, the card's (or its group's or stack's). Windows, the
 * Mac and Linux draw both with their theme, in its own face, whatever the
 * card's colour; on the web a card's backgroundColor (or backgroundPattern)
 * filled every push button, default button and tab panel on it (TerryL,
 * openxtalk.org p=25957 and p=26095, the web IDE on Windows 11).
 *
 * True with the web theme's face (em-theme.cpp: 240,240,240, or 32,32,32 on
 * a page that follows a dark browser) for an opaque push button (a standard
 * button, threeD, its border shown, no shadow, not a menu's item) or a tab
 * panel, with no background colour or pattern of its own, whose words can
 * be read on that face as the WCAG asks of words (4.5): it is then filled
 * with the face in place of the inherited colour, the button's hilited fill
 * aside. A stack, card and group that set no colour give their controls that
 * face already, so they look as before; so does a button whose words could
 * not be read on the face (white words of a dark card: they keep its
 * colour), a rectangle button (Windows' theme has none either), and every
 * control off the web. Only the drawing changes: the effective
 * backgroundColor is still the inherited one. */
bool OXTButton::getwebthemeface(OXTContextType p_type, OXTColor &r_face)
{
#ifdef __EMSCRIPTEN__
	if (OXTThemeGetCurrent() != NULL || OXTThemeGetLook() == LF_MOTIF || !(flags & F_OPAQUE))
		return false;
	uint2 t_style = getstyleint(flags);
	bool t_push = t_style == F_STANDARD && (flags & F_3D) && (flags & F_SHOW_BORDER) &&
	              !(flags & F_SHADOW) && !(flags & F_AUTO_ARM);
	bool t_tabs = t_style == F_MENU && menumode == WM_TOP_LEVEL;
	if (!t_push && !t_tabs)
		return false;
	uint2 i;
	if (getcindex(DI_BACK, i) || getpindex(DI_BACK, i))
		return false;
	if (!parent.IsValid())
		return false;

	OXTColor t_face;
	OXTPlatformControlType t_type;
	OXTPlatformControlPart t_part;
	OXTPlatformControlState t_state;
	OXTPlatformThemeProperty t_prop;
	OXTPlatformThemePropertyType t_prop_type;
	if (!getthemeselectorsforprop(P_BACK_COLOR, t_type, t_part, t_state, t_prop, t_prop_type) ||
	    !OXTPlatformGetControlThemePropColor(t_type, t_part, OXTPlatformControlState(t_state & ~kOXTPlatformControlStateSelected), t_prop, t_face))
		return false;

	// The words, their own colour or the one they inherit: the enabled
	// one, so that a disabled button (grey words) is filled as an enabled
	// one is. The first foregroundColor from the button up to its stack,
	// as getforecolor finds it, else the theme's words for the button with
	// its disabled state left out. getforecolor gives a disabled button or
	// group's words the theme's grey (6D6D6D, or the screen's grey) instead,
	// which reads on the light face (4.53) but not on the dark one (3.15):
	// until 0.2.7-rc.6.17's web check, a disabled push button on a coloured
	// card in a dark browser kept the card's colour
	OXTColor t_words;
	bool t_have_words = false;
	if (getcindex(DI_FORE, i))
	{
		t_words = colors[i];
		t_have_words = true;
	}
	else if (getpindex(DI_FORE, i))
		return false;
	for (OXTObject *t_object = parent; !t_have_words && t_object != nil && t_object != OXTdispatcher; t_object = t_object -> getparent())
	{
		if (t_object -> getcindex(DI_FORE, i))
		{
			t_words = t_object -> getcolors()[i];
			t_have_words = true;
		}
		else if (t_object -> getpindex(DI_FORE, i))
			return false;
	}
	if (!t_have_words &&
	    (!getthemeselectorsforprop(P_FORE_COLOR, t_type, t_part, t_state, t_prop, t_prop_type) ||
	     !OXTPlatformGetControlThemePropColor(t_type, t_part, OXTPlatformControlState(t_state & ~(kOXTPlatformControlStateDisabled | kOXTPlatformControlStateSelected)), t_prop, t_words)))
		return false;
	if (OXTObjectColorContrast(t_words, t_face) < 4.5)
		return false;

	r_face = t_face;
	return true;
#else
	return false;
#endif
}

/* OXT-Beyond: the face that a Mac draws under the words of this button
 * (mac-theme-draw.mm): a push button's, standard or bevelled, and a pulldown
 * menu's with its border, where the button has no background colour or
 * pattern of its own; an option menu's and a combo box's; and that of a tab
 * which is not the one selected.
 *
 * In the light appearance it is white, or nearly (a tab, a bevelled button),
 * whatever colour the window has, and so it is for a printer. In the dark one
 * a tab's is dark, and the others' are clear, white at a quarter over what is
 * behind the button and at a twentieth if it is bevelled: a push button's is
 * 91,91,91 on the window's own 37,37,37, and 191,221,191 on a stack's
 * 170,210,170, where the appearance's white words could not be read. A
 * disabled button or menu that is not bevelled is half as white in the dark,
 * and clear in the light too, where it is white at a half: 135,136,144 on a
 * stack's 14,17,32, which its grey words cannot be told from. (Measured on
 * macOS 15 and 26, which draw the same.)
 *
 * False for a clear one when what is behind cannot be told
 * (getbehindcolor), for the default button of the active app, which is
 * drawn in the accent colour with white words (draw), for every other
 * button, and off the Mac. r_from_owner: whether what is behind a clear one
 * is a colour that the window takes from the stack that owns its own. */
bool OXTButton::getmacface(OXTContextType p_type, OXTColor &r_face, bool &r_from_owner)
{
	r_from_owner = false;
#if defined(_MACOSX) && !defined(_SERVER)
	if (!IsMacLFAM() || menucontrol != MENUCONTROL_NONE)
		return false;

	uint2 i;
	bool t_own_back = getcindex(DI_BACK, i) || getpindex(DI_BACK, i);
	bool t_tab = false;
	bool t_bevelled = false;
	if (getstyleint(flags) == F_MENU)
	{
		t_tab = menumode == WM_TOP_LEVEL;
		bool t_pulldown = menumode == WM_PULLDOWN && (flags & F_SHOW_BORDER) && borderwidth != 0 && !t_own_back;
		if (!t_tab && !t_pulldown && menumode != WM_OPTION && menumode != WM_COMBO)
			return false;
	}
	else if (!standardbtn() || t_own_back)
		return false;
	else if (getstyleint(flags) != F_STANDARD)
		t_bevelled = true;
	else if ((state & CS_SHOW_DEFAULT) && !(flags & F_DISABLED) && OXTUIDC::isapplicationactive())
		return false;

	extern bool OXTPlatformGetSystemAppearanceIsDark(void);
	bool t_dark = p_type != CONTEXT_TYPE_PRINTER && OXTPlatformGetSystemAppearanceIsDark();
	if (t_tab)
	{
		// (OXTMacThemeDrawTab)
		r_face . red = r_face . green = r_face . blue = t_dark ? 0x3333 : 0xEDED;
		return true;
	}
	bool t_disabled = (flags & F_DISABLED) != 0;
	if (!t_dark && (!t_disabled || t_bevelled))
	{
		r_face = OXTscreen -> getwhite();
		return true;
	}

	// (the share of white over what is behind, one part in t_share)
	uint2 t_share;
	if (t_bevelled)
		t_share = 20;
	else if (!t_dark)
		t_share = 2;
	else
		t_share = t_disabled ? 8 : 4;

	OXTColor t_behind;
	if (!getbehindcolor(p_type, t_behind, &r_from_owner, true))
		return false;
	r_face . red = t_behind . red + (0xFFFF - t_behind . red) / t_share;
	r_face . green = t_behind . green + (0xFFFF - t_behind . green) / t_share;
	r_face . blue = t_behind . blue + (0xFFFF - t_behind . blue) / t_share;
	return true;
#else
	return false;
#endif
}

// OXT-Beyond: where the middle of p_part, half as wide and half as high, is in
// a rectangle with round corners (add_legacy_rounded_rectangle in
// graphicscontext.cpp): 1 when it is all on its fill; 2, 4, 8 or 16 when one
// of the corners cuts all of it off; and a sum of these when it is on an edge
static uint4 OXTGraphicGetRoundedPart(const OXTRectangle &p_rect, uint2 p_round_radius, const OXTRectangle &p_part)
{
	// (each corner is a quarter of an ellipse, t_across by t_down)
	double t_across = OXTU_min(p_rect . width, p_round_radius) / 2.0;
	double t_down = OXTU_min(p_rect . height, p_round_radius) / 2.0;
	uint4 t_found = 0;
	for (uint2 i = 0; i < 4; i++)
	{
		double t_x = p_part . x + p_part . width * ((i & 1) != 0 ? 0.75 : 0.25) - (p_rect . x + p_rect . width / 2.0);
		double t_y = p_part . y + p_part . height * ((i & 2) != 0 ? 0.75 : 0.25) - (p_rect . y + p_rect . height / 2.0);
		double t_in_x = fabs(t_x) - (p_rect . width / 2.0 - t_across);
		double t_in_y = fabs(t_y) - (p_rect . height / 2.0 - t_down);
		if (t_in_x <= 0 || t_in_y <= 0 ||
		    (t_in_x * t_in_x) / (t_across * t_across) + (t_in_y * t_in_y) / (t_down * t_down) <= 1)
			t_found |= 1;
		else
			t_found |= 2 << ((t_x > 0 ? 1 : 0) + (t_y > 0 ? 2 : 0));
	}
	return t_found;
}

// OXT-Beyond: whether p_part, a part of this graphic's rect, is all on the
// graphic's fill (r_filled), or on nothing that the graphic draws. A line or a
// border of 2 pixels or less that crosses it does not count, nor does the
// graphic's name. False when it is neither, or cannot be told without the
// shape's points: a gradient, a filled shape that is not a rectangle, and a
// thicker line. A round corner can cut off as much as a circle's does, and
// words are in the middle of a control, so there the middle of p_part counts
bool OXTGraphic::getfillon(const OXTRectangle &p_part, bool &r_filled)
{
	uint2 t_style = getstyleint(flags);
	bool t_rectangle = t_style == F_G_RECTANGLE || t_style == F_ROUNDRECT;
	uint2 t_edge = linesize + ((flags & F_SHOW_BORDER) != 0 ? borderwidth : 0);
	if (t_edge > 2 && (!t_rectangle || !OXTU_rect_in_rect(p_part, OXTU_reduce_rect(rect, t_edge))))
		return false;
	r_filled = (flags & F_OPAQUE) != 0 && t_style != F_LINE;
	if (r_filled && t_style == F_ROUNDRECT)
	{
		uint4 t_where = OXTGraphicGetRoundedPart(rect, roundradius, p_part);
		if (t_where == 1 && t_edge > 2)
			t_where |= OXTGraphicGetRoundedPart(OXTU_reduce_rect(rect, t_edge), roundradius, p_part);
		if (t_where != 1)
		{
			r_filled = false;
			return (t_where & (t_where - 1)) == 0;
		}
	}
	return !r_filled || (t_rectangle && m_fill_gradient == NULL);
}

////////////////////////////////////////////////////////////////////////////////
