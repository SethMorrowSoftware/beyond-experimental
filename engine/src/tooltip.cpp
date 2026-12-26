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
   Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
   CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"

#include "stack.h"
#include "card.h"
#include "tooltip.h"
#include "tooltip-placement.h"
#include "util.h"
#include "globals.h"
#include "templateobjects.h"
#include "interface-settings.h"
#include "mctheme.h"
#include "mode.h"
#include "font.h"
#include "exec.h"

#include "context.h"

// The tooltip's color, where the system's theme gives none
#define TOOLTIP_BACKGROUND_COLOR MCSTR("255,255,207")

// Its font, where the theme has none for it
#ifdef _WINDOWS
#define TOOLTIP_TEXT_FONT "Tahoma"
#define TOOLTIP_TEXT_SIZE 11
#else
#define TOOLTIP_TEXT_FONT DEFAULT_TEXT_FONT
#define TOOLTIP_TEXT_SIZE 12
#endif

// How long it shows, in milliseconds
#define TOOLTIP_DURATION 5000

MCTooltip::MCTooltip()
{
	setname_cstring("Tool Tip");
	tip = MCValueRetain(kMCEmptyString);
	state |= CS_NO_MESSAGES;
	card = NULL;
	cards = MCTemplatesGetCard()->clone(False, False);
	cards->setparent(this);
	cards->setstate(True, CS_NO_MESSAGES);

	m_font = nil;
}

MCTooltip::~MCTooltip()
{}

void MCTooltip::close(void)
{
	if (!MCModeMakeLocalWindows())
		MCModeHideToolTip();
	MCStack::close();
}

void MCTooltip::timer(MCNameRef mptr, MCParameter *params)
{
#ifndef _MOBILE
	if (MCNameIsEqualToCaseless(mptr, MCM_internal))
		opentip();
	else
		close();
#endif
}

void MCTooltip::mousemove(int2 x, int2 y, MCCard *c)
{
	MCscreen->cancelmessageobject(this, NULL);
	mx = x;
	my = y;
	card = c;
	if (!MCStringIsEmpty(tip))
    {
		if (opened)
			MCscreen->addtimer(this, MCM_internal2, TOOLTIP_DURATION);
		else
			if (!(state & CS_NO_FOCUS) && MCInterfaceRateSettings() . tool_tip_delay != 0)
				MCscreen->addtimer(this, MCM_internal, MCInterfaceRateSettings() . tool_tip_delay);
    }
}

void MCTooltip::clearmatch(MCCard *c)
{
	if (card != c)
		return;

	// The card closes, or its stack closes or is hidden, and what the tip tells about goes
	// with it. No movement of the mouse says so: the window that it was over may be gone
	card = NULL;
	cleartip();
}


void MCTooltip::cleartip()
{
	if (!MCStringIsEmpty(tip))
	{
		state &= ~CS_NO_FOCUS;
		if (opened && !(state & CS_IGNORE_CLOSE))
			close();
		MCscreen->cancelmessageobject(this, NULL);
	}
	MCValueAssign(tip, kMCEmptyString);
}

void MCTooltip::settip(MCStringRef p_tip)
{	
	if (MCStringIsEqualTo(tip, p_tip, kMCStringOptionCompareExact))
		return;
	
	if (MCStringIsEmpty(p_tip))
	{
		cleartip();
		return;
	}
	
	MCValueAssign(tip, p_tip);
	state &= ~CS_NO_FOCUS;
	if (opened && !(state & CS_IGNORE_CLOSE))
	{
		close();
		opentip();
	}
	else if (MCInterfaceRateSettings() . tool_tip_delay != 0)
		MCscreen->addtimer(this, MCM_internal, MCInterfaceRateSettings() . tool_tip_delay);
}

