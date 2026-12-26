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

#include "dispatch.h"
#include "stack.h"
#include "image.h"
#include "util.h"
#include "date.h"
#include "param.h"

#include "vclip.h"
#include "globals.h"
#include "inputstate.h"
#include "engine-settings.h"
#include "notify.h"
#include "osspec.h"

#include "w32dc.h"
#include "eventqueue.h"
#include "mode.h"
#include "redraw.h"

#include "meta.h"

#include <strsafe.h>
#include "resolution.h"

// Used to be in w32defs.h, but only used by MCScreenDC::boundrect.
#define WM_TITLE_HEIGHT 16

extern "C"
{
#define COMPILE_MULTIMON_STUBS  1
#include <multimon.h>
};

////////////////////////////////////////////////////////////////////////////////

extern bool MCWin32GetMonitorPixelScale(HMONITOR p_monitor, MCGFloat &r_pixel_scale);

static inline MCRectangle MCRectangleFromWin32RECT(const RECT &p_rect)
{
	return MCRectangleMake(p_rect.left, p_rect.top, p_rect.right - p_rect.left, p_rect.bottom - p_rect.top);
}

////////////////////////////////////////////////////////////////////////////////

typedef struct
{
	MCDisplay *displays;
	uint32_t display_count;
	uint32_t index;
} MCWin32GetDisplaysContext;

static BOOL CALLBACK CountMonitorsCallback(HMONITOR p_monitor, HDC p_monitor_dc, LPRECT p_rect, LPARAM p_data)
{
	*(uint32_t *)p_data += 1;
	return TRUE;
}

// IM-2014-01-28: [[ HiDPI ]] Set MCDisplay fields directly in monitor enumeration callback
static BOOL CALLBACK DescribeMonitorsCallback(HMONITOR p_monitor, HDC p_monitor_dc, LPRECT p_rect, LPARAM p_data)
{
	MCWin32GetDisplaysContext *t_context;
	t_context = (MCWin32GetDisplaysContext*)(p_data);

	MONITORINFO t_info;
	t_info.cbSize = sizeof(MONITORINFO);

	if (GetMonitorInfo(p_monitor, &t_info))
	{
		uint32_t t_index;
		if (t_info.dwFlags & MONITORINFOF_PRIMARY)
			t_index = 0;
		else
			t_index = t_context->index++;

		if (t_index <= t_context->display_count)
		{
			t_context->displays[t_index].index = t_index;

			// IM-2014-01-28: [[ HiDPI ]] Get the pixel scale for each display
			if (!MCWin32GetMonitorPixelScale(p_monitor, t_context->displays[t_index].pixel_scale))
				t_context->displays[t_index].pixel_scale = 1.0;

			MCRectangle t_viewport, t_workarea;
			t_viewport = MCRectangleFromWin32RECT(t_info.rcMonitor);
			t_workarea = MCRectangleFromWin32RECT(t_info.rcWork);

			// IM-2014-01-28: [[ HiDPI ]] Convert screen to logical coords
			t_context->displays[t_index].viewport = MCscreen->screentologicalrect(t_viewport);
			t_context->displays[t_index].workarea = MCscreen->screentologicalrect(t_workarea);
		}
	}

	return TRUE;
}

