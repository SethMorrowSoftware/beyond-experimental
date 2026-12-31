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
#include "eventqueue.h"
#include "debug.h"
#include "group.h"
#include "widget-events.h"

#include "resolution.h"

#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

#ifdef _MOBILE
static void handle_touch(OXTStack *p_stack, OXTEventTouchPhase p_phase, uint32_t p_id, uint32_t p_taps, int32_t x, int32_t y);
#endif

////////////////////////////////////////////////////////////////////////////////

enum OXTEventType
{
	kOXTEventTypeNotify,
	
	kOXTEventTypeQuitApp,
	kOXTEventTypeSuspendApp,
	kOXTEventTypeResumeApp,
	
	kOXTEventTypeUpdateMenu,
	kOXTEventTypeMenuPick,
	
	kOXTEventTypeWindowReshape,

	kOXTEventTypeMouseFocus,
	kOXTEventTypeMousePress,
	kOXTEventTypeMouseWheel,
	kOXTEventTypeMousePosition,

	kOXTEventTypeKeyFocus,
	kOXTEventTypeKeyPress,

	kOXTEventTypeImeCompose,

	kOXTEventTypeTouch,
	kOXTEventTypeMotion,
	kOXTEventTypeAcceleration,
	kOXTEventTypeOrientation,
	kOXTEventTypeLocation,
	kOXTEventTypeHeading,
	
	kOXTEventTypeCustom,
};

// Pointers to objects inside this structure shouldn't really be a raw
// OXTObjectProxy* but we can't embed the OXTObjectHandle RAII class here as it
// cannot be placed inside a union (without some C++11 magic).
// [[ C++11 ]] Refactor this to store the handles directly
struct OXTEvent
{
	OXTEvent *next;
	OXTEventType type;
	union
	{
		struct
		{
			OXTEventQueueNotifyCallback callback;
			void *state;
		} notify;

		struct
		{
			OXTObjectProxy<OXTStack>* stack;
			OXTGFloat scale;
		} window;
		
		struct
		{
            
            OXTObjectProxy<>* target;
			union 
			{
				struct
				{
                    // SN-2014-06-23: pick updated to StringRef
					OXTStringRef string;
				} pick;
			};
		} menu;
		
		struct
		{
			uint32_t time;
			OXTObjectProxy<OXTStack>* stack;
			union
			{
				struct
				{
					bool inside;
				} focus;
				struct
				{
					uint32_t modifiers;
					OXTMousePressState state;
					int32_t button;
				} press;
				struct
				{
					uint32_t modifiers;
					int32_t dh, dv;
				} wheel;
				struct
				{
					uint32_t modifiers;
					int32_t x, y;
				} position;
			};
		} mouse;

		struct
		{
			OXTObjectProxy<OXTStack>* stack;
			union
			{
				struct
				{
					bool owner;
				} focus;
				struct
				{
					uint32_t modifiers;
					uint32_t key_code;
					uint32_t char_code;
					OXTEventKeyState state;
				} press;
			};
		} key;

		struct
		{
			OXTObjectProxy<OXTStack>* stack;
			union
			{
				struct
				{
					bool enabled;
					uint32_t offset;
					uint32_t char_count;
					uint16_t *chars;
				} compose;
			};
		} ime;
		
		struct
		{
			OXTObjectProxy<OXTStack>* stack;
			OXTEventTouchPhase phase;
			uint32_t id;
			uint32_t taps;
			int32_t x;
			int32_t y;
		} touch;
		
		struct
		{
			OXTObjectProxy<OXTStack>* stack;
			OXTEventMotionType type;
		} motion;
		
		struct
		{
			double x, y, z, t;
		} acceleration;
		
		struct
		{
			const char *error;
		} location;
		
		struct
		{
			OXTCustomEvent *event;
		} custom;
	};
};

typedef bool (*OXTEventQueueFilterCallback)(void *context, OXTEvent *event);

static OXTEvent *s_first_event = nil;
static OXTEvent *s_last_event = nil;

static uint32_t s_click_time = 0;
static uint32_t s_click_count = 0;

#if defined(__EMSCRIPTEN__)
// OXT-Beyond: true once the press that a button made has started a drag
// in a web standalone (or would have), so that it starts one at most
static bool s_drag_click = false;
#endif

////////////////////////////////////////////////////////////////////////////////

