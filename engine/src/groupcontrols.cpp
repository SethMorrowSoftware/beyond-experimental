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

#include "card.h"
#include "graphics_util.h"
#include "group.h"
#include "scrollmessages.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// The controls that are in a group, and how large they make it.

OXTControl *OXTGroup::getcontrols()
{
	savenumber();
	return controls;
}

void OXTGroup::savenumber(void)
{
	getcard()->count(CT_LAYER, CT_UNDEFINED, this, number, True);
}

OXTRectangle OXTGroup::getgrect()
{
	OXTRectangle grect = rect;
	if (flags & F_SHOW_NAME)
	{
		// MW-2012-03-06: [[ Bug 10053 ]] The grect() can be requested when we don't have
		//   the font mapped (i.e. not open) so map/unmap the font as required.
		// MW-2012-03-16: [[ Bug ]] Make sure we only map/unmap a font if the group is
		//   closed *and* has no font since hscroll/vscroll set opened to 0 temporarily.
		// MW-2013-08-23: [[ MeasureText ]] Update to use measuretext() method for
		//   better encapsulation.
		OXTRectangle t_font_metrics;
		t_font_metrics = measuretext(kOXTEmptyString, false);
		
		int32_t fascent;
		fascent = -t_font_metrics . y;
		
		grect.y += fascent;
		grect.height -= fascent;
	}
	if (flags & F_HSCROLLBAR)
		grect.height -= scrollbarwidth;
	if (flags & F_VSCROLLBAR)
		grect.width -= scrollbarwidth;
	if (flags & F_SHOW_BORDER)
		grect = OXTU_reduce_rect(grect, borderwidth);
	return grect;
}

void OXTGroup::computecrect()
{
	minrect.x = rect.x + leftmargin;
	minrect.y = rect.y + topmargin;
	minrect.width = minrect.height = 0;
	if (controls != NULL)
	{
		OXTControl *cptr = controls;
		do
		{
			if (cptr->getflag(F_VISIBLE))
			{
				if (minrect.width == 0)
					minrect = cptr->getrect();
				else
					minrect = OXTU_union_rect(cptr->getrect(), minrect);
			}
			cptr = cptr->next();
		}
		while (cptr != controls);
	}
}

bool OXTGroup::computeminrect(Boolean scrolling)
{
	OXTScrollMessagesWait t_wait;

	OXTRectangle oldrect = rect;
	OXTRectangle oldmin = minrect;
	if (!(flags & F_BOUNDING_RECT))
	{
		computecrect();
		minrect.x -= leftmargin;
		minrect.y -= topmargin;
		minrect.width += leftmargin + rightmargin;
		minrect.height += topmargin + bottommargin;
		if (flags & F_SHOW_BORDER)
			minrect = OXTU_reduce_rect(minrect, -borderwidth);
	}

	// MW-2011-10-03: [[ Layers ]] If the distance between the old content
	//   origin and new content origin has changed, notify the layer.
	// OXT-Beyond: Before the content is moved: it then takes its origin with it.
	if (layer_isscrolling())
	{
		if (oldmin . x != minrect . x || oldmin . y != minrect . y)
			layer_contentoriginchanged(oldmin . x - minrect . x, oldmin . y - minrect . y);
	}

	// MERG-2013-08-12: [[ ClipsToRect ]] If true group clips to the set rect rather than the rect of children
    if (getflag(F_LOCK_LOCATION) || m_clips_to_rect)
	{
		boundcontrols();
		if (scrolling && flags & F_BOUNDING_RECT)
		{
			OXTRectangle grect = getgrect();
			if (mx < grect.x)
				hscroll((mx - grect.x) >> 1, False);
			else
				if (mx > grect.x + grect.width)
					hscroll((mx - (grect.x + grect.width)) >> 1, False);
			if (my < grect.y)
				vscroll((my - grect.y) >> 1, False);
			else
				if (my > grect.y + grect.height)
					vscroll((my - (grect.y + grect.height)) >> 1, False);
		}
		resetscrollbars(False);
	}
	else
	{
		rect = minrect;
		if (flags & F_SHOW_NAME)
		{
			// MW-2012-03-16: [[ Bug ]] Make sure we have a font to use to
			//   calculate the label height.
			// MW-2013-08-22: [[ MeasureText ]] Update to use new object method.
			OXTRectangle t_font_metrics;
			t_font_metrics = measuretext(kOXTEmptyString, false);
			
			int32_t fheight;
			fheight = t_font_metrics . height;
			rect.y -= fheight - borderwidth;
			rect.height += fheight - borderwidth;
		}
		if (flags & F_HSCROLLBAR)
			rect.height += scrollbarwidth;
		if (flags & F_VSCROLLBAR)
			rect.width += scrollbarwidth;
		scrollx = scrolly = 0;
		setsbrects();
	}

	if (oldrect.x != rect.x || oldrect.y != rect.y
	        || oldrect.width != rect.width || oldrect.height != rect.height)
	{
		bool t_all;

		uint4 oldstate = state;
		if (scrolling)
			state |= CS_MOVE;
		if (!resizeparent())
		{
			// MW-2011-08-18: [[ Layers ]] Notify of rect change and invalidate.
			if (!layer_isscrolling())
			{
				layer_rectchanged(oldrect, true);
				t_all = true;
			}
			else
			{
				layer_rectchanged(oldrect, false);
				t_all = false;
			}
		}
		else
			t_all = true;
		state = oldstate;
		
		// IM-2016-09-27: [[ Bug 17779 ]] redrawselection handles if selected
		if (getselected())
		{
			getcard()->dirtyselection(oldrect);
			getcard()->dirtyselection(rect);
		}
		
		// IM-2015-12-16: [[ NativeLayer ]] The group rect has changed, so send geometry change notification.
		geometrychanged(getrect());
		
		return t_all;
	}
	else if ((flags & F_HSCROLLBAR || flags & F_VSCROLLBAR)
				&& (oldmin.x != minrect.x || oldmin.y != minrect.y
					|| oldmin.width != minrect.width
					|| oldmin.height != minrect.height))
	{
		// MW-2011-08-18: [[ Layers ]] Invalidate the whole object.
		layer_redrawall();
	}
	return false;
}

void OXTGroup::boundcontrols()
{
	if ((flags & F_HSCROLLBAR || flags & F_VSCROLLBAR)
	        && !(flags & F_BOUNDING_RECT))
	{
		int2 dx = minrect.x > rect.x ? minrect.x - rect.x : 0;
		int2 dy = minrect.y > rect.y ? minrect.y - rect.y : 0;
		if (dx != 0 || dy != 0)
		{
			OXTControl *cptr = controls;
			if (controls)
			{
				do
				{
					OXTRectangle trect = cptr->getrect();
					trect.x -= dx;
					trect.y -= dy;
					cptr->setrect(trect);
					// MM-2012-09-05: [[ Property Listener ]] Scrolling a group will effect the loc propeties of its children.
					cptr -> signallisteners(P_LOCATION);
					cptr = cptr->next();
				}
				while (cptr != controls);
			}
			minrect.x -= dx;
			minrect.y -= dy;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////
