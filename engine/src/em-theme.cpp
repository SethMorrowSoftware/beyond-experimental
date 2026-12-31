/*                                                                     -*-c++-*-

Copyright (C) 2003-2015 LiveCode Ltd.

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

#include "prefix.h"

#include "parsedef.h"
#include "objdefs.h"
#include "font.h"
#include "platform.h"
#include "oxttheme.h"
#include "context.h"
#include "uidc.h"
#include "globals.h"

/* OXT-Beyond: the web has no native theme, so the engine draws every
 * control itself. It draws them in the look of the desktop engines' themes
 * on Windows and Linux, "Windows 95", which is what those engines draw a
 * control in when the system draws no part of it (as a Linux engine does
 * with -ui): this theme loads nothing, and the engine falls back to the
 * look of its family (X_open in globals.cpp), as when the Windows theme
 * fails to load. Before, it kept the look compiled in as the default,
 * Motif, which the web is the only place to show: the troughs of
 * scrollbars, sliders and progress bars were black, and fields grey.
 * "set the lookAndFeel to Motif" still gives that look. */
class OXTWebTheme : public OXTTheme
{
public:
	virtual Boolean load()
	{
		return False;
	}

	virtual uint2 getthemeid()
	{
		return LF_WIN95;
	}

	virtual uint2 getthemefamilyid()
	{
		return LF_WIN95;
	}
};

OXTTheme *
OXTThemeCreateNative()
{
	return new (nothrow) OXTWebTheme;
}

/* There is no native theme, so the engine draws its controls itself;
 * as on the server, drawing a native part fails. */
bool
OXTThemeDraw(OXTGContextRef p_context,
            OXTThemeDrawType p_type,
            OXTThemeDrawInfo *p_info)
{
	return false;
}


/* ================================================================
 * Platform theming
 * ================================================================ */

/* OXT-Beyond: the colours a control has when it sets none, as the
 * desktop engines take them from the system: here those of Windows 10's
 * light theme, which the Windows engine reads (windows-theme.cpp), so that
 * a stack looks on the web as it does there. As there, a control's border
 * stays black (on the Mac too). The shadow colour, which the Windows
 * engine leaves black, is the grey of a control's lower edge, as the
 * shadow is on the Mac and Linux: the engine draws the troughs of
 * scrollbars, sliders and progress bars with it, which the system draws on
 * the desktop. Before, there were no colours, so the engine's own defaults
 * were used: a stack's background was mid grey (#C0C0C0), the selection
 * navy, and every shadow black. */

static bool
em_theme_color(uint32_t p_rgb, OXTColor& r_color)
{
	r_color.red = ((p_rgb >> 16) & 0xFF) * 257;
	r_color.green = ((p_rgb >> 8) & 0xFF) * 257;
	r_color.blue = (p_rgb & 0xFF) * 257;
	return true;
}

/* Windows 10's GetSysColor() for the colours that windows-theme.cpp reads */
#define kOXTWebThemeWindowText       0x000000 /* COLOR_WINDOWTEXT, _BTNTEXT, _MENUTEXT */
#define kOXTWebThemeGrayText         0x6D6D6D /* COLOR_GRAYTEXT */
#define kOXTWebThemeHighlightText    0xFFFFFF /* COLOR_HIGHLIGHTTEXT */
#define kOXTWebThemeHighlight        0x0078D7 /* COLOR_HIGHLIGHT */
#define kOXTWebThemeMenuHighlight    0x3399FF /* COLOR_MENUHILIGHT */
#define kOXTWebThemeFace             0xF0F0F0 /* COLOR_BTNFACE, COLOR_MENU */
#define kOXTWebThemeWindow           0xFFFFFF /* COLOR_WINDOW */
#define kOXTWebThemeHilightEdge      0xFFFFFF /* COLOR_3DHILIGHT */
#define kOXTWebThemeShadowEdge       0xA0A0A0 /* COLOR_3DSHADOW */

/* OXT-Beyond: in the dark appearance (a page that follows the browser's
 * colour scheme: OXTScreenDC::getsystemappearance in em-dc.cpp), the colours
 * that the Windows engine gives a control in Windows' dark mode
 * (windows-theme.cpp): white text, and RGB(32,32,32) behind controls,
 * fields and windows. The others stay as in the light appearance, as
 * there. */
#define kOXTWebThemeDarkText         0xFFFFFF
#define kOXTWebThemeDarkFace         0x202020

/* OXT-Beyond: and the light edge of a 3-D border, a little lighter than
 * the dark face: white there drew a bright line around every field, scroll
 * bar and arrow box, and a disabled label's white emboss under its grey
 * text read as a second, brighter copy of the label (the web IDE's toolbar
 * and Preferences in a dark browser) */
#define kOXTWebThemeDarkHilightEdge  0x3A3A3A

/* OXT-Beyond: on a page that asks for it, with
 * <meta name="oxt-field-background" content="card"> (em-dc.js), a field,
 * list field or combo box that sets no colour is drawn in the light
 * appearance in the grey of a card that sets none (kOXTWebThemeFace), as
 * both are in the dark appearance (kOXTWebThemeDarkFace), instead of white
 * (bwmilby, openxtalk.org p=25615; seth's choice 9A of 2026-10-31). A page
 * without it, which every page was, keeps white fields. Menus keep their
 * white. */
extern "C" int32_t OXTEmscriptenGetFieldsLikeCard(void);

