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

//
// OXTTooltip class declarations
//
#ifndef	TOOLTIP_H
#define	TOOLTIP_H

#include "object.h"

class OXTTooltip : public OXTStack, public OXTMixinObjectHandle<OXTTooltip>
{
public:
    
    enum { kOXTObjectType = CT_TOOLTIP };
    using OXTMixinObjectHandle<OXTTooltip>::GetHandle;
    
private:
    
	OXTStringRef tip;
	int2 mx;
	int2 my;
	OXTCard *card;

	OXTFontRef m_font;
    
public:
    
	OXTTooltip();
	virtual ~OXTTooltip();
	virtual void close(void);
	virtual void timer(OXTNameRef mptr, OXTParameter *params);
	virtual void render(OXTContext *target, const OXTRectangle& dirty);

	void mousemove(int2 x, int2 y, OXTCard *c);
	void clearmatch(OXTCard *c);
	void opentip();
	void closetip();
	void cleartip();
	void settip(OXTStringRef p_tip);
    
protected:
    
    virtual OXTPlatformControlType getcontroltype();
};

////////////////////////////////////////////////////////////////////////////////

// There is one tooltip, for all of the engine. It is a transient stack of the
// dispatcher from the engine's start to its end, and lives on the thread that
// scripts run on. Before the one and after the other these functions do nothing.
void OXTTooltipInitialize(void);
void OXTTooltipFinalize(void);

// What the control that the pointer is over has to say. The tooltip opens when
// the pointer has not moved for the toolTipDelay
void OXTTooltipSetText(OXTStringRef p_text);

// The pointer is over nothing that has a tooltip: it closes
void OXTTooltipClear(void);

// It closes until the pointer moves again
void OXTTooltipClose(void);

// Where the pointer is on a card, and that the card is not open any more
void OXTTooltipPointerMoved(int2 p_x, int2 p_y, OXTCard *p_card);
void OXTTooltipForgetCard(OXTCard *p_card);

#endif
