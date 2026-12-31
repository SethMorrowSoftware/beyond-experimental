/* Copyright (C) 2019 LiveCode Ltd.
 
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

#ifndef __LIBBROWSER_NSVALUE_H__
#define __LIBBROWSER_NSVALUE_H__

#include "libbrowser.h"
#include "libbrowser_internal.h"

typedef bool (*OXTCustomNSObjectConverter)(id p_obj, OXTBrowserValue &r_value);

bool OXTNSArrayToBrowserList(NSArray *p_array, OXTBrowserListRef &r_list, OXTCustomNSObjectConverter p_converter = nil);

bool OXTNSNumberToBrowserValue(NSNumber *p_number, OXTBrowserValue &r_value);
bool OXTNSObjectToBrowserValue(id p_obj, OXTBrowserValue &r_value, OXTCustomNSObjectConverter p_converter = nil);
bool OXTNSDictionaryToBrowserValue(NSDictionary *p_dictionary, OXTBrowserValue &r_value, OXTCustomNSObjectConverter p_converter = nil);
bool OXTNSArrayToBrowserValue(NSArray * p_array, OXTBrowserValue &r_value, OXTCustomNSObjectConverter p_converter = nil);

#endif // __LIBBROWSER_NSVALUE_H__
