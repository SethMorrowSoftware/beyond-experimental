/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

// OXT-Beyond: which key a macOS "flags changed" event is, and whether it went
// down or up, for the modifierRawKeys (mac-keyboard.mm, flagsChanged). macOS
// sends no key-down or key-up for a modifier key pressed alone, only a change
// of the modifier flags, with the key's virtual key code in the event. Which
// way it went is in the flags' device-dependent bits, one per key (left and
// right Shift, Control, Option and Command); Caps Lock is a toggle, whose
// event comes once per press, so it is a press and a release at once.
//
// Plain C++ with no Cocoa, so that the C++ tests (engine/test/
// test_mac_modifier_keys.cpp) run it on every platform.

#ifndef MAC_MODIFIER_KEYS_H
#define MAC_MODIFIER_KEYS_H

#include <stdint.h>

enum OXTMacModifierKeyAction
{
	kOXTMacModifierKeyNone,
	kOXTMacModifierKeyDown,
	kOXTMacModifierKeyUp,
	kOXTMacModifierKeyDownUp,
};

// The engine's key codes (kOXTPlatformKeyCode... in platform.h, the X11 key
// symbols Windows and Linux give these keys); mac-keyboard.mm checks they agree.
enum
{
	kOXTMacModifierRawKeyLeftShift = 0xffe1,
	kOXTMacModifierRawKeyRightShift = 0xffe2,
	kOXTMacModifierRawKeyLeftControl = 0xffe3,
	kOXTMacModifierRawKeyRightControl = 0xffe4,
	kOXTMacModifierRawKeyCapsLock = 0xffe5,
	kOXTMacModifierRawKeyLeftCommand = 0xffe7,
	kOXTMacModifierRawKeyRightCommand = 0xffe8,
	kOXTMacModifierRawKeyLeftOption = 0xffe9,
	kOXTMacModifierRawKeyRightOption = 0xffea,
};

// The device-dependent bits of NSEvent's modifierFlags (NX_DEVICE...KEYMASK
// in IOKit's IOLLEvent.h).
enum
{
	kOXTMacDeviceLeftControl = 0x00000001,
	kOXTMacDeviceLeftShift = 0x00000002,
	kOXTMacDeviceRightShift = 0x00000004,
	kOXTMacDeviceLeftCommand = 0x00000008,
	kOXTMacDeviceRightCommand = 0x00000010,
	kOXTMacDeviceLeftOption = 0x00000020,
	kOXTMacDeviceRightOption = 0x00000040,
	kOXTMacDeviceRightControl = 0x00002000,
};

// p_mac_key_code is the event's keyCode (kVK_Shift and the rest), p_flags its
// modifierFlags. False (and kOXTMacModifierKeyNone) for any other key, such as
// Fn, whose code no other platform sends.
inline bool OXTMacModifierKeyFromFlagsChanged(uint16_t p_mac_key_code, uint64_t p_flags,
                                             uint32_t& r_key_code, OXTMacModifierKeyAction& r_action)
{
	uint32_t t_key_code;
	uint64_t t_device_bit;
	switch (p_mac_key_code)
	{
		case 0x38: t_key_code = kOXTMacModifierRawKeyLeftShift; t_device_bit = kOXTMacDeviceLeftShift; break;
		case 0x3C: t_key_code = kOXTMacModifierRawKeyRightShift; t_device_bit = kOXTMacDeviceRightShift; break;
		case 0x3B: t_key_code = kOXTMacModifierRawKeyLeftControl; t_device_bit = kOXTMacDeviceLeftControl; break;
		case 0x3E: t_key_code = kOXTMacModifierRawKeyRightControl; t_device_bit = kOXTMacDeviceRightControl; break;
		case 0x3A: t_key_code = kOXTMacModifierRawKeyLeftOption; t_device_bit = kOXTMacDeviceLeftOption; break;
		case 0x3D: t_key_code = kOXTMacModifierRawKeyRightOption; t_device_bit = kOXTMacDeviceRightOption; break;
		case 0x37: t_key_code = kOXTMacModifierRawKeyLeftCommand; t_device_bit = kOXTMacDeviceLeftCommand; break;
		case 0x36: t_key_code = kOXTMacModifierRawKeyRightCommand; t_device_bit = kOXTMacDeviceRightCommand; break;
		case 0x39: t_key_code = kOXTMacModifierRawKeyCapsLock; t_device_bit = 0; break;
		default:
			r_action = kOXTMacModifierKeyNone;
			return false;
	}
	r_key_code = t_key_code;
	if (t_device_bit == 0)
		r_action = kOXTMacModifierKeyDownUp;
	else
		r_action = (p_flags & t_device_bit) != 0 ? kOXTMacModifierKeyDown : kOXTMacModifierKeyUp;
	return true;
}

#endif
