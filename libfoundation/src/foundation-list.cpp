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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include <foundation.h>
#include <foundation-auto.h>

#include "foundation-private.h"

////////////////////////////////////////////////////////////////////////////////

bool OXTListCreateMutable(char_t p_delimiter, OXTListRef& r_list)
{
	__OXTList *self;
	if (!__OXTValueCreate(kOXTValueTypeCodeList, self))
		return false;

	if (!OXTStringCreateWithNativeChars((const char_t *)&p_delimiter, 1, self -> delimiter))
	{
		OXTValueRelease(self);
		return false;
	}

	self -> flags |= kOXTListFlagIsMutable;

	r_list = self;

	return true;
}

bool OXTListCreateMutable(OXTStringRef p_delimiter, OXTListRef& r_list)
{
	__OXTList *self;
	if (!__OXTValueCreate(kOXTValueTypeCodeList, self))
		return false;
    
	self -> delimiter = OXTValueRetain(p_delimiter);

	// (OXT-Beyond: nothing said that it is, so what was called a copy was the
	// list itself, and changed with it)
	self -> flags |= kOXTListFlagIsMutable;

	r_list = self;
    
	return true;
}

OXT_DLLEXPORT_DEF
bool OXTListAppend(OXTListRef self, OXTValueRef p_value)
{
	__OXTAssertIsList(self);
	OXTAssert(nil != p_value);

	bool t_first = self->buffer == nil;
	if (t_first)
		if (!OXTStringCreateMutable(0, self -> buffer))
			return false;

	// (OXT-Beyond: what is made here is let go again. The text of a value that
	// has none of its own, such as a number, stayed in memory.)
	OXTAutoStringRef t_made;
	OXTStringRef t_string = nil;

	switch (OXTValueGetTypeCode(p_value))
	{
	case kOXTValueTypeCodeName:
		t_string = OXTNameGetString((OXTNameRef)p_value);
		break;

	case kOXTValueTypeCodeString:
		t_string = (OXTStringRef)p_value;
		break;

	case kOXTValueTypeCodeBoolean:
		t_string = kOXTTrue == (OXTBooleanRef)p_value ? kOXTTrueString : kOXTFalseString;
		break;

	case kOXTValueTypeCodeList:
		t_string = ((OXTListRef)p_value)->buffer;
		if (t_string == nil)
			t_string = kOXTEmptyString;
		// (a list that is put into itself goes in as it was before that)
		if (p_value == self)
		{
			if (!OXTStringCopy(t_string, &t_made))
				return false;
			t_string = *t_made;
		}
		break;

	default:
		if (!OXTStringFormat(&t_made, "%@", p_value))
			return false;
		t_string = *t_made;
		break;
	}
	if (!t_first && !OXTStringAppend(self -> buffer, self -> delimiter))
		return false;

	return OXTStringAppend(self -> buffer, t_string);
}

OXT_DLLEXPORT_DEF
bool OXTListCopy(OXTListRef self, OXTListRef& r_list)
{
	__OXTAssertIsList(self);
    
    // If we are immutable, just bump the reference count
	if (!(self -> flags & kOXTListFlagIsMutable))
    {
        r_list = OXTValueRetain(self);
        return true;
    }
    
    // Create a new list
    OXTListRef t_new_list;
    if (!OXTListCreateMutable(self -> delimiter, t_new_list))
        return false;
    
    // Mark the new list as immutable
    t_new_list -> flags &= ~kOXTListFlagIsMutable;
    
    // Create an immutable copy of the list contents
    if (self -> buffer == nil)
    {
        t_new_list -> buffer = nil;
    }
    else if (!OXTStringCopy(self -> buffer, t_new_list -> buffer))
    {
        OXTValueRelease(t_new_list);
        return false;
    }
    
    r_list = t_new_list;
	return true;
}

