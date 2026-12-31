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

// OXT-Beyond: which modifier key a macOS "flags changed" event is, and which
// way it went (mac-modifier-keys.h), for the modifierRawKeys. The key codes
// are those Windows and Linux send for the same keys.

#include "gtest/gtest.h"

#include "mac-modifier-keys.h"

namespace
{
	struct Case
	{
		uint16_t mac_key;
		uint64_t device_bit;
		uint32_t key_code;
	};

	// kVK_Shift, kVK_RightShift, kVK_Control, kVK_RightControl, kVK_Option,
	// kVK_RightOption, kVK_Command, kVK_RightCommand
	const Case kCases[] =
	{
		{ 0x38, 0x00000002, 65505 }, // left Shift: Shift_L
		{ 0x3C, 0x00000004, 65506 }, // right Shift: Shift_R
		{ 0x3B, 0x00000001, 65507 }, // left Control: Control_L
		{ 0x3E, 0x00002000, 65508 }, // right Control: Control_R
		{ 0x3A, 0x00000020, 65513 }, // left Option: Alt_L
		{ 0x3D, 0x00000040, 65514 }, // right Option: Alt_R
		{ 0x37, 0x00000008, 65511 }, // left Command: Meta_L
		{ 0x36, 0x00000010, 65512 }, // right Command: Meta_R
	};

	// what NSEvent adds to the device bit: the device-independent flag of
	// the kind (NSEventModifierFlagShift and so on), here Shift's
	const uint64_t kShiftFlag = 1 << 17;
}

TEST(mac_modifier_keys, a_key_down_is_its_bit_set)
{
	for (const Case& c : kCases)
	{
		uint32_t t_code = 0;
		OXTMacModifierKeyAction t_action = kOXTMacModifierKeyNone;
		EXPECT_TRUE(OXTMacModifierKeyFromFlagsChanged(c.mac_key, c.device_bit | kShiftFlag | 0x100, t_code, t_action));
		EXPECT_EQ(c.key_code, t_code);
		EXPECT_EQ(kOXTMacModifierKeyDown, t_action);
	}
}

TEST(mac_modifier_keys, a_key_up_is_its_bit_clear)
{
	for (const Case& c : kCases)
	{
		uint32_t t_code = 0;
		OXTMacModifierKeyAction t_action = kOXTMacModifierKeyNone;
		EXPECT_TRUE(OXTMacModifierKeyFromFlagsChanged(c.mac_key, 0x100, t_code, t_action));
		EXPECT_EQ(c.key_code, t_code);
		EXPECT_EQ(kOXTMacModifierKeyUp, t_action);
	}
}

TEST(mac_modifier_keys, the_other_side_held_does_not_count)
{
	// left Shift let go of while right Shift is held: up, not down
	uint32_t t_code = 0;
	OXTMacModifierKeyAction t_action = kOXTMacModifierKeyNone;
	EXPECT_TRUE(OXTMacModifierKeyFromFlagsChanged(0x38, 0x00000004 | kShiftFlag, t_code, t_action));
	EXPECT_EQ(65505u, t_code);
	EXPECT_EQ(kOXTMacModifierKeyUp, t_action);
}

TEST(mac_modifier_keys, caps_lock_is_a_press_and_a_release)
{
	uint32_t t_code = 0;
	OXTMacModifierKeyAction t_action = kOXTMacModifierKeyNone;
	EXPECT_TRUE(OXTMacModifierKeyFromFlagsChanged(0x39, 1 << 16, t_code, t_action));
	EXPECT_EQ(65509u, t_code);
	EXPECT_EQ(kOXTMacModifierKeyDownUp, t_action);
	EXPECT_TRUE(OXTMacModifierKeyFromFlagsChanged(0x39, 0, t_code, t_action));
	EXPECT_EQ(kOXTMacModifierKeyDownUp, t_action);
}

TEST(mac_modifier_keys, other_keys_are_not_modifiers)
{
	// Fn (kVK_Function), A, Return
	const uint16_t t_others[] = { 0x3F, 0x00, 0x24 };
	for (uint16_t k : t_others)
	{
		uint32_t t_code = 12345;
		OXTMacModifierKeyAction t_action = kOXTMacModifierKeyDown;
		EXPECT_FALSE(OXTMacModifierKeyFromFlagsChanged(k, 0x00800000, t_code, t_action));
		EXPECT_EQ(kOXTMacModifierKeyNone, t_action);
		EXPECT_EQ(12345u, t_code);
	}
}
