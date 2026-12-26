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

// The mouse: where it is, which of its buttons are down, and the messages of Windows
// about it

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"
#include "stack.h"
#include "card.h"
#include "util.h"
#include "graphics_util.h"
#include "debug.h"
#include "osspec.h"

#include "globals.h"

#include "w32dc.h"

#define LEAVE_CHECK_INTERVAL 500

Boolean tripleclick;

Boolean MCScreenDC::istripleclick()
{
	return tripleclick;
}

void MCScreenDC::platform_querymouse(int2 &x, int2 &y)
{
	POINT p;
	if (GetCursorPos(&p))
	{
		MCPoint t_loc;
		t_loc = MCPointMake(p.x, p.y);

		// IM-2014-01-28: [[ HiDPI ]] Convert screen to logical coords
		t_loc = screentologicalpoint(t_loc);

		x = t_loc.x;
		y = t_loc.y;
	}
}

void MCScreenDC::platform_setmouse(int2 x, int2 y)
{
	MCPoint t_loc;
	t_loc = MCPointMake(x, y);

	// IM-2014-01-28: [[ HiDPI ]] Convert logical to screen coords
	t_loc = logicaltoscreenpoint(t_loc);

	SetCursorPos(t_loc.x, t_loc.y);
}

Boolean MCScreenDC::getmouse(uint2 button, Boolean& r_abort)
{
	static real8 lasttime;
	real8 newtime = clocktime();
	real8 sr = (real8)9.0 / 1000.0;
	if ((newtime - lasttime) < sr)
	{
		r_abort = MCscreen->wait(sr, False, False);
		if (r_abort)
			return False;
	}
	else
		r_abort = False;
	lasttime = newtime;
	switch (button)
	{
	case 1:
		if (GetSystemMetrics(SM_SWAPBUTTON))
			return (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
		else
			return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	case 2:
		return (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;
	case 3:
		if (GetSystemMetrics(SM_SWAPBUTTON))
			return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
		else
			return (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
	default:
		return ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_MBUTTON)
		         | GetAsyncKeyState(VK_RBUTTON)) & 0x8000) != 0;
	}
}

////////////////////////////////////////////////////////////////////////////////

void CALLBACK mouseproc(UINT id, UINT msg, DWORD_PTR user, DWORD_PTR dw1, DWORD_PTR dw2)
{
	MCScreenDC *pms = (MCScreenDC *)MCscreen;
	pms->setmousetimer(0);
	PostMessageA(pms->getinvisiblewindow(), WM_APP, 0, 0);
}

// Looks again in a while whether the mouse is still in the window (HandleLeaveCheck)
void MCScreenDC::startleavecheck(void)
{
	setmousetimer(timeSetEvent(LEAVE_CHECK_INTERVAL, 100,
	                           mouseproc, 0, TIME_ONESHOT));
}

// Where in the window the mouse was at the message
static MCPoint mouse_loc(const MSG& p_message)
{
	// IM-2014-01-28: [[ HiDPI ]] Convert screen to logical coords
	return MCscreen->screentologicalpoint(MCPointMake(LOWORD(p_message.lParam), HIWORD(p_message.lParam)));
}

// It is over a part of a window: which cursor is it to have?
bool MCScreenDC::HandleSetCursor(const MSG& p_message)
{
	if (m_event.live && !isgrabbed() && LOWORD(p_message.lParam) != HTCLIENT)
		return false;

	MCStack *omousestack = MCmousestackptr;
	MCWindowsDrawable t_window(p_message.hwnd);
	MCmousestackptr = MCdispatcher->findstackd(&t_window);
	if (MCmousestackptr)
	{
		MCmousestackptr->resetcursor(True);
		if (getmousetimer() == 0)
			startleavecheck();
	}
	if (!MCmousestackptr.IsBoundTo(omousestack))
	{
		if (omousestack != NULL && omousestack != MCtracestackptr)
			omousestack->munfocus();
		if (MCmousestackptr && MCmousestackptr != MCtracestackptr)
			MCmousestackptr->enter();
	}
	return true;
}