OXT_DLLEXPORT_DEF
bool OXTListCopyAndRelease(OXTListRef self, OXTListRef& r_list)
{
	__OXTAssertIsList(self);

    // If there are no other references, just clear the mutable flag
    if (self -> references == 1)
    {
        self -> flags &= ~kOXTListFlagIsMutable;
        r_list = self;
        return true;
    }
    
    // Otherwise perform a normal copy operation followed by a release
    if (!OXTListCopy(self, r_list))
        return false;
    OXTValueRelease(self);
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTListCopyAsString(OXTListRef self, OXTStringRef& r_string)
{
	__OXTAssertIsList(self);

	OXTStringRef t_string;
	if (self -> buffer != nil)
		t_string = self -> buffer;
	else
		t_string = kOXTEmptyString;

	if (!OXTStringCopy(t_string, r_string))
		return false;

	return true;
}

OXT_DLLEXPORT_DEF
bool OXTListCopyAsStringAndRelease(OXTListRef self, OXTStringRef& r_string)
{
	if (!OXTListCopyAsString(self, r_string))
		return false;

	OXTValueRelease(self);

	return true;
}

OXT_DLLEXPORT_DEF
bool OXTListAppendFormat(OXTListRef self, const char *p_format, ...)
{
	__OXTAssertIsList(self);
	OXTAssert(nil != p_format);

	bool t_success;
	t_success = true;

	OXTStringRef t_string;
	t_string = nil;
	
	va_list t_args;
	va_start(t_args, p_format);
	t_success = OXTStringFormatV(t_string, p_format, t_args);
	va_end(t_args);
	
	if (t_success)
		t_success = OXTListAppend(self, t_string);
	
	if (t_string != nil)
		OXTValueRelease(t_string);
	
	return t_success;
}

OXT_DLLEXPORT_DEF
bool OXTListAppendNativeChars(OXTListRef self, const char_t *p_chars, uindex_t p_char_count)
{
	__OXTAssertIsList(self);
	OXTAssert(p_chars != nil);

	bool t_first = self->buffer == nil;
	if (t_first)
		if (!OXTStringCreateMutable(0, self -> buffer))
			return false;

	if (!t_first && !OXTStringAppend(self -> buffer, self -> delimiter))
		return false;

	return OXTStringAppendNativeChars(self -> buffer, p_chars, p_char_count);
}

OXT_DLLEXPORT_DEF
bool OXTListAppendSubstring(OXTListRef self, OXTStringRef p_string, OXTRange p_range)
{
	return OXTListAppendFormat(self, "%*@", &p_range, p_string);
}

OXT_DLLEXPORT_DEF
bool OXTListIsEmpty(OXTListRef self)
{
	__OXTAssertIsList(self);
	return self -> buffer == nil;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF OXTListRef kOXTEmptyList;

bool __OXTListInitialize(void)
{
	if (!OXTListCreateMutable('\n', kOXTEmptyList))
		return false;

	kOXTEmptyList -> flags &= ~kOXTListFlagIsMutable;

	return true;
}

void __OXTListFinalize(void)
{
}

void __OXTListDestroy(__OXTList *self)
{
    OXTValueRelease(self -> delimiter);
	OXTValueRelease(self -> buffer);
}

hash_t __OXTListHash(__OXTList *self)
{
	if (self -> buffer == nil)
		return OXTStringHash(kOXTEmptyString, kOXTStringOptionCompareExact);
	return OXTStringHash(self -> buffer, kOXTStringOptionCompareExact);
}

bool __OXTListIsEqualTo(__OXTList *list, __OXTList *other_list)
{
	return OXTStringIsEqualTo(list -> buffer != nil ? list -> buffer : kOXTEmptyString, other_list -> buffer != nil ? other_list -> buffer : kOXTEmptyString, kOXTStringOptionCompareExact);
}

bool __OXTListCopyDescription(__OXTList *self, OXTStringRef& r_string)
{
	OXTAutoStringRef t_self_string;
	if (!OXTListCopyAsString (self, &t_self_string))
		return false;
	return OXTValueCopyDescription(*t_self_string, r_string);
}

bool __OXTListImmutableCopy(__OXTList *self, bool p_release, __OXTList*& r_immutable_value)
{
	if (!p_release)
        return OXTListCopy(self, r_immutable_value);
    
    return OXTListCopyAndRelease(self, r_immutable_value);
}

////////////////////////////////////////////////////////////////////////////////