void MCTooltip::opentip()
{
    // PM-2015-07-02: [[ Bug 15561 ]] Tooltip should not appear for controls out of the visible window
    if (MCStringIsEmpty(tip) || card == NULL
             || !MCU_point_in_rect(card -> getrect(), mx, my))
		return;

	MCStack *sptr = card->getstack();
	if (sptr->getmode() != WM_PALETTE && !sptr->getstate(CS_KFOCUSED))
		return;

	MCRectangle trect;
	MCU_set_rect(trect, mx, my, kMCTooltipLegacyCursorClearance, kMCTooltipLegacyCursorClearance);
	trect = MCU_recttoroot(card->getstack(), trect);

	// OXT-Beyond: the tooltip opens below trect (stack2.cpp, WM_TOOLTIP), so
	// make it reach just below the cursor, not 16 pixels below its hot spot,
	// where the pointer covered the tooltip's first line (tooltip-placement.h).
	// Where the platform cannot say how far its cursor reaches, or a scaled
	// stack's 16 is already further, nothing changes.
	trect . height = MCTooltipCursorClearance(MCscreen -> getcursorextentbelowhotspot(), trect . height);

	parent = MCdispatcher;

	if (!MCModeMakeLocalWindows())
	{
		MCColor t_color;
		MCscreen -> parsecolor(TOOLTIP_BACKGROUND_COLOR, t_color, nil);
		MCModeShowToolTip(trect . x, trect . y + trect . height,
				TOOLTIP_TEXT_SIZE, (t_color . red >> 8) | (t_color . green & 0xFF00) | ((t_color . blue & 0xFF00) << 8), MCSTR(TOOLTIP_TEXT_FONT),
				tip);
		MCscreen->addtimer(this, MCM_internal2, TOOLTIP_DURATION);
		openrect(trect, WM_TOOLTIP, NULL, WP_DEFAULT,OP_NONE);
		state |= CS_NO_FOCUS;
		return;
	}

	minheight = minwidth = 1;
    
    // Get the colour for the tooltip background
    MCColor t_bg_color;
    if (MCPlatformGetControlThemePropColor(getcontroltype(), getcontrolsubpart(), getcontrolstate(), kMCPlatformThemePropertyBackgroundColor, t_bg_color))
    {
        MCExecContext ctxt(this, nil, nil);
		uint32_t t_pixel = MCColorGetPixel(t_bg_color);
        SetBackPixel(ctxt, &t_pixel);
    }
    else
        setsprop(P_BACK_COLOR, TOOLTIP_BACKGROUND_COLOR);

    // Get the font for the tooltip
    if (!MCPlatformGetControlThemePropFont(getcontroltype(), getcontrolsubpart(), getcontrolstate(), kMCPlatformThemePropertyTextFont, m_font))
    {
        /* UNCHECKED */ MCFontCreate(MCNAME(TOOLTIP_TEXT_FONT), MCFontStyleFromTextStyle(FA_DEFAULT_STYLE), TOOLTIP_TEXT_SIZE, m_font);
    }
    
	rect.width = 0;

	if (MCThemeGetCurrent() != NULL)
		rect . height = MCThemeGetCurrent() -> fetchtooltipstartingheight();
	else
		rect . height = 0;

	int32_t t_fheight;
	t_fheight = MCFontGetAscent(m_font) + MCFontGetDescent(m_font);

	// Split the tooltip into lines in order to measure its bounding box
	MCAutoArrayRef lines;
	/* UNCHECKED */ MCStringSplit(tip, MCSTR("\n"), nil, kMCCompareExact, &lines);
	uindex_t nlines = MCArrayGetCount(*lines);
	for (uindex_t i = 0; i < nlines; i++)
	{
		MCStringRef t_line = nil;
		MCValueRef t_lineval = nil;
		/* UNCHECKED */ MCArrayFetchValueAtIndex(*lines, i + 1, t_lineval);
		t_line = (MCStringRef)t_lineval;
        // MM-2014-04-16: [[ Bug 11964 ]] Pass through the transform of the stack to make sure the measurment is correct for scaled text.
        rect.width = MCU_max(MCFontMeasureText(m_font, t_line, getstack() -> getdevicetransform()) + 8, rect.width);
		rect.height += t_fheight +3;
	}

	openrect(trect, WM_TOOLTIP, NULL, WP_DEFAULT,OP_NONE);
	state |= CS_NO_FOCUS;

	if (MCThemeGetCurrent() != NULL && window != NULL)
		MCThemeGetCurrent() -> applythemetotooltipwindow(window, rect);
}

void MCTooltip::closetip()
{
	MCFontRelease(m_font);
	m_font = nil;

	MCscreen->cancelmessageobject(this, NULL);
	if (opened)
		close();
}

