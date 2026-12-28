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
   Seth Morrow (2026), Emily-Elizabeth Howard (2026) and Tom Perry (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "interface-settings.h"
#include "object.h"
#include "player.h"
#include "stack.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// Where an object is, and whether it is shown

const MCRectangle& MCObject::getrect(void) const
{
	return rect;
}

void MCObject::setrect(const MCRectangle &p_rect)
{
	applyrect(p_rect);
	
	geometrychanged(getrect());
}

bool MCObject::isvisible(bool p_effective)
{
	if (!getflag(F_VISIBLE))
		return false;
	
	if (p_effective && parent && parent->gettype() == CT_GROUP)
		return parent->isvisible(true);
	
	return true;
}

bool MCObject::showinvisible()
{
	MCStackHandle t_stack = getstack();
	
	if (!t_stack)
		return false;
	
	return t_stack->geteffectiveshowinvisibleobjects();
}

////////////////////////////////////////////////////////////////////////////////

// (Whether the objects of a stack that are not visible are shown nevertheless)
MCStackObjectVisibility MCStack::gethiddenobjectvisibility()
{
	return m_hidden_object_visibility;
}

void MCStack::sethiddenobjectvisibility(MCStackObjectVisibility p_visibility)
{
	bool t_visible = showinvisible();
	
	m_hidden_object_visibility = p_visibility;
	
	if (t_visible != showinvisible())
	{
		// Visibility of objects has changed so redraw the stack.
		dirtyall();
	}
}

bool MCStack::geteffectiveshowinvisibleobjects()
{
	switch (gethiddenobjectvisibility())
	{
		case kMCStackObjectVisibilityDefault:
			return MCInterfaceControlSettings() . show_invisibles;
			
		case kMCStackObjectVisibilityShow:
			return true;
			
		case kMCStackObjectVisibilityHide:
			return false;

		default:
			MCUnreachable();
			return false;
	}
}

// The part of a player inside its border
MCRectangle MCPlayer::getactiverect(void)
{
	return MCU_reduce_rect(getrect(), getflag(F_SHOW_BORDER) ? borderwidth : 0);
}

////////////////////////////////////////////////////////////////////////////////

// Whether an object has a color of its own of this kind, and which of its colors it is
Boolean MCObject::getcindex(uint2 di, uint2 &i)
{
	i = 0;
	uint2 j = DF_FORE_COLOR;
	while (di--)
	{
		if (dflags & j)
			i++;
		j <<= 1;
	}
	if (dflags & j)
		return True;
	else
		return False;
}