// Another window gets what the mouse does from now on
void MCScreenDC::HandleCaptureChanged(const MSG& p_message)
{
	if (!m_event.live || !isgrabbed())
		return;

	MCWindowsDrawable t_window(p_message.hwnd);
	MCStack *sptr = MCdispatcher->findstackd(&t_window);
	if (sptr != NULL)
	{
		if (m_mouse.lastdown != 0)
			sptr->mup(m_mouse.lastdown, false);
		Boolean oldlock = MClockmessages;
		MClockmessages = True;
		sptr->kdown(MCSTR("\x1B"), XK_Escape);
		sptr->kup(MCSTR("\x1B"), XK_Escape);
		MClockmessages = oldlock;
		sptr->munfocus();
		setgrabbed(False);
		m_event.handled = True;
	}
	m_mouse.capturehwnd = NULL;
}

// Windows has a menu or a message of its own to show, so an open menu closes
void MCScreenDC::HandleCancelMode(const MSG& p_message)
{
	if (!isgrabbed())
		return;

	MCWindowsDrawable t_window(p_message.hwnd);
	Boolean oldlock = MClockmessages;
	MClockmessages = True;
	MCdispatcher->wkdown(&t_window, MCSTR("\x1B"), XK_Escape);
	MCdispatcher->wkup(&t_window, MCSTR("\x1B"), XK_Escape);
	MClockmessages = oldlock;
	m_event.handled = True;
	setgrabbed(False);
	MCmousex = MCmousey = -1; // prevent button msg from reopening menu
	MCdispatcher->wmfocus(&t_window, MCmousex, MCmousey);
}

bool MCScreenDC::HandleMouseMove(const MSG& p_message)
{
	bool t_in_title_bar;
	t_in_title_bar = p_message.message == WM_NCMOUSEMOVE;

	MCPoint t_mouseloc;
	t_mouseloc = mouse_loc(p_message);

	// IM-2013-09-23: [[ FullscreenMode ]] Update mouseloc with MCscreen getters & setters
	MCStack *t_old_mousestack;
	MCPoint t_old_mouseloc;
	MCscreen->getmouseloc(t_old_mousestack, t_old_mouseloc);
	if (t_old_mouseloc.x == t_mouseloc.x && t_old_mouseloc.y == t_mouseloc.y)
		return !t_in_title_bar;

	MCscreen->setmouseloc(t_old_mousestack, t_mouseloc);
	if (!m_event.dispatch)
	{
		queueevent(p_message);
		return !t_in_title_bar;
	}

	MCWindowsDrawable t_window(p_message.hwnd);
	if (!t_in_title_bar)
		MCscreen->setmouseloc(MCdispatcher->findstackd(&t_window), t_mouseloc);
	if (MCWindowsIsTraceWindow(p_message.hwnd))
		return !t_in_title_bar;

	if (t_old_mousestack != NULL && !MCmousestackptr.IsBoundTo(t_old_mousestack))
		t_old_mousestack->munfocus();
	if (!t_in_title_bar)
	{
		MCPoint t_clickloc;
		MCStack *t_stackptr;
		MCscreen->getclickloc(t_stackptr, t_clickloc);

		MCdispatcher->wmfocus(&t_window, t_mouseloc.x, t_mouseloc.y);
		if (m_mouse.capturehwnd != NULL && MCbuttonstate != 0 && !m_mouse.dragclick && (MCU_abs(t_mouseloc.x - t_clickloc.x) >= MCdragdelta || MCU_abs(t_mouseloc.y - t_clickloc.y) >= MCdragdelta))
		{
			m_mouse.dragclick = True;
			MCdispatcher -> wmdrag(&t_window);
		}
	}
	else
		if (MCmousestackptr)
			MCmousestackptr->munfocus();
	m_event.handled = True;
	return !t_in_title_bar;
}

// Whether the mouse is still in the window that it was in (every half a second)
void MCScreenDC::HandleLeaveCheck(void)
{
	if (MCmousestackptr && MCdispatcher->getmenu() == NULL)
	{
		// IM-2014-04-17: [[ Bug 12227 ]] Convert logical stack rect to screen coords when testing for mouse intersection
		// IM-2014-08-01: [[ Bug 13058 ]] Use stack view rect to get logical window rect
		MCRectangle t_rect;
		t_rect = logicaltoscreenrect(MCmousestackptr->view_getrect());

		POINT p;
		if (!GetCursorPos(&p)
		        || !MCU_point_in_rect(t_rect,
		                              (int2)p.x, (int2)p.y))
		{
			if (MCmousestackptr != MCtracestackptr)
				MCmousestackptr->munfocus();
		}
		else
			startleavecheck();
	}
	m_event.handled = True;
}

