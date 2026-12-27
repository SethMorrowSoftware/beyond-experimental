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

// The keyboard on macOS: what its keys are called, which of them are down, and what the
// system, with its input methods, says about typing in a window

#include <Cocoa/Cocoa.h>
#include <Carbon/Carbon.h>

#include "globdefs.h"
#include "unicode.h"
#include "globals.h"
#include "interface-settings.h"

#include "platform.h"
#include "platform-internal.h"

#include "mac-internal.h"
#include "mac-modifier-keys.h"

// OXT-Beyond: mac-modifier-keys.h names the engine's key codes without
// platform.h, so that its C++ test builds anywhere; they must agree
static_assert(kMCMacModifierRawKeyLeftShift == kMCPlatformKeyCodeLeftShift, "key code");
static_assert(kMCMacModifierRawKeyRightShift == kMCPlatformKeyCodeRightShift, "key code");
static_assert(kMCMacModifierRawKeyLeftControl == kMCPlatformKeyCodeLeftControl, "key code");
static_assert(kMCMacModifierRawKeyRightControl == kMCPlatformKeyCodeRightControl, "key code");
static_assert(kMCMacModifierRawKeyCapsLock == kMCPlatformKeyCodeCapsLock, "key code");
static_assert(kMCMacModifierRawKeyLeftCommand == kMCPlatformKeyCodeLeftCommand, "key code");
static_assert(kMCMacModifierRawKeyRightCommand == kMCPlatformKeyCodeRightCommand, "key code");
static_assert(kMCMacModifierRawKeyLeftOption == kMCPlatformKeyCodeLeftOption, "key code");
static_assert(kMCMacModifierRawKeyRightOption == kMCPlatformKeyCodeRightOption, "key code");

////////////////////////////////////////////////////////////////////////////////

// These tables are taken from the Carbon implementation - as keysDown takes into
// account shift states. I'm not sure this is entirely correct, but we must keep
// backwards compat.

