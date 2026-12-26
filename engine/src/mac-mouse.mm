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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

// The mouse on macOS: which of the engine's windows has it, its buttons and its clicks,
// and the events of the system about it

#include <Cocoa/Cocoa.h>
#include <Carbon/Carbon.h>

#include "typedefs.h"
#include "platform.h"
#include "platform-internal.h"
#include "globals.h"

#include "mac-internal.h"

////////////////////////////////////////////////////////////////////////////////

// Our mouse handling code relies on getting a stream of mouse move messages
// with screen co-ordinates, and mouse press messages indicating button state
// changes. As we need to handle things like mouse grabbing, and windows popping
// up and moving under the mouse we don't rely on enter/leave from the OS,
// instead we do it ourselves to ensure we never get into unpleasant situations.

// For this to work, we just need the OS to provide us with:
//   - mouse press messages within our own windows
//   - mouse move messages when the mouse moves over our windows *and* when
//     the mouse is down and the mouse is outside our windows.

// What the engine remembers of the mouse from one event to the next
struct MCMacMouse
{
	// If this is true, then the mouse is currently grabbed so we should defer
	// switching active window until ungrabbed.
	bool grabbed = false;

	// If this is true there was an explicit request for grabbing.
	bool grabbed_explicit = false;

	// This is the currently active window (the one receiving mouse events).
	MCPlatformWindowRef window = nil;

	// This is the current mask of buttons that are pressed.
	uint32_t buttons = 0;

	// This is the button that is being dragged (if not 0xffffffff).
	uint32_t drag_button = 0xffffffff;

	// This is the number of successive clicks detected on the primary button.
	uint32_t click_count = 0;

	// This is the button of the last click (mouseDown then mouseUp) that was
	// detected.
	uint32_t last_click_button = 0;

	// This is the time of the last mouseUp, used to detect multiple clicks.
	uint32_t last_click_time = 0;

	// This is the screen position of the last click, used to detect multiple
	// clicks.
	MCPoint last_click_screen_position = { 0, 0 };

	// This is the window location in the mouse window that we last posted
	// a position event for.
	MCPoint position = { INT16_MIN, INT16_MAX };

	// This is the last screen location we received a mouse move message for.
	MCPoint screen_position = { 0, 0 };

	// Whether the control key was down for a button 0 press.
	bool was_control_click = false;

	// MW-2014-06-11: [[ Bug 12436 ]] This is used to temporarily turn off cursor setting
	//   when doing an user-import snapshot.
	bool cursor_locked = false;

	// The last press or drag with the main button, which a drag and drop begins with
	NSEvent *last_event = nil;

	// (MCMacPlatformSyncMouseAfterModal says what these are for)
	NSTimer *resync_timer = nil;
	uint32_t resync_attempts = 0;
};

static MCMacMouse s_mouse;

void MCMacPlatformSetLastMouseEvent(NSEvent *p_event)
{
	if (p_event)
		[p_event retain];
	if (s_mouse.last_event)
		[s_mouse.last_event release];
	s_mouse.last_event = p_event;
}

NSEvent *MCMacPlatformGetLastMouseEvent(void)
{
	return s_mouse.last_event;
}

void MCMacPlatformClearLastMouseEvent(void)
{
	MCMacPlatformSetLastMouseEvent(nil);
}

////////////////////////////////////////////////////////////////////////////////

bool MCPlatformGetMouseButtonState(uindex_t p_button)
{
	NSUInteger t_buttons;
	t_buttons = [NSEvent pressedMouseButtons];
	if (p_button == 0)
		return t_buttons != 0;
	if (p_button == 1)
		return (t_buttons & (1 << 0)) != 0;
	if (p_button == 2)
		return (t_buttons & (1 << 2)) != 0;
	if (p_button == 3)
		return (t_buttons & (1 << 1)) != 0;
	return (t_buttons & (1 << (p_button - 1))) != 0;
}

