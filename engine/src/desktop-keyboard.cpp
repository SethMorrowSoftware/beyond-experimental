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

// Keys and typed text on their way from the system to the stacks (macOS)

#include <deque>

#include "platform.h"

#include "globdefs.h"
#include "filedefs.h"
#include "osspec.h"
#include "typedefs.h"
#include "parsedef.h"
#include "objdefs.h"
#include "unicode.h"

#include "globals.h"
#include "inputstate.h"
#include "dragdrop.h"
#include "util.h"
#include "stack.h"
#include "dispatch.h"
#include "field.h"
#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

// A key that has been pressed
struct MCKeyMessage
{
    MCPlatformKeyCode key_code;
    codepoint_t mapped_codepoint;
    codepoint_t unmapped_codepoint;
    // SN-2015-06-23: [[ Bug 3537 ]] Sometimes a keyUp key message can be already
    //  mapped (when nativised).
    bool needs_mapping;
};

// SN-2014-09-15: [[ Bug 13423 ]] The keys that an input method has got, and for which
//  no text has come yet: it takes two for a letter with an accent
static std::deque<MCKeyMessage> s_pending_key_down;

// SN-2014-11-03: [[ Bug 13832 ]] The keys of which the stacks know, until one is let go
static std::deque<MCKeyMessage> s_pending_key_up;

// Whether an input method has text in the field that is not final
static bool is_composing(void)
{
    int4 si, ei;
    MCField *t_field = MCField::getactive();
    return t_field != nil && t_field -> getcompositionrange(si, ei);
}

// MW-2014-06-25: [[ Bug 12370 ]] Map an input keyCode and mapped codepoint to
//   engine keysym and char. The engine expects keyCode to be the mapped key
//   if an ascii character and the raw keycode if not.
static void map_key_to_engine(const MCKeyMessage& p_key, MCPlatformKeyCode& r_key_code, MCStringRef &r_native_char)
{
    // SN-2015-06-23: [[ Bug 3537 ]] We don't want to map a nativised char -
    //  but we want to map key strokes like F1 and such
    if (!p_key . needs_mapping)
    {
        char_t t_char;
        t_char = char_t(p_key . mapped_codepoint);
        /* UNCHECKED */ MCStringCreateWithNativeChars(&t_char, 1, r_native_char);
        r_key_code = p_key . key_code;
        return;
    }
    
    // (a key that types nothing has 0xffffffff)
    if (p_key . mapped_codepoint > CODEPOINT_MAX)
    {
        r_native_char = MCValueRetain(kMCEmptyString);
        r_key_code = p_key . key_code;
        return;
    }

    // MW-2014-08-05: [[ Bug 13042 ]] This was a mis-merge from an updated fix to bug 12747
    //   (the code previously was using unmapped codepoint).
    unichar_t t_chars[2];
    unsigned int t_char_count;
    t_char_count = MCStringCodepointToSurrogates(p_key . mapped_codepoint, t_chars);
    
    char_t t_native_char;
    if (t_char_count == 1 && MCUnicodeMapToNative(t_chars, 1, t_native_char))
    {
        /* UNCHECKED */ MCStringCreateWithNativeChars(&t_native_char, 1, r_native_char);
        
        // MW-2014-06-25: [[ Bug 12370 ]] The engine expects keyCode to be the mapped key whenever
        //   the mapped key is ASCII. If the mapped key is not ASCII then the keyCode reflects
        //   the raw (US English) keycode.
        // SN-2014-12-08: [[ Bug 14067 ]] Avoid to use the native char instead of the key code
        // the numeric keypad keys.
        if (isascii(t_native_char) && (p_key . key_code < kMCPlatformKeyCodeKeypadSpace || p_key . key_code > kMCPlatformKeyCodeKeypadEqual))
            r_key_code = t_native_char;
        else
            r_key_code = p_key . key_code;
    }
    // SN-2014-12-05: [[ Bug 14162 ]] We can have unicode chars being typed.
    // We keep the given keycode (the codepoint) as the key code in these conditions.
    else
    {
        /* UNCHECKED */ MCStringCreateWithChars(t_chars, t_char_count, r_native_char);
        r_key_code = p_key . key_code;
    }
}