static uint4 keysyms[] = {
	0x61, 0x73, 0x64, 0x66, 0x68, 0x67, 0x7A, 0x78, 0x63, 0x76, 0, 0x62,
	0x71, 0x77, 0x65, 0x72, 0x79, 0x74, 0x31, 0x32, 0x33, 0x34, 0x36,
	0x35, 0x3D, 0x39, 0x37, 0x2D, 0x38, 0x30, 0x5D, 0x6F, 0x75, 0x5B,
	0x69, 0x70, 0xFF0D, 0x6C, 0x6A, 0x27, 0x6B, 0x3B, 0x5C, 0x2C, 0x2F,
	0x6E, 0x6D, 0x2E, 0xFF09, 0x20, 0x60, 0xFF08, 0xFF8D, 0xFF1B, 0, 0,
	0xFFE1, 0xFFE5, 0, 0xFFE3, 0, 0, 0, 0, 0, 0xFF9F, 0, 0xFFAA, 0,
	0xFFAB, 0, 0xFF7F, 0, 0, 0, 0xFFAF, 0xFF8D, 0, 0xFFAD, 0, 0, 0xFFBD,
	0xFF9E, 0xFF9C, 0xFF99, 0xFF9B, 0xFF96, 0xFF9D, 0xFF98, 0xFF95, 0,
	0xFF97, 0xFF9A, 0, 0, 0, 0xFFC2, 0xFFC3, 0xFFC4, 0xFFC0, 0xFFC5,
	0xFFC6, 0, 0xFFC8, 0, 0xFFCA, 0xFFCD, 0xFF14, 0, 0xFFC7, 0, 0xFFC9, 0,
	0xFF13, 0xFF6A, 0xFF50, 0xFF55, 0xFFFF, 0xFFC1, 0xFF57, 0xFFBF,
	0xFF56, 0xFFBE, 0xFF51, 0xFF53, 0xFF54, 0xFF52, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static uint4 shift_keysyms[] = {
	0x41, 0x53, 0x44, 0x46, 0x48, 0x47, 0x5A, 0x58, 0x43, 0x56, 0, 0x42,
	0x51, 0x57, 0x45, 0x52, 0x59, 0x54, 0x21, 0x40, 0x23, 0x24, 0x5E,
	0x25, 0x2B, 0x28, 0x26, 0x5F, 0x2A, 0x29, 0x7D, 0x4F, 0x55, 0x7B,
	0x49, 0x50, 0xFF0D, 0x4C, 0x4A, 0x22, 0x4B, 0x3A, 0x7C, 0x3C, 0x3F,
	0x4E, 0x4D, 0x3E, 0xFF09, 0x20, 0x7E, 0xFF08, 0xFF8D, 0xFF1B, 0, 0,
	0xFFE1, 0xFFE5, 0, 0xFFE3, 0, 0, 0, 0, 0, 0xFFAE, 0, 0xFFAA, 0,
	0xFFAB, 0, 0xFF7F, 0, 0, 0, 0xFFAF, 0xFF8D, 0, 0xFFAD, 0, 0, 0xFFBD,
	0xFFB0, 0xFFB1, 0xFFB2, 0xFFB3, 0xFFB4, 0xFFB5, 0xFFB6, 0xFFB7, 0,
	0xFFB8, 0xFFB9, 0, 0, 0, 0xFFC2, 0xFFC3, 0xFFC4, 0xFFC0, 0xFFC5,
	0xFFC6, 0, 0xFFC8, 0, 0xFF62, 0, 0xFF20, 0, 0xFFC7, 0, 0xFFC9, 0,
	0xFF6B, 0xFF6A, 0xFF50, 0xFF55, 0xFFFF, 0xFFC1, 0xFF57, 0xFFBF,
	0xFF56, 0xFFBE, 0xFF51, 0xFF53, 0xFF54, 0xFF52, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static MCPlatformKeyCode s_mac_keycode_map[] =
{
	/* 0x00 */ kMCPlatformKeyCodeA,
	/* 0x01 */ kMCPlatformKeyCodeS,
	/* 0x02 */ kMCPlatformKeyCodeD,
	/* 0x03 */ kMCPlatformKeyCodeF,
	/* 0x04 */ kMCPlatformKeyCodeH,
	/* 0x05 */ kMCPlatformKeyCodeG,
	/* 0x06 */ kMCPlatformKeyCodeZ,
	/* 0x07 */ kMCPlatformKeyCodeX,
	/* 0x08 */ kMCPlatformKeyCodeC,
	/* 0x09 */ kMCPlatformKeyCodeV,
	/* 0x0A */ kMCPlatformKeyCodeISOSection,
	/* 0x0B */ kMCPlatformKeyCodeB,
	/* 0x0C */ kMCPlatformKeyCodeQ,
	/* 0x0D */ kMCPlatformKeyCodeW,
	/* 0x0E */ kMCPlatformKeyCodeE,
	/* 0x0F */ kMCPlatformKeyCodeR,
	/* 0x10 */ kMCPlatformKeyCodeY,
	/* 0x11 */ kMCPlatformKeyCodeT,
	/* 0x12 */ kMCPlatformKeyCode1,
	/* 0x13 */ kMCPlatformKeyCode2,
	/* 0x14 */ kMCPlatformKeyCode3,
	/* 0x15 */ kMCPlatformKeyCode4,
	/* 0x16 */ kMCPlatformKeyCode6,
	/* 0x17 */ kMCPlatformKeyCode5,
	/* 0x18 */ kMCPlatformKeyCodeEqual,
	/* 0x19 */ kMCPlatformKeyCode9,
	/* 0x1A */ kMCPlatformKeyCode7,
	/* 0x1B */ kMCPlatformKeyCodeMinus,
	/* 0x1C */ kMCPlatformKeyCode8,
	/* 0x1D */ kMCPlatformKeyCode0,
	/* 0x1E */ kMCPlatformKeyCodeRightBracket,
	/* 0x1F */ kMCPlatformKeyCodeO,
	/* 0x20 */ kMCPlatformKeyCodeU,
	/* 0x21 */ kMCPlatformKeyCodeLeftBracket,
	/* 0x22 */ kMCPlatformKeyCodeI,
	/* 0x23 */ kMCPlatformKeyCodeP,
	/* 0x24 */ kMCPlatformKeyCodeReturn,
	/* 0x25 */ kMCPlatformKeyCodeL,
	/* 0x26 */ kMCPlatformKeyCodeJ,
	/* 0x27 */ kMCPlatformKeyCodeQuote,
	/* 0x28 */ kMCPlatformKeyCodeK,
	/* 0x29 */ kMCPlatformKeyCodeSemicolon,
	/* 0x2A */ kMCPlatformKeyCodeBackslash,
	/* 0x2B */ kMCPlatformKeyCodeComma,
	/* 0x2C */ kMCPlatformKeyCodeSlash,
	/* 0x2D */ kMCPlatformKeyCodeN,
	/* 0x2E */ kMCPlatformKeyCodeM,
	/* 0x2F */ kMCPlatformKeyCodePeriod,
	/* 0x30 */ kMCPlatformKeyCodeTab,
	/* 0x31 */ kMCPlatformKeyCodeSpace,
	/* 0x32 */ kMCPlatformKeyCodeGrave,
	/* 0x33 */ kMCPlatformKeyCodeBackspace,
	/* 0x34 */ kMCPlatformKeyCodeUndefined,
	/* 0x35 */ kMCPlatformKeyCodeEscape,
	/* 0x36 */ kMCPlatformKeyCodeRightCommand,
	/* 0x37 */ kMCPlatformKeyCodeLeftCommand,
	/* 0x38 */ kMCPlatformKeyCodeLeftShift,
	/* 0x39 */ kMCPlatformKeyCodeCapsLock,
	/* 0x3A */ kMCPlatformKeyCodeLeftOption,
	/* 0x3B */ kMCPlatformKeyCodeLeftControl,
	/* 0x3C */ kMCPlatformKeyCodeRightShift,
	/* 0x3D */ kMCPlatformKeyCodeRightOption,
	/* 0x3E */ kMCPlatformKeyCodeRightControl,
	/* 0x3F */ kMCPlatformKeyCodeFunction,
	/* 0x40 */ kMCPlatformKeyCodeF17,
	/* 0x41 */ kMCPlatformKeyCodeKeypadDecimal,
	/* 0x42 */ kMCPlatformKeyCodeUndefined,
	/* 0x43 */ kMCPlatformKeyCodeKeypadMultiply,
	/* 0x44 */ kMCPlatformKeyCodeUndefined,
	/* 0x45 */ kMCPlatformKeyCodeKeypadAdd,
	/* 0x46 */ kMCPlatformKeyCodeUndefined,
	/* 0x47 */ kMCPlatformKeyCodeNumLock, // COCO-TODO: This should be keypad-clear - double-check!
	/* 0x48 */ kMCPlatformKeyCodeVolumeUp,
	/* 0x49 */ kMCPlatformKeyCodeVolumeDown,
	/* 0x4A */ kMCPlatformKeyCodeMute,
	/* 0x4B */ kMCPlatformKeyCodeKeypadDivide,
	/* 0x4C */ kMCPlatformKeyCodeKeypadEnter,
	/* 0x4D */ kMCPlatformKeyCodeUndefined,
	/* 0x4E */ kMCPlatformKeyCodeKeypadSubtract,
	/* 0x4F */ kMCPlatformKeyCodeF18,
	/* 0x50 */ kMCPlatformKeyCodeF19,
	/* 0x51 */ kMCPlatformKeyCodeKeypadEqual,
	/* 0x52 */ kMCPlatformKeyCodeKeypad0,
	/* 0x53 */ kMCPlatformKeyCodeKeypad1,
	/* 0x54 */ kMCPlatformKeyCodeKeypad2,
	/* 0x55 */ kMCPlatformKeyCodeKeypad3,
	/* 0x56 */ kMCPlatformKeyCodeKeypad4,
	/* 0x57 */ kMCPlatformKeyCodeKeypad5,
	/* 0x58 */ kMCPlatformKeyCodeKeypad6,
	/* 0x59 */ kMCPlatformKeyCodeKeypad7,
	/* 0x5A */ kMCPlatformKeyCodeF20,
	/* 0x5B */ kMCPlatformKeyCodeKeypad8,
	/* 0x5C */ kMCPlatformKeyCodeKeypad9,
	/* 0x5D */ kMCPlatformKeyCodeJISYen,
	/* 0x5E */ kMCPlatformKeyCodeJISUnderscore,
	/* 0x5F */ kMCPlatformKeyCodeJISKeypadComma,
	/* 0x60 */ kMCPlatformKeyCodeF5,
	/* 0x61 */ kMCPlatformKeyCodeF6,
	/* 0x62 */ kMCPlatformKeyCodeF7,
	/* 0x63 */ kMCPlatformKeyCodeF3,
	/* 0x64 */ kMCPlatformKeyCodeF8,
	/* 0x65 */ kMCPlatformKeyCodeF9,
	/* 0x66 */ kMCPlatformKeyCodeJISEisu,
	/* 0x67 */ kMCPlatformKeyCodeF11,
	/* 0x68 */ kMCPlatformKeyCodeJISKana,
	/* 0x69 */ kMCPlatformKeyCodeF13,
	/* 0x6A */ kMCPlatformKeyCodeF16,
	/* 0x6B */ kMCPlatformKeyCodeF14,
	/* 0x6C */ kMCPlatformKeyCodeUndefined,
	/* 0x6D */ kMCPlatformKeyCodeF10,
	/* 0x6E */ kMCPlatformKeyCodeMenu,
	/* 0x6F */ kMCPlatformKeyCodeF12,
	/* 0x70 */ kMCPlatformKeyCodeUndefined,
	/* 0x71 */ kMCPlatformKeyCodeF15,
	/* 0x72 */ kMCPlatformKeyCodeHelp,
	/* 0x73 */ kMCPlatformKeyCodeBegin,
	/* 0x74 */ kMCPlatformKeyCodePrevious,
	/* 0x75 */ kMCPlatformKeyCodeDelete,
	/* 0x76 */ kMCPlatformKeyCodeF4,
	/* 0x77 */ kMCPlatformKeyCodeEnd,
	/* 0x78 */ kMCPlatformKeyCodeF2,
	/* 0x79 */ kMCPlatformKeyCodeNext,
	/* 0x7A */ kMCPlatformKeyCodeF1,
	/* 0x7B */ kMCPlatformKeyCodeLeft,
	/* 0x7C */ kMCPlatformKeyCodeRight,
	/* 0x7D */ kMCPlatformKeyCodeDown,
	/* 0x7E */ kMCPlatformKeyCodeUp,
	/* 0x7F */ kMCPlatformKeyCodeUndefined,
};

bool MCMacPlatformMapKeyCode(uint32_t p_mac_keycode, uint32_t p_modifier_flags, MCPlatformKeyCode& r_keycode)
{
	if (p_mac_keycode > 0x7f)
		return false;
    
	if (s_mac_keycode_map[p_mac_keycode] == kMCPlatformKeyCodeUndefined)
		return false;
    
    // PLATFORM-TODO: Shifted keysym handling should be in the engine rather than
    //   here.
    bool t_is_shift;
    t_is_shift = (p_modifier_flags & (NSShiftKeyMask | NSAlphaShiftKeyMask)) != 0;
    if (t_is_shift)
        r_keycode = shift_keysyms[p_mac_keycode];
    else
        r_keycode = keysyms[p_mac_keycode];
    
    /* The keysyms and shift_keysyms arrays don't have entries for everything. If
     * we get 0 here we fall back to the underlying list's entries. This means
     * that modifier keys are correctly handled */
    if (r_keycode == 0)
        r_keycode = s_mac_keycode_map[p_mac_keycode];
    
	return true;
}

////////////////////////////////////////////////////////////////////////////////

MCPlatformModifiers MCMacPlatformMapNSModifiersToModifiers(NSUInteger p_modifiers)
{
	MCPlatformModifiers t_modifiers;
	t_modifiers = 0;
	
	if ((p_modifiers & NSShiftKeyMask) != 0)
		t_modifiers |= kMCPlatformModifierShift;
	if ((p_modifiers & NSAlternateKeyMask) != 0)
		t_modifiers |= kMCPlatformModifierOption;
	
	// COCOA-TODO: Abstract Command/Control switching.
	if ((p_modifiers & NSControlKeyMask) != 0)
		t_modifiers |= kMCPlatformModifierCommand;
	if ((p_modifiers & NSCommandKeyMask) != 0)
		t_modifiers |= kMCPlatformModifierControl;
	
	if ((p_modifiers & NSAlphaShiftKeyMask) != 0)
		t_modifiers |= kMCPlatformModifierCapsLock;

	return t_modifiers;
}

MCPlatformModifiers MCPlatformGetModifiersState(void)
{
	return MCMacPlatformMapNSModifiersToModifiers([NSEvent modifierFlags]);
}

bool MCPlatformGetKeyState(MCPlatformKeyCode*& r_codes, uindex_t& r_code_count)
{
	MCPlatformKeyCode *t_codes;
	if (!MCMemoryNewArray(128, t_codes))
		return false;
	
	uindex_t t_code_count;
	t_code_count = 0;
	for(uindex_t i = 0; i < 127; i++)
	{
		if (!CGEventSourceKeyState(kCGEventSourceStateCombinedSessionState, i))
			continue;
		
		// (What the key types without Shift, whether Shift is down or not: that is what
		// the keysDown has on this platform.)
		MCPlatformKeyCode t_code;
        if (MCMacPlatformMapKeyCode(i, 0, t_code))
			t_codes[t_code_count++] = t_code;
	}
	
	r_codes = t_codes;
	r_code_count = t_code_count;
	
	return true;
}

////////////////////////////////////////////////////////////////////////////////

// The modifier keys as the engine has them: from the last event that said
static MCPlatformModifiers s_last_modifiers = 0;

void MCMacPlatformHandleModifiersChanged(MCPlatformModifiers p_modifiers)
{
	if (s_last_modifiers != p_modifiers)
	{
		s_last_modifiers = p_modifiers;
		MCPlatformCallbackSendModifiersChanged(p_modifiers);
	}
}

MCPlatformModifiers MCMacPlatformGetLastModifiers(void)
{
	return s_last_modifiers;
}

////////////////////////////////////////////////////////////////////////////////

bool MCMacMapNSStringToCodepoint(NSString *p_string, codepoint_t& r_codepoint)
{
	// If the length of the string is zero, do nothing.
	if ([p_string length] == 0)
		return false;
	
	// If it is more than one character then do nothing.
	if ([p_string length] > 2)
		return false;
	
	// If the length of the string is one, its easy.
	if ([p_string length] == 1)
	{
		r_codepoint = [p_string characterAtIndex: 0];
		return true;
	}
	
	// Otherwise check for surrogate pairs.
	unichar t_high, t_low;
	t_high = [p_string characterAtIndex: 0];
	t_low = [p_string characterAtIndex: 1];
	
	// If we don't have a high then a low, do nothing.
	if (!MCUnicodeCodepointIsHighSurrogate(t_high) ||
		!MCUnicodeCodepointIsLowSurrogate(t_low))
		return false;
	
	// We have a valid surrogate pair so return its value!
	r_codepoint = MCStringSurrogatesToCodepoint(t_high, t_low);
	
	return true;
}

bool MCMacMapCodepointToNSString(codepoint_t p_codepoint, NSString*& r_string)
{
	unichar_t t_chars[2];
	unsigned int t_char_count;
	t_char_count = MCStringCodepointToSurrogates(p_codepoint, t_chars);
	r_string = [[NSString alloc] initWithCharacters: t_chars length: t_char_count];
	return true;
}

////////////////////////////////////////////////////////////////////////////////

static struct { SEL selector; MCPlatformTextInputAction action; } s_mac_input_action_map[] =
{
	{ @selector(capitalizeWord:), kMCPlatformTextInputActionCapitalizeWord },
	{ @selector(changeCaseOfLetter:), kMCPlatformTextInputActionChangeCaseOfLetter },
	{ @selector(deleteBackward:), kMCPlatformTextInputActionDeleteBackward },
	{ @selector(deleteBackwardByDecomposingPreviousCharacter:), kMCPlatformTextInputActionDeleteBackwardByDecomposingPreviousCharacter },
	{ @selector(deleteForward:), kMCPlatformTextInputActionDeleteForward },
	{ @selector(deleteToBeginningOfLine:), kMCPlatformTextInputActionDeleteToBeginningOfLine },
	{ @selector(deleteToBeginningOfParagraph:), kMCPlatformTextInputActionDeleteToBeginningOfParagraph },
	{ @selector(deleteToEndOfLine:), kMCPlatformTextInputActionDeleteToEndOfLine },
	{ @selector(deleteToEndOfParagraph:), kMCPlatformTextInputActionDeleteToEndOfParagraph },
	{ @selector(deleteWordBackward:), kMCPlatformTextInputActionDeleteWordBackward },
	{ @selector(deleteWordForward:), kMCPlatformTextInputActionDeleteWordForward },
	{ @selector(insertBacktab:), kMCPlatformTextInputActionInsertBacktab },
	{ @selector(insertContainerBreak:), kMCPlatformTextInputActionInsertContainerBreak },
	{ @selector(insertLineBreak:), kMCPlatformTextInputActionInsertLineBreak },
	{ @selector(insertNewline:), kMCPlatformTextInputActionInsertNewline },
	{ @selector(insertParagraphSeparator:), kMCPlatformTextInputActionInsertParagraphSeparator },
	{ @selector(insertTab:), kMCPlatformTextInputActionInsertTab },
	{ @selector(lowercaseWord:), kMCPlatformTextInputActionLowercaseWord },
	{ @selector(moveBackward:), kMCPlatformTextInputActionMoveBackward },
	{ @selector(moveBackwardAndModifySelection:), kMCPlatformTextInputActionMoveBackwardAndModifySelection },
	{ @selector(moveParagraphForwardAndModifySelection:), kMCPlatformTextInputActionMoveParagraphForwardAndModifySelection },
	{ @selector(moveParagraphBackwardAndModifySelection:), kMCPlatformTextInputActionMoveParagraphBackwardAndModifySelection },
	{ @selector(moveToBeginningOfDocumentAndModfySelection:), kMCPlatformTextInputActionMoveToBeginningOfDocumentAndModfySelection },
	{ @selector(moveToEndOfDocumentAndModfySelection:), kMCPlatformTextInputActionMoveToEndOfDocumentAndModfySelection },
	{ @selector(moveToBeginningOfLineAndModfySelection:), kMCPlatformTextInputActionMoveToBeginningOfLineAndModfySelection },
	{ @selector(moveToEndOfLineAndModfySelection:), kMCPlatformTextInputActionMoveToEndOfLineAndModfySelection },
	{ @selector(moveToBeginningOfParagraphAndModfySelection:), kMCPlatformTextInputActionMoveToBeginningOfParagraphAndModfySelection },
	{ @selector(moveToEndOfParagraphAndModfySelection:), kMCPlatformTextInputActionMoveToEndOfParagraphAndModfySelection },
	{ @selector(moveToLeftEndOfLine:), kMCPlatformTextInputActionMoveToLeftEndOfLine },
	{ @selector(moveToLeftEndOfLineAndModfySelection:), kMCPlatformTextInputActionMoveToLeftEndOfLineAndModfySelection },
	{ @selector(moveToRightEndOfLine:), kMCPlatformTextInputActionMoveToRightEndOfLine },
	{ @selector(moveToRightEndOfLineAndModfySelection:), kMCPlatformTextInputActionMoveToRightEndOfLineAndModfySelection },
	{ @selector(moveDown:), kMCPlatformTextInputActionMoveDown },
	{ @selector(moveDownAndModifySelection:), kMCPlatformTextInputActionMoveDownAndModifySelection },
	{ @selector(moveForward:), kMCPlatformTextInputActionMoveForward },
	{ @selector(moveForwardAndModifySelection:), kMCPlatformTextInputActionMoveForwardAndModifySelection },
	{ @selector(moveLeft:), kMCPlatformTextInputActionMoveLeft },
	{ @selector(moveLeftAndModifySelection:), kMCPlatformTextInputActionMoveLeftAndModifySelection },
	{ @selector(moveRight:), kMCPlatformTextInputActionMoveRight },
	{ @selector(moveRightAndModifySelection:), kMCPlatformTextInputActionMoveRightAndModifySelection },
	{ @selector(moveToBeginningOfDocument:), kMCPlatformTextInputActionMoveToBeginningOfDocument },
	{ @selector(moveToBeginningOfLine:), kMCPlatformTextInputActionMoveToBeginningOfLine },
	{ @selector(moveToBeginningOfParagraph:), kMCPlatformTextInputActionMoveToBeginningOfParagraph },
	{ @selector(moveToEndOfDocument:), kMCPlatformTextInputActionMoveToEndOfDocument },
	{ @selector(moveToEndOfLine:), kMCPlatformTextInputActionMoveToEndOfLine },
	{ @selector(moveToEndOfParagraph:), kMCPlatformTextInputActionMoveToEndOfParagraph },
	{ @selector(moveUp:), kMCPlatformTextInputActionMoveUp },
	{ @selector(moveUpAndModifySelection:), kMCPlatformTextInputActionMoveUpAndModifySelection },
	{ @selector(moveWordBackward:), kMCPlatformTextInputActionMoveWordBackward },
	{ @selector(moveWordBackwardAndModifySelection:), kMCPlatformTextInputActionMoveWordBackwardAndModifySelection },
	{ @selector(moveWordForward:), kMCPlatformTextInputActionMoveWordForward },
	{ @selector(moveWordForwardAndModifySelection:), kMCPlatformTextInputActionMoveWordForwardAndModifySelection },
	{ @selector(moveWordLeft:), kMCPlatformTextInputActionMoveWordLeft },
	{ @selector(moveWordLeftAndModifySelection:), kMCPlatformTextInputActionMoveWordLeftAndModifySelection },
	{ @selector(moveWordRight:), kMCPlatformTextInputActionMoveWordRight },
	{ @selector(moveWordRightAndModifySelection:), kMCPlatformTextInputActionMoveWordRightAndModifySelection },
	{ @selector(pageUp:), kMCPlatformTextInputActionPageUp },
	{ @selector(pageUpAndModifySelection:), kMCPlatformTextInputActionPageUpAndModifySelection },
	{ @selector(pageDown:), kMCPlatformTextInputActionPageDown },
	{ @selector(pageDownAndModifySelection:), kMCPlatformTextInputActionPageDownAndModifySelection },
	{ @selector(scrollToBeginningOfDocument:), kMCPlatformTextInputActionScrollToBeginningOfDocument },
	{ @selector(scrollToEndOfDocument:), kMCPlatformTextInputActionScrollToEndOfDocument },
	{ @selector(scrollLineUp:), kMCPlatformTextInputActionScrollLineUp },
	{ @selector(scrollLineDown:), kMCPlatformTextInputActionScrollLineDown },
	{ @selector(scrollPageUp:), kMCPlatformTextInputActionScrollPageUp },
	{ @selector(scrollPageDown:), kMCPlatformTextInputActionScrollPageDown },
	{ @selector(selectAll:), kMCPlatformTextInputActionSelectAll },
	{ @selector(selectLine:), kMCPlatformTextInputActionSelectLine },
	{ @selector(selectParagraph:), kMCPlatformTextInputActionSelectParagraph },
	{ @selector(selectWord:), kMCPlatformTextInputActionSelectWord },
	{ @selector(transpose:), kMCPlatformTextInputActionTranspose },
	{ @selector(transposeWords:), kMCPlatformTextInputActionTransposeWords },
	{ @selector(uppercaseWord:), kMCPlatformTextInputActionUppercaseWord },
	{ @selector(yank:), kMCPlatformTextInputActionYank },
	{ @selector(cut:), kMCPlatformTextInputActionCut },
	{ @selector(copy:), kMCPlatformTextInputActionCopy },
	{ @selector(paste:), kMCPlatformTextInputActionPaste },
	{ @selector(undo:), kMCPlatformTextInputActionUndo },
	{ @selector(redo:), kMCPlatformTextInputActionRedo },
	{ @selector(delete:), kMCPlatformTextInputActionDelete },
};

bool MCMacMapSelectorToTextInputAction(SEL p_selector, MCPlatformTextInputAction& r_action)
{
	for(uindex_t i = 0; i < sizeof(s_mac_input_action_map) / sizeof(s_mac_input_action_map[0]); i++)
		if (p_selector == s_mac_input_action_map[i] . selector)
		{
			r_action = s_mac_input_action_map[i] . action;
			return true;
		}
	
	return false;
}

////////////////////////////////////////////////////////////////////////////////

@implementation com_runrev_livecode_MCWindowView (Keyboard)

- (void)flagsChanged: (NSEvent *)event
{
	MCMacPlatformHandleModifiersChanged(MCMacPlatformMapNSModifiersToModifiers([event modifierFlags]));

	// OXT-Beyond: with the modifierRawKeys true, a modifier key pressed or
	// let go of alone sends rawKeyDown or rawKeyUp, as on Windows and Linux
	// (richmond62, openxtalk.org). macOS gives no key event for it, only this
	// change of the flags; mac-modifier-keys.h says which key and which way.
	if (MCInterfaceControlSettings() . modifier_raw_keys)
		[self handleModifierKey: event];
}

- (void)handleModifierKey: (NSEvent *)event
{
	if (MCMacPlatformApplicationPseudoModalFor() != nil)
		return;

	uint32_t t_key_code;
	MCMacModifierKeyAction t_action;
	if (!MCMacModifierKeyFromFlagsChanged([event keyCode], [event modifierFlags], t_key_code, t_action))
		return;

	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;

	if (t_action == kMCMacModifierKeyDown || t_action == kMCMacModifierKeyDownUp)
		t_window -> ProcessModifierKey((MCPlatformKeyCode)t_key_code, true);
	if (t_action == kMCMacModifierKeyUp || t_action == kMCMacModifierKeyDownUp)
		t_window -> ProcessModifierKey((MCPlatformKeyCode)t_key_code, false);
}

// MW-2014-06-25: [[ Bug 12370 ]] Factor out key mapping code so it can be used by both
//   IME and direct key events.
void MCMacPlatformMapKeyEvent(NSEvent *event, MCPlatformKeyCode& r_key_code, codepoint_t& r_mapped, codepoint_t& r_unmapped)
{
	// (the engine does not know them all)
	if (!MCMacPlatformMapKeyCode([event keyCode], [event modifierFlags], r_key_code))
		r_key_code = kMCPlatformKeyCodeUndefined;
    
    // SN-2014-12-08: [[ Bug 14067 ]] If the key pressed was a numpad key, then we
    // do not produce a mapped char. That will allow a different treatment, as we
    // do not want to use the numeric value of the native char to get the rawKeyDown
    // parameter.
    if (([event modifierFlags] & NSNumericPadKeyMask) != 0)
    {
        // (after an accent that does not go with it, it types the accent as well)
        if (!MCMacMapNSStringToCodepoint([event characters], r_unmapped) &&
            !MCMacMapNSStringToCodepoint([event charactersIgnoringModifiers], r_unmapped))
            r_unmapped = 0xffffffffU;
        r_mapped = r_unmapped;
        return;
    }
    
    if (r_key_code > 0xff00 && r_key_code <= 0xffff)
    {
        r_mapped = r_unmapped = 0xffffffffU;
        return;
    }
    
    // MW-2014-07-17: [[ Bug 12747 ]] For reasons currently unknown to me, if Cmd is in the modifier
    //   flags, the characters / charactersIgnoringModifiers fields seem to be inverted.
    if (([event modifierFlags] & NSCommandKeyMask) == 0)
    {
        if (!MCMacMapNSStringToCodepoint([event characters], r_mapped))
            r_mapped = 0xffffffffU;
        
        if (!MCMacMapNSStringToCodepoint([event charactersIgnoringModifiers], r_unmapped))
            r_unmapped = 0xffffffffU;
        
        // MW-2014-08-26: [[ Bug 13279 ]] If Ctrl is used, then Space onwards gets mapped to 0 onwards,
        //   so undo this.
        if (([event modifierFlags] & NSControlKeyMask) != 0 &&
            r_mapped < 32)
        {
            r_mapped = r_unmapped;
        }
    }
    else
    {
        if (!MCMacMapNSStringToCodepoint([event charactersIgnoringModifiers], r_mapped))
            r_mapped = 0xffffffffU;
        
        if (!MCMacMapNSStringToCodepoint([event characters], r_unmapped))
            r_unmapped = 0xffffffffU;
    }
    
	// The unicode range 0xF700 - 0xF8FF is reserved by the system to indicate
	// keys which have no printable value, but represent an action (such as F11,
	// PageUp etc.). We don't want this mapping as we do it ourselves from the
	// keycode, so if the mapped codepoint is in this range we reset it.
	if (r_mapped >= 0xf700 && r_mapped < 0xf8ff)
		r_mapped = r_unmapped = 0xffffffffU;
	
	// Now, if we have an unmapped codepoint, but no mapped codepoint then we
	// propagate the unmapped codepoint as the mapped codepoint. This is so that
	// dead-keys (when input methods are turned off) propagate an appropriate
	// char (e.g. alt-e generates no mapped codepoint, but we want an e).
	if (r_mapped == 0xffffffffU)
		r_mapped = r_unmapped;
}

- (void)keyDown: (NSEvent *)event
{
	if ([self platformWindow] == nil)
		return;
	
	MCMacPlatformHandleModifiersChanged(MCMacPlatformMapNSModifiersToModifiers([event modifierFlags]));
	
    // Make the event key code to a platform keycode and codepoints.
    MCPlatformKeyCode t_key_code;
    codepoint_t t_mapped_codepoint, t_unmapped_codepoint;
    MCMacPlatformMapKeyEvent(event, t_key_code, t_mapped_codepoint, t_unmapped_codepoint);
    
    // Notify the host that a keyDown event has been received - this is to work around the
    // issue with IME not playing nice with rawKey messages. Eventually this should work
    // by completely separating rawKey messages from text input messages.
    MCPlatformCallbackSendRawKeyDown([self platformWindow], t_key_code, t_mapped_codepoint, t_unmapped_codepoint);
    
	if ([self useTextInput])
	{
		// Store the event being processed, if it results in a doCommandBySelector,
		// then dispatch as a key event.
		m_input_method_event = event;
		if ([[self inputContext] handleEvent: event])
		{
			m_input_method_event = nil;
			return;
		}
		m_input_method_event = nil;
	}
	[self handleKeyPress: event isDown: YES];
}

- (void)keyUp: (NSEvent *)event
{
	MCMacPlatformHandleModifiersChanged(MCMacPlatformMapNSModifiersToModifiers([event modifierFlags]));
	
    // SN-2014-10-31: [[ Bug 13832 ]] We want the rawKeyUp and keyUp messages to be sent in their due course when
    //  useTextInput is true, since the key messages have been enqueued appropriately
	[self handleKeyPress: event isDown: NO];
}

//////////

- (BOOL)useTextInput
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return NO;
	
	return t_window -> IsTextInputActive();
}

- (void)insertText:(id)aString replacementRange:(NSRange)replacementRange
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
	
	// It seems that if replacementRange is NSNotFound then we should
	// take the marked range if any, otherwise take the selected range.
	if (replacementRange . location == NSNotFound)
	{
		MCRange t_marked_range, t_selected_range;
		MCPlatformCallbackSendTextInputQueryTextRanges([self platformWindow], t_marked_range, t_selected_range);
		if (t_marked_range . offset != UINDEX_MAX)
			replacementRange = NSMakeRange(t_marked_range . offset, t_marked_range . length);
		else
			replacementRange = NSMakeRange(t_selected_range . offset, t_selected_range . length);
	}
	
	NSString *t_string;
	if ([aString isKindOfClass: [NSAttributedString class]])
		t_string = [aString string];
	else
		t_string = aString;
	
	NSUInteger t_length;
	t_length = [t_string length];
	
	unichar_t *t_chars;
	t_chars = new unichar_t[t_length];
	
	[t_string getCharacters: t_chars range: NSMakeRange(0, t_length)];
	
	// Insert the text replacing the given range and setting the selection after
	// it... (It isn't clear what should - if anything - be selected after insert!).
	MCPlatformCallbackSendTextInputInsertText(t_window,
											  t_chars, t_length,
											  MCRangeMake(replacementRange . location, replacementRange . length),
											  MCRangeMake(replacementRange . location + t_length, 0),
											  false);
	
	delete[] t_chars;
	
	// It appears that 'insert' is a commit operation - we've already told the input field to
	// not mark text, so now we just need to tell the input context.
	[[self inputContext] discardMarkedText];
	[[self inputContext] invalidateCharacterCoordinates];
}