bool MCPlatformGetMouseClick(uindex_t p_button, MCPoint& r_location)
{
	// We want to try and remove a whole click from the queue. Which button
	// is determined by p_button and if zero means any button. So, first
	// we search for a mouseDown.
	
	NSAutoreleasePool *t_pool;
	t_pool = [[NSAutoreleasePool alloc] init];
	
	NSUInteger t_down_mask;
	t_down_mask = 0;
	if (p_button == 0 || p_button == 1) 
		t_down_mask |= NSLeftMouseDownMask;
	if (p_button == 0 || p_button == 3) 
		t_down_mask |= NSRightMouseDownMask;
	if (p_button == 0 || p_button == 2) 
		t_down_mask |= NSOtherMouseDownMask;
	
	NSEvent *t_down_event;
	t_down_event = [NSApp nextEventMatchingMask: t_down_mask untilDate: nil inMode: NSEventTrackingRunLoopMode dequeue: NO];
	
	// If there is no mouse down event then there is no click.
	if (t_down_event == nil)
	{
		[t_pool release];
		return false;
	}
	
	// Now search for a matching mouse up event.
	NSUInteger t_up_mask;
	if ([t_down_event buttonNumber] == 0)
	{
		t_down_mask = NSLeftMouseDownMask;
		t_up_mask = NSLeftMouseUpMask;
	}
	else if ([t_down_event buttonNumber] == 1)
	{
		t_down_mask = NSRightMouseDownMask;
		t_up_mask = NSRightMouseUpMask;
	}
	else
	{
		t_down_mask = NSOtherMouseDownMask;
		t_up_mask = NSOtherMouseUpMask;
	}
	
	NSEvent *t_up_event;
	t_up_event = [NSApp nextEventMatchingMask: t_up_mask untilDate: nil inMode: NSEventTrackingRunLoopMode dequeue: NO];
	
	// If there is no mouse up event then there is no click.
	if (t_up_event == nil)
	{
		[t_pool release];
		return false;
	}
	
	// If the up event preceeds the down event, there is no click.
	if ([t_down_event timestamp] > [t_up_event timestamp])
	{
		[t_pool release];
		return false;
	}
	
	// Otherwise, clear out all dragged / move etc. messages up to the mouse up event.
	[NSApp discardEventsMatchingMask: NSLeftMouseDraggedMask |
										NSRightMouseDraggedMask |
											NSOtherMouseDraggedMask |
												NSMouseMovedMask |
													NSMouseEnteredMask |
														NSMouseExitedMask
						 beforeEvent: t_up_event];
	
	// And finally deque the up event and down event.
	t_down_event = [NSApp nextEventMatchingMask: t_down_mask untilDate: nil inMode: NSEventTrackingRunLoopMode dequeue: YES];
	t_up_event = [NSApp nextEventMatchingMask: t_up_mask untilDate: nil inMode: NSEventTrackingRunLoopMode dequeue: YES];
	
	// Fetch its location.
	NSPoint t_screen_loc;
	if ([t_up_event window] != nil)
		t_screen_loc = [[t_up_event window] convertBaseToScreen: [t_up_event locationInWindow]];
	else
		t_screen_loc = [t_up_event locationInWindow];
	
	MCMacPlatformMapScreenNSPointToMCPoint(t_screen_loc, r_location);
	
	[t_pool release];
	
	return true;
}

void MCPlatformGetMousePosition(MCPoint& r_location)
{
	MCMacPlatformMapScreenNSPointToMCPoint([NSEvent mouseLocation], r_location);
}

void MCPlatformSetMousePosition(MCPoint p_location)
{
	CGPoint t_point;
	t_point . x = p_location . x;
	t_point . y = p_location . y;
	CGWarpMouseCursorPosition(t_point);
}