bool OXTEventQueueInitialize(void)
{
	s_first_event = nil;
	s_last_event = nil;
#ifdef FEATURE_PLATFORM_URL
	OXTUrlSendEventsTo(OXTEventQueuePostCustom);
#endif
	return true;
}

void OXTEventQueueFinalize(void)
{
	while(s_first_event != nil)
	{
		OXTEvent *t_event;
		t_event = s_first_event;
		s_first_event = s_first_event -> next;

		switch(t_event -> type)
		{
		case kOXTEventTypeNotify:
			t_event -> notify . callback(t_event -> notify . state, false);
			break;
		default:
			break;
		}

		if (t_event -> type == kOXTEventTypeImeCompose)
			OXTMemoryDeleteArray(t_event -> ime . compose . chars);

		OXTMemoryDelete(t_event);
	}

	s_first_event = nil;
	s_last_event = nil;
}

////////////////////////////////////////////////////////////////////////////////

// The stack that a mouse event is for, nil when it has been deleted since
static OXTStack *OXTEventQueueGetMouseEventStack(OXTEvent *p_event)
{
	OXTStackHandle t_stack = p_event -> mouse . stack;
	return t_stack . IsValid() ? t_stack . Get() : nil;
}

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

static void OXTEventQueueRemoveEvent(OXTEvent *p_event)
{
	if (s_first_event == p_event)
	{
		s_first_event = p_event -> next;
		if (s_first_event == nil)
			s_last_event = nil;
	}
	else
	{
		OXTEvent *t_previous;
		for(t_previous = s_first_event; t_previous -> next != p_event; t_previous = t_previous -> next)
			;
		t_previous -> next = p_event -> next;
		if (s_last_event == p_event)
			s_last_event = t_previous;
	}
}

static OXTObjectProxy<OXTStack>* OXTEventQueueGetEventStack(OXTEvent *p_event)
{
	switch(p_event -> type)
	{
		case kOXTEventTypeWindowReshape:
			return p_event -> window . stack;
			
		case kOXTEventTypeMouseFocus:
		case kOXTEventTypeMousePress:
		case kOXTEventTypeMouseWheel:
		case kOXTEventTypeMousePosition:
			return p_event -> mouse . stack;
			
		case kOXTEventTypeKeyFocus:
		case kOXTEventTypeKeyPress:
			return p_event -> key . stack;
			
		case kOXTEventTypeImeCompose:
			return p_event -> ime . stack;
			
		default:
			break;
	}
	
	return nil;
}

static void OXTEventQueueDestroyEvent(OXTEvent *p_event)
{
    if (p_event -> type == kOXTEventTypeImeCompose)
        OXTMemoryDeleteArray(p_event -> ime . compose . chars);
    else if (p_event -> type == kOXTEventTypeUpdateMenu)
    {
		OXTObjectHandle(p_event->menu.target).ExternalRelease();
    }
    else if (p_event -> type == kOXTEventTypeMenuPick)
    {
		OXTObjectHandle(p_event->menu.target).ExternalRelease();
        OXTValueRelease(p_event -> menu . pick . string);
    }
    else if (OXTEventQueueGetEventStack(p_event) != nil)
    {
        OXTStackHandle(OXTEventQueueGetEventStack(p_event)).ExternalRelease();
    }
    else if (p_event -> type == kOXTEventTypeCustom)
    {
        p_event -> custom . event -> Destroy();
    }
    
    OXTMemoryDelete(p_event);
}

bool OXTEventQueueDispatch(void)
{
	if (s_first_event == nil)
		return false;

	OXTEvent *t_event;
	t_event = s_first_event;
	if (t_event -> next == nil)
		s_first_event = s_last_event = nil;
	else
		s_first_event = s_first_event -> next;

	// (what is for a stack that is gone is for nobody, also not for an open menu. On a Mac
	// the events of a stack that is deleted stay in the queue)
	OXTStackHandle t_stack = OXTEventQueueGetEventStack(t_event);
	if (!t_stack . IsBound() || t_stack . IsValid())
		OXTEventQueueDispatchEvent(t_event);
	
	OXTEventQueueDestroyEvent(t_event);
	
	return true;
}