// The stacks hear that a key has been let go
static void send_key_up(MCPlatformWindowRef p_window, const MCKeyMessage& p_key)
{
    MCPlatformKeyCode t_mapped_key_code;
    MCAutoStringRef t_mapped_char;
    map_key_to_engine(p_key, t_mapped_key_code, &t_mapped_char);
    
    MCdispatcher -> wkup(p_window, *t_mapped_char, t_mapped_key_code);
}

void MCPlatformHandleModifiersChanged(MCPlatformModifiers p_modifiers)
{
	uint2 t_modifiers;
	t_modifiers = 0;
	if ((p_modifiers & kMCPlatformModifierShift) != 0)
		t_modifiers |= MS_SHIFT;
	if ((p_modifiers & kMCPlatformModifierControl) != 0)
		t_modifiers |= MS_CONTROL;
	if ((p_modifiers & kMCPlatformModifierAlt) != 0)
		t_modifiers |= MS_MOD1;
	if ((p_modifiers & kMCPlatformModifierMeta) != 0)
		t_modifiers |= MS_MOD2;
	if ((p_modifiers & kMCPlatformModifierCapsLock) != 0)
		t_modifiers |= MS_CAPS_LOCK;
	MCInputSetModifiers(t_modifiers);
}

// MW-2014-04-15: [[ Bug 12086 ]] This method is invoked to give us the last key
//   code that was passed to an IME session. This allows us to correctly synthesize
//   a keydown / keyup pair if a single character is produced.
void MCPlatformHandleRawKeyDown(MCPlatformWindowRef p_window, MCPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    // SN-2014-09-15: [[ Bug 13423 ]] Clear the key sequence if needed, then append
    // the new key typed.
    if (!is_composing())
        s_pending_key_down . clear();
    
    // (without a field no text comes for it)
    if (MCField::getactive() != nil)
        s_pending_key_down . push_back({p_key_code, p_mapped_codepoint, p_unmapped_codepoint, true});
}

void MCPlatformHandleKeyDown(MCPlatformWindowRef p_window, MCPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    MCKeyMessage t_key = {p_key_code, p_mapped_codepoint, p_unmapped_codepoint, true};
    
    MCPlatformKeyCode t_mapped_key_code;
    MCAutoStringRef t_mapped_char;
    map_key_to_engine(t_key, t_mapped_key_code, &t_mapped_char);
    
    // (this was the key, so no text comes for it)
    if (!is_composing())
        s_pending_key_down . clear();
    
    // SN-2014-11-03: [[ Bug 13832]] Enqueue the event instead of firing it now (we are still in the NSApplication's keyDown)
    // (before the message: the key can be let go while a handler of it waits)
    s_pending_key_up . push_back(t_key);
    
    MCdispatcher -> wkdown(p_window, *t_mapped_char, t_mapped_key_code);
}

void MCPlatformHandleKeyUp(MCPlatformWindowRef p_window, MCPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    // SN-2014-10-31: [[ Bug 13832 ]] We now output all the key messages that have been queued
    //  (by either MCPlatformHandleKeyDown, or MCPlatformHandleTextInputInsertText)
    while (!s_pending_key_up . empty())
    {
        // (out of the queue before the message: while a handler of it waits, the next
        // key can be let go)
        MCKeyMessage t_key;
        t_key = s_pending_key_up . front();
        s_pending_key_up . pop_front();
        
        send_key_up(p_window, t_key);
    }
}

// OXT-Beyond: a modifier key pressed or let go of alone on macOS, when the
// modifierRawKeys is true (mac-keyboard.mm, flagsChanged). It goes to the
// dispatcher as a key with no text, as Windows sends such a key
// (w32dcw32.cpp, WM_KEYDOWN): the stack sends rawKeyDown or rawKeyUp with
// the key's code. Straight to the dispatcher, not through the queue of key
// releases that MCPlatformHandleKeyDown fills: any key's release empties
// that queue, and would send the modifier's rawKeyUp while it is still held.
void MCPlatformHandleModifierKey(MCPlatformWindowRef p_window, MCPlatformKeyCode p_key_code, bool p_is_down)
{
    if (p_is_down)
        MCdispatcher -> wkdown(p_window, kMCEmptyString, p_key_code);
    else
        MCdispatcher -> wkup(p_window, kMCEmptyString, p_key_code);
}

