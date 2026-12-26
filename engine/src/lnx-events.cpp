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

// What is done with the events of GDK: the keyboard, the mouse, the focus, and what a
// window manager does with a window

#include "lnxprefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"
#include "stack.h"
#include "card.h"
#include "field.h"
#include "util.h"
#include "region.h"
#include "stacklst.h"
#include "debug.h"

#include "globals.h"

#include "lnxdc.h"

#include "resolution.h"

#include <gdk/gdkkeysyms.h>

Boolean tripleclick = False;
static Boolean dragclick;

extern void MCLinuxSetPalettesOwner(MCStack *p_owner);
extern bool MCLinuxFocusEventIsForRaise(GdkWindow *p_window, bool p_in);

// The X input focus window (XGetInputFocus), or one of its ancestors, is a
// window GDK knows: a window of this process. An ancestor counts because a
// native layer embeds the window of another X connection in a stack (the
// browser widget's CEF window, MCNativeLayerX11): with the focus in that
// window the application still has the focus. The windows are walked with an
// X error trap: the focus window can go away while this runs.
static bool focus_window_is_ours(GdkDisplay *p_display, x11::Window p_window)
{
    x11::Display *t_xdisplay = x11::gdk_x11_display_get_xdisplay(p_display);
    x11::Window t_window = p_window;
    bool t_ours = false;
    
    gdk_error_trap_push();
    // None and PointerRoot (0 and 1) are no windows
    for (int t_depth = 0; !t_ours && t_window > 1 && t_depth < 64; t_depth++)
    {
        if (x11::gdk_x11_window_lookup_for_display(p_display, t_window) != NULL)
        {
            t_ours = true;
            break;
        }
        
        x11::Window t_root, t_parent;
        x11::Window *t_children = NULL;
        unsigned int t_child_count = 0;
        if (!x11::XQueryTree(t_xdisplay, t_window, &t_root, &t_parent, &t_children, &t_child_count))
            break;
        if (t_children != NULL)
            x11::XFree(t_children);
        if (t_parent == t_root)
            break;
        t_window = t_parent;
    }
    gdk_flush();
    gdk_error_trap_pop();
    
    return t_ours;
}

// OXT-Beyond: is the stack's window one the keyboard can be given to: open,
// shown, not iconified and mapped on the screen, in a mode a window takes the
// keys in (not a menu, a popup or a tooltip).
static bool backdrop_focus_candidate(MCStack *p_stack, bool p_modal)
{
    if (p_stack == nil || !p_stack->getopened() || p_stack->isiconic() || !p_stack->isvisible(false))
        return false;

    Window_mode t_mode = p_stack->getmode();
    if (p_modal ? (t_mode != WM_MODAL && t_mode != WM_SHEET) : (t_mode < WM_TOP_LEVEL || t_mode > WM_SHEET))
        return false;

    Window t_window = p_stack->getwindow();
    return t_window != nil && gdk_window_is_viewable(t_window);
}

// OXT-Beyond: the window of ours the keyboard belongs in when the window
// manager has put it in the backdrop. While the backdrop is shown every
// stack's window is transient for it (assignbackdrop), and a window manager
// that loses the window with the focus gives the focus to the window that one
// was transient for: Mutter does, under Wayland (XWayland) at least, when a
// palette closes (the IDE's Ctrl+M closes the Message Box, Ctrl+T the Tools
// palette). The backdrop is no stack, so the keys went nowhere, and as it
// skips the taskbar the dock showed no application active, until a click.
// A modal dialog first, then the topStack, then the frontmost other stack on
// the screen, one that is not a palette before a palette; nil when no stack
// is on the screen (the keys then stay in the backdrop, as before).
static Window backdrop_focus_target(void)
{
    MCStacknode *t_top = MCstacks != nil ? MCstacks->topnode() : nil;
    if (t_top == nil)
        return nil;

    MCStacknode *t_node = t_top;
    do
    {
        if (backdrop_focus_candidate(t_node->getstack(), true))
            return t_node->getstack()->getwindow();
        t_node = t_node->next();
    }
    while (t_node != t_top);

    if (MCtopstackptr.IsValid() && backdrop_focus_candidate(MCtopstackptr, false))
        return MCtopstackptr->getwindow();

    Window t_palette = nil;
    t_node = t_top;
    do
    {
        MCStack *t_stack = t_node->getstack();
        if (backdrop_focus_candidate(t_stack, false))
        {
            if (t_stack->getmode() != WM_PALETTE)
                return t_stack->getwindow();
            if (t_palette == nil)
                t_palette = t_stack->getwindow();
        }
        t_node = t_node->next();
    }
    while (t_node != t_top);

    return t_palette;
}

