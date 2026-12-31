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

static bool create_key_for_array(OXTStringRef p_string, OXTArrayRef p_target, OXTNameRef& r_key)
{
    OXTAutoStringRef t_key_string;
    
    bool t_success;
    t_success = true;

    /*
    if (OXTArrayIsFormSensitive(p_target) && !OXTStringIsNative(p_string))
    {
        t_success = OXTStringCreateWithBytes((const byte_t *)OXTStringGetCharPtr(p_string), OXTStringGetLength(p_string) * 2, kOXTStringEncodingNative, false, &t_key_string);
    }
    else
     */
        t_key_string = p_string;
    
    
    if (t_success)
        t_success = OXTNameCreate(*t_key_string, r_key);
    
    return t_success;
}

static bool create_key_for_matrix(OXTProperListRef p_list, OXTNameRef*& r_path, uindex_t& r_length)
{
    bool t_success;
    t_success = true;
    
    OXTAutoArray<OXTNameRef> t_path;
    for (uindex_t i = 0; t_success && i < OXTProperListGetLength(p_list); i++)
    {
        OXTValueRef t_list_element;
        t_list_element = OXTProperListFetchElementAtIndex(p_list, i);
        
        t_success = OXTValueGetTypeCode(t_list_element) == kOXTValueTypeCodeNumber
        && OXTNumberIsInteger((OXTNumberRef)t_list_element);
        
        OXTAutoStringRef t_string;
        OXTNameRef t_key;
        t_key = nil;
        if (t_success)
            t_success = OXTStringFormat(&t_string, "%d", OXTNumberFetchAsInteger((OXTNumberRef)t_list_element))
            && OXTNameCreate(*t_string, t_key);
        
        if (t_success)
            t_success = t_path . Push(t_key);
        
        if (!t_success)
            OXTValueRelease(t_key);
    }
    
    t_path . Take(r_path, r_length);
    return t_success;
}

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

extern "C" void OXTMapEvalKeysOf(OXTArrayRef p_target, OXTProperListRef& r_output)
{
    OXTProperListRef t_list;
    if (OXTProperListCreateMutable(t_list) &&
        OXTArrayApply(p_target, list_array_keys, t_list) &&
        OXTProperListCopyAndRelease(t_list, r_output))
        return;

    // ctxt . Throw()
}

extern "C" void OXTMapEvalElementsOf(OXTArrayRef p_target, OXTProperListRef& r_output)
{
    OXTProperListRef t_list;
    if (OXTProperListCreateMutable(t_list) &&
        OXTArrayApply(p_target, list_array_elements, t_list) &&
        OXTProperListCopyAndRelease(t_list, r_output))
        return;
    
    // ctxt . Throw()
}

extern "C" void OXTMapEvalNumberOfElementsIn(OXTArrayRef p_target, uindex_t& r_output)
{
    r_output = OXTArrayGetCount(p_target);
}

extern "C" void OXTMapEvalIsAmongTheElementsOf(OXTValueRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)
{
    r_output = !OXTArrayApply(p_target, is_not_among_the_elements_of, p_needle);
}

extern "C" void OXTMapEvalIsAmongTheKeysOf(OXTStringRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)
{
    OXTNewAutoNameRef t_key;
    create_key_for_array(p_needle, p_target, &t_key);
    
    OXTValueRef t_value;
    t_value = nil;
    
    r_output = OXTArrayFetchValue(p_target, OXTArrayIsCaseSensitive(p_target), *t_key, t_value);
    
    if (p_is_not)
        r_output = !r_output;
}

void OXTMapEvalIsAmongTheKeysOfNumeric(integer_t p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)
{
    OXTAutoStringRef t_string;
    if (OXTStringFormat(&t_string, "%d", p_needle))
    {
        OXTMapEvalIsAmongTheKeysOf(*t_string, p_is_not, p_target, r_output);
        return;
    }
    
    // ctxt . Throw
}

void OXTMapEvalIsAmongTheKeysOfMatrix(OXTProperListRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)
{
    bool t_output;
    t_output = false;

    OXTNameRef *t_path;
    uindex_t t_path_length;
    if (create_key_for_matrix(p_needle, t_path, t_path_length))
    {
        OXTValueRef t_value;
        t_value = nil;
        t_output = OXTArrayFetchValueOnPath(p_target, true, t_path, t_path_length, t_value);
    }
    
    for (uindex_t i = 0; i < t_path_length; i++)
        OXTValueRelease(t_path[i]);
    
    OXTMemoryDeleteArray(t_path);
    
    if (p_is_not)
        t_output = !t_output;
    
    r_output = t_output;
}