void MCPlatformHandleTextInputQueryTextRanges(MCPlatformWindowRef p_window, MCRange& r_marked_range, MCRange& r_selected_range)
{
	MCField *t_field = MCField::getactive();
	if (t_field == nil)
	{
		r_marked_range = MCRangeMake(UINDEX_MAX, 0);
		r_selected_range = MCRangeMake(UINDEX_MAX, 0);
		return;
	}
	
	int4 si, ei;
	t_field -> selectedmark(False, si, ei, False);
	t_field -> unresolvechars(0, si, ei);
	r_selected_range = MCRangeMakeMinMax(si, ei);
	if (t_field -> getcompositionrange(si, ei))
	{
		t_field -> unresolvechars(0, si, ei);
		r_marked_range = MCRangeMakeMinMax(si, ei);
	}
	else
		r_marked_range = MCRangeMake(UINDEX_MAX, 0);
}

void MCPlatformHandleTextInputQueryTextIndex(MCPlatformWindowRef p_window, MCPoint p_location, uindex_t& r_index)
{
	MCField *t_field = MCField::getactive();
	if (t_field == nil)
	{
		r_index = 0;
		return;
	}
	
	MCPoint t_location;
	t_location = t_field -> getstack() -> windowtostackloc(p_location);
	
	int32_t si, ei;
	if (t_field -> locmarkpoint(p_location, False, False, False, False, si, ei))
		t_field -> unresolvechars(0, si, ei);
	else
		si = 0;
	
	r_index = si;
}

void MCPlatformHandleTextInputQueryTextRect(MCPlatformWindowRef p_window, MCRange p_range, MCRectangle& r_first_line_rect, MCRange& r_actual_range)
{
	MCField *t_field = MCField::getactive();
	if (t_field == nil)
	{
		r_first_line_rect = MCRectangleMake(0, 0, 0, 0);
		r_actual_range = MCRangeMake(UINDEX_MAX, 0);
		return;
	}
	
	int32_t t_si, t_ei;
	t_si = 0;
	t_ei = INT32_MAX;
	t_field -> resolvechars(0, t_si, t_ei, p_range . offset, p_range . length);
	
	MCRectangle t_rect;
	t_rect = t_field -> firstRectForCharacterRange(t_si, t_ei);
	
	t_field -> unresolvechars(0, t_si, t_ei);
	
	MCPoint t_top_left, t_bottom_right;
	t_top_left = t_field -> getstack() -> stacktowindowloc(MCPointMake(t_rect . x, t_rect . y));
	t_bottom_right = t_field -> getstack() -> stacktowindowloc(MCPointMake(t_rect . x + t_rect . width, t_rect . y + t_rect . height));
	
	r_first_line_rect = MCRectangleMake(t_top_left . x, t_top_left . y, t_bottom_right . x - t_top_left . x, t_bottom_right . y - t_top_left . y);
	r_actual_range = MCRangeMakeMinMax(t_si, t_ei);
}

void MCPlatformHandleTextInputQueryText(MCPlatformWindowRef p_window, MCRange p_range, unichar_t*& r_chars, uindex_t& r_char_count, MCRange& r_actual_range)
{
    MCField *t_field = MCField::getactive();
    if (t_field == nil)
    {
        r_chars = nil;
        r_char_count = 0;
        r_actual_range = MCRangeMake(p_range . offset, 0);
        return;
    }
    
	int32_t t_si, t_ei;
    MCAutoStringRef t_text;
	t_si = 0;
	t_ei = INT32_MAX;
	t_field -> resolvechars(0, t_si, t_ei, p_range . offset, p_range . length);
    
    t_field -> exportastext(0, t_si, t_ei, &t_text);
    
	t_field -> unresolvechars(0, t_si, t_ei);
    
    /* UNCHECKED */ MCStringConvertToUnicode(*t_text, r_chars, r_char_count);
    r_actual_range = MCRangeMakeMinMax(t_si, t_ei);
}