static bool motion_event_filter_fn(GdkEvent *p_event, void*)
{
    return p_event->type == GDK_MOTION_NOTIFY;
}

Boolean MCScreenDC::handle(Boolean dispatch, Boolean anyevent, Boolean& abort, Boolean& reset)
{
    // Event object. Note that GDK requires these to be disposed of after handling
    GdkEvent *t_event = NULL;
    
    // Loop until both the pending event queue and GDK event queue are empty
    abort = reset = False;
    bool t_handled = false;
    while (true || dispatch || g_main_context_pending(NULL) || gdk_events_pending())
    {
        // Place all events onto the pending event queue
        EnqueueGdkEvents();
        
        bool t_queue = false;
        if (dispatch && pendingevents != NULL)
        {
            // Get the next event from the queue
            t_event = gdk_event_copy(pendingevents->event);
            MCEventnode *tptr = (MCEventnode *)pendingevents->remove(pendingevents);
            delete tptr;
        }
        
        if (t_event == NULL)
        {
            break;
        }

        // What type of event are we dealing with?
        switch (t_event->type)
        {
            case GDK_DELETE:
            {
                MCdispatcher->wclose(t_event->any.window);
                break;
            }
            
            case GDK_EXPOSE:
            case GDK_DAMAGE:
            {
                // Handled separately
                //fprintf(stderr, "GDK_EXPOSE (window %p)\n", t_event->expose.window);
                EnqueueEvent(gdk_event_copy(t_event));
                expose();
                break;
            }
                
            case GDK_FOCUS_CHANGE:
            {
                // OXT-Beyond: under labwc the keyboard goes to a palette and back to raise
                // it: no script hears of that (lnxmisc.cpp)
                if (dispatch &&
                    MCLinuxFocusEventIsForRaise(t_event->focus_change.window, t_event->focus_change.in))
                {
                    if (t_event->focus_change.in)
                        MCLinuxSetPalettesOwner(MCdispatcher->findstackd(t_event->focus_change.window));
                    t_handled = true;
                    break;
                }

                // Was focus gained or lost?
                if (t_event->focus_change.in)
                {
                    // Focus was gained. If we do not currently have focus, we
                    // can now assume that we do.
                    if (!m_application_has_focus)
                    {
                        m_application_has_focus = true;
                        hidebackdrop(true);
                        if (MCdefaultstackptr)
                            MCdefaultstackptr->getcard()->message(MCM_resume);
                        
                        MCstacks->hidepalettes(false);
                    }
                    
                    if (dispatch)
                    {
                        if (t_event->focus_change.window != MCtracewindow)
                            MCdispatcher->wkfocus(t_event->focus_change.window);

                        // OXT-Beyond: under labwc the palettes follow the
                        // stack that was clicked (lnxmisc.cpp)
                        MCLinuxSetPalettesOwner(MCdispatcher->findstackd(t_event->focus_change.window));

                        // OXT-Beyond: the window manager put the keyboard in
                        // the backdrop (backdrop_focus_target says when):
                        // it goes on to the stack it belongs in. That stack
                        // is given the keyboard focus at once, as if the
                        // window manager had done it: a window manager may
                        // not hand the X focus on (Mutter and xfwm4 keep it
                        // in a backdrop that was clicked), and the keys the
                        // backdrop then gets go to this stack (GDK_KEY_PRESS
                        // below), whose focused field must have them. When
                        // the window manager does hand it on, the stack's
                        // own focus event finds it focused already (kfocus).
                        if (backdrop != DNULL && t_event->focus_change.window == backdrop)
                        {
                            Window t_target = backdrop_focus_target();
                            if (t_target != nil)
                            {
                                setinputfocus(t_target);
                                if (t_target != MCtracewindow)
                                    MCdispatcher->wkfocus(t_target);
                            }
                        }
                    }
                    else
                        t_queue = true;
                }
                else
                {
                    // Focus was lost. Was it to another LiveCode window or to
                    // a different application?
                    bool t_lostfocus = false;
                    x11::Window t_return_window;
                    int t_return_revert_window;
                    
                    if (m_application_has_focus)
                    {
                        // GDK doesn't let us get the focus window so we have
                        // to use Xlib to get it. Sigh.
                        x11::XGetInputFocus(x11::gdk_x11_display_get_xdisplay(dpy), &t_return_window, &t_return_revert_window);
                        
                        // Look up the X11 window XID in GDK's window table. If
                        // it isn't found, it definitely isn't one of ours.
                        GdkWindow *t_window;
                        if ((t_window = x11::gdk_x11_window_lookup_for_display(dpy, t_return_window)) == NULL &&
                            !focus_window_is_ours(dpy, t_return_window))
                            t_lostfocus = true;
                        
                        // Even if we found it, it may not be ours. This is very
                        // unlikely but could happen if we've created a GdkWindow
                        // for it in the past (e.g. in import snapshot)
                        if ((backdrop != NULL && t_window == backdrop) || MCdispatcher->findstackd(t_window) != NULL)
                            t_lostfocus = false;
                        
                        if (t_lostfocus)
                        {
                            // Another application gained focus
                            m_application_has_focus = false;
                            hidebackdrop(true);
                            if (MCdefaultstackptr)
                                MCdefaultstackptr->getcard()->message(MCM_suspend);
                            
                            MCstacks->hidepalettes(true);
                        }
                    }
                    
                    if (dispatch)
                    {
                        if (t_event->focus_change.window != MCtracewindow)
                            MCdispatcher->wkunfocus(t_event->focus_change.window);
                    }
                    else
                        t_queue = true;
                }
                
                t_handled = true;
                break;
            }
                
            case GDK_KEY_PRESS:
            case GDK_KEY_RELEASE:
            {
                // We also want the key symbol for non-character keys etc
                uint32_t t_keysym = translatekeysym(t_event->key.keyval, t_event->key.hardware_keycode);
                
                // Update the current modifier state
                setmods(t_event->key.state, t_keysym, 0, False);
                
                // Check for the interrupt command
                if (t_event->type == GDK_KEY_PRESS && MCmodifierstate & MS_CONTROL)
                {
                    if (t_keysym == XK_Break || t_keysym == '.')
                    {
                        if (MCallowinterrupts && !MCdefaultstackptr->cantabort())
                            abort = True;
                        else
                            MCinterrupt = true;
                    }
                }
                
                if (dispatch)
                {
                    if (t_event->key.window != MCtracewindow)
                    {
                        // Let the IME have the key event first
                        bool t_ignore = false;
                        if (dispatch && MCactivefield && m_im_context != nil)
                        {
                            t_ignore = gtk_im_context_filter_keypress(m_im_context, &t_event->key);
                        }
                        
                        // No further processing of the event if the IME ate it
                        if (t_ignore)
                        {
                            t_handled = true;
                            break;
                        }
                        
                        // Convert the key event into a Unicode character
                        codepoint_t t_codepoint = gdk_keyval_to_unicode(t_event->key.keyval);
                        MCAutoStringRef t_text;
                        if (t_codepoint != 0)
                            /* UNCHECKED */ MCStringCreateWithBytes((byte_t*)&t_codepoint, sizeof(t_codepoint), kMCStringEncodingUTF32, false, &t_text);
                        else
                            t_text = MCValueRetain(kMCEmptyString);
                        
                        // OXT-Beyond: a key the backdrop got (the window
                        // manager left the keyboard in it, or took no focus
                        // given back) goes to the stack the keyboard belongs
                        // in, as on macOS, where the backdrop never has the
                        // keys; it was lost.
                        Window t_key_window = t_event->key.window;
                        if (backdrop != DNULL && t_key_window == backdrop)
                        {
                            Window t_target = backdrop_focus_target();
                            if (t_target != nil)
                                t_key_window = t_target;
                        }

                        MCeventtime = t_event->key.time;
                        if (t_event->type == GDK_KEY_PRESS)
                            MCdispatcher->wkdown(t_key_window, *t_text, t_keysym);
                        else
                            MCdispatcher->wkup(t_key_window, *t_text, t_keysym);
                    }
                }
                else
                {
                    t_queue = true;
                }
                
                t_handled = true;
                break;
            }
                
            case GDK_ENTER_NOTIFY:
            case GDK_LEAVE_NOTIFY:
            {
                if (t_event->type == GDK_ENTER_NOTIFY)
                {
                    // Update which stack currently contains the mouse
                    MCmousestackptr = MCdispatcher->findstackd(t_event->crossing.window);
                    if (MCmousestackptr)
                        MCmousestackptr->resetcursor(True);
                }
                else
                {
                    // The mouse is not within any of our stacks
                    MCmousestackptr = nil;
                }
                if (dispatch)
                {
                    if (t_event->crossing.window != MCtracewindow)
                    {
                        if (t_event->type == GDK_ENTER_NOTIFY)
                        {
                            if (MCmousestackptr)
                            {
                                // Send a window focus event
                                MCdispatcher->enter(t_event->crossing.window);
                                // OXT-Beyond: [[ HiDPI ]] in logical coords
                                MCPoint t_crossing_loc;
                                t_crossing_loc = screentologicalpoint(MCPointMake(t_event->crossing.x, t_event->crossing.y));
                                MCdispatcher->wmfocus(t_event->crossing.window, t_crossing_loc.x, t_crossing_loc.y);
                            }
                        }
                        else
                        {
                            // Send a window unfocus event
                            MCdispatcher->wmunfocus(t_event->crossing.window);
                        }
                    }
                }
                else
                {
                    t_queue = true;
                }
                
                t_handled = true;
                break;
            }
                
            case GDK_MOTION_NOTIFY:
            {
                // Get the most up-to-date motion event
                GdkEvent *t_new_event;
                while (GetFilteredEvent(&motion_event_filter_fn, t_new_event, NULL))
                {
                    gdk_event_free(t_event);
                    t_event = t_new_event;
                }
                
                // Update the modifier keys flags
                setmods(t_event->motion.state, 0, 0, False);
                
                // IM-2013-08-12: [[ ResIndependence ]] Scale mouse coords to user space
                // OXT-Beyond: [[ HiDPI ]] and from the screen's pixels to logical coords
                MCGFloat t_scale;
                t_scale = MCResGetPixelScale() * MCLinuxGetLogicalToScreenScale();
                
                MCPoint t_mouseloc;
                t_mouseloc = MCPointMake(t_event->motion.x / t_scale, t_event->motion.y / t_scale);
                
                MCStack *t_mousestack;
                t_mousestack = MCdispatcher->findstackd(t_event->motion.window);
                
                // In certain types of modal loops (e.g. drag-and-drop) we may
                // be receiving events from other windows - in that case, the
                // window won't be found and some massaging is required
                if (t_mousestack == NULL && MCmousestackptr)
                {
                    // Retain the current mouse stack and adjust the coordinates
                    // to be relative to it
                    t_mousestack = MCmousestackptr;
                    gint ox, oy;
                    gdk_window_get_origin(MCmousestackptr->getwindow(), &ox, &oy);
                    t_mouseloc = MCPointMake((t_event->motion.x_root - ox) / t_scale, (t_event->motion.y_root - oy) / t_scale);
                }
                
                // IM-2013-10-09: [[ FullscreenMode ]] Update mouseloc with MCscreen getters & setters
                MCscreen->setmouseloc(t_mousestack, t_mouseloc);
                
                // If this is a motion hint event, request the rest
                if (t_event->motion.is_hint)
                    gdk_event_request_motions(&t_event->motion);
                
                // Detect if we should start a drag
                if (!dragclick && (MCU_abs(MCmousex - MCclicklocx) > 4 || MCU_abs(MCmousey - MCclicklocy) > 4) && MCbuttonstate != 0)
                {
                    last_window = t_event->motion.window;
                    dragclick = true;
                    MCdispatcher->wmdrag(last_window);
                }
                
                if (dispatch)
                {
                    if (t_event->motion.window != MCtracewindow)
                    {
                        MCeventtime = t_event->motion.time;
                        MCdispatcher->wmfocus(t_event->motion.window, t_mouseloc.x, t_mouseloc.y);
                    }
                }
                else
                    t_queue = true;
                
                t_handled = true;
                break;
            }
             
            case GDK_SCROLL:
            case GDK_BUTTON_PRESS:
            {
                // We're not dragging
                dragclick = false;
                
                // Update the mouse button status
                if (t_event->type == GDK_BUTTON_PRESS)
                    setmods(t_event->button.state, 0, t_event->button.button, False);
                else
                    setmods(t_event->scroll.state, 0, 0, False);
                
                // IM-2013-08-12: [[ ResIndependence ]] Scale mouse coords to user space
                // OXT-Beyond: [[ HiDPI ]] and from the screen's pixels to logical coords
                MCGFloat t_scale;
                t_scale = MCResGetPixelScale() * MCLinuxGetLogicalToScreenScale();
                
                // NOTE: this depends on the offsets for the x and y positions
                // of the event being in the same place in the GdkEventButton
                // and GdkEventScroll structures.
                MCPoint t_clickloc;
                t_clickloc = MCPointMake(t_event->button.x / t_scale, t_event->button.y / t_scale);
                
                MCStack *t_mousestack;
                t_mousestack = MCdispatcher->findstackd(t_event->motion.window);
                
                // IM-2013-10-09: [[ FullscreenMode ]] Update mouseloc with MCscreen getters & setters
                // FG-2014-09-22: [[ Bugfix 13225 ]] Update the mouse position before the click
                MCscreen->setmouseloc(t_mousestack, t_clickloc);
                
                MCStack *t_old_clickstack;
                MCPoint  t_old_clickloc;
                MCscreen->getclickloc(t_old_clickstack, t_old_clickloc);
                
                // IM-2013-10-09: [[ FullscreenMode ]] Update clicklock with MCscreen getters & setters
                MCscreen->setclickloc(MCmousestackptr, t_clickloc);
                
                // Used for measuring double clicks
                static guint32 clicktime = -1;
                
                if (dispatch)
                {
                    if (t_event->button.window != MCtracewindow)
                    {
                        MCeventtime = t_event->button.time;
                        
                        // Is this a mouse scroll event?
                        if (MCmousestackptr && t_event->type == GDK_SCROLL)
                        {
                            // Find the object that should receive the scroll
                            MCObject *mfocused = MCmousestackptr->getcard()->getmfocused();
                            if (mfocused == NULL)
                                mfocused = MCmousestackptr->getcard();
                            
                            if (mfocused != NULL)
                            {
                                switch (t_event->scroll.direction)
                                {
                                    // GDK events are named for the 'natural scrolling' version and interpreted according to system settings
                                    case GDK_SCROLL_UP:
                                        mfocused->kdown(kMCEmptyString, XK_WheelDown);
                                        break;
                                        
                                    case GDK_SCROLL_DOWN:
                                        mfocused->kdown(kMCEmptyString, XK_WheelUp);
                                        break;
                                        
                                    case GDK_SCROLL_LEFT:
                                        mfocused->kdown(kMCEmptyString, XK_WheelRight);
                                        break;
                                        
                                    case GDK_SCROLL_RIGHT:
                                        mfocused->kdown(kMCEmptyString, XK_WheelLeft);
                                        break;
                                }
                            }
                        }
                        else
                        {
                            // Not a scroll, actually a button press
                            uint16_t t_delay;
                            
                            if (t_event->button.time < clicktime) /* 32-bit wrap */
                                t_delay = (t_event->button.time + 10000) - (clicktime + 10000);
                            else
                                t_delay = t_event->button.time - clicktime;
                            
                            clicktime = t_event->button.time;
                            
                            // A click into a stack while the keyboard focus is
                            // in a window a native layer embeds in a stack (the
                            // browser widget's CEF window, which takes the focus
                            // when it is clicked) gives the focus back to the
                            // clicked stack. The window manager does not: to it
                            // the stack's window is still the active window, so
                            // the keys went on to the browser.
                            if (t_mousestack != NULL && t_mousestack->getwindow() != NULL)
                            {
                                x11::Display *t_xdisplay = x11::gdk_x11_display_get_xdisplay(dpy);
                                x11::Window t_focus_window;
                                int t_focus_revert;
                                x11::XGetInputFocus(t_xdisplay, &t_focus_window, &t_focus_revert);
                                if (x11::gdk_x11_window_lookup_for_display(dpy, t_focus_window) == NULL &&
                                    focus_window_is_ours(dpy, t_focus_window))
                                {
                                    gdk_error_trap_push();
                                    x11::XSetInputFocus(t_xdisplay, x11::gdk_x11_drawable_get_xid(t_mousestack->getwindow()), RevertToParent, t_event->button.time);
                                    gdk_flush();
                                    gdk_error_trap_pop();
                                }
                            }
                            
                            // Was the click on the background window?
                            if (backdrop != DNULL && t_event->button.window == backdrop)
                                MCdefaultstackptr->getcard()->message_with_args(MCM_mouse_down_in_backdrop, t_event->button.button);
                            else
                            {
                                // MM-2013-09-16: [[ Bugfix 11176 ]] Make sure we calculate the y delta correctly.
                                if (t_delay < MCdoubletime
                                    && MCU_abs(t_old_clickloc.x - t_clickloc.x) < MCdoubledelta
                                    && MCU_abs(t_old_clickloc.y - t_clickloc.y) < MCdoubledelta)
                                {
                                    // If we've already detected a double-click,
                                    // this must be a treble-click event.
                                    if (doubleclick)
                                    {
                                        doubleclick = False;
                                        tripleclick = True;
                                        MCdispatcher->wmdown(t_event->button.window, t_event->button.button);
                                    }
                                    else
                                    {
                                        // This is a double-click event
                                        doubleclick = True;
                                        MCdispatcher->wdoubledown(t_event->button.window, t_event->button.button);
                                    }
                                    
                                    reset = True;
                                }
                                else
                                {
                                    doubleclick = tripleclick = false;
                                    MCdispatcher->wmfocus(t_event->button.window, t_clickloc.x, t_clickloc.y);
                                    MCdispatcher->wmdown(t_event->button.window, t_event->button.button);
                                }
                            }
                        }
                    }
                }
                else
                {
                    t_queue = true;
                }
                
                t_handled = true;
                break;
            }
                
            case GDK_BUTTON_RELEASE:
            {
                // No longer in a drag-and-drop situation
                dragclick = false;
                
                // Update the current button state
                setmods(t_event->button.state, 0, t_event->button.button, True);
                
                if (dispatch)
                {
                    if (backdrop != DNULL && t_event->button.window == backdrop)
                    {
                        // Don't send mouse events to the backdrop
                        MCdefaultstackptr->getcard()->message_with_args(MCM_mouse_up_in_backdrop, t_event->button.button);
                    }
                    else
                    {
                        if (t_event->button.window != MCtracewindow)
                        {
                            MCeventtime = t_event->button.time;
                            if (doubleclick)
                                MCdispatcher->wdoubleup(t_event->button.window, t_event->button.button);
                            else
                                MCdispatcher->wmup(t_event->button.window, t_event->button.button);
                            reset = True;
                        }
                    }
                }
                else
                {
                    t_queue = true;
                }
                
                t_handled = true;
                break;
            }
                
            // This replaces the need to check for state changes in the property
            // notify handler.
            case GDK_WINDOW_STATE:
            {
                // Which window underwent a state change?
                MCeventtime = gdk_event_get_time(t_event);
                MCStack *t_target = MCdispatcher->findstackd(t_event->window_state.window);
                if (t_target != NULL)
                {
                    // Which state flags changed?
                    if (t_event->window_state.changed_mask & GDK_WINDOW_STATE_ICONIFIED)
                    {
                        // Was the iconified flag set or cleared?
                        if (t_event->window_state.new_window_state & GDK_WINDOW_STATE_ICONIFIED)
                            t_target->iconify();
                        else
                            t_target->uniconify();
                    }
                }
                
                t_handled = true;
                break;
            }
                
            case GDK_PROPERTY_NOTIFY:
            case GDK_DESTROY:
                // Not required for the engine's own windows: GDK has more
                // explicit events for the changes of their state
                HandleSelectionTransfer(t_event);
                break;
                
            case GDK_CONFIGURE:
            {
                // Window geometry has changed
                // We may need to handle window geometry limits ourselves
                MCStack *t_stack = MCdispatcher->findstackd(t_event->configure.window);
                if (t_stack == nil)
                    break;

                // OXT-Beyond: only a resizable stack is held to its minimum
                // and maximum size here. A stack that is not resizable asks
                // the window manager for exactly its own size (setsizehints
                // makes the minimum and the maximum both that size), and a
                // script may have made that size larger than its maxHeight or
                // smaller than its minWidth, as the Property Inspector's
                // effect popup does (its height is the maxHeight the
                // inspector gave its rows, plus the OK button). Asking for
                // the clamped size then never ended: the window manager kept
                // the size its hints allowed and answered every request
                // with another configure event, so the engine sent
                // unmaximize and resize requests in a tight loop, a core of
                // CPU busy and the window manager's state for that window
                // rewritten thousands of times a second, for as long as the
                // window was open. The window keeps the size the stack has.
                if (!t_stack->getflag(F_RESIZABLE))
                {
                    MCdispatcher->wreshape(t_event->configure.window);
                    break;
                }

                GdkGeometry t_geom;
                gint t_new_width, t_new_height;
                guint t_flags = GDK_HINT_MIN_SIZE|GDK_HINT_MAX_SIZE;
 
                t_geom.min_width = t_stack->getminwidth();
                t_geom.max_width = t_stack->getmaxwidth();
                t_geom.min_height = t_stack->getminheight();
                t_geom.max_height = t_stack->getmaxheight();
                
                // OXT-Beyond: [[ HiDPI ]] The limits are in logical coords, the
                // event's size in the screen's pixels.
                MCGFloat t_scale;
                t_scale = MCLinuxGetLogicalToScreenScale();
                if (t_scale != 1.0)
                {
                    MCRectangle t_minrect, t_maxrect;
                    t_minrect = logicaltoscreenrect(MCRectangleMake(0, 0, t_stack->getminwidth(), t_stack->getminheight()));
                    t_maxrect = logicaltoscreenrect(MCRectangleMake(0, 0, t_stack->getmaxwidth(), t_stack->getmaxheight()));
                    t_geom.min_width = t_minrect.width;
                    t_geom.min_height = t_minrect.height;
                    t_geom.max_width = t_maxrect.width;
                    t_geom.max_height = t_maxrect.height;
                }
                
                gdk_window_constrain_size(&t_geom, GdkWindowHints(t_flags),
                                         t_event->configure.width, t_event->configure.height,
                                         &t_new_width, &t_new_height);
                
                if (t_new_width != t_event->configure.width || t_new_height != t_event->configure.height)
                {
                    gdk_window_unmaximize(t_event->configure.window);
                    gdk_window_resize(t_event->configure.window, t_new_width, t_new_height);
                }                        
                
                MCdispatcher->wreshape(t_event->configure.window);
                break;
            }
                
#ifndef _LINUX_GTK3
            case GDK_CLIENT_EVENT:
                // Hmm - do we still need to react to any of these?
                break;
#endif
                
            case GDK_SELECTION_CLEAR:
            {
                // Tell the appropriate clipboard that it lost ownership
                MCLinuxRawClipboard* t_clipboard = NULL;
                if (t_event->selection.selection == GDK_SELECTION_PRIMARY)
                    t_clipboard = static_cast<MCLinuxRawClipboard*> (MCselection->GetRawClipboard());
                else if (t_event->selection.selection == GDK_SELECTION_CLIPBOARD)
                    t_clipboard = static_cast<MCLinuxRawClipboard*> (MCclipboard->GetRawClipboard());
                else if (t_event->selection.selection == MCdndselectionatom)
                    t_clipboard = static_cast<MCLinuxRawClipboard*> (MCdragboard->GetRawClipboard());
                if (t_clipboard)
                    t_clipboard->LostSelection();
                
                // OXT-Beyond: only what another program selects takes the place
                // of what is selected here. When it copied something, the text
                // that was selected in a field no longer was.
                if (t_event->selection.selection == GDK_SELECTION_PRIMARY &&
                    t_event->selection.time != MCeventtime)
                {
                    // Clear the active selection
                    if (MCactivefield)
                        MCactivefield->unselect(False, False);
                }
                
                break;
            }
                
            case GDK_SELECTION_NOTIFY:
                // Handled as a drag-and-drop event
                DnDClientEvent(t_event);
                break;
                
            case GDK_SELECTION_REQUEST:
                HandleSelectionRequest(t_event);
                break;
            
            case GDK_DRAG_ENTER:
            case GDK_DRAG_LEAVE:   
            case GDK_DRAG_MOTION:  
            case GDK_DRAG_STATUS:
            case GDK_DROP_START:
            case GDK_DROP_FINISHED:
                DnDClientEvent(t_event);
                break;

            default:
                // Any other event types are ignored
                break;
        }
        
        // Flush all pending messages to X11
        gdk_display_flush(dpy);
        
        // Queue the message if required. Otherwise, dispose of it
        if (t_queue)
        {
            EnqueueEvent(t_event);
            t_event = NULL;
        }
        else if (t_event != NULL)
        {
            gdk_event_free(t_event);
            t_event = NULL;
        }
    }
    
    return t_handled;
}