static bool
em_theme_is_dark(void)
{
	OXTSystemAppearance t_appearance;
	OXTscreen->getsystemappearance(t_appearance);
	return t_appearance == kOXTSystemAppearanceDark;
}

/* OXT-Beyond: the box of a check box that sets no colour of its own
 * (OXTButton::drawcheck, buttondraw.cpp), in the dark appearance: the dark
 * face, as Windows' dark mode draws one, and the light edge's grey while
 * the mouse is down in it. It was white there, as in the light appearance,
 * so an unticked box looked like a ticked one on a dark card (found in the
 * web IDE, 2026-10-29). False in the light appearance, where the box stays
 * white (grey while the mouse is down in it), as before. */
bool
OXTEmscriptenThemeGetCheckBoxColor(bool p_pressed, OXTColor& r_color)
{
	if (!em_theme_is_dark())
		return false;
	return em_theme_color(p_pressed ? kOXTWebThemeDarkHilightEdge : kOXTWebThemeDarkFace, r_color);
}

/* OXT-Beyond: the text of a tooltip (OXTTooltip::render, tooltip.cpp), in
 * the dark appearance: white, as the Windows engine writes a control's text
 * in Windows' dark mode. A tooltip's background follows the appearance
 * (OXTPlatformGetControlThemePropColor below: the dark face), but its text
 * was always black, so in a dark browser every tooltip, the IDE's and a
 * stack's, was black on RGB(32,32,32) (bwmilby, openxtalk.org p=26171, the
 * web IDE in Safari's dark mode). False in the light appearance, where the
 * text stays black, as before. */
bool
OXTEmscriptenThemeGetTooltipTextColor(OXTColor& r_color)
{
	if (!em_theme_is_dark())
		return false;
	return em_theme_color(kOXTWebThemeDarkText, r_color);
}

bool
OXTPlatformGetControlThemePropColor(OXTPlatformControlType p_type,
                                   OXTPlatformControlPart p_part,
                                   OXTPlatformControlState p_state,
                                   OXTPlatformThemeProperty p_prop,
                                   OXTColor& r_color)
{
	bool t_dark = em_theme_is_dark();

	switch (p_prop)
	{
	case kOXTPlatformThemePropertyTextColor:
		if (p_state & kOXTPlatformControlStateDisabled)
			return em_theme_color(kOXTWebThemeGrayText, r_color);
		if (p_state & kOXTPlatformControlStateSelected)
			return em_theme_color(kOXTWebThemeHighlightText, r_color);
		return em_theme_color(t_dark ? kOXTWebThemeDarkText : kOXTWebThemeWindowText, r_color);

	case kOXTPlatformThemePropertyBackgroundColor:
		if (p_state & kOXTPlatformControlStateSelected)
		{
			switch (p_type)
			{
			case kOXTPlatformControlTypeMenu:
			case kOXTPlatformControlTypeMenuItem:
			case kOXTPlatformControlTypeOptionMenu:
			case kOXTPlatformControlTypePulldownMenu:
			case kOXTPlatformControlTypeComboBox:
				return em_theme_color(kOXTWebThemeMenuHighlight, r_color);
			default:
				return em_theme_color(kOXTWebThemeHighlight, r_color);
			}
		}
		switch (p_type)
		{
		case kOXTPlatformControlTypeInputField:
		case kOXTPlatformControlTypeList:
		case kOXTPlatformControlTypeComboBox:
			if (!t_dark && OXTEmscriptenGetFieldsLikeCard() != 0)
				return em_theme_color(kOXTWebThemeFace, r_color);
			return em_theme_color(t_dark ? kOXTWebThemeDarkFace : kOXTWebThemeWindow, r_color);
		case kOXTPlatformControlTypeOptionMenu:
		case kOXTPlatformControlTypePulldownMenu:
		case kOXTPlatformControlTypePopupMenu:
			return em_theme_color(t_dark ? kOXTWebThemeDarkFace : kOXTWebThemeWindow, r_color);
		default:
			return em_theme_color(t_dark ? kOXTWebThemeDarkFace : kOXTWebThemeFace, r_color);
		}

	case kOXTPlatformThemePropertyShadowColor:
		return em_theme_color(kOXTWebThemeShadowEdge, r_color);

	case kOXTPlatformThemePropertyTopEdgeColor:
	case kOXTPlatformThemePropertyLeftEdgeColor:
		return em_theme_color(t_dark ? kOXTWebThemeDarkHilightEdge : kOXTWebThemeHilightEdge, r_color);

	case kOXTPlatformThemePropertyBottomEdgeColor:
	case kOXTPlatformThemePropertyRightEdgeColor:
		return em_theme_color(kOXTWebThemeShadowEdge, r_color);

	default:
		/* the border and the focus ring, which the Windows engine leaves
		 * to the engine's defaults too */
		return false;
	}
}

bool
OXTPlatformGetControlThemePropFont(OXTPlatformControlType p_type,
                                  OXTPlatformControlPart p_part,
                                  OXTPlatformControlState p_state,
                                  OXTPlatformThemeProperty p_prop,
                                  OXTFontRef& r_font)
{
	/* For now, ask for the compiled-in default font name and size*/
	return OXTFontCreate(OXTNAME(DEFAULT_TEXT_FONT), 0,
	                    DEFAULT_TEXT_SIZE, r_font);
}