void MCPlatformGetWindowAtPoint(MCPoint p_loc, MCPlatformWindowRef& r_window)
{
	NSPoint t_loc_cocoa;
	MCMacPlatformMapScreenMCPointToNSPoint(p_loc, t_loc_cocoa);
	
	NSInteger t_number;
	t_number = [NSWindow windowNumberAtPoint: t_loc_cocoa belowWindowWithWindowNumber: 0];
	
	NSWindow *t_window;
	t_window = [NSApp windowWithWindowNumber: t_number];
	NSRect t_content_rect;
    if (t_window != nil && [t_window conformsToProtocol:NSProtocolFromString(@"com_runrev_livecode_MCMovingFrame")])
        t_content_rect = [(NSWindow <com_runrev_livecode_MCMovingFrame>*)t_window movingFrame];
    else
        t_content_rect = [t_window frame];
    
    // MW-2014-05-28: [[ Bug 12437 ]] Seems the window at point uses inclusive co-ords
    //   in the in-rect calculation - so adjust the rect appropriately.
    t_content_rect = [t_window contentRectForFrameRect: t_content_rect];
    
    bool t_is_in_frame;
    t_content_rect . size . width += 1, t_content_rect . size . height += 1;
    t_is_in_frame = NSPointInRect(t_loc_cocoa, t_content_rect);
    
	if (t_window != nil &&
		[[t_window delegate] isKindOfClass: [MCWindowDelegate class]] &&
		t_is_in_frame)
		r_window = [(MCWindowDelegate *)[t_window delegate] platformWindow];
	else
		r_window = nil;
}

////////////////////////////////////////////////////////////////////////////////

void MCMacPlatformLockCursor(void)
{
    s_mouse.cursor_locked = true;
}

void MCMacPlatformUnlockCursor(void)
{
    s_mouse.cursor_locked = false;
    
    if (s_mouse.window == nil)
        MCMacPlatformResetCursor();
    else
        MCMacPlatformHandleMouseCursorChange(s_mouse.window);
}

void MCPlatformGrabPointer(MCPlatformWindowRef p_window)
{
	// If we are grabbing for the given window already, do nothing.
	if (s_mouse.grabbed && p_window == s_mouse.window)
	{
		s_mouse.grabbed_explicit = true;
		return;
	}
	
	// If the mouse window is already w, then just grab.
	if (p_window == s_mouse.window)
	{
		s_mouse.grabbed = true;
		s_mouse.grabbed_explicit = true;
		return;
	}
	
	// Otherwise do nothing - the mouse window must be w for us to grab.
	// (If we don't have this rule, then strange things could happen with
	//  mouse presses in different windows!).
}

void MCPlatformUngrabPointer(void)
{
	// If buttons are down, then ungrab will happen when they are released.
	if (s_mouse.buttons != 0)
		return;
	
	// Otherwise just turn off the grabbed flag.
	s_mouse.grabbed = false;
	s_mouse.grabbed_explicit = false;
}