void OXTMapFetchElementOfBinary(OXTArrayRef p_target, OXTDataRef p_key, OXTValueRef& r_output)
{
    OXTAutoStringRef t_key_string;
    OXTNewAutoNameRef t_key;
    
    if (OXTStringCreateWithBytes(OXTDataGetBytePtr(p_key), OXTDataGetLength(p_key), kOXTStringEncodingNative, false, &t_key_string) &&
        OXTNameCreate(*t_key_string, &t_key) &&
        OXTArrayFetchValue(p_target, false, *t_key, r_output))
    {
        OXTValueRetain(r_output);
        return;
    }
}

void OXTMapStoreElementOfBinary(OXTValueRef p_value, OXTArrayRef& x_target, OXTDataRef p_key)
{
    OXTAutoStringRef t_key_string;
    OXTNewAutoNameRef t_key;
    
    OXTAutoArrayRef t_array;
    OXTArrayMutableCopy(x_target, &t_array);
    
    if (!OXTStringCreateWithBytes(OXTDataGetBytePtr(p_key), OXTDataGetLength(p_key), kOXTStringEncodingNative, false, &t_key_string) ||
        !OXTNameCreate(*t_key_string, &t_key) ||
        !OXTArrayStoreValue(*t_array, false, *t_key, p_value))
        return;
    
    OXTAutoArrayRef t_new_array;
    if (!OXTArrayCopy(*t_array, &t_new_array))
        return;
    
    OXTValueAssign(x_target, *t_new_array);
}

extern "C" void OXTMapFetchElementOf(OXTArrayRef p_target, OXTStringRef p_key, OXTValueRef& r_output)
{
    OXTNewAutoNameRef t_key;
    
    if (create_key_for_array(p_key, p_target, &t_key) &&
        OXTArrayFetchValue(p_target, OXTArrayIsCaseSensitive(p_target), *t_key, r_output))
    {
        OXTValueRetain(r_output);
        return;
        
    }
}

extern "C" void OXTMapStoreElementOf(OXTValueRef p_value, OXTArrayRef& x_target, OXTStringRef p_key)
{
    OXTNewAutoNameRef t_key;
    OXTAutoArrayRef t_array;
    OXTArrayMutableCopy(x_target, &t_array);
    
    if (!create_key_for_array(p_key, x_target, &t_key) ||
        !OXTArrayStoreValue(*t_array, OXTArrayIsCaseSensitive(*t_array), *t_key, p_value))
        return;
    
    OXTAutoArrayRef t_new_array;
    if (!OXTArrayCopy(*t_array, &t_new_array))
        return;
    
    OXTValueAssign(x_target, *t_new_array);
}

void OXTMapFetchElementOfNumeric(OXTArrayRef p_target, integer_t p_key, OXTValueRef& r_output)
{
    OXTAutoStringRef t_string;
    if (OXTStringFormat(&t_string, "%d", p_key))
    {
        OXTMapFetchElementOf(p_target, *t_string, r_output);
        return;
    }
    
    // ctxt . Throw
}

void OXTMapStoreElementOfNumeric(OXTValueRef p_value, OXTArrayRef& x_target, integer_t p_key)
{
    OXTAutoStringRef t_string;
    if (OXTStringFormat(&t_string, "%d", p_key))
    {
        OXTMapStoreElementOf(p_value, x_target, *t_string);
        return;
    }
}

void OXTMapFetchElementOfMatrix(OXTArrayRef p_target, OXTProperListRef p_key, OXTValueRef& r_output)
{
    bool t_found;
    
    OXTNameRef *t_path;
    uindex_t t_path_length;
    t_found = create_key_for_matrix(p_key, t_path, t_path_length) &&
              OXTArrayFetchValueOnPath(p_target, true, t_path, t_path_length, r_output);

    for (uindex_t i = 0; i < t_path_length; i++)
        OXTValueRelease(t_path[i]);
    
    OXTMemoryDeleteArray(t_path);
    
   if (t_found)
   {
       OXTValueRetain(r_output);
       return;
   }
    
    // ctxt . Throw()
}

