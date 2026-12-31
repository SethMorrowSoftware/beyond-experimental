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
#include "foundation-hash.h"

////////////////////////////////////////////////////////////////////////////////

static bool __check_conformance_of_field(const OXTRecordTypeFieldInfo& p_field, OXTValueRef p_value)
{
    if (OXTTypeInfoConforms(OXTValueGetTypeInfo(p_value), p_field . type))
        return true;
    
    return OXTErrorThrowGenericWithMessage(OXTSTR("record field %{field} does not conform to target type %{type}"),
                                          "field", p_field . name,
                                          "type", p_field . type,
                                          nullptr);
}

// OXT-Beyond: the values were refused when they were of the right types, and
// taken when they were not. The number of fields stayed zero, so a record that
// was made had no room for them, and they were written behind it. As a copy of a
// mutable record was made through here too, there was none either.
static bool __check_conformance(OXTTypeInfoRef p_typeinfo, const OXTValueRef *p_values, uindex_t p_value_count)
{
    if (p_typeinfo -> record . field_count > p_value_count)
        return OXTErrorThrowGeneric(OXTSTR("record does not conform to target type: not enough fields"));
    
    for(uindex_t i = 0; i < p_typeinfo -> record . field_count; i++)
        if (!__check_conformance_of_field(p_typeinfo -> record . fields[i], p_values[i]))
            return false;
    
    return true;
}

