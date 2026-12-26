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

// What waits for its turn: what the user did while a script ran that does not let
// messages be sent, and what of it a script asks for or throws away

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "stack.h"
#include "util.h"
#include "graphics_util.h"
#include "osspec.h"

#include "globals.h"

#include "w32dc.h"
#include "eventqueue.h"
#include "mode.h"

void MCScreenDC::appendevent(MCEventnode *tptr)
{
	tptr->appendto(pendingevents);
}

void MCScreenDC::queueevent(const MSG& p_message, KeySym p_keysym)
{
	appendevent(new (nothrow) MCEventnode(p_message.hwnd, p_message.message, p_message.wParam, p_message.lParam,
	                                      p_keysym, MCmodifierstate, MCeventtime));
}

Boolean MCScreenDC::abortkey()
{
	if (MCabortscript)
		return True;
	if (!MCalarm)
		return False;
	MCalarm = False;
	MSG msg;
	Boolean abort = False;
	Boolean reset;
	while (PeekMessageA(&msg, NULL, WM_KEYDOWN, WM_KEYDOWN, PM_NOREMOVE))
		handle(0, False, True, abort, reset);
	if (pendingevents != NULL)
	{
		MCEventnode *tptr = pendingevents;
		do
		{
			// MW-2005-10-29: We should use tptr -> modifier here as opposed to direct
			//   GetAsyncKeyState, but unfortunately the stored modifierstate is also
			//   acquired directly, meaning it is (potentially) out of step with key
			//   presses
			if (tptr->msg == WM_KEYDOWN && (tptr->wParam == VK_CANCEL
			                                || (tptr->wParam == 190
			                                    && GetAsyncKeyState(VK_CONTROL)
			                                    & 0x8000)))
			{
				//_RPT0(_CRT_WARN, "Abort found in pending messages queue\n");
				abort = True;
				tptr->remove
				(pendingevents);
				delete tptr;
				if (pendingevents == NULL)
					break;
				tptr = pendingevents;
				continue;
			}
			tptr = (MCEventnode *)tptr->next();
		}
		while (tptr != pendingevents);
	}
	if (abort)
		if (MCallowinterrupts && !MCdefaultstackptr->cantabort())
		{
			//_RPT0(_CRT_WARN, "Abort caught as break\n");
			return True;
		}
		else
		{
			//_RPT0(_CRT_WARN, "Abort caught as interrupt\n");
			MCinterrupt = True;
		}
	return False;
}