void OXTEventQueueFlush(OXTStack *p_stack)
{
	bool t_changed;
	do
	{
		t_changed = false;
		for(OXTEvent *t_event = s_first_event; t_event != nil; t_event = t_event -> next)
        {
			OXTStackHandle t_stack = OXTEventQueueGetEventStack(t_event);
            
            // Remove events referencing this stack or any dead stack
            if (t_stack.IsBound() && (!t_stack.IsValid() || t_stack.UnsafeGet() == p_stack))
			{
				OXTEventQueueRemoveEvent(t_event);
				OXTEventQueueDestroyEvent(t_event);
				t_changed = true;
				break;
			}
        }
	}
	while(t_changed);
}

void OXTEventQueueFilter(OXTEventQueueFilterCallback p_callback, void *p_context)
{
	OXTEvent *t_new_first_event, *t_new_last_event;
	t_new_first_event = nil;
	t_new_last_event = nil;
	
	OXTEvent *t_event;
	t_event = s_first_event;
	while(t_event != nil)
	{
		OXTEvent *t_next_event;
		t_next_event = t_event -> next;
		
		if (p_callback(p_context, t_event))
		{
			if (t_new_last_event == nil)
				t_new_first_event = t_event;
			else
				t_new_last_event -> next = t_event;
			t_new_last_event = t_event;
		}
		else
			OXTEventQueueDestroyEvent(t_event);
		
		t_event = t_next_event;
	}
	
	s_first_event = t_new_first_event;
	s_last_event = t_new_last_event;
	
	if (s_last_event != nil)
		s_last_event -> next = nil;
}

// Search through the eventqueue for a mouse click (mousedown followed by mouseup)
// and remove it from the queue. This will also remove all but the last mousemove.
bool OXTEventQueueGetMouseClick(uint32_t p_button)
{
	// Look for the first mouse down event in the queue
	OXTEvent *t_mouse_down, *t_mouse_move;
	t_mouse_down = nil;
    t_mouse_move = nil;
	for(OXTEvent *t_event = s_first_event; t_event != nil; t_event = t_event -> next)
	{
		if (t_event -> type == kOXTEventTypeMousePosition)
			t_mouse_move = t_event;
		if (t_event -> type == kOXTEventTypeMousePress &&
			t_event -> mouse . press . state == kOXTMousePressStateDown &&
		    (p_button == 0 || (uint32_t) t_event -> mouse . press . button == p_button))
		{
			t_mouse_down = t_event;
			break;
		}
	}
	
	if (t_mouse_down == nil)
		return false;
	
	// Look for a subsequent mouse up event in the queue
	OXTEvent *t_mouse_up;
	t_mouse_up = nil;
	for(OXTEvent *t_event = t_mouse_down -> next; t_event != nil; t_event = t_event -> next)
		if (t_event -> type == kOXTEventTypeMousePress &&
			t_event -> mouse . press . state == kOXTMousePressStateUp &&
		    (p_button == 0 || (uint32_t) t_event -> mouse . press . button == p_button))
		{
			t_mouse_up = t_event;
			break;
		}
	
	if (t_mouse_up == nil)
		return false;
	
	// The mouse can have come into the stack with the click: then the event
	// that says so is still in the queue.
	OXTStack *t_stack;
	t_stack = OXTInputGetMouseStack();
	if (t_stack == nil)
		t_stack = OXTEventQueueGetMouseEventStack(t_mouse_up);
	
	OXTInputSetModifiers(t_mouse_up -> mouse . press . modifiers);
	OXTInputSetClickStack(t_stack);
    
    // If there is a mouse-move event then update the clickloc with that position
    // otherwise use the mouse's place.
    if (t_mouse_move != nil)
    {
        // Take into account fullscreenmode.
        OXTPoint t_mouseloc;
        t_mouseloc = OXTPointMake(t_mouse_move->mouse.position.x, t_mouse_move->mouse.position.y);
        if (t_stack != nil)
            t_mouseloc = t_stack->windowtostackloc(t_mouseloc);
        
        OXTInputSetClickLoc(t_mouseloc . x, t_mouseloc . y);
	}
    else
        OXTInputSetClickLoc(OXTInputGetMouseX(), OXTInputGetMouseY());
    
	// Now remove *all* mouse events from the queue up to and including the
	// mouse up.
	OXTEvent *t_event;
	t_event = s_first_event;
	for(;;)
	{
		OXTEvent *t_next;
		t_next = t_event -> next;
		
		if (t_event -> type == kOXTEventTypeMouseFocus ||
			t_event -> type == kOXTEventTypeMousePosition ||
			t_event -> type == kOXTEventTypeMousePress ||
			t_event -> type == kOXTEventTypeMouseWheel)
		{
			OXTEventQueueRemoveEvent(t_event);
			OXTEventQueueDestroyEvent(t_event);
		}
		
		if (t_event == t_mouse_up)
			break;
		
		t_event = t_next;
	}
	
	return true;
}