void MCMacPlatformHandleMousePress(uint32_t p_button, bool p_new_state)
{
	bool t_state;
	t_state = (s_mouse.buttons & (1 << p_button)) != 0;
	
	// If the state is not different from the new state, do nothing.
	if (p_new_state == t_state)
		return;
	
	// If we are mouse downing with no window, then do nothing.
	if (p_new_state && s_mouse.window == nil)
		return;
	
	// Update the state.
	if (p_new_state)
		s_mouse.buttons |= (1 << p_button);
	else
		s_mouse.buttons &= ~(1 << p_button);
	
	// Record whether it was an explicit grab.
	bool t_grabbed_explicit;
	t_grabbed_explicit = s_mouse.grabbed_explicit;
	
	// If we are grabbed, and mouse buttons are zero, then ungrab.
	// If mouse buttons are zero, then reset the drag button.
	if (s_mouse.buttons == 0)
	{
		s_mouse.grabbed = false;
		s_mouse.grabbed_explicit = false;
		s_mouse.drag_button = 0xffffffff;
	}
		
	// If mouse buttons are non-zero, then grab.
	if (s_mouse.buttons != 0)
		s_mouse.grabbed = true;
	
	// If the control key is down (which we will see as the command key) and if
	// the button is 0, then we actually want to dispatch a button 2.
	if (p_button == 0 &&
		(MCMacPlatformGetLastModifiers() & kMCPlatformModifierCommand) != 0 &&
		p_new_state)
	{
		p_button = 2;
		s_mouse.was_control_click = true;
	}
	
	if (!p_new_state &&
		s_mouse.was_control_click && p_button == 0)
		p_button = 2;
		
	// Determine the press state - this can be down, up or release. If
	// the new state is 'up', then we must dispatch a release message
	// if the mouse location is not within the window.
	if (p_new_state)
	{
		// Get the time of the mouse press event.
		uint32_t t_event_time;
		t_event_time = MCPlatformGetEventTime();
		
		// If the click occurred within the double click time and double click
		// radius *and* if the button is the same as the last clicked button
		// then increment the click count.
		if (t_event_time - s_mouse.last_click_time < MCdoubletime &&
			MCU_abs(s_mouse.last_click_screen_position . x - s_mouse.screen_position . x) < MCdoubledelta &&
			MCU_abs(s_mouse.last_click_screen_position . y - s_mouse.screen_position . y) < MCdoubledelta &&
			s_mouse.last_click_button == p_button)
			s_mouse.click_count += 1;
		else
			s_mouse.click_count = 0;
		
		// Update the last click position / button.
		s_mouse.last_click_button = p_button;
		s_mouse.last_click_screen_position = s_mouse.screen_position;
		
		MCPlatformCallbackSendMouseDown(s_mouse.window, p_button, s_mouse.click_count);
	}
	else
	{
		MCPoint t_global_pos;
		MCPlatformMapPointFromWindowToScreen(s_mouse.window, s_mouse.position, t_global_pos);
		
		Window t_new_mouse_window;
		MCPlatformGetWindowAtPoint(t_global_pos, t_new_mouse_window);
		
		s_mouse.was_control_click = false;
		
		// If the mouse was grabbed explicitly, we send mouseUp not mouseRelease.
		if (t_new_mouse_window == s_mouse.window || t_grabbed_explicit)
		{
			// If this is the same button as the last mouseDown, then
			// update the click time.
			if (p_button == s_mouse.last_click_button)
				s_mouse.last_click_time = MCPlatformGetEventTime();
			
			MCPlatformCallbackSendMouseUp(s_mouse.window, p_button, s_mouse.click_count);
		}
		else
		{
			// Any release causes us to cancel multi-click tracking.
			s_mouse.click_count = 0;
			s_mouse.last_click_time = 0;
			
            // MW-2014-06-11: [[ Bug 12339 ]] Only send a mouseRelease message if this wasn't the result of a popup menu.
			MCPlatformCallbackSendMouseRelease(s_mouse.window, p_button, false);
		}
	}
}

void MCMacPlatformHandleMouseCursorChange(MCPlatformWindowRef p_window)
{
    // If the mouse is not currently over the window whose cursor has
    // changed - do nothing.
    if (s_mouse.window != p_window)
        return;
    
    // MW-2014-06-11: [[ Bug 12436 ]] If the cursor is locked, do nothing.
    if (s_mouse.cursor_locked)
        return;
    
    MCMacPlatformWindow *t_window;
    t_window = (MCMacPlatformWindow *)p_window;
    
    // MW-2014-06-25: [[ Bug 12634 ]] Make sure we only change the cursor if we are not
    //   within a native view.
    // Note: a Lion-era block that checked the superview's tracking areas to avoid
    // overriding the system resize cursors was removed here.  On modern macOS the
    // superview's tracking areas cover the entire content area (not just resize
    // handles), so that check unconditionally suppressed cursor changes on any
    // resizable stack.  The hitTest below is the correct gate: when the mouse is
    // over a resize handle it sits in the window chrome (outside our view
    // hierarchy), hitTest does not return our view, and we leave the cursor alone.
    if ([t_window -> GetContainerView() hitTest: [t_window -> GetView() mapMCPointToNSPoint: s_mouse.position]] == t_window -> GetView())
    {
        // Show the cursor attached to the window.
        MCPlatformCursorRef t_cursor;
        MCPlatformGetWindowProperty(p_window, kMCPlatformWindowPropertyCursor, kMCPlatformPropertyTypeCursorRef, &t_cursor);
        
        // PM-2014-04-02: [[ Bug 12082 ]] IDE no longer crashes when changing an applied pattern
        if (t_cursor != nil)
            MCPlatformSetCursor(t_cursor);
        // SN-2014-10-01: [[ Bug 13516 ]] Hiding a cursor here is not what we want to happen if a cursor hasn't been found
        else
            MCMacPlatformResetCursor();
    }
}

