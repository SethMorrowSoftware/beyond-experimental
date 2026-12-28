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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "cardlst.h"
#include "currentstacks.h"
#include "cursors.h"
#include "engine-settings.h"
#include "exec.h"
#include "inputstate.h"
#include "interface-settings.h"
#include "lockmessages.h"
#include "mcerror.h"
#include "menustate.h"
#include "messagepath.h"
#include "redraw.h"
#include "scriptflow.h"
#include "sellst.h"
#include "stack.h"
#include "uidc.h"
#include "uncaughterror.h"

#include "saveprops.h"

////////////////////////////////////////////////////////////////////////////////

void MCU_resetprops(Boolean update)
{
	if (update)
	{
		if (MCCursorsEndScript())
		{
			if (MCInputGetMouseStack() != nil)
				MCInputGetMouseStack()->resetcursor(True);
			else
				MCDefaultStackGet()->resetcursor(True);
		}
		
		// MW-2011-08-18: [[ Redraw ]] Update to use redraw.
		MCRedrawForceUnlockScreen();

		if (MCMenusAreLocked())
		{
			MCscreen->updatemenubar(True);
			MCMenusSetLocked(false);
		}
		if (MCInputIsDragging())
		{
			MCInputSetDragging(false);
			MCSelectedObjectsRedraw();
		}
	}
	MCErrorsLocked::SetCount(0);
	MCErrorDialogsSetLocked(false);
	MCMessagesSetLocked(false);
	MCRecentCardsSetLocked(false);
	MCscreen->setlockmoves(False);
	MCErrorDialogsSetReceiver(nil);
	MCEngineSetIsInterrupted(false);
	MCInterfaceChangeDragSpeed(0);
	MCMessagePathSetDynamicCard(nil);
	MCMessagePathEndDynamic();
	MCExitToTop::SetAsked(false);
    
    // The clipboard lock is counted and needs to be balanced
    MCPasteboardUnlockClipboardFully();
}

void MCU_saveprops(MCSaveprops &sp)
{
	sp.watchcursor = MCCursorsIsWatch();
	MCCursorsSetWatch(false);
	// MW-2011-08-18: [[ Redraw ]] Update to use redraw.
	MCRedrawSaveLockScreen(sp.lockscreen);
	sp.errorlock = MCErrorsLocked::Count();
	sp.errorlockptr = MCErrorDialogsGetReceiver();
	sp.lockerrors = MCErrorDialogsAreLocked();
	sp.lockmessages = MCMessagesAreLocked();
	sp.lockmoves = MCscreen->getlockmoves();
	sp.lockrecent = MCRecentCardsIsLocked();
	sp.interrupt = MCEngineIsInterrupted();
	sp.dragspeed = MCInterfaceRateSettings() . drag_speed;
	sp.dynamiccard = MCMessagePathGetDynamicCard();
	sp.errorptr = MCErrorsGetObject();
	sp.exitall = MCExitToTop::IsAsked();
}

void MCU_restoreprops(MCSaveprops &sp)
{
	MCCursorsSetWatch(sp.watchcursor);
	// MW-2011-08-18: [[ Redraw ]] Update to use redraw.
	MCRedrawRestoreLockScreen(sp.lockscreen);
	MCErrorsLocked::SetCount(sp.errorlock);
	MCErrorDialogsSetReceiver(sp.errorlockptr);
	MCErrorDialogsSetLocked(sp.lockerrors);
	MCMessagesSetLocked(sp.lockmessages);
	MCscreen->setlockmoves(sp.lockmoves);
	MCRecentCardsSetLocked(sp.lockrecent);
	MCEngineSetIsInterrupted(sp.interrupt);
	MCInterfaceChangeDragSpeed(sp.dragspeed);
	MCMessagePathSetDynamicCard(sp.dynamiccard.IsValid() ? sp.dynamiccard.Get() : nil);
	MCErrorsSetObject(sp.errorptr);
	MCExitToTop::SetAsked(sp.exitall);
}

////////////////////////////////////////////////////////////////////////////////
