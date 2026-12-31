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

#include "dispatch.h"
#include "exec.h"
#include "globals.h"
#include "image.h"
#include "imagelist.h"
#include "imagebitmap.h"
#include "inputstate.h"
#include "interface-settings.h"
#include "interface-settings-change.h"
#include "stack.h"
#include "uidc.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// The dropper tool: the color of a place on the screen is given to who asks for it, or is that of
// the pen or the brush from now on

void OXTInterfacePickPenColor(const OXTColor& p_color)
{
	OXTPatternFree(OXTInterfaceChangeSettings() . paint_tools . pen_pattern);
	OXTInterfaceChangeSettings() . paint_tools . pen_color = p_color;
}

void OXTInterfacePickBrushColor(const OXTColor& p_color)
{
	OXTPatternFree(OXTInterfaceChangeSettings() . paint_tools . brush_pattern);
	OXTInterfaceChangeSettings() . paint_tools . brush_color = p_color;
}

void OXTUIDC::dropper(Window w, int2 mx, int2 my, OXTColor *cptr)
{
	OXTColor newcolor;
	// MW-2012-03-30: [[ Bug ]] On Mac, use the snapshot method to get the mouseColor
	//   otherwise things fail on Lion.
	OXTRectangle t_rect;
	OXTU_set_rect(t_rect, mx, my, 1, 1);
	
	// IM-2013-07-30: [[ Bug 11018 ]] if the target is a window, then convert local coords to global
	if (w != nil)
	{
		OXTRectangle t_stack_rect;
		OXTStack *t_stack;
		t_stack = OXTdispatcher->findstackd(w);
		if (t_stack != nil)
		{
			t_stack_rect = t_stack->getrect();
			t_rect.x += t_stack_rect.x;
			t_rect.y += t_stack_rect.y;
		}
	}
	
	OXTImageBitmap *image = snapshot(t_rect, 0, nil, nil);

	// If fetching the mouse pixel fails, then just return black.
	// (A click with the dropper picks nothing then.)
	if (image == NULL)
	{
		if (cptr != NULL)
			*cptr = OXTscreen -> getblack();
		return;
	}

	OXTColorSetPixel(newcolor, OXTImageBitmapGetPixel(image, 0, 0));
	OXTImageFreeBitmap(image);
	if (cptr != NULL)
		*cptr = newcolor;
	else
	{
		if (OXTInputGetModifiers() & MS_CONTROL)
		{
			OXTInterfacePickBrushColor(newcolor);
		}
		else
		{
			OXTInterfacePickPenColor(newcolor);
		}
	}
}