void MCMacPlatformHandleMouseAfterWindowHidden(void)
{
	MCMacPlatformHandleMouseMove(s_mouse.screen_position);
}

// MW-2014-06-27: [[ Bug 13284 ]] When live resizing starts, leave the window, and enter it again when it finishes.
void MCMacPlatformHandleMouseForResizeStart(void)
{
    if (s_mouse.window != nil)
        MCPlatformCallbackSendMouseLeave(s_mouse.window);
}

void MCMacPlatformHandleMouseForResizeEnd(void)
{
    if (s_mouse.window != nil)
        MCPlatformCallbackSendMouseEnter(s_mouse.window);
}

void MCMacPlatformHandleMouseMove(MCPoint p_screen_loc)
{
	// First compute the window that should be active now.
	MCPlatformWindowRef t_new_mouse_window;
	if (s_mouse.grabbed)
	{
		// If the mouse is grabbed, the mouse window does not change.
		t_new_mouse_window = s_mouse.window;
	}
	else
	{
		// If the mouse is not grabbed, then we must determine which of our
		// window views we are now over.
		MCPlatformGetWindowAtPoint(p_screen_loc, t_new_mouse_window);
	}
	
	// If the mouse window has changed, then we must exit/enter.
	bool t_window_changed;
	t_window_changed = false;
	if (t_new_mouse_window != s_mouse.window)
	{
		if (s_mouse.window != nil)
			MCPlatformCallbackSendMouseLeave(s_mouse.window);
		
		if (t_new_mouse_window != nil)
			MCPlatformCallbackSendMouseEnter(t_new_mouse_window);
		
		// If there is no mouse window, reset the cursor to default.
		if (t_new_mouse_window == nil)
        {
            // MW-2014-06-11: [[ Bug 12436 ]] If the cursor is locked, do nothing.
            if (!s_mouse.cursor_locked)
                MCMacPlatformResetCursor();
        }
			
		if (s_mouse.window != nil)
			MCPlatformReleaseWindow(s_mouse.window);
		
		s_mouse.window = t_new_mouse_window;
		
		if (s_mouse.window != nil)
			MCPlatformRetainWindow(s_mouse.window);
			
		t_window_changed = true;
	}
	
	// Regardless of whether we post a mouse move, update the screen mouse position.
	s_mouse.screen_position = p_screen_loc;
	
	// If we have a new mouse window, then translate screen loc and update.
	if (s_mouse.window != nil)
	{
		MCPoint t_window_loc;
		MCPlatformMapPointFromScreenToWindow(s_mouse.window, p_screen_loc, t_window_loc);
		
		if (t_window_changed ||
			t_window_loc . x != s_mouse.position . x ||
			t_window_loc . y != s_mouse.position . y)
		{
			s_mouse.position = t_window_loc;
			
			// Send the mouse move.
			MCPlatformCallbackSendMouseMove(s_mouse.window, t_window_loc);
			
			// If this is the start of a drag, then send a mouse drag.
			if (s_mouse.buttons != 0 && s_mouse.drag_button == 0xffffffff &&
				(MCU_abs(p_screen_loc . x - s_mouse.last_click_screen_position . x) >= MCdragdelta ||
				 MCU_abs(p_screen_loc . y - s_mouse.last_click_screen_position . y) >= MCdragdelta))
			{
				s_mouse.drag_button = s_mouse.last_click_button;
				MCPlatformCallbackSendMouseDrag(s_mouse.window, s_mouse.drag_button);
			}
		}
        
        // MW-2014-04-22: [[ Bug 12253 ]] Ending a drag-drop can cause the mouse window to go.
        // Update the mouse cursor for the mouse window.
        if (s_mouse.window != nil)
            MCMacPlatformHandleMouseCursorChange(s_mouse.window);
	}
}