void MCPlatformHandleTextInputInsertText(MCPlatformWindowRef p_window, unichar_t *p_chars, uindex_t p_char_count, MCRange p_replace_range, MCRange p_selection_range, bool p_mark)
{
	MCField *t_field = MCField::getactive();
	if (t_field == nil)
		return;
	
	// OXT-Beyond: the Mac's unmarkText (mac-keyboard.mm) commits the marked
	// text by sending no characters at all: p_chars is nil. Everything
	// below reads p_chars[0] (MCUnicodeMapToNative, *p_chars), so it read
	// address 0 and the engine crashed whenever macOS asked a focused
	// field to commit, marked text or none. When macOS asks is up to the
	// input source. (Found while tracing the crash on Apply after typing
	// with the Accessibility Keyboard, forum p=25871, whose cause was
	// another: a view left pointing at a destroyed window, #308.)
	// Committing keeps the text: the composition just ends, and the
	// selection is left as it is. An empty string from insertText or
	// setMarkedText is not nil and goes on as before.
	if (p_chars == nil)
	{
		t_field -> stopcomposition(False, False);
		return;
	}

    // SN-2014-12-04: [[ Bug 14152 ]] Locking the screen here doesn't allow the screen to refresh after
    //  text input, inside an MCWait loop
//	MCRedrawLockScreen();
	
	// (a handler can close it, or give the keys to something else)
	MCFieldHandle t_field;
	t_field = MCField::getactive();
	
	int32_t t_r_si, t_r_ei;
	t_r_si = 0;
	t_r_ei = INT32_MAX;
	t_field -> resolvechars(0, t_r_si, t_r_ei, p_replace_range . offset, p_replace_range . length);
	
    // SN-2014-09-15: [[ Bug 13423 ]] t_was_compositing now used further in the function
    bool t_was_compositing;
    t_was_compositing = false;
	if (!p_mark)
	{
        // MW-2014-08-05: [[ Bug 13098 ]] If we have been compositing, then don't synthesise a
        //   keyDown / keyUp.
		int4 si, ei;
		if (t_field -> getcompositionrange(si, ei))
		{
			if (si < t_r_si)
				t_r_si -= MCMin(t_r_si - si, ei - si);
			if (si < t_r_ei)
				t_r_ei -= MCMin(t_r_ei - si, ei - si);
			
			t_field -> stopcomposition(True, False);
            
            t_was_compositing = true;
		}
        else
            t_was_compositing = false;
		
		// If the char count is 1 and the replacement range matches the current selection,
		// the char is native and the requested selection is after the char, then synthesis a
		// keydown/up pair.        
        // MW-2014-06-25: [[ Bug 12370 ]] If the char is ascii then map appropriately so we get
        //   the keycodes the engine expects.
		char_t t_char;

		// (Text for which no key was pressed is from a palette of characters, say, and goes
		// into the field as it is.)
		if (!t_was_compositing &&
            !s_pending_key_down . empty() &&
            p_char_count == 1 &&
			MCUnicodeMapToNative(p_chars, 1, t_char) &&
			p_selection_range . offset == p_replace_range . offset + 1 &&
			p_selection_range . length == 0)
		{
			int32_t t_s_si, t_s_ei;
			t_field -> selectedmark(False, t_s_si, t_s_ei, False);
			if (t_s_si == t_r_si &&
				t_s_ei == t_r_ei)
			{

                // SN-2014-09-15: [[ Bug 13423 ]] Send the messages for all the characters typed
                // (all of them out of the queue first: while a handler waits, the next
                // key can be pressed)
                std::deque<MCKeyMessage> t_typed;
                t_typed . swap(s_pending_key_down);
                
                for (const MCKeyMessage& t_key : t_typed)
                {
                    // MW-2014-04-15: [[ Bug 12086 ]] Pass the keycode from the last event that was
                    //   passed to the IME.
                    MCAutoStringRef t_mapped_char;
                    MCPlatformKeyCode t_mapped_key_code;
                    map_key_to_engine(t_key, t_mapped_key_code, &t_mapped_char);
                    
                    // SN-2014-11-03: [[ Bug 13832 ]] Enqueue the event, instead of firing it now (we are still in the NSApplication's keyDown).
                    s_pending_key_up . push_back(t_key);
                    
                    MCdispatcher -> wkdown(p_window, *t_mapped_char, t_mapped_key_code);
                }
				return;
			}
		}
	}
	else
	{
		if (p_char_count == 0)
			t_field -> stopcomposition(True, False);
		else
		{
			int4 si, ei;
			if (t_field -> getcompositionrange(si, ei))
			{
				if (si < t_r_si)
					t_r_si -= MCMin(t_r_si - si, ei - si);
				if (si < t_r_ei)
					t_r_ei -= MCMin(t_r_ei - si, ei - si);
				
				t_field -> stopcomposition(True, False);
			}
		}
	}
	
    // SN-2014-09-14: [[ Bug 13423 ]] MCPlatformHandleRawKeyDown gets the US mac layout key, without any modifier included.
    // We need to update the elements:
    // if the key pressed leads to an actual char:
    //    this wrong key is replaced by this new 'combined' char
    // if the key pressed fails to generate a char:
    //    this wrong key is replaced by the dead-key char
    // SN-2015-04-10: [[ Bug 14205 ]] When using the dictation, there is no
    //  pending key down, but the composition was still on though.
    // SN-2015-06-23: [[ Bug 3537 ]] We should not cast p_char as a uint1 if it
    //  is not a native char.
    // (An input method that takes text away sends none: then there is no char.)
    char_t t_char;
    bool t_is_native_char;
    t_is_native_char = p_char_count != 0 && MCUnicodeMapToNative(p_chars, 1, t_char);
    
    if (t_was_compositing && !s_pending_key_down . empty() && t_is_native_char)
    {
        MCKeyMessage t_key = {t_char, t_char, t_char, true};
        s_pending_key_down . front() = t_key;
        
        // SN-2015-05-18: [[ Bug 15385 ]] Enqueue the first char in the sequence
        //  here - that will be the same as keyDown.
        // SN-2015-06-23: [[ Bug 3537 ]] In this only case, we don't want this
        //  nativised char to be mapped again in MCPlatformHandleKeyUp.
        t_key . needs_mapping = false;
        s_pending_key_up . push_back(t_key);
    }
    
	// Set the text.	
	t_field -> seltext(t_r_si, t_r_ei, False);
	
	if (p_mark)
		t_field -> startcomposition();
    
    // SN-2014-09-15: [[ Bug 13423 ]] If the character typed is not Unicode and follows a dead key character, then we send
    // [Raw]KeyDown/Up and remove the first character from the sequence of keys typed.
    // If the character successfully combined with the dead char before it in a native char, we don't use finsert
    // Otherwise, we have the dead char in p_chars, we need to remove the one stored first in the sequence
    MCAutoStringRef t_string;
    
    // SN-2015-01-20: [[ Bug 14406 ]] If we have a series of pending keys, we have two possibilities:
    //   - typing IME characters: the characters are native, so we use the finsertnew
    //   - typing dead characters: the character, if we arrive here, is > 127
    // SN-2015-04-13: [[ Bug 14205 ]] Ensure that s_pending_key_down is not nil
    if (t_is_native_char && *p_chars > 127 && s_pending_key_down . size() > 1)
    {
        MCStringCreateWithNativeChars(&t_char, 1, &t_string);
        s_pending_key_down . pop_front();
        
        MCdispatcher -> wkdown(p_window, *t_string, t_char);
    }
    else
    {
        MCStringCreateWithChars(p_chars, p_char_count, &t_string);
        
        // SN-2014-12-05: [[ Bug 14162 ]] In case the character is a Unicode alphanumeric char,
        // then that's not a combining char - and it deserves its (raw)Key(Down|Up) messages
        // SN-2015-05-18: [[ Bug 3537 ]] Use p_mark to determine whether we are
        //  in an IME state
        // SN-2015-05-05: [[ Bug 15305 ]] Check that s_pending_key_down is not
        //  nil before trying to use it, and use IME only if p_mark says so.
        if (p_char_count != 0 && !s_pending_key_down . empty() && !p_mark)
        {
            MCKeyMessage t_key;
            t_key = s_pending_key_down . front();
            t_key . key_code = *p_chars;
            s_pending_key_down . pop_front();
            
            // SN-2015-05-18: [[ Bug 3537 ]] If we were compositing, then we want
            //  to send the same message for keyUp and keyDown - which might be
            //  seeveral character-long
            if (!t_was_compositing)
                s_pending_key_up . push_back(t_key);
            
            MCdispatcher -> wkdown(p_window, *t_string, *p_chars);
            
            if (t_was_compositing)
                MCdispatcher -> wkup(p_window, *t_string, *p_chars);
        }
        else
            t_field -> finsertnew(FT_IMEINSERT, *t_string, True);
    }
	
	if (!t_field || !t_field . IsBoundTo(MCField::getactive()))
		return;
	
	// And update the selection range.
	int32_t t_s_si, t_s_ei;
	t_s_si = 0;
	t_s_ei = INT32_MAX;
	t_field -> resolvechars(0, t_s_si, t_s_ei, p_selection_range . offset, p_selection_range . length);
	t_field -> setcompositioncursoroffset(t_s_si - t_r_si);
	t_field -> seltext(t_s_si, t_s_ei, True);
	
    // SN-2014-12-04: [[ Bug 14152 ]] Locking the screen here doesn't allow the screen to refresh after
    //  text input, inside an MCWait loop
//	MCRedrawUnlockScreen();
}

