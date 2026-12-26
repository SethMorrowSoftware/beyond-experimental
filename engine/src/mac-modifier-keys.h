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

enum MCMacModifierKeyAction
{
	kMCMacModifierKeyNone,
	kMCMacModifierKeyDown,
	kMCMacModifierKeyUp,
	kMCMacModifierKeyDownUp,
};

// The engine's key codes (kMCPlatformKeyCode... in platform.h, the X11 key
// symbols Windows and Linux give these keys); mac-keyboard.mm checks they agree.
enum
{
	kMCMacModifierRawKeyLeftShift = 0xffe1,
	kMCMacModifierRawKeyRightShift = 0xffe2,
	kMCMacModifierRawKeyLeftControl = 0xffe3,
	kMCMacModifierRawKeyRightControl = 0xffe4,
	kMCMacModifierRawKeyCapsLock = 0xffe5,
	kMCMacModifierRawKeyLeftCommand = 0xffe7,
	kMCMacModifierRawKeyRightCommand = 0xffe8,
	kMCMacModifierRawKeyLeftOption = 0xffe9,
	kMCMacModifierRawKeyRightOption = 0xffea,
};

// The device-dependent bits of NSEvent's modifierFlags (NX_DEVICE...KEYMASK
// in IOKit's IOLLEvent.h).
enum
{
	kMCMacDeviceLeftControl = 0x00000001,
	kMCMacDeviceLeftShift = 0x00000002,
	kMCMacDeviceRightShift = 0x00000004,
	kMCMacDeviceLeftCommand = 0x00000008,
	kMCMacDeviceRightCommand = 0x00000010,
	kMCMacDeviceLeftOption = 0x00000020,
	kMCMacDeviceRightOption = 0x00000040,
	kMCMacDeviceRightControl = 0x00002000,
};

// p_mac_key_code is the event's keyCode (kVK_Shift and the rest), p_flags its
// modifierFlags. False (and kMCMacModifierKeyNone) for any other key, such as
// Fn, whose code no other platform sends.
inline bool MCMacModifierKeyFromFlagsChanged(uint16_t p_mac_key_code, uint64_t p_flags,
                                             uint32_t& r_key_code, MCMacModifierKeyAction& r_action)
{
	uint32_t t_key_code;
	uint64_t t_device_bit;
	switch (p_mac_key_code)
	{
		case 0x38: t_key_code = kMCMacModifierRawKeyLeftShift; t_device_bit = kMCMacDeviceLeftShift; break;
		case 0x3C: t_key_code = kMCMacModifierRawKeyRightShift; t_device_bit = kMCMacDeviceRightShift; break;
		case 0x3B: t_key_code = kMCMacModifierRawKeyLeftControl; t_device_bit = kMCMacDeviceLeftControl; break;
		case 0x3E: t_key_code = kMCMacModifierRawKeyRightControl; t_device_bit = kMCMacDeviceRightControl; break;
		case 0x3A: t_key_code = kMCMacModifierRawKeyLeftOption; t_device_bit = kMCMacDeviceLeftOption; break;
		case 0x3D: t_key_code = kMCMacModifierRawKeyRightOption; t_device_bit = kMCMacDeviceRightOption; break;
		case 0x37: t_key_code = kMCMacModifierRawKeyLeftCommand; t_device_bit = kMCMacDeviceLeftCommand; break;
		case 0x36: t_key_code = kMCMacModifierRawKeyRightCommand; t_device_bit = kMCMacDeviceRightCommand; break;
		case 0x39: t_key_code = kMCMacModifierRawKeyCapsLock; t_device_bit = 0; break;
		default:
			r_action = kMCMacModifierKeyNone;
			return false;
	}
	r_key_code = t_key_code;
	if (t_device_bit == 0)
		r_action = kMCMacModifierKeyDownUp;
	else
		r_action = (p_flags & t_device_bit) != 0 ? kMCMacModifierKeyDown : kMCMacModifierKeyUp;
	return true;
}

#endif