void MCMacPlatformHandleMouseScroll(CGFloat dx, CGFloat dy)
{
	if (s_mouse.window == nil)
		return;
	
	if (dx != 0.0 || dy != 0.0)
		MCPlatformCallbackSendMouseScroll(s_mouse.window, dx < 0.0 ? -1 : (dx > 0.0 ? 1 : 0), dy < 0.0 ? -1 : (dy > 0.0 ? 1 : 0));
}

void MCMacPlatformHandleMouseSync(void)
{
	if (s_mouse.window != nil)
	{
		for(uindex_t i = 0; i < 3; i++)
			if ((s_mouse.buttons & (1 << i)) != 0)
			{
				s_mouse.buttons &= ~(1 << i);
				
                // MW-2014-06-11: [[ Bug 12339 ]] Don't send a mouseRelease message in this case.
				if (s_mouse.was_control_click &&
					i == 0)
					MCPlatformCallbackSendMouseRelease(s_mouse.window, 2, true);
				else
					MCPlatformCallbackSendMouseRelease(s_mouse.window, i, true);
			}
	}
	
	s_mouse.grabbed = false;
	s_mouse.drag_button = 0xffffffff;
	s_mouse.click_count = 0;
	s_mouse.last_click_time = 0;
	s_mouse.was_control_click = false;

	MCPoint t_location;
	MCMacPlatformMapScreenNSPointToMCPoint([NSEvent mouseLocation], t_location);
	
	MCMacPlatformHandleMouseMove(t_location);
}

void MCMacPlatformSyncMouseBeforeDragging(void)
{
	// Release the mouse.
	uindex_t t_button_to_release;
	if (s_mouse.buttons != 0)
	{
		t_button_to_release = s_mouse.drag_button;
		if (t_button_to_release == 0xffffffffU)
			t_button_to_release = s_mouse.last_click_button;
		
		s_mouse.buttons = 0;
		s_mouse.grabbed = false;
		s_mouse.click_count = 0;
		s_mouse.last_click_time = 0;
		s_mouse.drag_button = 0xffffffff;
		s_mouse.was_control_click = false;
	}
	else
		t_button_to_release = 0xffffffff;
	
	if (s_mouse.window != nil)
	{
        // MW-2014-06-11: [[ Bug 12339 ]] Ensure mouseRelease is sent if drag is starting.
		if (t_button_to_release != 0xffffffff)
			MCPlatformCallbackSendMouseRelease(s_mouse.window, t_button_to_release, false);
		MCPlatformCallbackSendMouseLeave(s_mouse.window);
		
        // SN-2015-01-13: [[ Bug 14350 ]] The user can close the stack in
        //  a mouseLeave handler
        if (s_mouse.window != nil)
        {
            MCPlatformReleaseWindow(s_mouse.window);
            s_mouse.window = nil;
        }
	}
}

void MCMacPlatformSyncMouseAfterTracking(void)
{
	NSEvent *t_event;
	t_event = [NSEvent otherEventWithType:NSApplicationDefined
								 location:NSMakePoint(0, 0)
							modifierFlags:0
								timestamp:0
							 windowNumber:0
								  context:NULL
								  subtype:kMCMacPlatformMouseSyncEvent
									data1:0
									data2:0];
	[NSApp postEvent: t_event atStart: YES];
}

