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
#include <foundation-stdlib.h>

#include "foundation-private.h"

////////////////////////////////////////////////////////////////////////////////

// Returns true if the list is indirect.
bool OXTProperListIsIndirect(OXTProperListRef self);

// Creates an indirect mutable list with contents.
static bool __OXTProperListCreateIndirect(__OXTProperList *contents, __OXTProperList*& r_list);

// Returns true if the list is indirect.
static bool __OXTProperListIsIndirect(__OXTProperList *self);

// Replaces all the values in the list with immutable copies.
static bool __OXTProperListMakeContentsImmutable(__OXTProperList *self);

// Creates an immutable list from this one, changing 'self' to indirect.
static bool __OXTProperListMakeIndirect(__OXTProperList *self);

// Ensures the given mutable but indirect list is direct.
static bool __OXTProperListResolveIndirect(__OXTProperList *self);

static bool __OXTProperListExpandAt(OXTProperListRef self, uindex_t p_at, uindex_t p_count);

static bool __OXTProperListShrinkAt(OXTProperListRef self, uindex_t p_at, uindex_t p_count);

static void __OXTProperListClampRange(OXTProperListRef self, OXTRange& x_range);

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTProperListCreate(const OXTValueRef *p_values, uindex_t p_length, OXTProperListRef& r_list)
{
	bool t_success;
	t_success = true;

	OXTProperListRef t_list;
	t_list = nil;
	if (t_success)
		t_success = OXTProperListCreateMutable(t_list);

	if (t_success)
        t_success = OXTProperListPushElementsOntoBack(t_list, p_values, p_length);

	if (t_success)
		return OXTProperListCopyAndRelease(t_list, r_list);

	OXTValueRelease(t_list);
	return false;
}