- (void)doCommandBySelector:(SEL)aSelector
{
    //MCLog("doCommandBySelector:", 0);
	
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
	
	// If the event came about as a result of a keyDown input method event
	// then process the key directly.
	if (m_input_method_event != nil)
	{
		[self handleKeyPress: m_input_method_event isDown: YES];
        // SN-2014-11-03: [[ Bug 13832 ]] keyUp will be called, and the message will have been queued.
//		[self handleKeyPress: m_input_method_event isDown: NO];
        
        // PM-2014-09-15: [[ Bug 13442 ]] Set m_input_method_event to nil to prevent rawKeyDown from firing twice when altKey is down
        m_input_method_event = nil;
	}
	else
	{
		MCPlatformTextInputAction t_action;
		if (MCMacMapSelectorToTextInputAction(aSelector, t_action))
		{
			MCPlatformCallbackSendTextInputAction([self platformWindow], t_action);
			return;
		}
		
		[super doCommandBySelector: aSelector];
	}
}

- (void)setMarkedText:(id)aString selectedRange:(NSRange)newSelection replacementRange:(NSRange)replacementRange
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
	
	// It seems that if replacementRange is NSNotFound then we should
	// take the marked range if any, otherwise take the selected range.
	if (replacementRange . location == NSNotFound)
	{
		MCRange t_marked_range, t_selected_range;
		MCPlatformCallbackSendTextInputQueryTextRanges(t_window, t_marked_range, t_selected_range);
		if (t_marked_range . offset != UINDEX_MAX)
			replacementRange = NSMakeRange(t_marked_range . offset, t_marked_range . length);
		else
			replacementRange = NSMakeRange(t_selected_range . offset, t_selected_range . length);
	}
	
	NSString *t_string;
	if ([aString isKindOfClass: [NSAttributedString class]])
		t_string = [aString string];
	else
		t_string = aString;
	
	NSUInteger t_length;
	t_length = [t_string length];
	
	unichar_t *t_chars;
	t_chars = new unichar_t[t_length];
	
	[t_string getCharacters: t_chars range: NSMakeRange(0, t_length)];

	MCPlatformCallbackSendTextInputInsertText(t_window,
											  t_chars, t_length,
											  MCRangeMake(replacementRange . location, replacementRange . length),
											  MCRangeMake(replacementRange . location + newSelection . location, newSelection . length),
											  true);

	delete[] t_chars;
	
	// If the operation had a zero length string, it means remove markedText
	// (it seems!).
	if (t_length == 0)
		[[self inputContext] discardMarkedText];
	
	// We've inserted something, so tell the context to invalidate its caches.
	[[self inputContext] invalidateCharacterCoordinates];
}

