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
   Seth Morrow (2026), Tom Perry (2026) and docmeth02 (2026); its Git
   history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "dispatch.h"
#include "menustate.h"

////////////////////////////////////////////////////////////////////////////////

// The object whose menu is open: it gets what the mouse and the keys do, wherever that is

void OXTDispatch::addmenu(OXTObject *target)
{
	menu = target->GetHandle();
	target->getcard()->ungrab();
}

void OXTDispatch::removemenu()
{
	//  menu->getstack()->mfocus(OXTInputGetMouseX(), OXTInputGetMouseY()); //disrupts card kfocus
	menu = nil;
}

void OXTDispatch::closemenus()
{
	OXTObject *t_menu = getmenu();
	if (t_menu != nil)
	{
		OXTObjectKeeper t_keeper(t_menu);
		t_menu->closemenu(True, True);
		
		// Closing the menu of a button leaves that the menu object while a
		// message about its menu is on its way, as scripts ask for the
		// menuButton in menuPick. Here nothing is the menu object any more.
		OXTMenusForgetMenuObject(t_menu);
	}
}

////////////////////////////////////////////////////////////////////////////////
