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
#include "oxterror.h"
#include "menustate.h"
#include "messagepath.h"
#include "redraw.h"
#include "scriptflow.h"
#include "sellst.h"
#include "stack.h"
#include "uidc.h"

#include "saveprops.h"

////////////////////////////////////////////////////////////////////////////////

void OXTU_resetprops(Boolean update)
{
	if (update)
	{
		if (OXTCursorsEndScript())
		{
			if (OXTInputGetMouseStack() != nil)
				OXTInputGetMouseStack()->resetcursor(True);
			else
				OXTDefaultStackGet()->resetcursor(True);
		}
		
		// MW-2011-08-18: [[ Redraw ]] Update to use redraw.
		OXTRedrawForceUnlockScreen();

		if (OXTMenusAreLocked())
		{
			OXTscreen->updatemenubar(True);
			OXTMenusSetLocked(false);
		}
		if (OXTInputIsDragging())
		{
			OXTInputSetDragging(false);
			OXTSelectedObjectsRedraw();
		}
	}
	OXTErrorsLocked::SetCount(0);
	OXTErrorDialogsSetLocked(false);
	OXTMessagesSetLocked(false);
	OXTRecentCardsSetLocked(false);
	OXTscreen->setlockmoves(False);
	OXTErrorDialogsSetReceiver(nil);
	OXTEngineSetIsInterrupted(false);
	OXTInterfaceChangeDragSpeed(0);
	OXTMessagePathSetDynamicCard(nil);
	OXTMessagePathEndDynamic();
	OXTExitToTop::SetAsked(false);
    
    // The clipboard lock is counted and needs to be balanced
    OXTPasteboardUnlockClipboardFully();
}

void OXTU_saveprops(OXTSaveprops &sp)
{
	sp.watchcursor = OXTCursorsIsWatch();
	OXTCursorsSetWatch(false);
	// MW-2011-08-18: [[ Redraw ]] Update to use redraw.
	OXTRedrawSaveLockScreen(sp.lockscreen);
	sp.errorlock = OXTErrorsLocked::Count();
	sp.errorlockptr = OXTErrorDialogsGetReceiver();
	sp.lockerrors = OXTErrorDialogsAreLocked();
	sp.lockmessages = OXTMessagesAreLocked();
	sp.lockmoves = OXTscreen->getlockmoves();
	sp.lockrecent = OXTRecentCardsIsLocked();
	sp.interrupt = OXTEngineIsInterrupted();
	sp.dragspeed = OXTInterfaceRateSettings() . drag_speed;
	sp.dynamiccard = OXTMessagePathGetDynamicCard();
	sp.errorptr = OXTErrorsGetObject();
	sp.exitall = OXTExitToTop::IsAsked();
}

void OXTU_restoreprops(OXTSaveprops &sp)
{
	OXTCursorsSetWatch(sp.watchcursor);
	// MW-2011-08-18: [[ Redraw ]] Update to use redraw.
	OXTRedrawRestoreLockScreen(sp.lockscreen);
	OXTErrorsLocked::SetCount(sp.errorlock);
	OXTErrorDialogsSetReceiver(sp.errorlockptr);
	OXTErrorDialogsSetLocked(sp.lockerrors);
	OXTMessagesSetLocked(sp.lockmessages);
	OXTscreen->setlockmoves(sp.lockmoves);
	OXTRecentCardsSetLocked(sp.lockrecent);
	OXTEngineSetIsInterrupted(sp.interrupt);
	OXTInterfaceChangeDragSpeed(sp.dragspeed);
	OXTMessagePathSetDynamicCard(sp.dynamiccard.IsValid() ? sp.dynamiccard.Get() : nil);
	OXTErrorsSetObject(sp.errorptr);
	OXTExitToTop::SetAsked(sp.exitall);
}

////////////////////////////////////////////////////////////////////////////////