- (void)unmarkText
{
    //MCLog("unmarkText", 0);
	
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
	
	// This is the 'commit' operation, any marked text currently in the buffer should be accepted.
	// We do this by inserting an empty string, leaving the current selection untouched.
	// OXT-Beyond: the nil is how MCPlatformHandleTextInputInsertText (desktop-keyboard.cpp) tells a
	// commit from an insert; it used to read the first of these no characters, and crashed.

	MCRange t_marked_range, t_selected_range;
	MCPlatformCallbackSendTextInputQueryTextRanges(t_window, t_marked_range, t_selected_range);
	
	MCPlatformCallbackSendTextInputInsertText(t_window, nil, 0, MCRangeMake(0, 0), t_selected_range, false);
	
	[[self inputContext] discardMarkedText];
}

- (NSRange)selectedRange
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return NSMakeRange(NSNotFound, 0);
	
	MCRange t_marked_range, t_selected_range;
	MCPlatformCallbackSendTextInputQueryTextRanges(t_window, t_marked_range, t_selected_range);
    //MCLog("selectedRange() = (%d, %d)", t_selected_range . offset, t_selected_range . length);
	return NSMakeRange(t_selected_range . offset, t_selected_range . length);
}

- (NSRange)markedRange
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return NSMakeRange(NSNotFound, 0);
	
	MCRange t_marked_range, t_selected_range;
	MCPlatformCallbackSendTextInputQueryTextRanges(t_window, t_marked_range, t_selected_range);
    //MCLog("markedRange() = (%d, %d)", t_marked_range . offset, t_marked_range . length);
	return NSMakeRange(t_marked_range . offset, t_marked_range . length);
}

