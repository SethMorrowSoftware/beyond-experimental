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
#include "group.h"
#include "inputstate.h"
#include "oxtcontrol.h"
#include "objptr.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// Which control has the keyboard, and which one the pointer is over: a card and a group know it of
// what is on them

OXTControlHandle OXTControl::focused;

OXTControl *OXTCard::getkfocused()
{
	if (kfocused == NULL)
		return NULL;
	OXTControl *cptr = kfocused->getref();
	while (cptr != NULL && cptr->gettype() == CT_GROUP)
	{
		OXTGroup *gptr = (OXTGroup *)cptr;
		cptr = gptr->getkfocused();
	}
	return cptr;
}

OXTControl *OXTCard::getmfocused()
{
	if (mfocused == NULL)
		return NULL;
	OXTControl *cptr = mfocused->getref();
	while (cptr != NULL && cptr->gettype() == CT_GROUP)
	{
		OXTGroup *gptr = (OXTGroup *)cptr;
		cptr = gptr->getmfocused();
	}
	return cptr;
}

OXTControl *OXTGroup::getkfocused()
{
	return kfocused;
}

OXTControl *OXTGroup::getmfocused()
{
	return mfocused;
}

////////////////////////////////////////////////////////////////////////////////

// OK-2009-01-19: Created to ensure OXTMouseControl::eval behaves the same as OXTProperty::eval where the property
// is a property of the mouseControl. Will return NULL if no mouseControl exists.
OXTControl *OXTCard::getmousecontrol(void)
{
	if (OXTInputGetMouseStack() == nil)
		return nil;

	OXTControl *t_focused;
	t_focused = OXTInputGetMouseStack() -> getcard() -> getmfocused();

	if (t_focused != NULL)
		return t_focused;

	// OK-2008-12-11: [[Bug 7259]] - If focus has just been moved from an ungrouped control
	// to a grouped one, the mouseMove message will be sent before the card has had a chance
	// to update its mfocused member. This means that OXTCard::getmfocused() will return null
	// even though the mouse is over the grouped control.
	t_focused = OXTControl::getfocused();
	if (t_focused != NULL && t_focused -> getcard() == OXTInputGetMouseStack() -> getcard())
		return t_focused;

	return NULL;
}

////////////////////////////////////////////////////////////////////////////////