// Makes a record with these values, one for each of the type's fields; without
// values, each is null.
static bool __OXTRecordCreateWithValues(OXTTypeInfoRef p_typeinfo, const OXTValueRef *p_values, __OXTRecord*& r_record)
{
    uindex_t t_field_count;
    t_field_count = __OXTRecordTypeInfoGetFieldCount(__OXTTypeInfoResolve(p_typeinfo));
    
    OXTAutoArray<OXTValueRef> t_fields;
    if (!t_fields . New(t_field_count))
        return false;
    
    __OXTRecord *self;
    if (!__OXTValueCreate(kOXTValueTypeCodeRecord, self))
        return false;
    
    for(uindex_t i = 0; i < t_field_count; i++)
        t_fields[i] = OXTValueRetain(p_values != nil ? p_values[i] : kOXTNull);
    
    uindex_t t_count;
    t_fields . Take(self -> fields, t_count);
    self -> typeinfo = OXTValueRetain(p_typeinfo);
    
    r_record = self;
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTRecordCreate(OXTTypeInfoRef p_typeinfo, const OXTValueRef *p_values, uindex_t p_value_count, OXTRecordRef& r_record)
{
	OXTAssert(p_values != nil || p_value_count == 0);

    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(p_typeinfo);

    OXTAssert(OXTTypeInfoIsRecord(t_resolved_typeinfo));
    
    if (!__check_conformance(t_resolved_typeinfo, p_values, p_value_count))
        return false;
    
    return __OXTRecordCreateWithValues(p_typeinfo, p_values, r_record);
}

OXT_DLLEXPORT_DEF
bool OXTRecordCreateMutable(OXTTypeInfoRef p_typeinfo, OXTRecordRef& r_record)
{
    OXTAssert(OXTTypeInfoIsRecord(__OXTTypeInfoResolve(p_typeinfo)));

    if (!__OXTRecordCreateWithValues(p_typeinfo, nil, r_record))
        return false;
    
    r_record -> flags |= kOXTRecordFlagIsMutable;
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTRecordCopy(OXTRecordRef self, OXTRecordRef& r_new_record)
{
    if (!OXTRecordIsMutable(self))
    {
        OXTValueRetain(self);
        r_new_record = self;
        return true;
    }
    
    return __OXTRecordCreateWithValues(self -> typeinfo, self -> fields, r_new_record);
}

OXT_DLLEXPORT_DEF
bool OXTRecordCopyAndRelease(OXTRecordRef self, OXTRecordRef& r_new_record)
{
    // If the OXTRecord is immutable we just pass it through (as we are releasing it).
    if (!OXTRecordIsMutable(self))
    {
        r_new_record = self;
        return true;
    }
    
    // If the reference is 1, convert it to an immutable OXTData
    if (self->references == 1)
    {
        self->flags &= ~kOXTRecordFlagIsMutable;
        r_new_record = self;
        return true;
    }
    
    // Otherwise make a copy of the data and then release the original
    if (!__OXTRecordCreateWithValues(self -> typeinfo, self -> fields, r_new_record))
        return false;
    
    OXTValueRelease(self);
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTRecordMutableCopy(OXTRecordRef self, OXTRecordRef& r_new_record)
{
    OXTRecordRef t_new_self;
    if (!__OXTRecordCreateWithValues(self -> typeinfo, self -> fields, t_new_self))
        return false;
    
    t_new_self -> flags |= kOXTRecordFlagIsMutable;
    
    r_new_record = t_new_self;
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTRecordMutableCopyAndRelease(OXTRecordRef self, OXTRecordRef& r_new_record)
{
    if (OXTRecordMutableCopy(self, r_new_record))
    {
        OXTValueRelease(self);
        return true;
    }
    
    return false;
}

OXT_DLLEXPORT_DEF
bool OXTRecordIsMutable(OXTRecordRef self)
{
	__OXTAssertIsRecord(self);
    return (self -> flags & kOXTRecordFlagIsMutable) != 0;
}

static bool __fetch_value(OXTTypeInfoRef p_typeinfo, OXTRecordRef self, OXTNameRef p_field, OXTValueRef& r_value)
{
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(self -> typeinfo);
    
    for(uindex_t i = 0; i < t_resolved_typeinfo -> record . field_count; i++)
        if (OXTNameIsEqualToCaseless(p_field, t_resolved_typeinfo -> record . fields[i] . name))
        {
            r_value = self -> fields[i];
            return true;
        }
    
    return false;
}

OXT_DLLEXPORT_DEF
bool OXTRecordFetchValue(OXTRecordRef self, OXTNameRef p_field, OXTValueRef& r_value)
{
	__OXTAssertIsRecord(self);
	__OXTAssertIsName(p_field);
    return __fetch_value(self -> typeinfo, self, p_field, r_value);
}

static bool __store_value(OXTTypeInfoRef p_typeinfo, OXTRecordRef self, OXTNameRef p_field, OXTValueRef p_value)
{
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(self -> typeinfo);
    
    for(uindex_t i = 0; i < t_resolved_typeinfo -> record . field_count; i++)
        if (OXTNameIsEqualToCaseless(p_field, t_resolved_typeinfo -> record . fields[i] . name))
        {
            if (!__check_conformance_of_field(t_resolved_typeinfo -> record . fields[i], p_value))
                return false;
            
            // (OXT-Beyond: the value that was there is let go again)
            OXTValueRef t_old_value;
            t_old_value = self -> fields[i];
            self -> fields[i] = OXTValueRetain(p_value);
            OXTValueRelease(t_old_value);
            return true;
        }
    
    return false;
}

OXT_DLLEXPORT_DEF
bool OXTRecordStoreValue(OXTRecordRef self, OXTNameRef p_field, OXTValueRef p_value)
{
	__OXTAssertIsRecord(self);
	__OXTAssertIsName(p_field);
	OXTAssert(nil != p_value);
    return __store_value(self -> typeinfo, self, p_field, p_value);
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF bool
OXTRecordEncodeAsArray(OXTRecordRef record,
                      OXTArrayRef & r_array)
{
	__OXTAssertIsRecord(record);

	OXTTypeInfoRef t_typeinfo = OXTValueGetTypeInfo (record);
	uindex_t t_num_fields = OXTRecordTypeInfoGetFieldCount (t_typeinfo);

	/* Each field name in the record is used as a key in the array.
	 * N.b. records decode/encode to dictionaries, not maps, so field
	 * names are case insensitive. */
	OXTArrayRef t_new_array;
	if (!OXTArrayCreateMutable (t_new_array))
		return false;

	for (uindex_t i = 0; i < t_num_fields; ++i)
	{
		OXTNameRef t_field_name = OXTRecordTypeInfoGetFieldName (t_typeinfo, i);
		OXTValueRef t_field_value;

		if (!(OXTRecordFetchValue (record, t_field_name, t_field_value) &&
		      OXTArrayStoreValue (t_new_array, false,
		                         t_field_name, t_field_value)))
		{
			OXTValueRelease (t_new_array);
			return false;
		}
	}

	return OXTArrayCopyAndRelease (t_new_array, r_array);
}

OXT_DLLEXPORT_DEF bool
OXTRecordDecodeFromArray(OXTArrayRef array,
                        OXTTypeInfoRef p_typeinfo,
                        OXTRecordRef & r_record)
{
	__OXTAssertIsArray(array);
	OXTAssert(OXTTypeInfoIsRecord(__OXTTypeInfoResolve(p_typeinfo)));

	/* Create the result record */
	OXTRecordRef t_new_record;
	if (!OXTRecordCreateMutable (p_typeinfo, t_new_record))
		return false;

	/* We require each field name in the record to be a key in the
	 * array, and for the types to match.  N.b. records decode/encode
	 * to dictionaries, not maps, so field names are case
	 * insensitive. */
	uindex_t t_num_fields = OXTRecordTypeInfoGetFieldCount (p_typeinfo);
	for (uindex_t i = 0; i < t_num_fields; ++i)
	{
		OXTNameRef t_field_name = OXTRecordTypeInfoGetFieldName (p_typeinfo, i);
		OXTValueRef t_field_value;
		if (!(OXTArrayFetchValue (array, false, t_field_name, t_field_value) &&
		      OXTRecordStoreValue (t_new_record, t_field_name, t_field_value)))
		{
			OXTValueRelease (t_new_record);
			return false;
		}
	}

	return OXTRecordCopyAndRelease (t_new_record, r_record);
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF bool
OXTRecordIterate(OXTRecordRef record,
                uintptr_t& x_iterator,
                OXTNameRef& r_field_name,
                OXTValueRef& r_field_value)
{
	OXTTypeInfoRef t_typeinfo = OXTValueGetTypeInfo (record);
	uindex_t t_num_fields = OXTRecordTypeInfoGetFieldCount (t_typeinfo);
    
    /* If the iterator parameter has reached the field count then we are
     * done. */
    if (x_iterator >= (uintptr_t)t_num_fields)
        return false;
    
    r_field_name = OXTRecordTypeInfoGetFieldName (t_typeinfo, x_iterator);
    r_field_value = record -> fields[x_iterator];
    
    x_iterator += 1;
    
    return true;
}

////////////////////////////////////////////////////////////////////////////////

void __OXTRecordDestroy(__OXTRecord *self)
{
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(self -> typeinfo);
    
    for(uindex_t i = 0; i < __OXTRecordTypeInfoGetFieldCount(t_resolved_typeinfo); i++)
        OXTValueRelease(self -> fields[i]);
    OXTValueRelease(self -> typeinfo);
    OXTMemoryDelete(self -> fields);
}

hash_t __OXTRecordHash(__OXTRecord *self)
{
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(self -> typeinfo);
    
    hash_t t_hash;
    t_hash = 0;

	t_hash = OXTHashObjectStream(t_hash, OXTHashPointer(self->typeinfo));

    for(uindex_t i = 0; i < __OXTRecordTypeInfoGetFieldCount(t_resolved_typeinfo); i++)
    {
        t_hash = OXTHashObjectStream(t_hash, OXTValueHash(self -> fields[i]));
    }
    return t_hash;
}

bool __OXTRecordIsEqualTo(__OXTRecord *self, __OXTRecord *other_self)
{
    // Records must have the same typeinfo to be equal.
    if (self -> typeinfo != other_self -> typeinfo)
        return false;
    
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(self -> typeinfo);
    
    // Each field within the record must be equal to be equal.
    for(uindex_t i = 0; i < __OXTRecordTypeInfoGetFieldCount(t_resolved_typeinfo); i++)
        if (!OXTValueIsEqualTo(self -> fields[i], other_self -> fields[i]))
            return false;

    return true;
}

bool __OXTRecordCopyDescription(__OXTRecord *self, OXTStringRef &r_description)
{
    return false;
}

bool __OXTRecordImmutableCopy(__OXTRecord *self, bool p_release, __OXTRecord *&r_immutable_value)
{
    if (!p_release)
        return OXTRecordCopy(self, r_immutable_value);
    return OXTRecordCopyAndRelease(self, r_immutable_value);
}

bool __OXTRecordInitialize(void)
{
	return true;
}

void __OXTRecordFinalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////