static bool OXTEventQueueEventIsMouse(OXTEvent *p_event)
{
	return p_event -> type == kOXTEventTypeMouseFocus ||
		p_event -> type == kOXTEventTypeMousePosition ||
		p_event -> type == kOXTEventTypeMousePress ||
		p_event -> type == kOXTEventTypeMouseWheel;
}

////////////////////////////////////////////////////////////////////////////////

static bool OXTEventQueuePost(OXTEventType p_type, OXTEvent*& r_event)
{
	OXTEvent *t_event;
	if (!OXTMemoryNew(t_event))
		return false;

	if (s_last_event == nil)
		s_first_event = s_last_event = t_event;
	else
	{
		s_last_event -> next = t_event;
		s_last_event = t_event;
	}

	t_event -> type = p_type;
	
	// MW-2011-08-16: [[ Wait ]] Ping any running wait loop to make sure it
	//   picks up the new event if it wants to.
	OXTscreen -> pingwait();
	
	r_event = t_event;

	return true;
}

static bool OXTEventQueuePostAtFront(OXTEventType p_type, OXTEvent*& r_event)
{
	OXTEvent *t_event;
	if (!OXTMemoryNew(t_event))
		return false;
	
	if (s_first_event == nil)
		s_first_event = s_last_event = t_event;
	else
	{
		t_event -> next = s_first_event;
		s_first_event = t_event;
	}
	
	t_event -> type = p_type;
	
	// MW-2011-08-16: [[ Wait ]] Ping any running wait loop to make sure it
	//   picks up the new event if it wants to.
	OXTscreen -> pingwait();
	
	r_event = t_event;
	
	return true;
}

//////////

bool OXTEventQueuePostNotify(OXTEventQueueNotifyCallback p_callback, void *p_state)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePost(kOXTEventTypeNotify, t_event))
		return false;

	t_event -> notify . callback = p_callback;
	t_event -> notify . state = p_state;

	return true;
}

//////////

// IM-2014-02-14: [[ HiDPI ]] Post backing scale changes with window reshape message
OXT_DLLEXPORT_DEF
bool OXTEventQueuePostWindowReshape(OXTStack *p_stack, OXTGFloat p_backing_scale)
{
	// We look through the current event queue, looking for the last window
	// reshape event for this stack and coalesce the event.
	OXTEvent *t_event;
	t_event = nil;
	for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event -> next)
    {
        if (t_new_event -> type == kOXTEventTypeWindowReshape)
        {
            OXTStackHandle t_stack = t_new_event->window.stack;
            if (t_stack.IsValid() && t_stack == p_stack)
            {
                t_event = t_new_event;
            }
        }
    }

	// If we found an event, remove it since we are about to replace it
	// with a more recent mouse position event.
	if (t_event != nil)
	{
		OXTEventQueueRemoveEvent(t_event);
		OXTEventQueueDestroyEvent(t_event);
	}

	if (!OXTEventQueuePost(kOXTEventTypeWindowReshape, t_event))
		return false;
	
	t_event -> window . stack = p_stack->GetHandle().ExternalRetain();
	t_event -> window . scale = p_backing_scale;
	
	return true;
}

//////////

static bool OXTEventQueuePostMouse(OXTEventType p_type, OXTStack *p_stack, uint32_t p_time, OXTEvent*& r_event)
{
	if (!OXTEventQueuePost(p_type, r_event))
		return false;

	r_event -> mouse . stack = p_stack->GetHandle().ExternalRetain();
	r_event -> mouse . time = p_time;

	return true;
}

OXT_DLLEXPORT_DEF
bool OXTEventQueuePostMouseFocus(OXTStack *p_stack, uint32_t p_time, bool p_inside)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePostMouse(kOXTEventTypeMouseFocus, p_stack, p_time, t_event))
		return false;
	
	t_event -> mouse . focus . inside = p_inside;

	//OXTLog("MouseFocus(%p, %d, %d)", p_stack, p_time, p_inside);
	
	return true;
}