void OXTMapStoreElementOfMatrix(OXTValueRef p_value, OXTArrayRef& x_target, OXTProperListRef p_key)
{
    bool t_success;
    
    OXTNewAutoNameRef t_key;
    OXTAutoArrayRef t_array;
    OXTArrayMutableCopy(x_target, &t_array);
    
    OXTNameRef *t_path;
    uindex_t t_path_length;
    t_success = create_key_for_matrix(p_key, t_path, t_path_length) &&
                OXTArrayStoreValueOnPath(*t_array, true, t_path, t_path_length, p_value);

    for (uindex_t i = 0; i < t_path_length; i++)
        OXTValueRelease(t_path[i]);
    
    OXTMemoryDeleteArray(t_path);
    
    if (!t_success)
        return;
    
    OXTAutoArrayRef t_new_array;
    if (!OXTArrayCopy(*t_array, &t_new_array))
        return;
    
    OXTValueAssign(x_target, *t_new_array);
}

#ifdef _TEST
extern void log(const char *module, const char *test, bool result);
#define log_result(test, result) log("MAP MODULE", test, result)
void OXTMapRunTests()
{
/*
    OXTMapFetchElementOfBinary(OXTArrayRef p_target, OXTDataRef p_key, OXTValueRef& r_output)
    OXTMapStoreElementOfBinary(OXTValueRef p_value, OXTArrayRef& x_target, OXTDataRef p_key)
    OXTMapFetchElementOf(OXTArrayRef p_target, OXTStringRef p_key, OXTValueRef& r_output)
    OXTMapStoreElementOf(OXTValueRef p_value, OXTArrayRef& x_target, OXTStringRef p_key)
    OXTMapFetchElementOfNumeric(OXTArrayRef p_target, integer_t p_key, OXTValueRef& r_output)
    OXTMapStoreElementOfNumeric(OXTValueRef p_value, OXTArrayRef& x_target, integer_t p_key)
 */
    
    OXTAutoArrayRef t_array, t_array_for_keys;
    OXTAutoArrayRef t_caseless, t_cs_array, t_cs_fs_array, t_fs_array;
    OXTArrayCreateMutable(&t_array);
    
    OXTNewAutoNameRef t_1, t_2, t_3;
    OXTNameCreateWithNativeChars((const char_t *)"1", 1, &t_1);
    OXTNameCreateWithNativeChars((const char_t *)"2", 1, &t_2);
    OXTNameCreateWithNativeChars((const char_t *)"3", 1, &t_3);
    
    OXTAutoNumberRef t_1n, t_2n, t_3n;
    OXTNumberCreateWithInteger(1, &t_1n);
    OXTNumberCreateWithInteger(2, &t_2n);
    OXTNumberCreateWithInteger(3, &t_3n);
    
    OXTAutoArray<OXTNameRef> t_path;
    t_path . Push(*t_1);
    t_path . Push(*t_2);
    t_path . Push(*t_3);
    
    OXTAutoArray<OXTValueRef> t_list_elts;
    t_list_elts . Push(*t_1n);
    t_list_elts . Push(*t_2n);
    t_list_elts . Push(*t_3n);
    
    unichar_t t_chars[6] = {0xE1, 'a', 0x301, 0xC1, 'A', 0x301};
    
    OXTAutoStringRef t_lc_norm_str, t_uc_norm_str, t_lc_decomp_str, t_uc_decomp_str;
    OXTStringCreateWithChars((const unichar_t *)t_chars, 1, &t_lc_norm_str);
    OXTStringCreateWithChars((const unichar_t *)&t_chars[1], 2, &t_lc_decomp_str);
    OXTStringCreateWithChars((const unichar_t *)&t_chars[3], 1, &t_uc_norm_str);
    OXTStringCreateWithChars((const unichar_t *)&t_chars[4], 2, &t_uc_decomp_str);
    
    OXTNewAutoNameRef t_lc_norm, t_uc_norm, t_lc_decomp, t_uc_decomp;
    OXTNameCreate(*t_lc_norm_str, &t_lc_norm);
    OXTNameCreate(*t_uc_norm_str, &t_uc_norm);
    OXTNameCreate(*t_lc_decomp_str, &t_lc_decomp);
    OXTNameCreate(*t_uc_decomp_str, &t_uc_decomp);
    
    OXTAutoArray<OXTNameRef> t_keys;
    t_keys . Push(*t_lc_norm);
    t_keys . Push(*t_lc_decomp);
    t_keys . Push(*t_uc_norm);
    t_keys . Push(*t_uc_decomp);
    
    OXTAutoArray<OXTStringRef> t_strings;
    t_strings . Push(*t_lc_norm_str);
    t_strings . Push(*t_lc_decomp_str);
    t_strings . Push(*t_uc_norm_str);
    t_strings . Push(*t_uc_decomp_str);
    
    OXTNameRef t_key = *t_lc_norm;
    OXTArrayCreateWithOptions(false, false, &t_key, t_list_elts . Ptr(), 1, &t_caseless);
    t_key = *t_lc_decomp;
    OXTArrayCreateWithOptions(false, true, &t_key, t_list_elts . Ptr(), 1, &t_fs_array);
    t_key = *t_uc_norm;
    OXTArrayCreateWithOptions(true, false, &t_key, t_list_elts . Ptr(), 1, &t_cs_array);
    t_key = *t_uc_decomp;
    OXTArrayCreateWithOptions(true, true, &t_key, t_list_elts . Ptr(), 1, &t_cs_fs_array);
    
    
    /* OXTMapEvalIsAmongTheKeysOf(OXTStringRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output) */
    bool t_none, t_cs, t_fs, t_cs_fs;
    OXTMapEvalIsAmongTheKeysOf(*t_lc_norm_str, false, *t_caseless, t_none);
    OXTMapEvalIsAmongTheKeysOf(*t_uc_norm_str, false, *t_caseless, t_cs);
    OXTMapEvalIsAmongTheKeysOf(*t_lc_decomp_str, false, *t_caseless, t_fs);
    OXTMapEvalIsAmongTheKeysOf(*t_uc_decomp_str, false, *t_caseless, t_cs_fs);
    
    log_result("caseless map, uncased string", t_none);
    log_result("caseless map, cased string", t_cs);
    log_result("caseless map, uncased decomp string", t_fs);
    log_result("caseless map, cased decomp string", t_cs_fs);
    
    OXTMapEvalIsAmongTheKeysOf(*t_lc_norm_str, true, *t_cs_array, t_none);
    OXTMapEvalIsAmongTheKeysOf(*t_uc_norm_str, false, *t_cs_array, t_cs);
    OXTMapEvalIsAmongTheKeysOf(*t_lc_decomp_str, true, *t_cs_array, t_fs);
    OXTMapEvalIsAmongTheKeysOf(*t_uc_decomp_str, false, *t_cs_array, t_cs_fs);
    
    log_result("case sensitive map, uncased string", t_none);
    log_result("case sensitive map, cased string", t_cs);
    log_result("case sensitive map, uncased decomp string", t_fs);
    log_result("case sensitive map, cased decomp string", t_cs_fs);
    
    OXTMapEvalIsAmongTheKeysOf(*t_lc_norm_str, true, *t_fs_array, t_none);
    OXTMapEvalIsAmongTheKeysOf(*t_uc_norm_str, true, *t_fs_array, t_cs);
    OXTMapEvalIsAmongTheKeysOf(*t_lc_decomp_str, false, *t_fs_array, t_fs);
    OXTMapEvalIsAmongTheKeysOf(*t_uc_decomp_str, false, *t_fs_array, t_cs_fs);
    
    log_result("form sensitive map, uncased string", t_none);
    log_result("form sensitive map, cased string", t_cs);
    log_result("form sensitive map, uncased decomp string", t_fs);
    log_result("form sensitive map, cased decomp string", t_cs_fs);
    
    OXTMapEvalIsAmongTheKeysOf(*t_lc_norm_str, true, *t_cs_fs_array, t_none);
    OXTMapEvalIsAmongTheKeysOf(*t_uc_norm_str, true, *t_cs_fs_array, t_cs);
    OXTMapEvalIsAmongTheKeysOf(*t_lc_decomp_str, true, *t_cs_fs_array, t_fs);
    OXTMapEvalIsAmongTheKeysOf(*t_uc_decomp_str, false, *t_cs_fs_array, t_cs_fs);
    
    log_result("case and form sensitive map, uncased string", t_none);
    log_result("case and form sensitive map map, cased string", t_cs);
    log_result("case and form sensitive map map, uncased decomp string", t_fs);
    log_result("case and form sensitive map map, cased decomp string", t_cs_fs);
    
    /*OXTMapEvalKeysOf(OXTArrayRef p_target, OXTProperListRef& r_output)*/
    OXTAutoProperListRef t_keys_list;
    OXTArrayCreateWithOptions(true, true, t_keys . Ptr(), (OXTValueRef *)t_strings . Ptr(), t_keys . Size(), &t_array_for_keys);
    OXTMapEvalKeysOf(*t_array_for_keys, &t_keys_list);
    bool t_result;
    t_result = OXTProperListGetLength(*t_keys_list) == 4;
    
    uindex_t t_offset;
    if (t_result)
        t_result = OXTProperListFirstIndexOfElement(*t_keys_list, *t_uc_decomp_str, 0, t_offset);

    if (t_result)
        t_result = OXTProperListFirstIndexOfElement(*t_keys_list, *t_lc_decomp_str, 0, t_offset);
    
    if (t_result)
        t_result = OXTProperListFirstIndexOfElement(*t_keys_list, *t_uc_norm_str, 0, t_offset);
    
    if (t_result)
        t_result = OXTProperListFirstIndexOfElement(*t_keys_list, *t_lc_norm_str, 0, t_offset);
    
    log_result("the keys of", t_result);
    
    /*OXTMapEvalElementsOf(OXTArrayRef p_target, OXTProperListRef& r_output)*/
    
    OXTAutoProperListRef t_elts_list;
    OXTMapEvalElementsOf(*t_array_for_keys, &t_elts_list);
    t_result = OXTProperListGetLength(*t_elts_list) == 4;

    if (t_result)
        t_result = OXTProperListFirstIndexOfElement(*t_elts_list, *t_uc_decomp_str, 0, t_offset);
    
    if (t_result)
        t_result = OXTProperListFirstIndexOfElement(*t_elts_list, *t_lc_decomp_str, 0, t_offset);
    
    if (t_result)
        t_result = OXTProperListFirstIndexOfElement(*t_elts_list, *t_uc_norm_str, 0, t_offset);
    
    if (t_result)
        t_result = OXTProperListFirstIndexOfElement(*t_elts_list, *t_lc_norm_str, 0, t_offset);
    
    log_result("the elements of", t_result);
    
    /*OXTMapEvalNumberOfElementsIn(OXTArrayRef p_target, uindex_t& r_output)*/

    uindex_t t_number;
    OXTMapEvalNumberOfElementsIn(*t_array_for_keys, t_number);
    log_result("the number of elements in", t_number == 4);
    
    /*OXTMapEvalIsAmongTheElementsOf(OXTValueRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)*/
    
    t_result = true;
    if (t_result)
        OXTMapEvalIsAmongTheElementsOf(*t_uc_decomp_str, false, *t_array_for_keys, t_result);
    
    if (t_result)
        OXTMapEvalIsAmongTheElementsOf(*t_lc_decomp_str, false, *t_array_for_keys, t_result);
    
    if (t_result)
        OXTMapEvalIsAmongTheElementsOf(*t_uc_norm_str, false, *t_array_for_keys, t_result);
    
    if (t_result)
        OXTMapEvalIsAmongTheElementsOf(*t_lc_norm_str, false, *t_array_for_keys, t_result);
    
    log_result("is among the elements of", t_result);
    
    /*OXTMapEvalIsAmongTheKeysOf(OXTStringRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)
     OXTMapEvalIsAmongTheKeysOfNumeric(integer_t p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)
     OXTMapEvalIsAmongTheKeysOfMatrix(OXTProperListRef p_needle, bool p_is_not, OXTArrayRef p_target, bool& r_output)*/
    
    OXTArrayStoreValueOnPath(*t_array, true, t_path . Ptr(), t_path . Size(), kOXTTrue);
    
    OXTAutoProperListRef t_list;
    OXTProperListCreateMutable(&t_list);
    OXTProperListPushElementsOntoBack(*t_list, t_list_elts .Ptr(), t_list_elts . Size() - 1);
    bool t_is_among;
    OXTMapEvalIsAmongTheKeysOfMatrix(*t_list, false, *t_array, t_is_among);
    
    log_result("is (partial) among the keys of matrix", t_is_among);
    
    OXTProperListPushElementOntoBack(*t_list, *t_3n);
    
    OXTMapEvalIsAmongTheKeysOfMatrix(*t_list, false, *t_array, t_is_among);
    
    log_result("is among the keys of matrix", t_is_among);
    
    /*OXTMapStoreElementOfMatrix(OXTValueRef p_value, OXTArrayRef& x_target, OXTProperListRef p_key)*/
    OXTAutoNumberRef t_4n;
    OXTNumberCreateWithInteger(4, &t_4n);
    OXTProperListPushElementOntoBack(*t_list, *t_4n);
    
    OXTArrayRef t_matrix;
    OXTArrayCreateMutable(t_matrix);
    OXTMapStoreElementOfMatrix(kOXTTrue, t_matrix, *t_list);
    
    /*OXTMapFetchElementOfMatrix(OXTArrayRef p_target, OXTProperListRef p_key, OXTValueRef& r_output)*/
    OXTValueRef t_value;
    OXTMapFetchElementOfMatrix(t_matrix, *t_list, t_value);
    
    OXTValueRelease(t_matrix);
    
    log_result("store/fetch element of matrix", t_value == kOXTTrue);
}
#endif
