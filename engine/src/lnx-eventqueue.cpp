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

// The events that wait for their turn: a script that runs, or waits without messages,
// keeps them waiting, and can look among them for a click or have some thrown away

#include "lnxprefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "stack.h"
#include "util.h"
#include "graphics_util.h"

#include "globals.h"

#include "lnxdc.h"

#include <gdk/gdkkeysyms.h>

void MCScreenDC::EnqueueGdkEvents(bool p_block)
{
    MCLinuxTermHold t_hold;

    while (true)
    {
        // Run the GLib main loop. We only block for the first iteration.
        //gdk_threads_leave();
        while (g_main_context_iteration(NULL, p_block))
            p_block = false;
        //gdk_threads_enter();
        
        // Enqueue any further GDK events
        GdkEvent *t_event = gdk_event_get();
        if (t_event == NULL)
            break;
        
        // GTK hasn't had a chance at this event yet
        //gtk_main_do_event(t_event);
        
        EnqueueEvent(t_event);
    }
}

bool MCScreenDC::GetFilteredEvent(bool (*p_filterfn)(GdkEvent*, void*), GdkEvent* &r_event, void *p_context, bool p_may_block)
{
    // Gather all events into the pending events queue. Because we are looking
    // for a particular event, we can allow blocking until it arrives if the
    // caller desires it.
    //
    // OXT-Beyond: only when it is not there yet. It may have come together with
    // the one that the caller got last, and waiting for more then lasted until
    // something else happened.
    EnqueueGdkEvents(false);
    if (TakeFilteredEvent(p_filterfn, r_event, p_context))
        return true;
    if (!p_may_block)
        return false;
    
    EnqueueGdkEvents(true);
    return TakeFilteredEvent(p_filterfn, r_event, p_context);
}

bool MCScreenDC::TakeFilteredEvent(bool (*p_filterfn)(GdkEvent*, void*), GdkEvent* &r_event, void *p_context)
{
    MCEventnode *t_eventnode = pendingevents;
    while (t_eventnode != NULL)
    {
        if (p_filterfn(t_eventnode->event, p_context))
        {
            r_event = gdk_event_copy(t_eventnode->event);
            t_eventnode = t_eventnode->remove(pendingevents);
            delete t_eventnode;
            return true;
        }
        
        // Remember that the list is circular
        if (t_eventnode->next() == pendingevents)
            t_eventnode = NULL;
        else
            t_eventnode = t_eventnode->next();
    }
    
    return false;
}

// Whether the event is the key press that stops a script: Control-period or
// Control-Break, as on Windows (w32dce.cpp) and as the dictionary's
// allowInterrupts says. (OXT-Beyond: Control applied to Break only, so a period
// alone stopped the running handler: one typed while it ran, or into a GTK file
// dialog it had opened (gdk_event_fn queues the dialog's keys here too), once
// the dialog had returned.)
static bool is_abort_key(const GdkEvent *p_event)
{
    return p_event->type == GDK_KEY_PRESS &&
           (p_event->key.state & GDK_CONTROL_MASK) != 0 &&
           (p_event->key.keyval == XK_Break || p_event->key.keyval == 0x2e /*XK_period*/);
}

void MCScreenDC::EnqueueEvent(GdkEvent* p_event)
{
    if (is_abort_key(p_event))
        m_has_abort_key = true;

    MCEventnode *t_node = new (nothrow) MCEventnode(p_event);
    t_node->appendto(pendingevents);
}

// Whether the running script is to be stopped, as one of the events that have come
// since this was last asked says. That event is gone then, with all the others of
// its kind: a key that is held down is pressed many times. A script that must not
// be stopped finds it in the interrupt, and the event stays where it is: it is a
// key like any other for the stack that has the keyboard, once the script has ended.
Boolean MCScreenDC::takeabortkey(void)
{
    // (there can be thousands of events, and this is asked very often)
    if (!m_has_abort_key)
        return False;
    m_has_abort_key = false;

    bool t_stops = MCallowinterrupts && MCdefaultstackptr && !MCdefaultstackptr->cantabort();
    bool t_found = false;
    MCEventnode *t_node = pendingevents;
    while (t_node != NULL)
    {
        MCEventnode *t_next = t_node->next();
        bool t_is_last = t_next == pendingevents;
        if (is_abort_key(t_node->event))
        {
            t_found = true;
            if (t_stops)
            {
                t_node->remove(pendingevents);
                delete t_node;
            }
        }
        t_node = t_is_last ? NULL : t_next;
    }

    // (a wait for messages can have dealt with it)
    if (!t_found)
        return False;

    if (!t_stops)
        MCinterrupt = True;
    return t_stops;
}

////////////////////////////////////////////////////////////////////////////////

Boolean MCScreenDC::abortkey()
{
	if (MCabortscript)
		return True;
	if (!MCalarm)
		return False;
	MCU_play();
	MCalarm = False;
	flush(DNULL);
	Boolean abort, reset;
	handle(False, False, abort, reset);
	return takeabortkey();
}

Boolean MCScreenDC::getmouseclick(uint2 button, Boolean& r_abort)
{
	Boolean abort, reset;
	handle(False, False, abort, reset);
	if (abort)
	{
		r_abort = True;
		return False;
	}
	
	r_abort = False;
	
	MCEventnode *tptr = pendingevents;
	MCEventnode *pressptr = NULL;
	MCEventnode *releaseptr = NULL;
	if (pendingevents != NULL)
		do
		{
			if (tptr->event->type == GDK_BUTTON_PRESS)
			{
				GdkEventButton *bpevent = (GdkEventButton *)tptr->event;
				if (button == 0
				    || bpevent->state >> 8 & 0x1F & ~(0x1L << (button - 1)))
				{
					setmods(bpevent->state, 0, bpevent->button, False);
					
					MCPoint t_clickloc;
					t_clickloc = MCPointMake(bpevent->x, bpevent->y);
					
					// IM-2014-01-29: [[ HiDPI ]] Convert screen to logical coords
					t_clickloc = screentologicalpoint(t_clickloc);
					
					// IM-2013-10-09: [[ FullscreenMode ]] Update clickloc with MCscreen getters & setters
					MCscreen->setclickloc(MCmousestackptr, t_clickloc);
					
					pressptr = tptr;
					tptr = (MCEventnode *)tptr->next();
					break;
				}
			}
			tptr = (MCEventnode *)tptr->next();
		}
		while (tptr != pendingevents);
	Boolean value = False;
	if (tptr != pendingevents)
		do
		{
			if (tptr->event->type == GDK_BUTTON_RELEASE)
			{
				GdkEventButton *brevent = (GdkEventButton *)tptr->event;
				if (button == 0
				    || brevent->state >> 8 & 0x1F & ~(0x1L << (button - 1)))
				{
					setmods(brevent->state, 0, brevent->button, False);
					releaseptr = tptr;
					break;
				}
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
	static int event_types[FE_LAST] = { 0, GDK_BUTTON_PRESS, GDK_BUTTON_RELEASE,
	                                    GDK_KEY_PRESS, GDK_KEY_RELEASE, 1, 1,
	                                    GDK_FOCUS_CHANGE, 1, 1 };
	Boolean abort, reset;
	handle(False, False, abort, reset);
	if (pendingevents != NULL)
	{
		MCEventnode *tptr = pendingevents;
		Boolean done;
		do
		{
			done = True;
			if (e == FE_ALL || event_types[e] == tptr->event->type)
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
