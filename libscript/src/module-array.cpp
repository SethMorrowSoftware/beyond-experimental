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

static bool is_not_among_the_elements_of(void *context, OXTArrayRef p_target, OXTNameRef p_key, OXTValueRef p_value)
{
    OXTValueRef t_needle = (OXTValueRef)context;
    return !OXTValueIsEqualTo(t_needle, p_value);
}

static bool list_array_keys(void *context, OXTArrayRef p_target, OXTNameRef p_key, OXTValueRef p_value)
{
    OXTProperListRef t_list = (OXTProperListRef)context;
    return OXTProperListPushElementOntoBack(t_list, OXTNameGetString(p_key));
}

static bool list_array_elements(void *context, OXTArrayRef p_target, OXTNameRef p_key, OXTValueRef p_value)
{
    OXTProperListRef t_list = (OXTProperListRef)context;
    return OXTProperListPushElementOntoBack(t_list, p_value);
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayEvalKeysOf(OXTArrayRef p_target, OXTProperListRef& r_output)
{
    OXTProperListRef t_list;
    if (OXTProperListCreateMutable(t_list) &&
        OXTArrayApply(p_target, list_array_keys, t_list) &&
        OXTProperListCopyAndRelease(t_list, r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayEvalElementsOf(OXTArrayRef p_target, OXTProperListRef& r_output)
{
    OXTProperListRef t_list;
    if (OXTProperListCreateMutable(t_list) &&
        OXTArrayApply(p_target, list_array_elements, t_list) &&
        OXTProperListCopyAndRelease(t_list, r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayEvalNumberOfElementsIn(OXTArrayRef p_target, uindex_t& r_output)
{
    r_output = OXTArrayGetCount(p_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayEvalIsAmongTheElementsOf(OXTValueRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)
{
    OXTValueRef t_value;
    t_value = p_needle != nil ? p_needle : kOXTNull;
    r_output = !OXTArrayApply(p_target, is_not_among_the_elements_of, t_value);
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayEvalIsAmongTheKeysOfCaseless(OXTStringRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)
{
    OXTNewAutoNameRef t_key;
    if (!OXTNameCreate(p_needle, &t_key))
        return;
    
    OXTValueRef t_value;
    t_value = nil;
    
    r_output = OXTArrayFetchValue(p_target, false, *t_key, t_value);
    
    if (p_is_not)
        r_output = !r_output;
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayFetchElementOfCaseless(OXTArrayRef p_target, OXTStringRef p_key, OXTValueRef& r_output)
{
    OXTNewAutoNameRef t_key;
    if (!OXTNameCreate(p_key, &t_key))
        return;
    
    OXTValueRef t_value;
    t_value = nil;
    if (!OXTArrayFetchValue(p_target, false, *t_key, t_value))
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("array key does not exist"), nil);
        return;
    }
    
    r_output = OXTValueRetain(t_value);
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayStoreElementOfCaseless(OXTValueRef p_value, OXTArrayRef& x_target, OXTStringRef p_key)
{
    OXTAutoArrayRef t_array;
    OXTArrayMutableCopy(x_target, &t_array);
    
    OXTValueRef t_value;
    t_value = p_value != nil ? p_value : kOXTNull;
    
    OXTNewAutoNameRef t_key;
    if (!OXTNameCreate(p_key, &t_key) ||
        !OXTArrayStoreValue(*t_array, false, *t_key, t_value))
        return;
    
    OXTAutoArrayRef t_new_array;
    if (!OXTArrayCopy(*t_array, &t_new_array))
        return;
    
    OXTValueAssign(x_target, *t_new_array);
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayDeleteElementOfCaseless(OXTArrayRef& x_target, OXTStringRef p_key)
{
    OXTAutoArrayRef t_array;
    OXTArrayMutableCopy(x_target, &t_array);
    
    OXTNewAutoNameRef t_key;
    if (!OXTNameCreate(p_key, &t_key) ||
        !OXTArrayRemoveValue(*t_array, false, *t_key))
        return;
    
    OXTAutoArrayRef t_new_array;
    if (!OXTArrayCopy(*t_array, &t_new_array))
        return;
    
    OXTValueAssign(x_target, *t_new_array);
}

extern "C" OXT_DLLEXPORT_DEF void OXTArrayEvalEmpty(OXTArrayRef& r_output)
{
    r_output = OXTValueRetain(kOXTEmptyArray);
}

extern "C" bool OXT_DLLEXPORT_DEF OXTArrayRepeatForEachElement(void*& x_iterator, OXTValueRef& r_iterand, OXTArrayRef p_array)
{
    OXTValueRef t_value;
    // If this is a numerical array, do it in order
/*    if (OXTArrayIsSequence(p_array))
    {
        uindex_t t_offset;
        t_offset = (uindex_t)x_iterator;
        
        if (t_offset == OXTArrayGetCount(p_array))
            return false;
        
        if (!OXTArrayFetchValueAtIndex(p_array, t_offset, t_value))
            return false;
    }
    else */
    {
        OXTNameRef t_key;
        
        uintptr_t t_ptr;
        t_ptr = (uintptr_t)x_iterator;
        
        if (!OXTArrayIterate(p_array, t_ptr, t_key, t_value))
            return false;
        
        x_iterator = (void *)(t_ptr);
    }
    
    r_iterand = OXTValueRetain(t_value);
    return true;
}

extern "C" bool OXT_DLLEXPORT_DEF OXTArrayRepeatForEachKey(void*& x_iterator, OXTStringRef& r_iterand, OXTArrayRef p_array)
{
    OXTNameRef t_key;
    OXTValueRef t_value;
    
    uintptr_t t_offset;
    t_offset = (uintptr_t)x_iterator;
    
    if (!OXTArrayIterate(p_array, t_offset, t_key, t_value))
        return false;
    
    r_iterand = OXTValueRetain(OXTNameGetString(t_key));
    
    x_iterator = (void *)(t_offset);
    
    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_array_Initialize(void)
{
    return true;
}

extern "C" void com_livecode_array_Finalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////