// [[ Bug 525 ]] Native modal panels (NSOpenPanel/NSSavePanel, NSAlert, print
//   panels) keep their window on screen for a short while after runModal
//   returns - the close animation is still running. A single mouse sync
//   posted at that point asks the window server what is under the pointer,
//   gets the still-fading panel back and so leaves s_mouse.window nil until
//   the user physically moves the mouse. How long the panel lingers depends
//   on how it was dismissed and on how quickly the engine gets back to the
//   event loop, so we retry for a short period until the mouse window is
//   re-established.
static const NSTimeInterval kMCMacPlatformMouseResyncInterval = 0.05;
static const uint32_t kMCMacPlatformMouseResyncMaxAttempts = 20; // ~1s

static void MCMacPlatformStopMouseResync(void)
{
    if (s_mouse.resync_timer != nil)
    {
        [s_mouse.resync_timer invalidate];
        [s_mouse.resync_timer release];
        s_mouse.resync_timer = nil;
    }
    s_mouse.resync_attempts = 0;
}

static void MCMacPlatformPostMouseResyncEvent(void)
{
	NSEvent *t_event;
	t_event = [NSEvent otherEventWithType:NSApplicationDefined
								 location:NSMakePoint(0, 0)
							modifierFlags:0
								timestamp:0
							 windowNumber:0
								  context:NULL
								  subtype:kMCMacPlatformMouseResyncEvent
									data1:0
									data2:0];
	[NSApp postEvent: t_event atStart: NO];
}

void MCMacPlatformHandleMouseResync(void)
{
    // Only step in while no mouse window has been established and the user
    // isn't in the middle of a press - a real mouse event has already done
    // the job (or is about to), and we must never disturb button state.
    if (s_mouse.window != nil || s_mouse.buttons != 0 || s_mouse.grabbed)
    {
        MCMacPlatformStopMouseResync();
        return;
    }

	MCPoint t_location;
	MCMacPlatformMapScreenNSPointToMCPoint([NSEvent mouseLocation], t_location);

    // Force the move to be processed even if the pointer hasn't moved.
	MCMacPlatformHandleMouseMove(t_location);

    if (s_mouse.window != nil)
        MCMacPlatformStopMouseResync();
}

void MCMacPlatformSyncMouseAfterModal(void)
{
    // Do the normal (destructive) sync first - this releases any button that
    // was down when the modal started, exactly as after menu tracking.
    MCMacPlatformSyncMouseAfterTracking();

    // Then keep checking until the panel's window has actually gone.
    MCMacPlatformStopMouseResync();
    s_mouse.resync_timer = [[NSTimer timerWithTimeInterval: kMCMacPlatformMouseResyncInterval
                                                   repeats: YES
                                                     block: ^(NSTimer *p_timer) {
        s_mouse.resync_attempts += 1;
        if (s_mouse.resync_attempts > kMCMacPlatformMouseResyncMaxAttempts)
        {
            MCMacPlatformStopMouseResync();
            return;
        }
        // Post rather than handle directly so the resulting mouseEnter /
        // mouseMove messages are dispatched from the normal event path.
        MCMacPlatformPostMouseResyncEvent();
    }] retain];
    [[NSRunLoop currentRunLoop] addTimer: s_mouse.resync_timer forMode: NSRunLoopCommonModes];
}

////////////////////////////////////////////////////////////////////////////////

@implementation com_runrev_livecode_MCWindowView (Mouse)

- (void)mouseDown: (NSEvent *)event
{
	// Save the mouse event for use when starting drag-drop
	MCMacPlatformSetLastMouseEvent(event);
	
	if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    if ([self useTextInput])
		if ([[self inputContext] handleEvent: event])
			return;
	
	[self handleMousePress: event isDown: YES];
}