static void synthesize_key_press(MCPlatformWindowRef p_window, char p_char, KeySym p_sym)
{
    MCAutoStringRef t_key;
    /* UNCHECKED */ MCStringCreateWithNativeChars((char_t*)&p_char, 1, &t_key);
	MCdispatcher -> wkdown(p_window, *t_key, p_sym);
	MCdispatcher -> wkup(p_window, *t_key, p_sym);
}

static void synthesize_move_with_shift(MCField *p_field, Field_translations p_action)
{
	uint2 t_modifier_state;
	t_modifier_state = MCInputGetModifiers();
	MCInputSetModifiers(MS_SHIFT);
	p_field -> fmove(p_action, nil, 0);
	MCInputSetModifiers(t_modifier_state);
}

// This is probably never called now as we catch keyDown's for IME input
// and dispatch them rather than go through actions.
void MCPlatformHandleTextInputAction(MCPlatformWindowRef p_window, MCPlatformTextInputAction p_action)
{
	MCField *t_field = MCField::getactive();
	if (t_field == nil)
		return;
	
	switch(p_action)
	{
		case kMCPlatformTextInputActionCapitalizeWord:
			break;
		case kMCPlatformTextInputActionChangeCaseOfLetter:
			break;
		case kMCPlatformTextInputActionDeleteBackward:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELBCHAR, nil, 0);
			break;
		case kMCPlatformTextInputActionDeleteBackwardByDecomposingPreviousCharacter:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELBSUBCHAR, nil, 0);
			break;
		case kMCPlatformTextInputActionDeleteForward:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELFCHAR, nil, 0);
			break;
		case kMCPlatformTextInputActionDeleteToBeginningOfLine:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELBOL, nil, 0);
			break;
		case kMCPlatformTextInputActionDeleteToBeginningOfParagraph:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELBOP, nil, 0);
			break;
		case kMCPlatformTextInputActionDeleteToEndOfLine:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELEOL, nil, 0);
			break;
		case kMCPlatformTextInputActionDeleteToEndOfParagraph:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELEOP, nil, 0);
			break;
		case kMCPlatformTextInputActionDeleteWordBackward:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELBWORD, nil, 0);
			break;
		case kMCPlatformTextInputActionDeleteWordForward:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fdel(FT_DELFWORD, nil, 0);
			break;
		case kMCPlatformTextInputActionInsertBacktab:
			break;
		case kMCPlatformTextInputActionInsertContainerBreak:
			break;
		case kMCPlatformTextInputActionInsertLineBreak:
			synthesize_key_press(p_window, 11, 0);
			break;
		case kMCPlatformTextInputActionInsertNewline:
			synthesize_key_press(p_window, '\n', XK_Return);
			break;
		case kMCPlatformTextInputActionInsertParagraphSeparator:
			synthesize_key_press(p_window, '\n', XK_Return);
			break;
		case kMCPlatformTextInputActionInsertTab:
			synthesize_key_press(p_window, '\t', XK_Tab);
			break;
		case kMCPlatformTextInputActionLowercaseWord:
			break;
		case kMCPlatformTextInputActionMoveBackward:
			t_field -> fmove(FT_BACKCHAR, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveBackwardAndModifySelection:
			synthesize_move_with_shift(t_field, FT_BACKCHAR);
			break;
		case kMCPlatformTextInputActionMoveParagraphForwardAndModifySelection:
			synthesize_move_with_shift(t_field, FT_FORWARDPARA);
			break;
		case kMCPlatformTextInputActionMoveParagraphBackwardAndModifySelection:
			synthesize_move_with_shift(t_field, FT_BACKPARA);
			break;
		case kMCPlatformTextInputActionMoveToBeginningOfDocumentAndModfySelection:
			synthesize_move_with_shift(t_field, FT_BOF);
			break;
		case kMCPlatformTextInputActionMoveToEndOfDocumentAndModfySelection:
			synthesize_move_with_shift(t_field, FT_EOF);
			break;
		case kMCPlatformTextInputActionMoveToBeginningOfLineAndModfySelection:
			synthesize_move_with_shift(t_field, FT_BOL);
			break;
		case kMCPlatformTextInputActionMoveToEndOfLineAndModfySelection:
			synthesize_move_with_shift(t_field, FT_EOL);
			break;
		case kMCPlatformTextInputActionMoveToBeginningOfParagraphAndModfySelection:
			synthesize_move_with_shift(t_field, FT_BOP);
			break;
		case kMCPlatformTextInputActionMoveToEndOfParagraphAndModfySelection:
			synthesize_move_with_shift(t_field, FT_EOP);
			break;
		case kMCPlatformTextInputActionMoveToLeftEndOfLine:
			t_field -> fmove(FT_BOL, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveToLeftEndOfLineAndModfySelection:
			synthesize_move_with_shift(t_field, FT_BOL);
			break;
		case kMCPlatformTextInputActionMoveToRightEndOfLine:
			t_field -> fmove(FT_EOL, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveToRightEndOfLineAndModfySelection:
			synthesize_move_with_shift(t_field, FT_EOL);
			break;
		case kMCPlatformTextInputActionMoveDown:
			t_field -> fmove(FT_DOWN, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveDownAndModifySelection:
			synthesize_move_with_shift(t_field, FT_DOWN);
			break;
		case kMCPlatformTextInputActionMoveForward:
			t_field -> fmove(FT_FORWARDCHAR, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveForwardAndModifySelection:
			synthesize_move_with_shift(t_field, FT_FORWARDCHAR);
			break;
		case kMCPlatformTextInputActionMoveLeft:
			t_field -> fmove(FT_LEFTCHAR, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveLeftAndModifySelection:
			synthesize_move_with_shift(t_field, FT_LEFTCHAR);
			break;
		case kMCPlatformTextInputActionMoveRight:
			t_field -> fmove(FT_RIGHTCHAR, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveRightAndModifySelection:
			synthesize_move_with_shift(t_field, FT_RIGHTCHAR);
			break;
		case kMCPlatformTextInputActionMoveToBeginningOfDocument:
			t_field -> fmove(FT_BOF, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveToBeginningOfLine:
			t_field -> fmove(FT_BOL, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveToBeginningOfParagraph:
			t_field -> fmove(FT_BOP, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveToEndOfDocument:
			t_field -> fmove(FT_EOF, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveToEndOfLine:
			t_field -> fmove(FT_EOL, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveToEndOfParagraph:
			t_field -> fmove(FT_EOF, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveUp:
			t_field -> fmove(FT_UP, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveUpAndModifySelection:
			synthesize_move_with_shift(t_field, FT_UP);
			break;
		case kMCPlatformTextInputActionMoveWordBackward:
			t_field -> fmove(FT_BACKWORD, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveWordBackwardAndModifySelection:
			synthesize_move_with_shift(t_field, FT_BACKWORD);
			break;
		case kMCPlatformTextInputActionMoveWordForward:
			t_field -> fmove(FT_FORWARDWORD, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveWordForwardAndModifySelection:
			synthesize_move_with_shift(t_field, FT_FORWARDWORD);
			break;
		case kMCPlatformTextInputActionMoveWordLeft:
			t_field -> fmove(FT_LEFTWORD, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveWordLeftAndModifySelection:
			synthesize_move_with_shift(t_field, FT_LEFTWORD);
			break;
		case kMCPlatformTextInputActionMoveWordRight:
			t_field -> fmove(FT_RIGHTWORD, nil, 0);
			break;
		case kMCPlatformTextInputActionMoveWordRightAndModifySelection:
			synthesize_move_with_shift(t_field, FT_RIGHTWORD);
			break;
		case kMCPlatformTextInputActionPageUp:
			t_field -> fmove(FT_PAGEUP, nil, 0);
			break;
		case kMCPlatformTextInputActionPageUpAndModifySelection:
			synthesize_move_with_shift(t_field, FT_PAGEUP);
			break;
		case kMCPlatformTextInputActionPageDown:
			t_field -> fmove(FT_PAGEDOWN, nil, 0);
			break;
		case kMCPlatformTextInputActionPageDownAndModifySelection:
			synthesize_move_with_shift(t_field, FT_PAGEDOWN);
			break;
		case kMCPlatformTextInputActionScrollToBeginningOfDocument:
			t_field -> fscroll(FT_SCROLLTOP, nil, 0);
			break;
		case kMCPlatformTextInputActionScrollToEndOfDocument:
			t_field -> fscroll(FT_SCROLLBOTTOM, nil, 0);
			break;
		case kMCPlatformTextInputActionScrollLineUp:
			t_field -> fscroll(FT_SCROLLUP, nil, 0);
			break;
		case kMCPlatformTextInputActionScrollLineDown:
			t_field -> fscroll(FT_SCROLLDOWN, nil, 0);
			break;
		case kMCPlatformTextInputActionScrollPageUp:
			t_field -> fscroll(FT_SCROLLPAGEUP, nil, 0);
			break;
		case kMCPlatformTextInputActionScrollPageDown:
			t_field -> fscroll(FT_SCROLLPAGEDOWN, nil, 0);
			break;
		case kMCPlatformTextInputActionSelectAll:
			break;
		case kMCPlatformTextInputActionSelectLine:
			break;
		case kMCPlatformTextInputActionSelectParagraph:
			break;
		case kMCPlatformTextInputActionSelectWord:
			break;
		case kMCPlatformTextInputActionTranspose:
			break;
		case kMCPlatformTextInputActionTransposeWords:
			break;
		case kMCPlatformTextInputActionUppercaseWord:
			break;
		case kMCPlatformTextInputActionYank:
			break;
		case kMCPlatformTextInputActionCut:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fcut(FT_CUT, nil, 0);
			break;
		case kMCPlatformTextInputActionCopy:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fcopy(FT_COPY, nil, 0);
			break;
		case kMCPlatformTextInputActionPaste:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fpaste(FT_PASTE, nil, 0);
			break;
		case kMCPlatformTextInputActionUndo:
			if (!t_field -> getflag(F_LOCK_TEXT))
				t_field -> fundo(FT_UNDO, nil, 0);
			break;
		case kMCPlatformTextInputActionRedo:
			break;
		case kMCPlatformTextInputActionDelete:
			t_field -> deleteselection(False);
			break;
	};
}

////////////////////////////////////////////////////////////////////////////////