- (BOOL)hasMarkedText
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return NO;
	
	MCRange t_marked_range, t_selected_range;
	MCPlatformCallbackSendTextInputQueryTextRanges(t_window, t_marked_range, t_selected_range);
    //MCLog("hasMarkedText() = %d", t_marked_range . offset != UINDEX_MAX);
	return t_marked_range . offset != UINDEX_MAX;
}

- (NSAttributedString *)attributedSubstringForProposedRange:(NSRange)aRange actualRange:(NSRangePointer)actualRange
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return nil;
	
	unichar_t *t_chars;
	uindex_t t_char_count;
	MCRange t_actual_range;
	MCPlatformCallbackSendTextInputQueryText(t_window,
											 MCRangeMake(aRange . location, aRange . length),
											 t_chars, t_char_count,
											 t_actual_range);
	
	NSString *t_string;
	NSAttributedString *t_attr_string;
	t_string = [[NSString alloc] initWithCharacters: t_chars length: t_char_count];
	t_attr_string = [[[NSAttributedString alloc] initWithString: t_string] autorelease];
	[t_string release];
	
	if (actualRange != nil)
		*actualRange = NSMakeRange(t_actual_range . offset, t_actual_range . length);
	
	return t_attr_string;
}

- (NSArray*)validAttributesForMarkedText
{
    //MCLog("validAttributesForMarkedText() = []", nil);
	return [NSArray array];
}

