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

#import <Foundation/Foundation.h>

#include <core.h>

#include "libbrowser_internal.h"
#include "libbrowser_nsvalue.h"

bool OXTNSObjectToBrowserValue(id p_obj, OXTBrowserValue &r_value, OXTCustomNSObjectConverter p_converter)
{
	if ([p_obj isKindOfClass: [NSString class]])
		return OXTBrowserValueSetUTF8String(r_value, [(NSString*)p_obj cStringUsingEncoding: NSUTF8StringEncoding]);
	else if ([p_obj isKindOfClass: [NSNumber class]])
		return OXTNSNumberToBrowserValue((NSNumber*)p_obj, r_value);
	else if ([p_obj isKindOfClass: [NSDictionary class]])
		return OXTNSDictionaryToBrowserValue((NSDictionary*)p_obj, r_value);
	else if ([p_obj isKindOfClass: [NSArray class]])
		return OXTNSArrayToBrowserValue((NSArray*)p_obj, r_value);
	
	if (p_converter != nil)
		return p_converter(p_obj, r_value);
	
	return false;
}

bool OXTNSDictionaryToBrowserDictionary(NSDictionary *p_dictionary, OXTBrowserDictionaryRef &r_dict, OXTCustomNSObjectConverter p_converter)
{
	__block bool t_success;
	t_success = true;
	
	__block OXTBrowserDictionaryRef t_dict;
	t_dict = nil;
	
	if (t_success)
		t_success = OXTBrowserDictionaryCreate(t_dict, [p_dictionary count]);
	
	if (t_success)
		[p_dictionary enumerateKeysAndObjectsUsingBlock: ^(id p_key, id p_obj, BOOL *r_stop) {
			OXTBrowserValue t_value;
			OXTBrowserMemoryClear(&t_value, sizeof(OXTBrowserValue));
			
			t_success = [p_key isKindOfClass: [NSString class]];
			
			if (t_success)
				t_success = OXTNSObjectToBrowserValue(p_obj, t_value, p_converter);
			
			if (t_success)
				t_success = OXTBrowserDictionarySetValue(t_dict, [(NSString*)p_key cStringUsingEncoding: NSUTF8StringEncoding], t_value);
			
			if (!t_success)
				*r_stop = YES;
			
			OXTBrowserValueClear(t_value);
		}];
	
	if (t_success)
		r_dict = t_dict;
	else
		OXTBrowserDictionaryRelease(t_dict);
	
	return t_success;
}

bool OXTNSArrayToBrowserList(NSArray *p_array, OXTBrowserListRef &r_list, OXTCustomNSObjectConverter p_converter)
{
	__block bool t_success;
	t_success = true;
	
	__block OXTBrowserListRef t_list;
	t_list = nil;
	
	if (t_success)
		t_success = OXTBrowserListCreate(t_list, [p_array count]);
	
	if (t_success)
		[p_array enumerateObjectsUsingBlock: ^(id p_obj, NSUInteger p_index, BOOL *r_stop) {
			OXTBrowserValue t_value;
			OXTBrowserMemoryClear(&t_value, sizeof(OXTBrowserValue));
			
			t_success = OXTNSObjectToBrowserValue(p_obj, t_value, p_converter);
			
			if (t_success)
				t_success = OXTBrowserListSetValue(t_list, p_index, t_value);
			
			if (!t_success)
				*r_stop = YES;
			
			OXTBrowserValueClear(t_value);
		}];
	
	if (t_success)
		r_list = t_list;
	else
		OXTBrowserListRelease(t_list);
	
	return t_success;
}

bool OXTNSNumberToBrowserValue(NSNumber *p_number, OXTBrowserValue &r_value)
{
	if (p_number == [NSNumber numberWithBool:YES])
		return OXTBrowserValueSetBoolean(r_value, true);
	else if (p_number == [NSNumber numberWithBool:NO])
		return OXTBrowserValueSetBoolean(r_value, false);
	else if (OXTCStringEqual([p_number objCType], @encode(int)))
		return OXTBrowserValueSetInteger(r_value, [p_number intValue]);
	else
		return OXTBrowserValueSetDouble(r_value, [p_number doubleValue]);
}

//////////

bool OXTNSDictionaryToBrowserValue(NSDictionary *p_dictionary, OXTBrowserValue &r_value, OXTCustomNSObjectConverter p_converter)
{
	bool t_success;
	t_success = true;
	
	OXTBrowserDictionaryRef t_dict;
	t_dict = nil;

	t_success = OXTNSDictionaryToBrowserDictionary(p_dictionary, t_dict, p_converter);
	
	if (t_success)
		t_success = OXTBrowserValueSetDictionary(r_value, t_dict);
	
	OXTBrowserDictionaryRelease(t_dict);
	
	return t_success;
}

bool OXTNSArrayToBrowserValue(NSArray *p_array, OXTBrowserValue &r_value, OXTCustomNSObjectConverter p_converter)
{
	bool t_success;
	t_success = true;
	
	OXTBrowserListRef t_list;
	t_list = nil;
	
	t_success = OXTNSArrayToBrowserList(p_array, t_list, p_converter);
	
	if (t_success)
		t_success = OXTBrowserValueSetList(r_value, t_list);
	
	OXTBrowserListRelease(t_list);
	
	return t_success;
}