void MCScreenDC::HandleTimer(void)
{
	m_event.handled = True;
	if (MCmousestackptr && MCdispatcher->getmenu() == NULL)
	{
		int2 x, y;
		querymouse(x, y);
		MCRectangle rect;
		if (getwindowgeometry(MCmousestackptr->getw(), rect)
		        && m_mouse.capturehwnd == NULL && !getgrabbed()
		        && !MCU_point_in_rect(rect, x, y))
		{
			MCmousestackptr->munfocus();
			MCmousestackptr = nil;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////

void MCScreenDC::HandleButton(const MSG& p_message)
{
	uint2 button;
	bool down;
	switch (p_message.message)
	{
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
	case WM_LBUTTONUP:
		button = 1;
		down = p_message.message != WM_LBUTTONUP;
		break;
	case WM_MBUTTONDOWN:
	case WM_MBUTTONDBLCLK:
	case WM_MBUTTONUP:
		button = 2;
		down = p_message.message != WM_MBUTTONUP;
		break;
	default:
		button = 3;
		down = p_message.message != WM_RBUTTONUP;
		break;
	}

	if (!down)
	{
		if (m_event.live && !isgrabbed())
		{
			ReleaseCapture();
			m_mouse.capturehwnd = NULL;
		}
		MCbuttonstate &= ~(1L << (button - 1));
		m_mouse.lastdown = 0;
	}
	else
	{
		if (m_event.live && !isgrabbed())
		{
			SetCapture(p_message.hwnd);
			m_mouse.capturehwnd = p_message.hwnd;
			m_mouse.lastdown = button;
		}
		MCbuttonstate |= 1L << (button - 1);
		if (p_message.message == WM_LBUTTONDBLCLK || p_message.message == WM_MBUTTONDBLCLK
		        || p_message.message == WM_RBUTTONDBLCLK)
			m_mouse.doubledown = True;
	}

	if (!m_event.dispatch)
	{
		queueevent(p_message);
		return;
	}

	if (!MCWindowsIsTraceWindow(p_message.hwnd))
	{
		MCWindowsDrawable t_window(p_message.hwnd);
		if (down && m_mouse.doubledown)
			MCdispatcher->wdoubledown(&t_window, button);
		else if (down)
		{
			MCPoint t_mouseloc;
			t_mouseloc = mouse_loc(p_message);
			if (m_mouse.doubleclick && MCeventtime - m_mouse.clicktime < MCdoubletime
			        && MCU_abs(MCclicklocx - t_mouseloc.x) < MCdoubledelta
			        && MCU_abs(MCclicklocy - t_mouseloc.y) < MCdoubledelta)
				tripleclick = True;
			else
				tripleclick = False;
			m_mouse.doubleclick = False;
			// IM-2013-09-23: [[ FullscreenMode ]] Update clickloc with MCscreen getters & setters
			MCscreen->setclickloc(MCmousestackptr, t_mouseloc);
			m_mouse.dragclick = False;
			MCdispatcher->wmfocus(&t_window, t_mouseloc.x, t_mouseloc.y);
			MCdispatcher->wmdown(&t_window, button);
		}
		else if (m_mouse.doubledown)
		{
			m_mouse.doubledown = False;
			m_mouse.doubleclick = True;
			m_mouse.clicktime = MCeventtime;
			MCdispatcher->wdoubleup(&t_window, button);
		}
		else
			MCdispatcher->wmup(&t_window, button);
	}
	m_event.handled = m_event.reset = True;
}

void MCScreenDC::HandleWheel(const MSG& p_message)
{
	if (!MCmousestackptr)
		return;

	MCObject *mfocused = MCmousestackptr->getcard()->getmfocused();
	if (mfocused == NULL)
		mfocused = MCmousestackptr -> getcard();
	if (mfocused == NULL)
		return;

	int4 val = (short)HIWORD(p_message.wParam);
	if (p_message.message == WM_MOUSEWHEEL)
	{
		if (val < 0)
			mfocused->kdown(kMCEmptyString, XK_WheelUp);
		else
			mfocused->kdown(kMCEmptyString, XK_WheelDown);
	}
	else
	{
		if (val < 0)
			mfocused->kdown(kMCEmptyString, XK_WheelLeft);
		else
			mfocused->kdown(kMCEmptyString, XK_WheelRight);
	}
}