- (NSRect)firstRectForCharacterRange:(NSRange)aRange actualRange:(NSRangePointer)actualRange
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return NSZeroRect;
	
	MCRange t_actual_range;
	MCRectangle t_rect;
	MCPlatformCallbackSendTextInputQueryTextRect(t_window,
												 MCRangeMake(aRange . location, aRange . length),
												 t_rect,
												 t_actual_range);
	
	NSRect t_ns_rect;
	t_ns_rect = [self mapMCRectangleToNSRect: t_rect];
	
	if (actualRange != nil)
		*actualRange = NSMakeRange(t_actual_range . offset, t_actual_range . length);
	
    //MCLog("firstRectForCharacterRange(%d, %d -> %d, %d) = [%d, %d, %d, %d]", aRange . location, aRange . length, t_actual_range . offset, t_actual_range . length, t_rect . x, t_rect . y, t_rect . width, t_rect . height);
	
	t_ns_rect . origin = [[self window] convertBaseToScreen: t_ns_rect . origin];
	
	return t_ns_rect;
}

- (NSUInteger)characterIndexForPoint:(NSPoint)aPoint
{
	aPoint = [[self window] convertScreenToBase: aPoint];
	
	MCPoint t_location;
	t_location = [self mapNSPointToMCPoint: aPoint];
	
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return 0;
	
	uindex_t t_index;
	MCPlatformCallbackSendTextInputQueryTextIndex(t_window, t_location, t_index);
	
    //MCLog("characterIndexForPoint(%d, %d) = %d", t_location . x, t_location . y, t_index);
	
	return t_index;
}