Boolean MCScreenDC::getmouseclick(uint2 button, Boolean& r_abort)
{
	if (!MCModeMakeLocalWindows())
	{
		r_abort = wait(0.0, False, True);
		if (r_abort)
			return False;
		return MCEventQueueGetMouseClick(button);
	}
	
	Boolean abort, reset;
	MSG msg;
	
	// MW-2008-03-19: [[ Bug 6124 ]] Make sure we reset the r_abort variable to
	//   false by default.
	r_abort = False;
	
	while (PeekMessageA(&msg, NULL, WM_MOUSEFIRST, WM_MOUSELAST, PM_NOREMOVE))
	{
		handle(0, False, True, abort, reset);
		if (abort)
		{
			r_abort = True;
			return False;
		}
	}
	MCEventnode *tptr = pendingevents;
	MCEventnode *pressptr = NULL;
	MCEventnode *releaseptr = NULL;
	uint2 b;
	if (pendingevents != NULL)
		do
		{
			if (button == 0
			        && (tptr->msg == WM_LBUTTONDOWN || tptr->msg == WM_MBUTTONDOWN
			            || tptr->msg == WM_RBUTTONDOWN || tptr->msg == WM_LBUTTONDBLCLK
			            || tptr->msg == WM_MBUTTONDBLCLK
			            || tptr->msg == WM_RBUTTONDBLCLK)
			        || (button == 1
			            && (tptr->msg == WM_LBUTTONDOWN||tptr->msg == WM_LBUTTONDBLCLK))
			        || (button == 2 && (tptr->msg == WM_MBUTTONDOWN
			                            || tptr->msg == WM_MBUTTONDBLCLK))
			        || (button == 3 && (tptr->msg == WM_RBUTTONDOWN
			                            || tptr->msg == WM_RBUTTONDBLCLK)))
			{
				switch (tptr->msg)
				{
				case WM_MBUTTONDOWN:
				case WM_MBUTTONDBLCLK:
					b = 2;
					break;
				case WM_RBUTTONDOWN:
				case WM_RBUTTONDBLCLK:
					b = 3;
					break;
				default:
					b = 1;
					break;
				}
				pressptr = tptr;
				MCbuttonstate |= 1L << (b - 1);
				tptr = (MCEventnode *)tptr->next();
				break;
			}
			tptr = (MCEventnode *)tptr->next();
		}
		while (tptr != pendingevents);
	Boolean value = False;
	if (tptr != pendingevents)
		do
		{
			if (button == 0
			        && (tptr->msg == WM_LBUTTONUP || tptr->msg == WM_MBUTTONUP
			            || tptr->msg == WM_RBUTTONUP)
			        || button == 1 && tptr->msg == WM_LBUTTONUP
			        || button == 2 && tptr->msg == WM_MBUTTONUP
			        || button == 3 && tptr->msg == WM_RBUTTONUP)
			{
				switch (tptr->msg)
				{
				case WM_MBUTTONUP:
					b = 2;
					break;
				case WM_RBUTTONUP:
					b = 3;
					break;
				default:
					b = 1;
					break;
				}
				MCbuttonstate &= ~(1L << (b - 1));

				MCPoint t_clickloc;
				t_clickloc = MCPointMake(LOWORD(tptr->lParam), HIWORD(tptr->lParam));

				// IM-2014-01-28: [[ HiDPI ]] Convert screen to logical coords
				t_clickloc = MCscreen->screentologicalpoint(t_clickloc);

				MCscreen->setclickloc(MCmousestackptr, t_clickloc);
				releaseptr = tptr;
				break;
			}
			tptr = (MCEventnode *)tptr->next();
		}
		while (tptr != pendingevents);
	if (pressptr != NULL && releaseptr != NULL)
		value = True;
	else
		pressptr = releaseptr = NULL;
	if (pressptr != NULL)
	{
		tptr = (MCEventnode *)pressptr->remove
		       (pendingevents);
		delete tptr;
	}
	if (releaseptr != NULL)
	{
		tptr = (MCEventnode *)releaseptr->remove
		       (pendingevents);
		delete tptr;
	}
	return value;
}

void MCScreenDC::flushevents(uint2 e)
{
	static UINT event_types[FE_LAST] = { 0, WM_LBUTTONDOWN, WM_LBUTTONUP,
	                                     WM_KEYDOWN, WM_KEYUP, 0, 0,
	                                     WM_SETFOCUS, 0, 0 };
	Boolean abort, reset;
	MSG msg;
	while (PeekMessageA(&msg, NULL, 0, 0, PM_NOREMOVE))
		handle(0, False, True, abort, reset);
	if (pendingevents != NULL)
	{
		MCEventnode *tptr = pendingevents;
		Boolean done;
		do
		{
			done = True;
			if (e == FE_ALL || event_types[e] == tptr->msg
			        || e == FE_KEYDOWN && tptr->msg == WM_CHAR
			        || e == FE_MOUSEDOWN && (tptr->msg == WM_MBUTTONDOWN
			                                 || tptr->msg == WM_RBUTTONDOWN
			                                 || tptr->msg == WM_LBUTTONDBLCLK
			                                 || tptr->msg == WM_MBUTTONDBLCLK
			                                 || tptr->msg == WM_RBUTTONDBLCLK)
			        || e == FE_MOUSEUP && (tptr->msg == WM_MBUTTONUP
			                               || tptr->msg == WM_RBUTTONUP))
			{
				tptr->remove
				(pendingevents);
				delete tptr;
				if (pendingevents == NULL)
					break;
				tptr = pendingevents;
				done = False;
			}
			else
				tptr = (MCEventnode *)tptr->next();
		}
		while (!done || tptr != pendingevents);
	}
}
