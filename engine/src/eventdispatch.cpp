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
   Seth Morrow (2026) and Tom Perry (2026); its Git history and CHANGELOG.md
   say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "globals.h"
#include "currentstacks.h"
#include "lockmessages.h"
#include "engine-settings.h"
#include "inputstate.h"
#include "interface-settings.h"
#include "stack.h"
#include "card.h"
#include "field.h"
#include "mode.h"
#include "dispatch.h"
#include "eventqueue-events.h"
#include "debug.h"
#include "group.h"
#include "widget-events.h"

#include "graphics_util.h"

// Gives the events of the engine's own queue (eventqueue.cpp) to the stacks they are for, one at
// each turn of the main loop

////////////////////////////////////////////////////////////////////////////////

static uint32_t s_click_time = 0;
static uint32_t s_click_count = 0;

#if defined(__EMSCRIPTEN__)
// OXT-Beyond: true once the press that a button made has started a drag
// in a web standalone (or would have), so that it starts one at most
static bool s_drag_click = false;
#endif

////////////////////////////////////////////////////////////////////////////////

#ifdef _MOBILE

static bool s_touches_for_widget = false;

static void handle_touch(OXTStack *p_stack, OXTEventTouchPhase p_phase, uint32_t p_id, uint32_t p_taps, int32_t x, int32_t y)
{
    /* Touch messages might flow to a widget, or to a control.
     *
     * If a widget handles the first touch in a sequence, then the sequence is
     * considered grabbed by the widget event manager and should receive all
     * subsequent touch events in the sequence.
     *
     * If a widget does not handle the first touch in a sequence, then the
     * sequence is considered not grabbed by the widget event manager and no
     * touch events should flow into the widget event manager. */

	OXTTouch *&t_touches = OXTEventQueueTouches();

	OXTTouch *t_previous_touch;
	t_previous_touch = nil;
	
	OXTTouch *t_touch;
	t_touch = nil;
	
	OXTObject *t_target;
	t_target = nil;
	
	// IM-2013-09-30: [[ FullscreenMode ]] Translate touch location to stack coords
	OXTPoint t_touch_loc;
	t_touch_loc = p_stack->view_viewtostackloc(OXTPointMake(x, y));

    /* If true, then the event should be passed to the widget event manager
     * first. If the touches are already grabbed by a widget then the event
     * must be passed to the widget event manager. */
    bool t_widget_first = s_touches_for_widget;

    if (p_phase != kOXTEventTouchPhaseBegan)
    {
        for(t_touch = t_touches; t_touch != nil; t_previous_touch = t_touch, t_touch = t_touch -> next)
            if (t_touch -> id == p_id)
                break;
        
        /* If there is a touch, fetch the target and delete the touch record if it
         * is ending or cancelling a touch. */
        if (t_touch != nil)
        {
			if ((t_touch -> target).IsValid())
			{
				t_target = t_touch -> target;
			}
			
            // MW-2011-09-05: [[ Bug 9683 ]] Make sure we remove (and delete the touch) here if
            //   it is 'end' or 'cancelled' so that a cleartouches inside an invoked handler
            //   doesn't cause a crash.			
            if (p_phase == kOXTEventTouchPhaseEnded ||
				p_phase == kOXTEventTouchPhaseCancelled ||
				!(t_touch -> target).IsValid())
            {
                if (t_previous_touch == nil)
                    t_touches = t_touch -> next;
                else
                    t_previous_touch -> next = t_touch -> next;
                
                delete t_touch;
            }
        }
    }
    else
    {
        t_touch = new (nothrow) OXTTouch;
        t_touch -> next = t_touches;
        t_touch -> id = p_id;

        /* If the touch sequence isn't for widgets, then we must find a control
         * to send the event to. In this case, if this is the first touch in 
         * a sequence *and* the target is a widget, we must allow the widget
         * event manager to have a look at it. */
        if (!s_touches_for_widget)
        {
            t_target = p_stack -> getcurcard() -> hittest(t_touch_loc.x, t_touch_loc.y);
            if (t_target != nullptr)
            {
                if (t_touch->next == nullptr &&
                    t_target->gettype() == CT_WIDGET)
                {
                    t_widget_first = true;
                }
            
                t_touch -> target = t_target -> GetHandle();
            }
        }
        else
        {
            t_target = t_touches -> target;
            t_touch -> target = t_target -> GetHandle();
        }
        
        t_touches = t_touch;
    }
    
	if (t_target != nil)
	{
        /* If the touch must be passed to the widget event manager then do that
         * first. */
        if (t_widget_first)
        {
            /* If the widget handled the touch, or a widget has grabbed all
             * touches in a sequence (s_touches_for_widget == true), then
             * make sure all future touches are handled by the widget em and
             * don't fall through to the engine. */
            if (OXTWidgetGetEventManager()->event_touch(OXTObjectCast<OXTWidget>(t_target),
                                                  p_id, p_phase, t_touch_loc.x, t_touch_loc.y) ||
                s_touches_for_widget)
            {
                /* If this was touch event caused the sequence to end, then
                 * make sure future touch events reconsider the target. */
                s_touches_for_widget = t_touches != nullptr;
                return;
            }
        }
        
        switch(p_phase)
        {
            case kOXTEventTouchPhaseBegan:
                t_target -> message_with_args(OXTM_touch_start, p_id);
                break;
            case kOXTEventTouchPhaseMoved:
                t_target -> message_with_args(OXTM_touch_move, p_id, t_touch_loc.x, t_touch_loc.y);
                break;
            case kOXTEventTouchPhaseEnded:
                t_target -> message_with_args(OXTM_touch_end, p_id);
                break;
            case kOXTEventTouchPhaseCancelled:
                t_target -> message_with_args(OXTM_touch_release, p_id);
                break;
        }
	}
}