//////////

// MW-2014-08-06: [[ Bug 13114 ]] It seems Cmd+Ctrl+Arrow by-passes the input system and various
//   other mechanisms for no apparant reason. Therefore if we get these selectors we dispatch
//   directly.
- (void)synthesizeKeyPress: (uint32_t)p_key_code
{
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
    
    t_window -> ProcessKeyDown(p_key_code, 0xffffffffU, 0xffffffffU);
    t_window -> ProcessKeyUp(p_key_code, 0xffffffffU, 0xffffffffU);
}

- (void)moveLeft:(id)sender
{
    [self synthesizeKeyPress: 0xff51];
}

- (void)moveRight:(id)sender
{
    [self synthesizeKeyPress: 0xff53];
}

- (void)moveUp:(id)sender
{
    [self synthesizeKeyPress: 0xff52];
}

- (void)moveDown:(id)sender
{
    [self synthesizeKeyPress: 0xff54];
}

//////////

- (void)handleKeyPress: (NSEvent *)event isDown: (BOOL)pressed
{
	MCPlatformKeyCode t_key_code;
	codepoint_t t_mapped_codepoint;
	codepoint_t t_unmapped_codepoint;
    MCMacPlatformMapKeyEvent(event, t_key_code, t_mapped_codepoint, t_unmapped_codepoint);
    
	// Finally we process.
	MCMacPlatformWindow *t_window;
	t_window = [self platformWindow];
	if (t_window == nil)
		return;
	
	if (pressed)
		t_window -> ProcessKeyDown(t_key_code, t_mapped_codepoint, t_unmapped_codepoint);
	else
		t_window -> ProcessKeyUp(t_key_code, t_mapped_codepoint, t_unmapped_codepoint);
}

@end

////////////////////////////////////////////////////////////////////////////////