OXT_DLLEXPORT_DEF
bool OXTEventQueuePostMousePress(OXTStack *p_stack, uint32_t p_time, uint32_t p_modifiers, OXTMousePressState p_state, int32_t p_button)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePostMouse(kOXTEventTypeMousePress, p_stack, p_time, t_event))
		return false;

	t_event -> mouse . press . modifiers = p_modifiers;
	t_event -> mouse . press . state = p_state;
	t_event -> mouse . press . button = p_button;
	
	//OXTLog("MousePress(%p, %d, %d, %d, %d)", p_stack, p_time, p_modifiers, p_state, p_button);
	
	return true;
}

bool OXTEventQueuePostMouseWheel(OXTStack *p_stack, uint32_t p_time, uint32_t p_modifiers, int32_t p_dh, int32_t p_dv)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePostMouse(kOXTEventTypeMouseWheel, p_stack, p_time, t_event))
		return false;

	t_event -> mouse . wheel . modifiers = p_modifiers;
	t_event -> mouse . wheel . dh = p_dh;
	t_event -> mouse . wheel . dv = p_dv;

	return true;
}

OXT_DLLEXPORT_DEF
bool OXTEventQueuePostMousePosition(OXTStack *p_stack, uint32_t p_time, uint32_t p_modifiers, int32_t p_x, int32_t p_y)
{
	// We look through the current event queue, looking for the last mouse
	// position event for this stack. If we encounter a press, wheel or focus
	// event, we reset our search.
	OXTEvent *t_event;
	t_event = nil;
	for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event -> next)
		if (OXTEventQueueEventIsMouse(t_new_event) &&
			OXTStackHandle(t_new_event->mouse.stack) == p_stack)
		{
			if (t_new_event -> type == kOXTEventTypeMousePosition)
				t_event = t_new_event;
			else
				t_event = nil;
		}
	
	// If we found an event, remove it since we are about to replace it
	// with a more recent mouse position event.
	if (t_event != nil)
	{
		OXTEventQueueRemoveEvent(t_event);
		OXTEventQueueDestroyEvent(t_event);
	}
		
	if (!OXTEventQueuePostMouse(kOXTEventTypeMousePosition, p_stack, p_time, t_event))
		return false;

	t_event -> mouse . position . modifiers = p_modifiers;
	t_event -> mouse . position . x = p_x;
	t_event -> mouse . position . y = p_y;
	
	//OXTLog("MousePosition(%p, %d, %d, %d, %d)", p_stack, p_time, p_modifiers, p_x, p_y);
	
	return true;
}

OXT_DLLEXPORT_DEF
bool OXTEventQueuePostKeyFocus(OXTStack *p_stack, bool p_owner)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePost(kOXTEventTypeKeyFocus, t_event))
		return false;

	t_event -> key . stack = p_stack->GetHandle().ExternalRetain();
	t_event -> key . focus . owner = p_owner;

	return true;
}

OXT_DLLEXPORT_DEF
bool OXTEventQueuePostKeyPress(OXTStack *p_stack, uint32_t p_modifiers, uint32_t p_char_code, uint32_t p_key_code, OXTEventKeyState p_key_state)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePost(kOXTEventTypeKeyPress, t_event))
		return false;

	t_event -> key . stack = p_stack->GetHandle().ExternalRetain();
	t_event -> key . press . modifiers = p_modifiers;
	t_event -> key . press . char_code = p_char_code;
	t_event -> key . press . key_code = p_key_code;
	t_event -> key . press . state = p_key_state;

	return true;
}

OXT_DLLEXPORT_DEF
bool OXTEventQueuePostImeCompose(OXTStack *p_stack, bool p_enabled, uint32_t p_offset, const uint16_t *p_chars, uint32_t p_char_count)
{
	// Fix for menu crash: Check for null stack pointer
	if (p_stack == nullptr)
		return false;
	
	uint16_t *t_new_chars;
	if (!OXTMemoryNewArray(p_char_count, t_new_chars))
		return false;

	OXTEvent *t_event;
	if (!OXTEventQueuePost(kOXTEventTypeImeCompose, t_event))
	{
		OXTMemoryDeleteArray(t_new_chars);
		return false;
	}

	t_event -> ime . stack = p_stack->GetHandle().ExternalRetain();
	t_event -> ime . compose . enabled = p_enabled;
	t_event -> ime . compose . offset = p_offset;
	t_event -> ime . compose . chars = t_new_chars;
	t_event -> ime . compose . char_count = p_char_count;

	OXTMemoryCopy(t_new_chars, p_chars, sizeof(uint16_t) * p_char_count);

	return true;
}