OXT_DLLEXPORT_DEF
bool OXTProperListCreateWithForeignValues(OXTTypeInfoRef p_typeinfo, const void *p_values, uindex_t p_value_count, OXTProperListRef& r_list)
{
    __OXTAssertIsForeignTypeInfo(p_typeinfo);
    OXTAssert(p_values != nullptr || p_value_count == 0);

    OXTAutoProperListRef t_list;
    if (!OXTProperListCreateMutable(&t_list))
    {
        return false;
    }

    const OXTForeignTypeDescriptor *t_descriptor =
            OXTForeignTypeInfoGetDescriptor(p_typeinfo);

    while(p_value_count > 0)
    {
        OXTAutoValueRef t_value;
        if (t_descriptor->doimport != nil)
        {
            if (!t_descriptor->doimport(t_descriptor,
                                        (void *)p_values,
                                        false,
                                        &t_value))
            {
                   return false;
            }
        }
        else
        {
            if (!OXTForeignValueCreate(p_typeinfo,
                                      (void *)p_values,
                                      (OXTForeignValueRef&)&t_value))
            {
                   return false;
            }
        }

        if (!OXTProperListPushElementOntoBack(*t_list,
                                             *t_value))
        {
            return false;
        }

        p_value_count -= 1;
        p_values = (byte_t *)p_values + t_descriptor->size;
    }

    if (!t_list.MakeImmutable())
    {
            return false;
    }

    r_list = t_list.Take();

    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListConvertToForeignValues(OXTProperListRef self, OXTTypeInfoRef p_typeinfo, void*& r_values_ptr, uindex_t& r_values_count)
{
    __OXTAssertIsForeignTypeInfo(p_typeinfo);
    
    const OXTForeignTypeDescriptor *t_descriptor =
    OXTForeignTypeInfoGetDescriptor(p_typeinfo);
    
    uindex_t t_values_count = OXTProperListGetLength(self);
    void *t_values = nullptr;
    if (!OXTMemoryNew(t_values_count * t_descriptor->size, t_values))
    {
        return false;
    }
    
    byte_t *t_values_ptr = (byte_t*)t_values;
    for(uindex_t t_index = 0; t_index < t_values_count; t_index++)
    {
        OXTValueRef t_value = OXTProperListFetchElementAtIndex(self, t_index);
        if (OXTValueGetTypeInfo(t_value) == p_typeinfo)
        {
            OXTMemoryCopy(t_values_ptr, OXTForeignValueGetContentsPtr(t_value), t_descriptor->size);
        }
        else if (OXTValueGetTypeInfo(t_value) == t_descriptor->bridgetype)
        {
            if (!t_descriptor->doexport(t_descriptor, t_value, false, t_values_ptr))
            {
                OXTMemoryDelete(t_values);
                return false;
            }
        }
        else
        {
            OXTMemoryDelete(t_values);
            return false;
        }
        t_values_ptr += t_descriptor->size;
    }
    
    r_values_ptr = t_values;
    r_values_count = t_values_count;
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListCreateMutable(OXTProperListRef& r_list)
{
	if (!__OXTValueCreate(kOXTValueTypeCodeProperList, r_list))
		return false;

	r_list -> flags |= kOXTProperListFlagIsMutable;

	return true;
}	

bool
OXTProperListCreateAndRelease(OXTValueRef *p_values,
                             uindex_t p_length,
                             OXTProperListRef& r_list)
{
	__OXTProperList *t_list;
	if (!__OXTValueCreate(kOXTValueTypeCodeProperList, t_list))
		return false;

	t_list -> list = p_values;
	t_list -> length = p_length;

	r_list = t_list;
	return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListCopy(OXTProperListRef self, OXTProperListRef& r_new_list)
{
	// If we aren't mutable, then we can just copy directly.
	if (!OXTProperListIsMutable(self))
	{
		r_new_list = OXTValueRetain(self);
		return true;
	}

	// If we mutable, but still indirect just take the contents list.
	if (__OXTProperListIsIndirect(self))
	{
		r_new_list = OXTValueRetain(self -> contents);
		return true;
	}

	// Make the contents immutable.
	if (!__OXTProperListMakeContentsImmutable(self))
		return false;

	// Make the array indirect.
	if (!__OXTProperListMakeIndirect(self))
		return false;

	// Return a copy of the contents.
	r_new_list = OXTValueRetain(self -> contents);
	return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListCopyAndRelease(OXTProperListRef self, OXTProperListRef& r_new_list)
{
	// If we aren't mutable, then new list is just us.
	if (!OXTProperListIsMutable(self))
	{
		r_new_list = self;
		return true;
	}

	// If we are indirect, then new list is the contents, we are released.
	if (__OXTProperListIsIndirect(self))
	{
		r_new_list = OXTValueRetain(self -> contents);
		OXTValueRelease(self);
		return true;
	}

	// We need to make an immutable copy, so first change all our contents
	// to immutable.
	if (!__OXTProperListMakeContentsImmutable(self))
		return false;

	// If we have a reference count of one 'self' becomes the immutable copy.
	if (self -> references == 1)
	{
		// We are no longer immutable.
		self -> flags &= ~kOXTProperListFlagIsMutable;

		// Return this as the new list.
		r_new_list = self;
		return true;
	}

	// Otherwise we must build a new indirect value.
	if (!__OXTProperListMakeIndirect(self))
		return false;

	// Reduce our reference count.
	self -> references -= 1;

	// Return a copy of the contents.
	r_new_list = OXTValueRetain(self -> contents);
	return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListMutableCopy(OXTProperListRef self, OXTProperListRef& r_new_list)
{
	// If the list is immutable, then the new mutable list will be indirect
	// referencing it. [ non-mutable lists cannot be indirect so self does not
	// need resolving ].
	if (!OXTProperListIsMutable(self))
		return __OXTProperListCreateIndirect(self, r_new_list);

	// If the list is already indirect, we just create a new reference to the
	// same contents.
	if (__OXTProperListIsIndirect(self))
		return __OXTProperListCreateIndirect(self -> contents, r_new_list);

	// If the list is mutable, we make it immutable and indirect and share
	// the indirect copy.
	if (!__OXTProperListMakeContentsImmutable(self))
		return false;

	// Make self indirect, and fetch its contents.
	if (!__OXTProperListMakeIndirect(self))
		return false;

	// Finally, create a new indirect list with contents of self.
	return __OXTProperListCreateIndirect(self -> contents, r_new_list);
}

OXT_DLLEXPORT_DEF
bool OXTProperListMutableCopyAndRelease(OXTProperListRef self, OXTProperListRef& r_new_list)
{
	// (A unique value is one that others may get at any time, so it can't be the
	// one that changes.)
	if (self -> references == 1 && !OXTValueIsUnique(self))
	{
		if (!OXTProperListIsMutable(self))
			self -> flags |= kOXTProperListFlagIsMutable;

		r_new_list = self;
		return true;
	}

	if (!OXTProperListMutableCopy(self, r_new_list))
		return false;

	self -> references -= 1;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTProperListIsMutable(OXTProperListRef self)
{
	return (self -> flags & kOXTProperListFlagIsMutable) != 0;
}

bool OXTProperListIsIndirect(OXTProperListRef self)
{
	return (self -> flags & kOXTProperListFlagIsIndirect) != 0;
}

OXT_DLLEXPORT_DEF
uindex_t OXTProperListGetLength(OXTProperListRef self)
{
	if (!__OXTProperListIsIndirect(self))
		return self -> length;
	return self -> contents -> length;
}

OXT_DLLEXPORT_DEF
bool OXTProperListIsEmpty(OXTProperListRef self)
{
	if (!__OXTProperListIsIndirect(self))
        return (self -> length == 0);
    
    return (self -> contents -> length == 0);
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTProperListPushElementsOntoBack(OXTProperListRef self, const OXTValueRef *p_values, uindex_t p_length)
{
    return OXTProperListInsertElements(self, p_values, p_length, OXTProperListGetLength(self));
}

OXT_DLLEXPORT_DEF
bool OXTProperListPushElementsOntoFront(OXTProperListRef self, const OXTValueRef *p_values, uindex_t p_length)
{
    return OXTProperListInsertElements(self, p_values, p_length, 0);
}

OXT_DLLEXPORT_DEF
bool OXTProperListPushElementOntoBack(OXTProperListRef self, const OXTValueRef p_value)
{
    return OXTProperListPushElementsOntoBack(self, &p_value, 1);
}

OXT_DLLEXPORT_DEF
bool OXTProperListPushElementOntoFront(OXTProperListRef self, const OXTValueRef p_value)
{
    return OXTProperListPushElementsOntoFront(self, &p_value, 1);
}

OXT_DLLEXPORT_DEF
bool OXTProperListAppendList(OXTProperListRef self, OXTProperListRef p_value)
{
    // (OXT-Beyond: asked before its contents are taken: they are self's own too,
    // which gives them up before it adds to them)
    if (p_value != self)
    {
        if (OXTProperListIsIndirect(p_value))
            p_value = p_value -> contents;
        return OXTProperListPushElementsOntoBack(self, p_value -> list, p_value -> length);
    }
    
    OXTAutoProperListRef t_list;
	if (!OXTProperListCopy(p_value, &t_list))
		return false;

    return OXTProperListAppendList(self, *t_list);
}

OXT_DLLEXPORT_DEF
bool OXTProperListInsertElements(OXTProperListRef self, const OXTValueRef *p_values, uindex_t p_length, index_t p_index)
{
    OXTAssert(OXTProperListIsMutable(self));
    
    if (__OXTProperListIsIndirect(self))
        if (!__OXTProperListResolveIndirect(self))
            return false;
    
    if (!__OXTProperListExpandAt(self, p_index, p_length))
        return false;
    
    for (uindex_t i = 0; i < p_length; i++)
        self -> list[i + p_index] = OXTValueRetain(p_values[i]);
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListInsertElement(OXTProperListRef self, OXTValueRef p_value, index_t p_index)
{
    return OXTProperListInsertElements(self, &p_value, 1, p_index);
}

OXT_DLLEXPORT_DEF
bool OXTProperListInsertList(OXTProperListRef self, OXTProperListRef p_value, index_t p_index)
{
    if (p_value != self)
    {
        if (OXTProperListIsIndirect(p_value))
            p_value = p_value -> contents;
        return OXTProperListInsertElements(self, p_value -> list, p_value -> length, p_index);
    }
    
    OXTAutoProperListRef t_list;
	if (!OXTProperListCopy(p_value, &t_list))
		return false;

    return OXTProperListInsertList(self, *t_list, p_index);
}

OXT_DLLEXPORT_DEF
bool OXTProperListRemoveElements(OXTProperListRef self, uindex_t p_start, uindex_t p_count)
{
    OXTAssert(OXTProperListIsMutable(self));
    
    if (__OXTProperListIsIndirect(self))
        if (!__OXTProperListResolveIndirect(self))
            return false;
    
    OXTAutoArray<OXTValueRef> t_values;
    for (uindex_t i = p_start; i < p_start + p_count; i++)
	{
		if (!t_values . Push(self -> list[i]))
			return false;
	}
    
    if (!__OXTProperListShrinkAt(self, p_start, p_count))
        return false;
    
    for (uindex_t i = 0; i < t_values . Size(); i++)
        OXTValueRelease(t_values[i]);
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListRemoveElement(OXTProperListRef self, uindex_t p_index)
{
    return OXTProperListRemoveElements(self, p_index, 1);
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
OXTValueRef OXTProperListFetchHead(OXTProperListRef self)
{
    if (OXTProperListIsIndirect(self))
        self = self -> contents;

	OXTAssert (self->length > 0);

    return self -> list[0];
}

OXT_DLLEXPORT_DEF
OXTValueRef OXTProperListFetchTail(OXTProperListRef self)
{
    if (OXTProperListIsIndirect(self))
        self = self -> contents;

	OXTAssert (self->length > 0);

    return self -> list[self -> length - 1];
}

OXT_DLLEXPORT_DEF
OXTValueRef OXTProperListFetchElementAtIndex(OXTProperListRef self, uindex_t p_index)
{
    if (OXTProperListIsIndirect(self))
        self = self -> contents;
    
    if (p_index >= self -> length)
        return kOXTNull;
    
    return self -> list[p_index];
}

OXT_DLLEXPORT_DEF
bool OXTProperListPopBack(OXTProperListRef self, OXTValueRef& r_value)
{
    OXTAssert(OXTProperListIsMutable(self));
    
    if (__OXTProperListIsIndirect(self))
        if (!__OXTProperListResolveIndirect(self))
            return false;

	OXTAssert (self -> length > 0);

    OXTValueRef t_value;
    t_value = self -> list[self -> length - 1];
    
    if (!__OXTProperListShrinkAt(self, self -> length - 1, 1))
        return false;
    
    r_value = t_value;
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListPopFront(OXTProperListRef self, OXTValueRef& r_value)
{
    OXTAssert(OXTProperListIsMutable(self));
    
    if (__OXTProperListIsIndirect(self))
        if (!__OXTProperListResolveIndirect(self))
            return false;

	OXTAssert (self -> length > 0);

    OXTValueRef t_value;
    t_value = self -> list[0];
    
    if (!__OXTProperListShrinkAt(self, 0, 1))
        return false;
    
    r_value = t_value;
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListCopySublist(OXTProperListRef self, OXTRange p_range, OXTProperListRef& r_elements)
{
    if (OXTProperListIsIndirect(self))
        self = self -> contents;
    
    __OXTProperListClampRange(self, p_range);
    return OXTProperListCreate(self -> list + p_range . offset, p_range . length, r_elements);
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTProperListFirstIndexOfElement(OXTProperListRef self, OXTValueRef p_needle, uindex_t p_after, uindex_t& r_offset)
{
	return OXTProperListFirstIndexOfElementInRange(self, p_needle,
	            OXTRangeMake(p_after, UINDEX_MAX), r_offset);
}

OXT_DLLEXPORT_DEF bool
OXTProperListFirstIndexOfElementInRange (OXTProperListRef self,
                                        OXTValueRef p_needle,
                                        OXTRange p_range,
                                        uindex_t & r_offset)
{
	if (OXTProperListIsIndirect (self))
		self = self->contents;

	__OXTProperListClampRange (self, p_range);

	for (uindex_t t_offset = 0; /* Relative to start of range */
	     t_offset < p_range.length;
	     ++t_offset)
	{
		uindex_t t_index = p_range.offset + t_offset;
		if (OXTValueIsEqualTo(p_needle, self->list[t_index]))
		{
			r_offset = t_offset;
			return true;
		}
	}

	return false;
}

OXT_DLLEXPORT_DEF bool
OXTProperListLastIndexOfElementInRange (OXTProperListRef self,
                                       OXTValueRef p_needle,
                                       OXTRange p_range,
                                       uindex_t & r_offset)
{
	if (OXTProperListIsIndirect (self))
		self = self->contents;

	__OXTProperListClampRange (self, p_range);

	uindex_t t_offset = p_range.length; /* Relative to start of range */
	while (0 < t_offset--)
	{
		uindex_t t_index = p_range.offset + t_offset;
		if (OXTValueIsEqualTo (p_needle, self->list[t_index]))
		{
			r_offset = t_offset;
			return true;
		}
	}
	return false;
}

OXT_DLLEXPORT_DEF
bool OXTProperListFirstOffsetOfList(OXTProperListRef self, OXTProperListRef p_needle, uindex_t p_after, uindex_t& r_offset)
{
	return OXTProperListFirstOffsetOfListInRange (self, p_needle,
	            OXTRangeMake (p_after, UINDEX_MAX), r_offset);
}

OXT_DLLEXPORT_DEF bool
OXTProperListFirstOffsetOfListInRange (OXTProperListRef self,
                                      OXTProperListRef p_needle,
                                      OXTRange p_range,
                                      uindex_t & r_offset)
{
	if (OXTProperListIsIndirect(p_needle))
		p_needle = p_needle->contents;

	/* Empty lists are never found */
	if (0 == p_needle->length)
		return false;

	if (OXTProperListIsIndirect(self))
		self = self->contents;

	__OXTProperListClampRange (self, p_range);

	/* If the range is too short to contain the needle, the needle
	 * clearly can't be found. */
	if (p_range.length < p_needle->length)
		return false;

	/* Search algorithm: look forward along the range for the first
	 * occurrence of the *last* element of the needle, then work
	 * backward along the needle to see if the lists match. */

	for (uindex_t t_offset = 0; /* Relative to start of range */
	     t_offset <= p_range.length - p_needle->length;
	     ++t_offset)
	{
		bool t_match = true;

		/* Correlate the two lists at this offset */
		for (uindex_t t_needle_rindex = 0; /* Relative to *end* of needle */
		     t_needle_rindex < p_needle->length && t_match;
		     ++t_needle_rindex)
		{
			uindex_t t_needle_index = p_needle->length - t_needle_rindex - 1;
			uindex_t t_self_index = p_range.offset + t_offset + t_needle_index;

			t_match = OXTValueIsEqualTo (p_needle->list[t_needle_index],
			                            self->list[t_self_index]);
		}

		if (t_match)
		{
			r_offset = t_offset;
			return true;
		}
	}
	return false;
}

OXT_DLLEXPORT_DEF bool
OXTProperListLastOffsetOfListInRange (OXTProperListRef self,
                                     OXTProperListRef p_needle,
                                     OXTRange p_range,
                                     uindex_t & r_offset)
{
	if (OXTProperListIsIndirect (p_needle))
		p_needle = p_needle->contents;

	/* Empty lists are never found */
	if (0 == p_needle->length)
		return false;

	if (OXTProperListIsIndirect (self))
		self = self->contents;

	__OXTProperListClampRange (self, p_range);

	/* If the range is too short to contain the needle, the needle clearly
	 * can't be found. */
	if (p_range.length < p_needle->length)
		return false;

	/* Search algorithm: look backward along the range for the first
	 * occurrence of the first element of the needle, then work
	 * forward along the needle to see if the lists match. */

	/* t_roffset is the reverse offset of the first index in a
	 * possible match, relative to the last element in the range
	 * (i.e. t_roffset = 0 for the last element). */
	for (uindex_t t_roffset = p_needle->length - 1;
	     t_roffset < p_range.length;
	     ++t_roffset)
	{
		/* Offset of first element in the match, relative to start of
		 * range (i.e. t_offset = 0 for the first element) */
		uindex_t t_offset = p_range.length - t_roffset - 1;

		bool t_match = true;

		/* Correlate the two lists at this offset */
		for (uindex_t t_needle_index = 0; /* Relative to start of needle */
		     t_needle_index < p_needle->length && t_match;
		     ++t_needle_index)
		{
			uindex_t t_self_index = p_range.offset + t_offset + t_needle_index;

			t_match = OXTValueIsEqualTo (p_needle->list[t_needle_index],
			                            self->list[t_self_index]);
		}

		if (t_match)
		{
			r_offset = t_offset;
			return true;
		}
	}
	return false;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTProperListIterate(OXTProperListRef self, uintptr_t& x_iterator, OXTValueRef& r_element)
{
    if (OXTProperListIsIndirect(self))
        self = self -> contents;
    
    if (x_iterator == self -> length)
        return false;
    
    r_element = self -> list[x_iterator];
    
    x_iterator += 1;
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListApply(OXTProperListRef self, OXTProperListApplyCallback p_callback, void *context)
{
    if (OXTProperListIsIndirect(self))
        self = self -> contents;
    
    for (uindex_t i = 0; i < self -> length; i++)
        if (!p_callback(context, self -> list[i]))
            return false;
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListMap(OXTProperListRef self, OXTProperListMapCallback p_callback, OXTProperListRef& r_new_list, void *context)
{
    if (OXTProperListIsIndirect(self))
        self = self -> contents;
    
	OXTAutoValueRefArray t_values;
	if (!t_values.New (self -> length))
		return false;

    bool t_success;
    t_success = true;
    
    for (uindex_t i = 0; t_success && i < self -> length; i++)
    {
        OXTValueRef t_value;
		t_value = NULL;

        if (!p_callback(context, self -> list[i], t_value))
            t_success = false;
        

		/* In case the callback returns a value into t_value but also
		 * indicates failure, make sure to release t_value on
		 * failure. */
		if (t_success)
			t_values[i] = t_value;
		else
			OXTValueRelease (t_value);
    }
    
    if (t_success)
		t_success = t_values.TakeAsProperList (r_new_list);

    return t_success;
}

OXT_DLLEXPORT_DEF
bool OXTProperListSort(OXTProperListRef self, bool p_reverse, OXTProperListQuickSortCallback p_callback)
{
    OXTAssert(OXTProperListIsMutable(self));
 
    uindex_t t_item_count;
    t_item_count = OXTProperListGetLength(self);
    
    if (t_item_count < 2)
        return true;
    
    if (OXTProperListIsIndirect(self))
        if (!__OXTProperListResolveIndirect(self))
            return false;

    qsort(self -> list, self -> length, sizeof(OXTValueRef), (int (*)(const void *, const void *))p_callback);
    
    // (OXT-Beyond: nothing was done with p_reverse)
    if (p_reverse)
        OXTInplaceReverse(self -> list, self -> length);

    return true;
}

static void OXTProperListDoStableSort(OXTValueRef*& list, uindex_t p_item_count, OXTValueRef*& p_temp, bool p_reverse, OXTProperListCompareElementCallback p_callback, void *context)
{
    if (p_item_count <= 1)
        return;
    
    uint32_t t_first_half_count = p_item_count / 2;
    uint32_t t_second_half_count = p_item_count - t_first_half_count;
    OXTValueRef *t_first_half = list;
    OXTValueRef *t_second_half = t_first_half + t_first_half_count;
    
    // Sort the halves recursively
    OXTProperListDoStableSort(t_first_half, t_first_half_count, p_temp, p_reverse, p_callback, context);
    OXTProperListDoStableSort(t_second_half, t_second_half_count, p_temp, p_reverse, p_callback, context);
    
    // And interleave appropriately
    OXTValueRef *tmp = p_temp;
    while (t_first_half_count > 0 && t_second_half_count > 0)
    {
        compare_t t_result;
        t_result = p_callback(context, *t_first_half, *t_second_half);
        bool t_take_first;
        t_take_first = p_reverse ? t_result >= 0 : t_result <= 0;
        
        if (t_take_first)
        {
            *tmp++ = *t_first_half++;
            t_first_half_count--;
        }
        else
        {
            *tmp++ = *t_second_half++;
            t_second_half_count--;
        }
    }
    
    for (uindex_t i = 0; i < t_first_half_count; i++)
        tmp[i] = t_first_half[i];
    for (uindex_t i = 0; i < (p_item_count - t_second_half_count); i++)
        list[i] = p_temp[i];
}

OXT_DLLEXPORT_DEF
bool OXTProperListStableSort(OXTProperListRef self, bool p_reverse, OXTProperListCompareElementCallback p_callback, void *context)
{
    OXTAssert(OXTProperListIsMutable(self));
    
    uindex_t t_item_count;
    t_item_count = OXTProperListGetLength(self);
        
    if (t_item_count < 2)
        return true;
        
    if (__OXTProperListIsIndirect(self))
        if (!__OXTProperListResolveIndirect(self))
            return false;
    
    OXTAutoArray<OXTValueRef> t_temp_array;
    if (!t_temp_array . New(t_item_count))
        return false;
    
    OXTValueRef *t_temp;
    t_temp = t_temp_array . Ptr();
    OXTProperListDoStableSort(self -> list, t_item_count, t_temp, p_reverse, p_callback, context);
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListIsEqualTo(OXTProperListRef self, OXTProperListRef p_other)
{
    return __OXTProperListIsEqualTo(self, p_other);
}

OXT_DLLEXPORT_DEF
bool OXTProperListBeginsWithList(OXTProperListRef self, OXTProperListRef p_prefix)
{
    // If the list is indirect, get the contents.
    OXTProperListRef t_contents;
    if (!__OXTProperListIsIndirect(self))
        t_contents = self;
    else
        t_contents = self -> contents;
    
    // If the other list is indirect, get its contents.
    OXTProperListRef t_other_contents;
    if (!__OXTProperListIsIndirect(p_prefix))
        t_other_contents = p_prefix;
    else
        t_other_contents = p_prefix -> contents;
    
    if (t_other_contents -> length > t_contents -> length)
        return false;
    
    for(uindex_t i = 0; i < t_other_contents -> length; i++)
    {
        if (!OXTValueIsEqualTo(t_contents -> list[i], t_other_contents -> list[i]))
            return false;
    }
    
    // If we get here it means all values in the p_prefix are the same as their equivalents in self.
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListEndsWithList(OXTProperListRef self, OXTProperListRef p_suffix)
{
    // If the list is indirect, get the contents.
    OXTProperListRef t_contents;
    if (!__OXTProperListIsIndirect(self))
        t_contents = self;
    else
        t_contents = self -> contents;
    
    // If the other list is indirect, get its contents.
    OXTProperListRef t_other_contents;
    if (!__OXTProperListIsIndirect(p_suffix))
        t_other_contents = p_suffix;
    else
        t_other_contents = p_suffix -> contents;
    
    if (t_other_contents -> length > t_contents -> length)
        return false;
    
    for(uindex_t i = 1; i <= t_other_contents -> length; i++)
    {
        if (!OXTValueIsEqualTo(t_contents -> list[t_contents -> length - i], t_other_contents -> list[t_other_contents -> length - i]))
            return false;
    }
    
    // If we get here it means all values in the p_suffix are the same as their equivalents in self.
    return true;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTProperListIsListOfType(OXTProperListRef self, OXTValueTypeCode p_type)
{
    // If the list is indirect, get the contents.
    OXTProperListRef t_contents;
    if (!__OXTProperListIsIndirect(self))
        t_contents = self;
    else
        t_contents = self -> contents;
    
    for(uindex_t i = 0; i < t_contents -> length; i++)
    {
        if (OXTValueGetTypeCode(t_contents -> list[i]) != p_type)
            return false;
    }
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListIsHomogeneous(OXTProperListRef self, OXTValueTypeCode& r_type)
{
    if (OXTProperListIsEmpty(self))
    {
        r_type = kOXTValueTypeCodeNull;
        return true;
    }
    
    // If the list is indirect, get the contents.
    OXTProperListRef t_contents;
    if (!__OXTProperListIsIndirect(self))
        t_contents = self;
    else
        t_contents = self -> contents;
    
    OXTValueTypeCode t_type;
    t_type = OXTValueGetTypeCode(t_contents -> list[0]);
    
    if (OXTProperListIsListOfType(t_contents, t_type))
    {
        r_type = t_type;
        return true;
    }
    
    return false;
}

OXT_DLLEXPORT_DEF
bool OXTProperListReverse(OXTProperListRef self)
{
    OXTAssert(OXTProperListIsMutable(self));

    // Ensure the list ref is not indirect
    if (__OXTProperListIsIndirect(self))
        if (!__OXTProperListResolveIndirect(self))
            return false;

    OXTInplaceReverse(self->list, self->length);
    return true;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTProperListConvertToArray(OXTProperListRef p_list, OXTArrayRef& r_array)
{
    OXTAutoArrayRef t_array;
    if (!OXTArrayCreateMutable(&t_array))
    {
        return false;
    }
    
    for(uindex_t t_index = 0; t_index < OXTProperListGetLength(p_list); t_index++)
    {
        if (!OXTArrayStoreValueAtIndex(*t_array, t_index + 1, OXTProperListFetchElementAtIndex(p_list, t_index)))
        {
            return false;
        }
    }
    
    if (!t_array.MakeImmutable())
    {
        return false;
    }
    
    r_array = t_array.Take();
    
    return true;
}

////////////////////////////////////////////////////////////////////////////////

void __OXTProperListDestroy(__OXTProperList *self, __OXTNestedValues& x_nested)
{
	if (__OXTProperListIsIndirect(self))
		x_nested . Release(self -> contents);
	else
	{
		for(uindex_t i = 0; i < self -> length; i++)
			x_nested . Release(self -> list[i]);

		OXTMemoryDeleteArray(self -> list);
	}
}

hash_t __OXTProperListHash(__OXTProperList *self)
{
	// (OXT-Beyond: also of one that shares its contents with a copy)
	return (hash_t)OXTProperListGetLength(self);
}

bool __OXTProperListIsEqualTo(__OXTProperList *self, __OXTProperList *other_self)
{
	// If the list is indirect, get the contents.
	OXTProperListRef t_contents;
	if (!__OXTProperListIsIndirect(self))
		t_contents = self;
	else
		t_contents = self -> contents;

	// If the other list is indirect, get its contents.
	OXTProperListRef t_other_contents;
	if (!__OXTProperListIsIndirect(other_self))
		t_other_contents = other_self;
	else
		t_other_contents = other_self -> contents;

	if (t_contents -> length != t_other_contents -> length)
		return false;

	for(uindex_t i = 0; i < t_contents -> length; i++)
	{
		if (!OXTValueIsEqualTo(t_contents -> list[i], t_other_contents -> list[i]))
            return false;
	}

	// If we get here it means all values in the list are the same.
	return true;
}

bool __OXTProperListCopyDescription(__OXTProperList *self, OXTStringRef& r_string)
{
	/* Shortcut for empty lists */
	if (OXTProperListIsEmpty (self))
		return OXTStringCopy (OXTSTR("[]"), r_string);

	OXTAutoListRef t_contents_list;
	if (!OXTListCreateMutable (OXTSTR(", "), &t_contents_list))
		return false;

	uintptr_t t_iter = 0;
	OXTValueRef t_value;
	while (OXTProperListIterate (self, t_iter, t_value))
	{
        // AL-2015-03-26: [[ Bug 15005 ]] Use OXTValueCopyDescription to ensure the
        //  description of a proper list is as full as possible.
        OXTAutoStringRef t_string;
        if (!OXTValueCopyDescription(t_value, &t_string))
            return false;
        
		if (!OXTListAppend (*t_contents_list, *t_string))
			return false;
	}

	OXTAutoStringRef t_contents_string;
	if (!OXTListCopyAsString (*t_contents_list, &t_contents_string))
		return false;

	return OXTStringFormat(r_string, "[%@]", *t_contents_string);
}

bool __OXTProperListImmutableCopy(__OXTProperList *self, bool p_release, __OXTProperList*& r_immutable_self)
{
	if (!p_release)
		return OXTProperListCopy(self, r_immutable_self);

	return OXTProperListCopyAndRelease(self, r_immutable_self);
}

////////////////////////////////////////////////////////////////////////////////

static void __OXTProperListClampRange(OXTProperListRef self, OXTRange& x_range)
{
	uindex_t t_left, t_right;
	t_left = OXTMin(x_range . offset, self -> length);
	t_right = OXTMin(x_range . offset + OXTMin(x_range . length, UINDEX_MAX - x_range . offset), self -> length);
	x_range . offset = t_left;
	x_range . length = t_right - t_left;
}

static bool __OXTProperListExpandAt(OXTProperListRef self, uindex_t p_at, uindex_t p_count)
{
    OXTAssert(!OXTProperListIsIndirect(self));
    
    uindex_t t_old_length;
    t_old_length = self -> length;
    
    if (!OXTMemoryResizeArray(self -> length + p_count, self -> list, self -> length))
        return false;
    
    // (an empty list has no memory, and nothing may not be moved)
    if (t_old_length != p_at)
        OXTMemoryMove(self -> list + p_at + p_count, self -> list + p_at, (t_old_length - p_at) * sizeof(OXTValueRef));
    
    return true;
}

static bool __OXTProperListShrinkAt(OXTProperListRef self, uindex_t p_at, uindex_t p_count)
{
    OXTAssert(!OXTProperListIsIndirect(self));
    
    // (as above)
    if (self -> length != p_at + p_count)
        OXTMemoryMove(self -> list + p_at, self -> list + p_at + p_count, (self -> length - (p_at + p_count)) * sizeof(OXTValueRef));
    
    if (!OXTMemoryResizeArray(self -> length - p_count, self -> list, self -> length))
        return false;
    
    return true;
}

static bool __OXTProperListCreateIndirect(__OXTProperList *p_contents, __OXTProperList*& r_list)
{
	OXTProperListRef self;
	if (!__OXTValueCreate(kOXTValueTypeCodeProperList, self))
		return false;

	self -> flags |= kOXTProperListFlagIsMutable | kOXTProperListFlagIsIndirect;
	self -> contents = OXTValueRetain(p_contents);

	r_list = self;
	return true;
}


static bool __OXTProperListIsIndirect(__OXTProperList *self)
{
	return (self -> flags & kOXTProperListFlagIsIndirect) != 0;
}

static bool __OXTProperListMakeContentsImmutable(__OXTProperList *self)
{
	__OXTMutableValues t_mutable;
	return __OXTProperListMakeContentsImmutable(self, t_mutable) && t_mutable . Finish();
}

bool __OXTProperListMakeContentsImmutable(__OXTProperList *self, __OXTMutableValues& x_mutable)
{
	for(uindex_t i = 0; i < self -> length; i++)
	{
        __OXTValue *t_value = (__OXTValue *)self -> list[i];
        if (!x_mutable . Add(t_value))
            return false;

        self -> list[i] = t_value;
	}

	return true;
}

static bool __OXTProperListMakeIndirect(__OXTProperList *self)
{
	// If we are already indirect, there's nothing to do.
	if (__OXTProperListIsIndirect(self))
		return true;

	// Our key-values are now all immutable, so create a new immutable list
	// with them.
	OXTProperListRef t_list;
	if (!__OXTValueCreate(kOXTValueTypeCodeProperList, t_list))
		return false;

	// Fill in our new list.
	t_list -> length = self -> length;
	t_list -> list = self -> list;

	// 'self' now becomes indirect with a reference to the new list.
	self -> flags |= kOXTProperListFlagIsIndirect;
	self -> contents = t_list;
	return true;
}

static bool __OXTProperListResolveIndirect(__OXTProperList *self)
{
	// Make sure we are indirect.
	OXTAssert(__OXTProperListIsIndirect(self));

	// Fetch the contents.
	OXTProperListRef t_contents;
	t_contents = self -> contents;

	// If the contents only has a single reference, then re-absorb; otherwise
	// copy. (A unique value has to stay what it is while it is there.)
	if (self -> contents -> references == 1 && !OXTValueIsUnique(t_contents))
	{
		self -> length = t_contents -> length;
		self -> list = t_contents -> list;

		t_contents -> list = nil;
		t_contents -> length = 0;
	}
	else
	{
		uindex_t t_size;
		t_size = t_contents -> length;

		if (!OXTMemoryNewArray(t_size, self -> list))
			return false;

		self -> length = t_contents -> length;

		for(uindex_t i = 0; i < t_size; i++)
            self -> list[i] = OXTValueRetain(t_contents -> list[i]);
	}

	// Make sure the list is no longer marked as indirect.
	self -> flags &= ~kOXTProperListFlagIsIndirect;

	// Destroy the contents.
	OXTValueRelease(t_contents);

	return true;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF OXTProperListRef kOXTEmptyProperList;

bool __OXTProperListInitialize(void)
{
	if (!OXTProperListCreate(nil, 0, kOXTEmptyProperList))
		return false;

	return true;
}

void __OXTProperListFinalize(void)
{
	OXTValueRelease(kOXTEmptyProperList);
	// OXT-Beyond: forgotten, as kOXTEmptyArray is (__OXTArrayFinalize)
	kOXTEmptyProperList = nil;
}

////////////////////////////////////////////////////////////////////////////////

