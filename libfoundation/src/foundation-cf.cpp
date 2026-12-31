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

#define integer_t cf_integer_t
#include <CoreFoundation/CoreFoundation.h>
#undef integer_t

////////////////////////////////////////////////////////////////////////////////

template<typename T>
static inline void CFDeleter(T type)
{
    if (type == nullptr)
        return;
    CFRelease(type);
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTBooleanCreateWithCFBooleanRef(CFBooleanRef p_cf_boolean, OXTBooleanRef& r_boolean)
{
    if (p_cf_boolean == kCFBooleanTrue)
    {
        r_boolean = OXTValueRetain(kOXTTrue);
    }
    else
    {
        r_boolean = OXTValueRetain(kOXTFalse);
    }
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTBooleanConvertToCFBooleanRef(OXTBooleanRef p_boolean, CFBooleanRef& r_boolean_ref)
{
    if (p_boolean == kOXTTrue)
    {
        r_boolean_ref = (CFBooleanRef)CFRetain(kCFBooleanTrue);
    }
    else
    {
        r_boolean_ref = (CFBooleanRef)CFRetain(kCFBooleanFalse);
    }

    return true;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTNumberCreateWithCFNumberRef(CFNumberRef p_cf_number, OXTNumberRef& r_number)
{
    if (!CFNumberIsFloatType(p_cf_number))
    {
        int64_t t_integer;
        CFNumberGetValue(p_cf_number, kCFNumberSInt64Type, &t_integer);
        if (t_integer >= INTEGER_MIN && t_integer <= INTEGER_MAX)
        {
            return OXTNumberCreateWithInteger((integer_t)t_integer, r_number);
        }
        else if (t_integer >= UINTEGER_MIN && t_integer <= UINTEGER_MAX)
        {
            return OXTNumberCreateWithUnsignedInteger((uinteger_t)t_integer, r_number);
        }
    }
    
    double t_real;
    CFNumberGetValue(p_cf_number, kCFNumberDoubleType, &t_real);
    return OXTNumberCreateWithReal(t_real, r_number);
}

OXT_DLLEXPORT_DEF
bool OXTNumberConvertToCFNumberRef(OXTNumberRef p_number, CFNumberRef& r_number_ref)
{
    CFNumberRef t_number_ref;
    if (OXTNumberIsInteger(p_number))
    {
        t_number_ref = CFNumberCreate(nullptr, kCFNumberSInt32Type, &p_number->integer);
    }
    else
    {
        t_number_ref = CFNumberCreate(nullptr, kCFNumberDoubleType, &p_number->real);
    }
    
    if (t_number_ref == nullptr)
    {
        return false;
    }
    
    r_number_ref = t_number_ref;
    
    return true;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTStringCreateWithCFStringRef(CFStringRef p_cf_string, OXTStringRef& r_string)
{
	bool t_success;
	t_success = true;
	
	CFIndex t_string_length;
	t_string_length = CFStringGetLength(p_cf_string);
	
	CFIndex t_buffer_size;
	t_buffer_size = CFStringGetMaximumSizeForEncoding(t_string_length, kCFStringEncodingUnicode) + 1;
	
	OXTAutoMallocPointer<byte_t> t_buffer;
	t_success = OXTMemoryNewArray(t_buffer_size, &t_buffer);
	
	CFIndex t_used_size;
	if (t_success)
		CFStringGetBytes(p_cf_string, CFRangeMake(0, t_string_length), kCFStringEncodingUnicode, '?', false, (UInt8*)*t_buffer, t_buffer_size, &t_used_size);
	
	if (t_success)
		t_success = OXTStringCreateWithChars((unichar_t *)*t_buffer, t_used_size / 2, r_string);
	
	return t_success;
}

OXT_DLLEXPORT_DEF
bool OXTStringConvertToCFStringRef(OXTStringRef p_string, CFStringRef& r_cfstring)
{
    __OXTAssertIsString(p_string);
    
    uindex_t t_length;
    unichar_t* t_chars;
    
    t_length = OXTStringGetLength(p_string);
    if (!OXTMemoryNewArray(t_length + 1, t_chars))
        return false;
    
    OXTStringGetChars(p_string, OXTRangeMake(0, t_length), t_chars);
    r_cfstring = CFStringCreateWithCharacters(nil, t_chars, t_length);
    
    OXTMemoryDeleteArray(t_chars);
    return r_cfstring != nil;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTDataCreateWithCFDataRef(CFDataRef p_cf_data, OXTDataRef& r_data)
{
    return OXTDataCreateWithBytes(CFDataGetBytePtr(p_cf_data), CFDataGetLength(p_cf_data), r_data);
}

OXT_DLLEXPORT_DEF
bool OXTDataConvertToCFDataRef(OXTDataRef p_data, CFDataRef& r_cf_data)
{
    CFDataRef t_cf_data = CFDataCreate(nil, OXTDataGetBytePtr(p_data), OXTDataGetLength(p_data));
    if (t_cf_data == nullptr)
    {
        return false;
    }
    r_cf_data = t_cf_data;
    return true;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTProperListCreateWithCFArrayRef(CFArrayRef p_cf_array, bool p_use_lists, OXTProperListRef& r_list)
{
    OXTAutoProperListRef t_list;
    if (!OXTProperListCreateMutable(&t_list))
    {
        return false;
    }
    
    for(CFIndex t_index = 0; t_index < CFArrayGetCount(p_cf_array); t_index++)
    {
        OXTAutoValueRef t_value;
        if (!OXTValueCreateWithCFTypeRef(CFArrayGetValueAtIndex(p_cf_array, t_index), p_use_lists, &t_value) ||
            !OXTProperListPushElementOntoBack(*t_list, *t_value))
        {
            return false;
        }
    }
    
    if (!t_list.MakeImmutable())
    {
        return false;
    }
    
    r_list = t_list.Take();
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListConvertToCFArrayRef(OXTProperListRef p_list, bool p_use_lists, CFArrayRef& r_cf_array)
{
    OXTAutoCustomPointer<const void, CFDeleter> t_cf_array =
            CFArrayCreateMutable(nullptr, OXTProperListGetLength(p_list), &kCFTypeArrayCallBacks);
    
    if (!t_cf_array)
    {
        return OXTErrorThrowOutOfMemory();
    }
    
    for(uindex_t t_index = 0; t_index < OXTProperListGetLength(p_list); t_index++)
    {
        OXTAutoCustomPointer<const void, CFDeleter> t_cf_value;
        if (!OXTValueConvertToCFTypeRef(OXTProperListFetchElementAtIndex(p_list, t_index), p_use_lists, &t_cf_value))
        {
            return false;
        }
        CFArraySetValueAtIndex((CFMutableArrayRef)*t_cf_array, t_index, *t_cf_value);
    }
    
    r_cf_array = (CFArrayRef)t_cf_array.Release();
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTProperListCreateWithCFDictionaryRef(CFDictionaryRef p_cf_dictionary, bool p_use_lists, OXTProperListRef& r_proper_list)
{
    OXTAutoArrayRef t_array;
    if (!OXTArrayCreateWithCFDictionaryRef(p_cf_dictionary, p_use_lists, &t_array))
    {
        return false;
    }
    
    return OXTArrayConvertToProperList(*t_array, r_proper_list);
}

OXT_DLLEXPORT_DEF
bool OXTProperListConvertToCFDictionaryRef(OXTProperListRef p_list, bool p_use_lists, CFDictionaryRef& r_cf_dictionary)
{
    OXTAutoArrayRef t_array;
    if (!OXTProperListConvertToArray(p_list, &t_array))
    {
        return false;
    }
    
    return OXTArrayConvertToCFDictionaryRef(*t_array, p_use_lists, r_cf_dictionary);
}

////////////////////////////////////////////////////////////////////////////////

struct OXTArrayCreateWithCFDictionaryRefContext
{
    bool use_lists;
    OXTArrayRef array;
    bool result;
};

static void OXTArrayCreateWithCFDictionaryRefApplier(const void *p_key, const void *p_value, void *p_context)
{
    OXTArrayCreateWithCFDictionaryRefContext *context =
            static_cast<OXTArrayCreateWithCFDictionaryRefContext *>(p_context);
    
    CFTypeRef t_cf_key = (CFTypeRef)p_key;
    CFTypeRef t_cf_value = (CFTypeRef)p_value;
    
    if (p_value == nullptr)
    {
        return;
    }
    
    if (CFGetTypeID(p_key) != CFStringGetTypeID())
    {
        context->result = false;
        return;
    }
    
    OXTAutoStringRef t_key_string;
    OXTNewAutoNameRef t_key;
    OXTAutoValueRef t_value;
    if (!OXTStringCreateWithCFStringRef((CFStringRef)t_cf_key, &t_key_string) ||
        !OXTNameCreate(*t_key_string, &t_key) ||
        !OXTValueCreateWithCFTypeRef(t_cf_value, context->use_lists, &t_value) ||
        !OXTArrayStoreValue(context->array, true, *t_key, *t_value))
    {
        context->result = false;
        return;
    }
}

OXT_DLLEXPORT_DEF
bool OXTArrayCreateWithCFDictionaryRef(CFDictionaryRef p_cf_dict, bool p_use_lists, OXTArrayRef& r_array)
{
    OXTAutoArrayRef t_array;
    if (!OXTArrayCreateMutable(&t_array))
    {
        return false;
    }
    
    OXTArrayCreateWithCFDictionaryRefContext t_context;
    t_context.use_lists = p_use_lists;
    t_context.array = *t_array;
    t_context.result = true;
    CFDictionaryApplyFunction(p_cf_dict, OXTArrayCreateWithCFDictionaryRefApplier, &t_context);
    
    if (!t_context.result)
    {
        return false;
    }
    
    if (!t_array.MakeImmutable())
    {
        return false;
    }
    
    r_array = t_array.Take();
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTArrayConvertToCFDictionaryRef(OXTArrayRef p_array, bool p_use_lists, CFDictionaryRef& r_cf_dict)
{
    OXTAutoCustomPointer<const void, CFDeleter> t_cf_dict =
            CFDictionaryCreateMutable(nullptr, OXTArrayGetCount(p_array),
                                      &kCFTypeDictionaryKeyCallBacks,
                                      &kCFTypeDictionaryValueCallBacks);
    
    uintptr_t t_iterator = 0;
    OXTNameRef t_key = nullptr;
    OXTValueRef t_value = nullptr;
    while(OXTArrayIterate(p_array, t_iterator, t_key, t_value))
    {
        OXTAutoCustomPointer<const void, CFDeleter> t_cf_key;
        if (!OXTStringConvertToCFStringRef(OXTNameGetString(t_key), (CFStringRef&)t_cf_key))
        {
            return false;
        }
        
        OXTAutoCustomPointer<const void, CFDeleter> t_cf_value;
        if (!OXTValueConvertToCFTypeRef(t_value, p_use_lists, &t_cf_value))
        {
            return false;
        }
        
        CFDictionarySetValue((CFMutableDictionaryRef)*t_cf_dict, *t_cf_key, *t_cf_value);
    }
    
    r_cf_dict = (CFDictionaryRef)t_cf_dict.Release();
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTArrayCreateWithCFArrayRef(CFArrayRef p_cf_array, bool p_use_lists, OXTArrayRef& r_array)
{
    OXTAutoProperListRef t_list;
    if (!OXTProperListCreateWithCFArrayRef(p_cf_array, p_use_lists, &t_list))
    {
        return false;
    }
    
    return OXTProperListConvertToArray(*t_list, r_array);
}

OXT_DLLEXPORT_DEF
bool OXTArrayConvertToCFArrayRef(OXTArrayRef p_array, bool p_use_lists, CFArrayRef& r_cf_array)
{
    OXTAutoProperListRef t_list;
    if (!OXTArrayConvertToProperList(p_array, &t_list))
    {
        return false;
    }
    
    if (*t_list == nullptr)
    {
        r_cf_array = nullptr;
        return true;
    }
    
    return OXTProperListConvertToCFArrayRef(*t_list, p_use_lists, r_cf_array);
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTValueCreateWithCFTypeRef(CFTypeRef p_cf_type, bool p_use_lists, OXTValueRef& r_value)
{
    CFTypeID t_type_id = CFGetTypeID(p_cf_type);
    if ((CFNullRef)p_cf_type == kCFNull)
    {
        r_value = OXTValueRetain(kOXTNull);
        return true;
    }
    else if ((CFBooleanRef)p_cf_type == kCFBooleanTrue)
    {
        r_value = OXTValueRetain(kOXTTrue);
        return true;
    }
    else if ((CFBooleanRef)p_cf_type == kCFBooleanFalse)
    {
        r_value = OXTValueRetain(kOXTFalse);
        return true;
    }
    else if (t_type_id == CFNumberGetTypeID())
    {
        return OXTNumberCreateWithCFNumberRef((CFNumberRef)p_cf_type, (OXTNumberRef&)r_value);
    }
    else if (t_type_id == CFDataGetTypeID())
    {
        return OXTDataCreateWithCFDataRef((CFDataRef)p_cf_type, (OXTDataRef&)r_value);
    }
    else if (t_type_id == CFStringGetTypeID())
    {
        return OXTStringCreateWithCFStringRef((CFStringRef)p_cf_type, (OXTStringRef&)r_value);
    }
    else if (t_type_id == CFArrayGetTypeID())
    {
        if (p_use_lists)
        {
            return OXTProperListCreateWithCFArrayRef((CFArrayRef)p_cf_type, p_use_lists, (OXTProperListRef&)r_value);
        }
        return OXTArrayCreateWithCFArrayRef((CFArrayRef)p_cf_type, p_use_lists, (OXTArrayRef&)r_value);
    }
    else if (t_type_id == CFDictionaryGetTypeID())
    {
        OXTAutoArrayRef t_array;
        if (!OXTArrayCreateWithCFDictionaryRef((CFDictionaryRef)p_cf_type, p_use_lists, &t_array))
        {
            return false;
        }
        
        OXTValueRef t_value;
        if (p_use_lists &&
            OXTArrayFetchValueAtIndex(*t_array, 1, t_value))
        {
            OXTAutoProperListRef t_maybe_list;
            if (!OXTArrayConvertToProperList(*t_array, &t_maybe_list))
            {
                return false;
            }
            if (*t_maybe_list != nullptr)
            {
                r_value = t_maybe_list.Take();
                return true;
            }
        }
        
        r_value = t_array.Take();
        
        return true;
    }
    
    return OXTObjcObjectCreateWithId((void *)p_cf_type, (OXTObjcObjectRef&)r_value);
}

OXT_DLLEXPORT_DEF
bool OXTValueConvertToCFTypeRef(OXTValueRef p_value, bool p_use_lists, CFTypeRef& r_cf_type)
{
    switch(OXTValueGetTypeCode(p_value))
    {
        case kOXTValueTypeCodeNull:
            r_cf_type = CFRetain(kCFNull);
            return true;
            
        case kOXTValueTypeCodeBoolean:
            return OXTBooleanConvertToCFBooleanRef((OXTBooleanRef)p_value, (CFBooleanRef&)r_cf_type);
            
        case kOXTValueTypeCodeNumber:
            return OXTNumberConvertToCFNumberRef((OXTNumberRef)p_value, (CFNumberRef&)r_cf_type);
            
        case kOXTValueTypeCodeData:
            return OXTDataConvertToCFDataRef((OXTDataRef)p_value, (CFDataRef&)r_cf_type);
            
        case kOXTValueTypeCodeString:
            return OXTStringConvertToCFStringRef((OXTStringRef)p_value, (CFStringRef&)r_cf_type);
            
        case kOXTValueTypeCodeName:
            return OXTStringConvertToCFStringRef(OXTNameGetString((OXTNameRef)p_value), (CFStringRef&)r_cf_type);
                                                
        case kOXTValueTypeCodeArray:
            OXTValueRef t_value;
            if (p_use_lists &&
                OXTArrayFetchValueAtIndex((OXTArrayRef)p_value, 1, t_value))
            {
                CFTypeRef t_cf_type;
                if (!OXTArrayConvertToCFArrayRef((OXTArrayRef)p_value, p_use_lists, (CFArrayRef&)t_cf_type))
                {
                    return false;
                }
                if (t_cf_type != nullptr)
                {
                    r_cf_type = t_cf_type;
                    return true;
                }
            }
            return OXTArrayConvertToCFDictionaryRef((OXTArrayRef)p_value, p_use_lists, (CFDictionaryRef&)r_cf_type);
            
        case kOXTValueTypeCodeProperList:
            return OXTProperListConvertToCFArrayRef((OXTProperListRef)p_value, p_use_lists, (CFArrayRef&)r_cf_type);
            
        default:
            if (OXTValueGetTypeInfo(p_value) == kOXTObjcObjectTypeInfo)
            {
                r_cf_type = CFRetain(OXTObjcObjectGetId((OXTObjcObjectRef)p_value));
                return true;
            }
            break;
    }
    return false;
}

////////////////////////////////////////////////////////////////////////////////