#endif

////////////////////////////////////////////////////////////////////////////////

// Whether a mouse event is for the stack that the mouse is in
static bool OXTEventQueueIsForMouseStack(OXTEvent *p_event)
{
	OXTStack *t_stack = OXTEventQueueGetMouseEventStack(p_event);
	return t_stack != nil && t_stack == OXTInputGetMouseStack();
}

static void OXTEventQueueDispatchEvent(OXTEvent *p_event)
{
	OXTEvent *t_event;
	t_event = p_event;

	OXTObject *t_menu;
	t_menu = OXTdispatcher -> getmenu();

	switch(t_event -> type)
	{
	case kOXTEventTypeNotify:
		t_event -> notify . callback(t_event -> notify . state, true);
		break;
			
	case kOXTEventTypeQuitApp:
	{
		switch(OXTDefaultStackGet()->getcard()->message(OXTM_shut_down_request))
		{
			case ES_PASS:
			case ES_NOT_HANDLED:
				OXTDefaultStackGet()->getcard()->message(OXTM_shut_down);
				OXTEngineQuitAndExitHandlers();
				break;
			default:
				break;
		}
	}
	break;

	case kOXTEventTypeSuspendApp:
		OXTDefaultStackGet()->getcard()->message(OXTM_suspend);
		break;
		
	case kOXTEventTypeResumeApp:
		OXTDefaultStackGet()->getcard()->message(OXTM_resume);
		break;
			
	case kOXTEventTypeUpdateMenu:
	{
		OXTObjectHandle t_target = t_event->menu.target;
		if (t_target.IsValid())
			t_target->message_with_valueref_args(OXTM_mouse_down, kOXTEmptyString);
	}
	break;

	case kOXTEventTypeMenuPick:
	{
		OXTObjectHandle t_target = t_event->menu.target;
		if (t_target.IsValid())
            // SN-2014-06-23: pick updated to StringRef
			t_target->message_with_valueref_args(OXTM_menu_pick, t_event -> menu . pick . string);
	}
	break;
			
	case kOXTEventTypeWindowReshape:
    {
		OXTStackHandle t_stack = t_event->window.stack;
        if (t_stack.IsValid())
        {
            t_stack->view_setbackingscale(t_event->window.scale);
            t_stack->view_configure(true);
        }
		break;
    }
			
	case kOXTEventTypeMouseFocus:
		if (t_event -> mouse . focus . inside)
		{
			// (a stack that is gone has no mouse: on a Mac its events stay in the queue)
			OXTStack *t_stack = OXTEventQueueGetMouseEventStack(t_event);
			if (t_stack == nil)
				break;

			if (OXTInputGetMouseStack() != t_stack)
			{
				OXTInputSetMouseStack(t_stack);
				t_stack -> enter();
			}

			// (a handler of mouseEnter can close the stack, and open or
			// close a menu)
			t_menu = OXTdispatcher -> getmenu();
			OXTObjectKeeper t_keeper(t_menu);
			if (t_menu != nil)
				t_menu -> mfocus(OXTInputGetMouseX(), OXTInputGetMouseY());
			else if (OXTInputGetMouseStack() != nil)
				OXTInputGetMouseStack() -> mfocus(OXTInputGetMouseX(), OXTInputGetMouseY());
		}
		else if (OXTEventQueueIsForMouseStack(t_event))
		{
			OXTInputGetMouseStack() -> munfocus();
			OXTInputSetMouseStack(nil);
		}
		break;

	case kOXTEventTypeMousePress:
		if (OXTEventQueueIsForMouseStack(t_event) || t_menu != nil)
		{
			if (t_event -> mouse . press . state == kOXTMousePressStateDown)
				OXTInputAddButtons(1 << t_event -> mouse . press . button);
			else
				OXTInputRemoveButtons(1 << t_event -> mouse . press . button);

			if (t_event -> mouse . press . state == kOXTMousePressStateDown)
			{
				if (t_event -> mouse . time - s_click_time < OXTInterfacePointerSettings() . double_time &&
					OXTU_abs(OXTInputGetClickX() - OXTInputGetMouseX()) < OXTInterfacePointerSettings() . double_delta &&
					OXTU_abs(OXTInputGetClickY() - OXTInputGetMouseY()) < OXTInterfacePointerSettings() . double_delta)
					s_click_count += 1;
				else
					s_click_count = 0;
                
                OXTInputSetClickLoc(OXTInputGetMouseX(), OXTInputGetMouseY());

#if defined(__EMSCRIPTEN__)
				s_drag_click = false;
#endif
			}
			else
				s_click_time = t_event -> mouse . time;

			OXTInputSetEventTime(t_event -> mouse . time);
			OXTInputSetModifiers(t_event -> mouse . press . modifiers);
			OXTInputSetClickStack(OXTInputGetMouseStack());

			OXTObject *t_target;
			t_target = t_menu != nil ? t_menu : OXTInputGetClickStack();
			
			// (a handler can delete what gets the event)
			OXTObjectKeeper t_keeper(t_target);

			if (t_event -> mouse . press . state == kOXTMousePressStateDown)
			{
				OXTInputSetTripleClick(s_click_count == 2);

				if (s_click_count != 1)
					t_target -> mdown(t_event -> mouse . press . button + 1);
				else
					t_target -> doubledown(t_event -> mouse . press . button + 1);
			}
			else if (t_event -> mouse . press . state == kOXTMousePressStateUp)
			{
				if (s_click_count != 1)
					t_target -> mup(t_event -> mouse . press . button + 1, false);
				else
					t_target -> doubleup(t_event -> mouse . press . button + 1);
			}
			else
			{
				s_click_count = 0;
				OXTInputSetTripleClick(false);
			
				// If the press was 'released' i.e. cancelled then we stop messages, mup then
				// dispatch a mouseRelease message ourselves.
                
                // FG-2013-10-09 [[ Bugfix 11208 ]]
                // CS_NO_MESSAGES only applies to the target and not the controls it contains
                // so the mouse up message (on mouseUp) sets sent when it isn't desired
                // Hopefully nobody depends on the old behaviour...
            
                //t_target -> setstate(True, CS_NO_MESSAGES);
				//t_target -> mup(t_event -> mouse . press . button + 1);
				//t_target -> setstate(False, CS_NO_MESSAGES);
                
                {
                    OXTMessagesLocked t_locked;
                    t_target -> mup(t_event -> mouse . press . button + 1, false);
                }
				
				t_target -> message_with_args(OXTM_mouse_release, t_event -> mouse . press . button + 1);
			}
		}
		break;

	case kOXTEventTypeMouseWheel:
		// Notice that we recompute mfocused twice - this is because calling the key handler
		// could invalidate mfocused in between.
		if (OXTEventQueueIsForMouseStack(t_event))
		{
			OXTObject *mfocused;
			
			mfocused = OXTInputGetMouseStack()->getcard()->getmfocused();
			if (mfocused == NULL)
				mfocused = OXTInputGetMouseStack() -> getcard();
			if (mfocused == NULL)
				mfocused = OXTInputGetMouseStack();
			
			OXTInputSetEventTime(t_event -> mouse . time);
			OXTInputSetModifiers(t_event -> mouse . wheel . modifiers);
			if (t_event -> mouse . wheel . dv != 0)
				mfocused -> kdown(kOXTEmptyString, t_event -> mouse . wheel . dv < 0 ? XK_WheelUp : XK_WheelDown);
			
			// (and the stack may be closed since, too)
			if (OXTInputGetMouseStack() == nil)
				break;
			
			mfocused = OXTInputGetMouseStack()->getcard()->getmfocused();
			if (mfocused == NULL)
				mfocused = OXTInputGetMouseStack() -> getcard();
			if (mfocused == NULL)
				mfocused = OXTInputGetMouseStack();
			
			if (t_event -> mouse . wheel . dh != 0)
				mfocused -> kdown(kOXTEmptyString, t_event -> mouse . wheel . dh < 0 ? XK_WheelLeft : XK_WheelRight);
		}
		break;

	case kOXTEventTypeMousePosition:
		if (OXTEventQueueIsForMouseStack(t_event) || t_menu != nil)
		{
			OXTInputSetEventTime(t_event -> mouse . time);
			OXTInputSetModifiers(t_event -> mouse . position . modifiers);

			OXTObject *t_target;
			t_target = t_menu != nil ? t_menu : OXTInputGetMouseStack();
			
			// IM-2013-09-30: [[ FullscreenMode ]] Translate mouse location to stack coords
			OXTPoint t_mouseloc;
			t_mouseloc = OXTPointMake(t_event->mouse.position.x, t_event->mouse.position.y);
			
			// IM-2013-10-03: [[ FullscreenMode ]] Transform mouseloc based on the mousestack
			// (while a menu is open, the mouse can be in no stack)
			if (OXTInputGetMouseStack() != nil)
				t_mouseloc = OXTInputGetMouseStack()->windowtostackloc(t_mouseloc);
			
			OXTInputSetMouseLoc(t_mouseloc.x, t_mouseloc.y);

			OXTObjectKeeper t_keeper(t_target);
			t_target -> mfocus(t_mouseloc . x, t_mouseloc . y);

#if defined(__EMSCRIPTEN__)
			// OXT-Beyond: a web standalone starts a drag as the desktop
			// engines do (w32-mouse.cpp, mac-mouse.mm): when the mouse has
			// moved dragDelta points from where a button went down, while
			// it is still down. The page then follows the drag
			// (OXTScreenDC::dodragdrop(), em-dc.cpp). Mobile engines have
			// no drag and drop.
			if (t_menu == nil && OXTInputGetButtons() != 0 && !s_drag_click &&
				OXTInputGetMouseStack() != nil && OXTInputGetClickStack() == OXTInputGetMouseStack() &&
				(OXTU_abs(OXTInputGetMouseX() - OXTInputGetClickX()) >= OXTInterfacePointerSettings() . drag_delta ||
				 OXTU_abs(OXTInputGetMouseY() - OXTInputGetClickY()) >= OXTInterfacePointerSettings() . drag_delta))
			{
				s_drag_click = true;
				OXTdispatcher -> wmdrag(OXTInputGetMouseStack() -> getwindow());
			}
#endif
		}
		break;

	case kOXTEventTypeKeyFocus:
    {
		OXTStackHandle t_stack = t_event->key.stack;
		
		if (t_stack.IsValid())
		{
			if (t_event -> key . focus . owner)
				t_stack->kfocus();
			else
				t_stack->kunfocus();
		}
		break;
    }

	case kOXTEventTypeKeyPress:
		{
			OXTStackHandle t_stack = t_event->key.stack;

			OXTObject *t_target = t_menu != nil ? t_menu : t_stack;
			OXTObjectKeeper t_keeper(t_target);

			OXTInputSetModifiers(t_event -> key . press . modifiers);

			OXTAutoStringRef t_char;

			if (t_event -> key . press . char_code == 0)
			{
				// If 'char_code' is 0, then this key press has not generated a
				// character.
				t_char = kOXTEmptyString;
			}
			else
			{
				// Otherwise 'char_code' is the unicode codepoint, so first map to
				// UTF-16 codeunits
				unichar_t t_unichars[2];
				uindex_t t_length = 1;
				if (OXTUnicodeCodepointToSurrogates(t_event->key.press.char_code, t_unichars[0], t_unichars[1]))
					t_length = 2;

				// Now the string is created with the appropriate unicode-capable function
				OXTStringCreateWithChars(t_unichars, t_length, &t_char);
			}

			if (t_event->key.press.state == kOXTEventKeyStateDown || t_event->key.press.state == kOXTEventKeyStatePressed)
				t_target -> kdown(*t_char, t_event -> key . press . key_code);

			if (t_event->key.press.state == kOXTEventKeyStateUp || t_event->key.press.state == kOXTEventKeyStatePressed)
				t_target -> kup(*t_char, t_event -> key . press . key_code);
		}
		break;

	case kOXTEventTypeImeCompose:
		{
			OXTField *t_field = OXTField::getactive();
			if (t_field == nil)
				break;

			if (t_event -> ime . compose . enabled)
				t_field -> startcomposition();
			else
				t_field -> stopcomposition(True, False);

			t_field -> setcompositioncursoroffset(t_event -> ime . compose . offset * 2);

			OXTAutoStringRef t_unichars;
			OXTStringCreateWithChars((const unichar_t *)t_event->ime.compose.chars, t_event->ime.compose.char_count, &t_unichars);
			
			// MW-2012-02-13: [[ Block Unicode ]] Use the new 'finsert' method in
			//   unicode mode.
			t_field -> finsertnew(FT_IMEINSERT, *t_unichars, LCH_UNICODE);

			// (A handler of the messages about the text may have deleted the field)
			t_field = OXTField::getactive();
			if (t_field != nil && t_event -> ime . compose . enabled)
			{
				OXTRectangle r;
				t_field -> getcompositionrect(r, -1);
				OXTModeConfigureIme(t_field -> getstack(), true, r . x, r . y + r . height);
			}
		}
        break;
            
    case kOXTEventTypeCustom:
        t_event -> custom . event -> Dispatch();
        break;
		
	case kOXTEventTypeTouch:

	{
#ifdef _MOBILE
		OXTStackHandle t_stack(t_event->touch.stack);
        if (t_stack)
        {
            handle_touch(t_stack, t_event->touch.phase, t_event->touch.id, t_event->touch.taps, t_event->touch.x, t_event->touch.y);
        }
#else
        OXTUnreachable();
#endif

		break;
	}
		
	case kOXTEventTypeMotion:
#ifdef _MOBILE
		{
			OXTNameRef t_message;
			OXTStringRef t_motion;
			switch(t_event -> motion . type)
			{
				case kOXTEventMotionShakeBegan:
					t_motion = OXTSTR("shake");
					t_message = OXTM_motion_start;
					break;
				case kOXTEventMotionShakeEnded:
					t_motion = OXTSTR("shake");
					t_message = OXTM_motion_end;
					break;
				case kOXTEventMotionShakeCancelled:
					t_motion = OXTSTR("shake");
					t_message = OXTM_motion_release;
					break;
			}
			
			OXTDefaultStackGet() -> getcurcard() -> message_with_valueref_args(t_message, t_motion);
		}
#else
		OXTUnreachable();
#endif
		break;
		
	case kOXTEventTypeAcceleration:
#ifdef _MOBILE
		{
			OXTAutoStringRef t_value;
            /* UNCHECKED */ OXTStringFormat(&t_value, "%.6f,%.6f,%.6f,%f", t_event -> acceleration . x, t_event -> acceleration . y, t_event -> acceleration . z, t_event -> acceleration . t);
			OXTDefaultStackGet() -> getcurcard() -> message_with_valueref_args(OXTM_acceleration_changed, *t_value);
		}
#else
		OXTUnreachable();
#endif
		break;
		
	case kOXTEventTypeOrientation:
#ifdef _MOBILE
		OXTDefaultStackGet() -> getcurcard() -> message(OXTM_orientation_changed);
#else
		OXTUnreachable();
#endif
		break;
		
	case kOXTEventTypeLocation:
#ifdef _MOBILE
		OXTDefaultStackGet() -> getcurcard() -> message(t_event -> location . error == nil ? OXTM_location_changed : OXTM_location_error);
#else
		OXTUnreachable();
#endif
		break;
		
	case kOXTEventTypeHeading:
#ifdef _MOBILE
		OXTDefaultStackGet() -> getcurcard() -> message(t_event -> location . error == nil ? OXTM_heading_changed : OXTM_heading_error);
#else
		OXTUnreachable();
#endif
		break;
	}
}

bool OXTEventQueueDispatch(void)
{
	OXTEvent *t_event;
	t_event = OXTEventQueueTakeFirst();
	if (t_event == nil)
		return false;

	// (what is for a stack that is gone is for nobody, also not for an open menu. On a Mac
	// the events of a stack that is deleted stay in the queue)
	OXTStackHandle t_stack = OXTEventQueueGetEventStack(t_event);
	if (!t_stack . IsBound() || t_stack . IsValid())
		OXTEventQueueDispatchEvent(t_event);
	
	OXTEventQueueDestroyEvent(t_event);
	
	return true;
}