// IM-2014-01-28: [[ HiDPI ]] Refactored to handle display info caching in MCUIDC superclass
bool MCScreenDC::platform_getdisplays(bool p_effective, MCDisplay *&r_displays, uint32_t &r_count)
{
	bool t_success;
	t_success = true;

	MCDisplay *t_displays;
	t_displays = nil;

	uint32_t t_display_count;
	t_display_count = 0;

	t_success = EnumDisplayMonitors(NULL, NULL, CountMonitorsCallback, (LPARAM)&t_display_count);
	
	if (t_success)
		t_success = MCMemoryNewArray(t_display_count, t_displays);

	if (t_success)
	{
		// IM-2014-01-28: [[ HiDPI ]] Removed intermediary MONITORINFO array. Now using context info to fill MCDisplay array directly.
		MCWin32GetDisplaysContext t_context;
		t_context.displays = t_displays;
		t_context.display_count = t_display_count;
		t_context.index = 1;

		t_success = EnumDisplayMonitors(NULL, NULL, DescribeMonitorsCallback, (LPARAM)&t_context);
	}

	if (!t_success)
	{
		MCMemoryDeleteArray(t_displays);
		t_displays = nil;

		t_success = MCMemoryNew(t_displays);
		t_display_count = 1;

		if (t_success)
		{
			RECT r;
			SystemParametersInfoA(SPI_GETWORKAREA, 0, &r, 0);
			t_displays->index = 0;
			t_displays->pixel_scale = 1.0;
			t_displays->viewport = MCRectangleMake(0, 0, platform_getwidth(), platform_getheight());

			MCRectangle t_workarea;
			t_workarea = MCRectangleFromWin32RECT(r);

			// IM-2014-01-28: [[ HiDPI ]] Convert screen to logical coords
			t_displays->workarea = screentologicalrect(t_workarea);
		}
	}

	if (t_success)
	{
		if (taskbarhidden)
			for(uint32_t i = 0; i < t_display_count; i++)
				t_displays[i].workarea = t_displays[i].viewport;

		r_displays = t_displays;
		r_count = t_display_count;
	}
	else
		MCMemoryDeleteArray(t_displays);

	return t_success;
}

// IM-2014-01-29: [[ HiDPI ]] We receive notification of desktop changes on Windows, so can safely cache display info
bool MCScreenDC::platform_displayinfocacheable(void)
{
	return true;
}

////////////////////////////////////////////////////////////////////////////////

void MCScreenDC::platform_boundrect(MCRectangle &rect, Boolean title, Window_mode m, Boolean resizable)
{
	MCRectangle srect;

	if (m >= WM_MODAL)
	{
		const MCDisplay *t_display;
		t_display = getnearestdisplay(rect);
		srect = t_display -> workarea;
	}
	else
		srect = MCwbr;

	// IM-2014-01-28: [[ HiDPI ]] Don't scale to screen coords here
	/* CODE REMOVED */

	// TODO - This section needs to be revised as using a hardcoded titlebar size will give the wrong results

	if (rect.x < srect.x)
		rect.x = srect.x;
	else if (rect.x + rect.width > srect.x + srect.width)
		rect.x = MCU_max(srect.x, srect.x + srect.width - rect.width);
	int2 top = title ? WM_TITLE_HEIGHT : 0;
	srect.y += top;
	srect.height -= top;
	if (rect.y < srect.y)
		rect.y = srect.y;
	else if (rect.y + rect.height > srect.y + srect.height)
		rect.y = MCU_max(srect.y, srect.y + srect.height - rect.height);
}

void MCScreenDC::expose()
{
	MSG msg;
	while (PeekMessageW(&msg, NULL, WM_PAINT, WM_PAINT, PM_REMOVE))
		DispatchMessageW(&msg);
}

void MCScreenDC::addmessage(MCObject *optr, MCNameRef name, real8 time, MCParameter *params)
{
	WaitForSingleObject(mutex, 1000);
	MCUIDC::addmessage(optr, name, time, params);
	ReleaseMutex(mutex);
	PostMessageA(invisiblehwnd, WM_USER, 0, 0);
}

