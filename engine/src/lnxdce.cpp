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

//
// ScreenDC event and signal handling functions
//
#include "lnxprefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "dispatch.h"
#include "stack.h"
#include "card.h"
#include "image.h"
#include "util.h"
#include "date.h"
#include "param.h"

#include "notify.h"
#include "eventqueue.h"
#include "region.h"
#include "osspec.h"
#include "mode.h"
#include "globals.h"
#include "inputstate.h"
#include "engine-settings.h"
#include "notify.h"
#include "redraw.h"

#include "lnxdc.h"

#include "resolution.h"
#include "graphics_util.h"

#include <gdk/gdkkeysyms.h>

#define WM_TITLE_HEIGHT 16

// dsklnx.cpp: tells the players whose mplayer has ended
extern void MCS_handlechildexits(void);

// IM-2014-01-29: [[ HiDPI ]] Placeholder method for Linux HiDPI support
// OXT-Beyond: [[ HiDPI ]] Where the desktop scales, bound the rect in device
// coords and give it back in logical ones.
void MCScreenDC::platform_boundrect(MCRectangle &rect, Boolean title, Window_mode m, Boolean resizable)
{
	if (MCLinuxGetLogicalToScreenScale() == 1.0)
	{
		device_boundrect(rect, title, m);
		return;
	}

	MCRectangle t_rect;
	t_rect = logicaltoscreenrect(rect);
	device_boundrect(t_rect, title, m);

	// Only the position moves: keep the size as it was given.
	MCPoint t_origin;
	t_origin = screentologicalpoint(MCPointMake(t_rect.x, t_rect.y));
	rect.x = t_origin.x;
	rect.y = t_origin.y;
}

void MCScreenDC::device_boundrect(MCRectangle &rect, Boolean title, Window_mode m)
{
	MCRectangle srect;
	if (m >= WM_MODAL)
		MCU_set_rect(srect, 0, 0, device_getwidth(), device_getheight());
	else
	{
		// IM-2014-01-29: [[ HiDPI ]] Convert logical to screen coords
		srect = logicaltoscreenrect(MCwbr);
	}
	
	
	if (rect.x < srect.x)
		rect.x = srect.x;
	else
		if (rect.x + rect.width > srect.x + srect.width)
			rect.x = srect.x + srect.width - rect.width;
	int2 top = title ? WM_TITLE_HEIGHT : 0;
	srect.y += top;
	srect.height -= top;
	if (rect.y < srect.y)
		rect.y = srect.y;
	else
		if (rect.y + rect.height > srect.y + srect.height)
			rect.y = srect.y + srect.height - rect.height;
}

// OXT-Beyond: [[ HiDPI ]] The pointer's position in logical coords
void MCScreenDC::platform_querymouse(int16_t &x, int16_t &y)
{
	device_querymouse(x, y);

	MCPoint t_loc;
	t_loc = screentologicalpoint(MCPointMake(x, y));
	x = t_loc.x;
	y = t_loc.y;
}

void MCScreenDC::device_querymouse(int2 &x, int2 &y)
{
	gint rx, ry;
    gdk_display_get_pointer(dpy, NULL, &rx, &ry, NULL);
    x = rx;
    y = ry;
}

// OXT-Beyond: [[ HiDPI ]] Move the pointer to a position in logical coords
void MCScreenDC::platform_setmouse(int16_t x, int16_t y)
{
	MCPoint t_loc;
	t_loc = logicaltoscreenpoint(MCPointMake(x, y));
	device_setmouse(t_loc.x, t_loc.y);
}

void MCScreenDC::device_setmouse(int2 x, int2 y)
{
	gdk_display_warp_pointer(dpy, gdk_display_get_default_screen(dpy), x, y);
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
    
    GdkModifierType state;
    gdk_display_get_pointer(dpy, NULL, NULL, NULL, &state);

    // OXT-Beyond: 1 is the left button, 2 the middle and 3 the right one, as on the
    // other platforms and as up to LiveCode 6. (Each number then meant the button
    // after it.) With no number it is the left one.
    switch (button)
    {
        case 0:
        case 1:
            return !!(state & GDK_BUTTON1_MASK);
            
        case 2:
            return !!(state & GDK_BUTTON2_MASK);
            
        case 3:
            return !!(state & GDK_BUTTON3_MASK);
            
        case 4:
            return !!(state & GDK_BUTTON4_MASK);
            
        case 5:
            return !!(state & GDK_BUTTON5_MASK);
            
        default:
            return false;
    }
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
	modalclosed = False;
	Boolean done = False;
	Boolean donepending = False;
	do
	{
		// IM-2014-03-06: [[ revBrowserCEF ]] Call additional runloop callbacks
		{
			MCLinuxTermHold t_hold;
			DoRunloopActions();
		}

		real8 eventtime = exittime;
		donepending = handlepending(curtime, eventtime, dispatch);
		bool t_signalled = siguser();
		
		// MM-2012-09-04: Make sure MCModeQueueEvents is called.  This is used by the property listener feature.
		MCModeQueueEvents();
		
		// OXT-Beyond: what the SIGCHLD handler left to do (dsklnx.cpp)
		MCS_handlechildexits();
		if (MCplayers)
			IO_cleanprocesses();

		if (modalclosed)
			break;

		// OXT-Beyond: any of this can post a message (that a socket has been
		// opened, say, or one that the handler of an event sends), which is not
		// in eventtime yet, and so can the script that a signal had run. Then
		// the wait below must not sleep until that time: it only looks what has
		// come, and the next pass sends the message.
		bool t_dispatched;
		t_dispatched = MCNotifyDispatch(dispatch == True) ||
		               (dispatch && (MCEventQueueDispatch() || handle(abort)));

		// OXT-Beyond: Control-period stops a script while it waits, as on Windows
		// and macOS. The events of a "wait" without messages only wait for their
		// turn here, and abortkey(), which looks for the key among them, does so
		// twice a second at most, and never as long as the script waits.
		if (!dispatch)
		{
			EnqueueGdkEvents();
			if (takeabortkey())
				abort = True;
		}

		if (((t_dispatched || donepending) && anyevent) || abort)
			break;

		if (MCquit)
			break;

		// MW-2012-09-19: [[ Bug 10218 ]] Make sure we update the screen in case
		//   any engine event handling methods need us to.
		MCRedrawUpdateScreen();

		if (curtime < eventtime)
        {
            // If there are run loop actions, ensure they are run occasionally
            real64_t t_sleep;
            t_sleep = eventtime - curtime;
            if (HasRunloopActions())
                t_sleep = MCMin(t_sleep, 0.01);
            
            sync(DNULL);
            done = m_clock->Wait(donepending || t_dispatched || t_signalled ? 0 : t_sleep, x11::XConnectionNumber(x11::gdk_x11_display_get_xdisplay(dpy)));
        }
		curtime = clocktime();
	}
	while (curtime < exittime && !(anyevent && (done || donepending)));
	if (MCquit)
		abort = True;
	MCwaitdepth--;
	
	// MW-2012-09-19: [[ Bug 10218 ]] Make sure we update the screen in case
	//   any engine event handling methods need us to.
	MCRedrawUpdateScreen();

    MCDeletedObjectsLeaveWait(dispatch);
    
	return abort;
}