void MCScreenDC::waitmessage(GdkWindow* w, int event_type)
{
	// Does nothing
}

////////////////////////////////////////////////////////////////////////////////

static bool MCExposeEventFilter(GdkEvent *e, void *)
{
    return e->type == GDK_EXPOSE || e->type == GDK_DAMAGE;
}

bool MCLinuxRegionToMCGRegion(GdkRegion*, MCGRegionRef&);

void MCScreenDC::expose()
{
	GdkEvent *event;

    while (true)
    {
        MCGRegionRef t_dirty;
        Window t_window;
        if (GetFilteredEvent(&MCExposeEventFilter, event, NULL))
        {
            GdkEventExpose *eevent = (GdkEventExpose*)event;
            t_window = eevent->window;
            
            MCLinuxRegionToMCGRegion(eevent->region, t_dirty);
            
            gdk_event_free(event);
        }
        else
            break;
        
        MCStack *t_stack;
		t_stack = MCdispatcher -> findstackd(t_window);
		if (t_stack != nil)
			t_stack -> onexpose((MCRegionRef)t_dirty);
        
		MCGRegionDestroy(t_dirty);
    }
}

void MCScreenDC::waitconfigure(Window w)
{
}

void MCScreenDC::waitreparent(Window w)
{
	waitmessage(w, ReparentNotify);
}

static bool MCFocusOutFilter(GdkEvent *e, void *)
{
    if (e->type != GDK_FOCUS_CHANGE)
        return false;
    
    if (((GdkEventFocus*)e)->in)
        return false;
    
    return true;
}

void MCScreenDC::waitfocus()
{
	GdkEvent *e;
    gdk_display_sync(dpy);
    if (GetFilteredEvent(&MCFocusOutFilter, e, NULL))
    {
        MCdispatcher->wkunfocus(((GdkEventFocus*)e)->window);
        gdk_event_free(e);
    }
}

Boolean MCScreenDC::istripleclick()
{
	return tripleclick;
}