#if defined(__EMSCRIPTEN__)
// em-theme.cpp: the colour of a tooltip's text in the dark appearance
bool MCEmscriptenThemeGetTooltipTextColor(MCColor& r_color);
#endif

void MCTooltip::render(MCContext *dc, const MCRectangle &dirty)
{
	// IM-2012-05-31 [[ Malte ]] fix linux crashes that can occur when the tooltip text is NULL
	// (probably shouldn't happen, but there you go)!
	// SJT-2014-05-29 Fix crash when m_font was NULL, seems we
	// were being called on a closed window.  Probably caused by
	// stale update events.
	if (!opened)
		return;

	MCRectangle trect;
	MCU_set_rect(trect, 0, 0, rect.width, rect.height);

	bool t_themed;
	t_themed = false;

	if (MCThemeGetCurrent() != NULL &&
		MCThemeGetCurrent() -> drawtooltipbackground(dc, trect))
	{
		MCThemeGetCurrent() -> settooltiptextcolor(dc);
		t_themed = true;
	}
	else
	{
		setforeground(dc, DI_BACK, False);
		dc -> fillrect(trect);
#if defined(__EMSCRIPTEN__)
		// OXT-Beyond: on the web, in the dark appearance, the background is
		// dark (em-theme.cpp), so the text is white; in the light
		// appearance it is black, as before
		MCColor t_text_color;
		if (MCEmscriptenThemeGetTooltipTextColor(t_text_color))
			dc -> setforeground(t_text_color);
		else
#endif
		dc -> setforeground(MCscreen -> black_pixel);
	}

	int32_t t_fheight;
	t_fheight = MCFontGetAscent(m_font) + MCFontGetDescent(m_font);

	// Split the tooltip into lines in order to measure its bounding box
	int t_y = 0;
	MCAutoArrayRef lines;
	/* UNCHECKED */ MCStringSplit(tip, MCSTR("\n"), nil, kMCCompareExact, &lines);
	uindex_t nlines = MCArrayGetCount(*lines);
	for (uindex_t i = 0; i < nlines; i++)
	{
		MCStringRef t_line = nil;
		MCValueRef t_lineval = nil;
		/* UNCHECKED */ MCArrayFetchValueAtIndex(*lines, i + 1, t_lineval);
		t_line = (MCStringRef)t_lineval;
        
        drawdirectionaltext(dc, 4, t_y + t_fheight, t_line, m_font);

		t_y += t_fheight + 3;
	}

	if (!kMCThemeIsAqua && !t_themed)
		drawborder(dc, trect, 1);
}

MCPlatformControlType MCTooltip::getcontroltype()
{
    MCPlatformControlType t_type;
    t_type = MCObject::getcontroltype();
    
    if (t_type != kMCPlatformControlTypeGeneric)
        return t_type;
    else
        return kMCPlatformControlTypeTooltip;
}

////////////////////////////////////////////////////////////////////////////////

static MCTooltip *s_tooltip = nil;

void MCTooltipInitialize(void)
{
	s_tooltip = new (nothrow) MCTooltip;
	if (s_tooltip != nil)
		MCdispatcher -> add_transient_stack(s_tooltip);
}

void MCTooltipFinalize(void)
{
	if (s_tooltip == nil)
		return;
	MCdispatcher -> remove_transient_stack(s_tooltip);
	delete s_tooltip;
	s_tooltip = nil;
}

void MCTooltipSetText(MCStringRef p_text)
{
	if (s_tooltip != nil)
		s_tooltip -> settip(p_text);
}

void MCTooltipClear(void)
{
	if (s_tooltip != nil)
		s_tooltip -> cleartip();
}

void MCTooltipClose(void)
{
	if (s_tooltip != nil)
		s_tooltip -> closetip();
}

void MCTooltipPointerMoved(int2 p_x, int2 p_y, MCCard *p_card)
{
	if (s_tooltip != nil)
		s_tooltip -> mousemove(p_x, p_y, p_card);
}

void MCTooltipForgetCard(MCCard *p_card)
{
	if (s_tooltip != nil)
		s_tooltip -> clearmatch(p_card);
}