bool OXTEventQueuePostQuitApp(void)
{
	OXTEvent *t_event;
	return OXTEventQueuePost(kOXTEventTypeQuitApp, t_event);
}

bool OXTEventQueuePostSuspendApp(void)
{
	OXTEvent *t_event;
	return OXTEventQueuePost(kOXTEventTypeSuspendApp, t_event);
}

bool OXTEventQueuePostResumeApp(void)
{
	OXTEvent *t_event;
	return OXTEventQueuePost(kOXTEventTypeResumeApp, t_event);
}

bool OXTEventQueuePostUpdateMenu(OXTObjectHandle p_target)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePost(kOXTEventTypeUpdateMenu, t_event))
		return false;
    
	t_event -> menu . target = p_target.ExternalRetain();
    
	return true;
}

bool OXTEventQueuePostMenuPick(OXTObjectHandle p_target, OXTStringRef p_string)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePost(kOXTEventTypeMenuPick, t_event))
		return false;

	t_event -> menu . target = p_target.ExternalRetain();
    
    // SN-2014-06-23: pick updated to StringRef
	return OXTStringCopy(p_string, t_event -> menu . pick . string);
}

bool OXTEventQueuePostCustom(OXTCustomEvent *p_event)
{
	bool t_success;
	t_success = true;
	
	OXTEvent *t_event;
	t_event = nil;
	if (t_success)
		t_success = OXTEventQueuePost(kOXTEventTypeCustom, t_event);
    
	if (t_success)
		t_event -> custom . event = p_event;
	
	return t_success;
}

bool OXTEventQueuePostCustomAtFront(OXTCustomEvent *p_event)
{
	bool t_success;
	t_success = true;
	
	OXTEvent *t_event;
	t_event = nil;
	if (t_success)
		t_success = OXTEventQueuePostAtFront(kOXTEventTypeCustom, t_event);
	
	if (t_success)
		t_event -> custom . event = p_event;
	
	return t_success;
}

////////////////////////////////////////////////////////////////////////////////

#ifdef _MOBILE

struct OXTTouch
{
	OXTTouch *next;
	uint32_t id;
	int32_t x, y;
	OXTObjectHandle target;
};

static OXTTouch *s_touches = nil;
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
        for(t_touch = s_touches; t_touch != nil; t_previous_touch = t_touch, t_touch = t_touch -> next)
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
                    s_touches = t_touch -> next;
                else
                    t_previous_touch -> next = t_touch -> next;
                
                delete t_touch;
            }
        }
    }
    else
    {
        t_touch = new (nothrow) OXTTouch;
        t_touch -> next = s_touches;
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
            t_target = s_touches -> target;
            t_touch -> target = t_target -> GetHandle();
        }
        
        s_touches = t_touch;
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
                s_touches_for_widget = s_touches != nullptr;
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

// Clear all touch state.
static void clear_touches(void)
{
	while(s_touches != nil)
	{
		OXTTouch *t_touch;
		t_touch = s_touches;
		s_touches = s_touches -> next;
		
		delete t_touch;
	}
}

bool OXTEventQueuePostTouch(OXTStack *p_stack, OXTEventTouchPhase p_phase, uint32_t p_id, uint32_t p_taps, int32_t p_x, int32_t p_y)
{
	OXTEvent *t_event = nil;
	
	// If there is an existing unhandled touch move event in the queue, this new
	// one can be coalesced with it.
	bool t_existing = false;
	if (p_phase == kOXTEventTouchPhaseMoved)
	{
		for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event->next)
		{
			if (t_new_event -> type == kOXTEventTypeTouch &&
				OXTStackHandle(t_new_event->touch.stack) == p_stack &&
				t_new_event->touch.id == p_id &&
				t_new_event->touch.phase == p_phase)
			{
				t_event = t_new_event;
				t_existing = true;
			}
		}
	}
	
	// If there was no existing event, create and add a new one
	if (t_event == nil &&
		!OXTEventQueuePost(kOXTEventTypeTouch, t_event))
		return false;
	
	// Store a reference to the stack if this is a newly-created event
	if (!t_existing)
		t_event->touch.stack = p_stack->GetHandle().ExternalRetain();
	
	// Set the touch event parameters
	t_event -> touch . phase = p_phase;
	t_event -> touch . id = p_id;
	t_event -> touch . taps = p_taps;
	t_event -> touch . x = p_x;
	t_event -> touch . y = p_y;
	
	return true;
}