- (void)mouseUp: (NSEvent *)event
{
    // Clear the mouse event used when starting drag-drop
    MCMacPlatformSetLastMouseEvent(nil);

    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    if ([self useTextInput])
		if ([[self inputContext] handleEvent: event])
			return;
	
	[self handleMousePress: event isDown: NO];
}

- (void)mouseMoved: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    [self handleMouseMove: event];
}

- (void)mouseDragged: (NSEvent *)event
{
    // Save the mouse event for use when starting drag-drop
    MCMacPlatformSetLastMouseEvent(event);

    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    if ([self useTextInput])
		if ([[self inputContext] handleEvent: event])
			return;
	
	[self handleMouseMove: event];
}

- (void)rightMouseDown: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    // [[ Bug ]] When a sheet is shown, for some reason we get rightMouseDown events.
    if ([[self window] attachedSheet] != nil)
        return;
    
	[self handleMousePress: event isDown: YES];
}

- (void)rightMouseUp: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
    return;
    
    // [[ Bug ]] When a sheet is shown, for some reason we get rightMouseDown events.
    if ([[self window] attachedSheet] != nil)
        return;
    
	[self handleMousePress: event isDown: NO];
}

- (void)rightMouseMoved: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    [self handleMouseMove: event];
}

- (void)rightMouseDragged: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    [self handleMouseMove: event];
}

- (void)otherMouseDown: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    // [[ Bug ]] When a sheet is shown, for some reason we get rightMouseDown events.
    if ([[self window] attachedSheet] != nil)
        return;
    
	[self handleMousePress: event isDown: YES];
}

- (void)otherMouseUp: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    // [[ Bug ]] When a sheet is shown, for some reason we get rightMouseDown events.
    if ([[self window] attachedSheet] != nil)
        return;
    
	[self handleMousePress: event isDown: NO];
}

- (void)otherMouseMoved: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    [self handleMouseMove: event];
}

- (void)otherMouseDragged: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    [self handleMouseMove: event];
}

- (void)mouseEntered: (NSEvent *)event
{
    // MW-2014-04-22: [[ Bug 12255 ]] mouseEntered can get sent before dragEntered and when it is
    //   it isn't possible to tell if a dragging operation is going to start. Thus we don't handle
    //   this message, and rely on the first mouseMove instead.
	//[self handleMouseMove: event];
}

- (void)mouseExited: (NSEvent *)event
{
    if (MCMacPlatformApplicationPseudoModalFor() != nil)
        return;
    
    [self handleMouseMove: event];
}

- (void)scrollWheel: (NSEvent *)event
{
	MCMacPlatformHandleModifiersChanged(MCMacPlatformMapNSModifiersToModifiers([event modifierFlags]));
	
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
	
	t_window -> ProcessMouseScroll([event deltaX], [event deltaY]);
}

//////////

- (void)handleMouseMove: (NSEvent *)event
{
	MCMacPlatformHandleModifiersChanged(MCMacPlatformMapNSModifiersToModifiers([event modifierFlags]));
	
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
	
	NSPoint t_location;
	t_location = [event locationInWindow];
	if ([event window] != nil)
		t_location = [[event window] convertBaseToScreen: t_location];
	
	t_window -> ProcessMouseMove(t_location);
}

- (void)handleMousePress: (NSEvent *)event isDown: (BOOL)pressed
{
	[self handleMouseMove: event];
	
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
	
	// Swap button numbers 1 and 2.
	NSUInteger t_button;
	if ([event buttonNumber] == 1)
		t_button = 2;
	else if ([event buttonNumber] == 2)
		t_button = 1;
	else
		t_button = [event buttonNumber];
	
	// Before the engine handles it, which may run a script that sets the
	// backdrop to none
	if (!pressed)
		MCMacPlatformBackdropMouseReleased(t_window);
	
	t_window -> ProcessMousePress(t_button, pressed == YES);
}

@end

////////////////////////////////////////////////////////////////////////////////
