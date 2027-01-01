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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include <CoreFoundation/CoreFoundation.h>

// The small letter and the capital of each character of native text, which is MacRoman on a Mac.
// They are there before main() runs: sysdefs.h has the functions that look here

////////////////////////////////////////////////////////////////////////////////

// The small letters or the capitals of all characters of MacRoman, as the system has them
static uint1 *make_table(void (*p_change)(CFMutableStringRef, CFLocaleRef))
{
	uint1 *t_table = new uint1[256];
	for (uindex_t i = 0; i < 256; i++)
		t_table[i] = uint1(i);

	CFStringRef t_all = CFStringCreateWithBytes(NULL, t_table, 256, kCFStringEncodingMacRoman, false);
	CFMutableStringRef t_changed = CFStringCreateMutableCopy(NULL, 0, t_all);
	p_change(t_changed, NULL);
	CFIndex t_ignored;
	CFStringGetBytes(t_changed, CFRangeMake(0, 256), kCFStringEncodingMacRoman, '?', false, t_table, 256, &t_ignored);
	CFRelease(t_all);
	CFRelease(t_changed);
	return t_table;
}

uint1 *OXTlowercasingtable = make_table(CFStringLowercase);
uint1 *OXTuppercasingtable = make_table(CFStringUppercase);

////////////////////////////////////////////////////////////////////////////////