bool OXTEventQueuePostMotion(OXTStack *p_stack, OXTEventMotionType p_type, uint32_t p_timestamp)
{
	OXTEvent *t_event;
	if (!OXTEventQueuePost(kOXTEventTypeMotion, t_event))
		return false;
	
	t_event -> motion . stack = p_stack->GetHandle().ExternalRetain();
	t_event -> motion . type = p_type;
	
	return true;	
}

bool OXTEventQueuePostAccelerationChanged(double x, double y, double z, double t)
{
	OXTEvent *t_event;
	t_event = nil;
	for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event -> next)
		if (t_new_event -> type == kOXTEventTypeAcceleration)
		{
			t_event = t_new_event;
			break;
		}
	
	if (t_event == nil &&
		!OXTEventQueuePost(kOXTEventTypeAcceleration, t_event))
		return false;
	
	t_event -> acceleration . x = x;
	t_event -> acceleration . y = y;
	t_event -> acceleration . z = z;
	t_event -> acceleration . t = t;
	
	return true;	
}

bool OXTEventQueuePostOrientationChanged(void)
{
	OXTEvent *t_event;
	t_event = nil;
	for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event -> next)
		if (t_new_event -> type == kOXTEventTypeOrientation)
		{
			t_event = t_new_event;
			break;
		}
	
	if (t_event == nil &&
		!OXTEventQueuePost(kOXTEventTypeOrientation, t_event))
		return false;
	
	return true;
}

bool OXTEventQueuePostLocationChanged(void)
{
	OXTEvent *t_event;
	t_event = nil;
	for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event -> next)
		if (t_new_event -> type == kOXTEventTypeLocation)
		{
			t_event = t_new_event;
			break;
		}
	
	if (t_event == nil &&
		!OXTEventQueuePost(kOXTEventTypeLocation, t_event))
		return false;
	
	t_event -> location . error = nil;
	
	return true;
}

bool OXTEventQueuePostLocationError(void)
{
	OXTEvent *t_event;
	t_event = nil;
	for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event -> next)
		if (t_new_event -> type == kOXTEventTypeLocation)
		{
			t_event = t_new_event;
			break;
		}
	
	if (t_event == nil &&
		!OXTEventQueuePost(kOXTEventTypeLocation, t_event))
		return false;
	
	t_event -> location . error = "";
	
	return true;
}

bool OXTEventQueuePostHeadingChanged(void)
{
	OXTEvent *t_event;
	t_event = nil;
	for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event -> next)
		if (t_new_event -> type == kOXTEventTypeHeading)
		{
			t_event = t_new_event;
			break;
		}
	
	if (t_event == nil &&
		!OXTEventQueuePost(kOXTEventTypeHeading, t_event))
		return false;
	
	t_event -> location . error = nil;
	
	return true;
}

bool OXTEventQueuePostHeadingError(void)
{
	OXTEvent *t_event;
	t_event = nil;
	for(OXTEvent *t_new_event = s_first_event; t_new_event != nil; t_new_event = t_new_event -> next)
		if (t_new_event -> type == kOXTEventTypeHeading)
		{
			t_event = t_new_event;
			break;
		}
	
	if (t_event == nil &&
		!OXTEventQueuePost(kOXTEventTypeHeading, t_event))
		return false;
	
	t_event -> location . error = "";
	
	return true;
}

////////////////////////////////////////////////////////////////////////////////

static bool clear_touches_filter(void *p_context, OXTEvent *p_event)
{
	// MW-2011-03-30: [[ Bug ]] Don't clear the 'MouseFocus' messages as this
	//   stops later mouse downs from working!
	if (p_event -> type == kOXTEventTypeMousePosition ||
		p_event -> type == kOXTEventTypeMousePress ||
		p_event -> type == kOXTEventTypeMouseWheel ||
		p_event -> type == kOXTEventTypeTouch)
		return false;
	
	return true;
}

void OXTEventQueueClearTouches(void)
{
	// Clear the static state we have tracking touches.
	clear_touches();
	
	// And now clear anything touch-related in the message queue
	OXTEventQueueFilter(clear_touches_filter, nil);
}

#endif