Boolean MCScreenDC::wait(real8 duration, Boolean dispatch, Boolean anyevent)
{
    MCDeletedObjectsEnterWait(dispatch);
    
	MCwaitdepth++;
	real8 curtime = clocktime();
	if (duration < 0.0)
		duration = 0.0;
	real8 exittime = curtime + duration;
	Boolean abort = False;
	Boolean reset = False;
	Boolean done = False;
	do
	{
		// IM-2014-03-06: [[ revBrowserCEF ]] Call additional runloop callbacks
		DoRunloopActions();

		// Always handle notifications first.

		// MW-2009-08-26: Handle any pending notifications
		if (MCNotifyDispatch(dispatch == True))
        {
            if (anyevent)
                break;
        }

		// MW-2014-04-16: [[ Bug 11690 ]] Work out the next pending message time.
		real8 t_pending_eventtime;
		if (m_messages.GetCount() == 0)
			t_pending_eventtime = exittime;
		else
			t_pending_eventtime = m_messages[0].m_time;

		// MW-2014-04-16: [[ Bug 11690 ]] Work out the next system event time.
		real8 t_system_eventtime;
		MSG t_msg;
		if (PeekMessageA(&t_msg, NULL, 0, 0, FALSE))
		{
			// MW-2014-04-16: [[ Bug 11690 ]] Event times are in ticks since system startup,
			//   but pending messages use real time. Thus we need to adjust for the difference,
			//   and take into account the potential wrapping of the system ticks.
			static real8 s_event_start = 0.0f;
			static DWORD s_event_start_ticks = 0xffffffffU;

			// If the start ticks > message time then tick counter has wrapped so re-sync.
			if (s_event_start_ticks > t_msg . time)
			{
				s_event_start = clocktime();
				s_event_start_ticks = GetTickCount();
			}

			// Compute the system event time in real time.
			t_system_eventtime = s_event_start + (t_msg . time - s_event_start_ticks) / 1000.0;
		}
		else
			t_system_eventtime = DBL_MAX;

		// MW-2014-04-16: [[ Bug 11690 ]] If the pending event time is less than system eventime
		//   then dispatch a pending message. Otherwise don't do that, and move directly to
		//   dispatching a system message.
		Boolean donepending;
		real8 waittime;
		if (t_pending_eventtime < t_system_eventtime)
		{
			real8 eventtime = exittime;
			donepending = handlepending(curtime, eventtime, dispatch);
			waittime = donepending ? 0.0 : eventtime - curtime;
		}
		else
		{
			donepending = False;
			waittime = t_pending_eventtime - curtime;
		}
		
		// MW-2014-08-20: [[ Bug 12361 ]] If the waittime is negative then it gets coerced
		//   to a large positive value which causes waits to stall until an event occurs.
		if (waittime < 0.0)
			waittime = 0.0;

		MCModeQueueEvents();
		if (MCquit)
		{
			abort = True;
			break;
		}

		if ((dispatch && MCEventQueueDispatch() ||
			handle(waittime, dispatch, anyevent, abort, reset) ||
			donepending) && anyevent ||
			abort)
			break;

		if (MCquit)
		{
			abort = True;
			break;
		}
		
		// MW-2012-09-19: [[ Bug 10218 ]] Make sure we update the screen in case
		//   any engine event handling methods need us to.
		MCRedrawUpdateScreen();

		curtime = clocktime();
	}
	while (curtime < exittime);
	MCwaitdepth--;

	// MW-2012-09-19: [[ Bug 10218 ]] Make sure we update the screen in case
	//   any engine event handling methods need us to.
	MCRedrawUpdateScreen();

    MCDeletedObjectsLeaveWait(dispatch);
    
	return abort;
}

// MW-2006-03-21: Bug 3408 - fix memory leak due to unused memory allocation
// MW-2006-03-24: Bug 3408 - fix resource leak due to non-deletion of font
uint1 MCScreenDC::fontnametocharset(MCStringRef p_font)
{
	HDC hdc = f_src_dc;
	LOGFONTW logfont;
	memset(&logfont, 0, sizeof(LOGFONTW));

	MCAutoStringRefAsWString t_font_wstr;
	/* UNCHECKED */ t_font_wstr.Lock(p_font);

	/* UNCHECKED */ StringCchCopyW(logfont.lfFaceName, LF_FACESIZE, *t_font_wstr);

	//parse font and encoding
	logfont.lfCharSet = DEFAULT_CHARSET;
	HFONT newfont = CreateFontIndirectW(&logfont);
	HFONT oldfont = (HFONT)SelectObject(hdc, newfont);
	uint1 charset = MCU_wincharsettocharset(GetTextCharset(hdc));
	SelectObject(hdc, oldfont);
	DeleteObject(newfont);
	return charset;
}
