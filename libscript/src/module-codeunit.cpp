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
#include <foundation-chunk.h>

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitEvalNumberOfCodeunitsIn(OXTStringRef p_target, index_t& r_output)
{
    r_output = OXTStringGetLength(p_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitFetchCodeunitRangeOf(index_t p_start, index_t p_finish, OXTStringRef p_target, OXTStringRef& r_output)
{
    uindex_t t_start, t_count;
    if (!OXTChunkGetExtentsOfCodeunitChunkByRangeInRange(p_target, nil, p_start, p_finish, true, false, false, t_start, t_count))
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("chunk index out of range"), nil);
        return;
    }
    
    if (!OXTStringCopySubstring(p_target, OXTRangeMake(t_start, t_count), r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitStoreCodeunitRangeOf(OXTStringRef p_value, index_t p_start, index_t p_finish, OXTStringRef& x_target)
{
    uindex_t t_start, t_count;
    if (!OXTChunkGetExtentsOfCodeunitChunkByRangeInRange(x_target, nil, p_start, p_finish, true, false, false, t_start, t_count))
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("chunk index out of range"), nil);
        return;
    }
    
    OXTAutoStringRef t_string;
    if (!OXTStringMutableCopy(x_target, &t_string))
        return;
    
    if (!OXTStringReplace(*t_string, OXTRangeMake(t_start, t_count), p_value))
        return;
    
    OXTAutoStringRef t_new_string;
    if (!OXTStringCopy(*t_string, &t_new_string))
        return;
    
    OXTValueAssign(x_target, *t_new_string);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitFetchCodeunitOf(index_t p_index, OXTStringRef p_target, OXTStringRef& r_output)
{
    OXTCodeunitFetchCodeunitRangeOf(p_index, p_index, p_target, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitStoreCodeunitOf(OXTStringRef p_value, index_t p_index, OXTStringRef& x_target)
{
    OXTCodeunitStoreCodeunitRangeOf(p_value, p_index, p_index, x_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitEvalOffsetOfCodeunitsInRange(bool p_is_last, OXTStringRef p_needle, OXTStringRef p_target, OXTRange p_range, uindex_t& r_output)
{
    uindex_t t_offset;
    t_offset = 0;
    if (!OXTStringIsEmpty(p_needle))
    {
        bool t_found;
        if (p_is_last)
            t_found = OXTStringLastIndexOfStringInRange(p_target, p_needle, p_range, kOXTStringOptionCompareExact, t_offset);
        else
            t_found = OXTStringFirstIndexOfStringInRange(p_target, p_needle, p_range, kOXTStringOptionCompareExact, t_offset);
        
        // correct output index
        if (t_found)
        {
            t_offset -= p_range . offset;
            t_offset++;
        }
    }
    r_output = t_offset;
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitEvalOffsetOfCodeunits(bool p_is_last, OXTStringRef p_needle, OXTStringRef p_target, uindex_t& r_output)
{
    OXTCodeunitEvalOffsetOfCodeunitsInRange(p_is_last, p_needle, p_target, OXTRangeMake(0, UINDEX_MAX), r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitEvalOffsetOfCodeunitsAfter(bool p_is_last, OXTStringRef p_needle, index_t p_after, OXTStringRef p_target, uindex_t& r_output)
{
    uindex_t t_start, t_count;
    if (!OXTChunkGetExtentsOfCodeunitChunkByExpressionInRange(p_target, nil, p_after, true, true, false, t_start, t_count))
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("chunk index out of range"), nil);
        return;
    }
    
    OXTCodeunitEvalOffsetOfCodeunitsInRange(p_is_last, p_needle, p_target, OXTRangeMake(t_start + t_count, UINDEX_MAX), r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitEvalOffsetOfCodeunitsBefore(bool p_is_first, OXTStringRef p_needle, index_t p_before, OXTStringRef p_target, uindex_t& r_output)
{
    uindex_t t_start, t_count;
    if (!OXTChunkGetExtentsOfCodeunitChunkByExpressionInRange(p_target, nil, p_before, true, false, true, t_start, t_count))
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("chunk index out of range"), nil);
        return;
    }
    
    OXTCodeunitEvalOffsetOfCodeunitsInRange(!p_is_first, p_needle, p_target, OXTRangeMake(0, t_start), r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitEvalContains(OXTStringRef p_source, OXTStringRef p_needle, bool& r_result)
{
    r_result = OXTStringContains(p_source, p_needle, kOXTStringOptionCompareExact);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitEvalBeginsWith(OXTStringRef p_source, OXTStringRef p_prefix, bool& r_result)
{
    r_result = OXTStringBeginsWith(p_source, p_prefix, kOXTStringOptionCompareExact);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitEvalEndsWith(OXTStringRef p_source, OXTStringRef p_suffix, bool& r_result)
{
    r_result = OXTStringEndsWith(p_source, p_suffix, kOXTStringOptionCompareExact);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitFetchFirstCodeunitOf(OXTStringRef p_target, OXTStringRef& r_output)
{
    OXTCodeunitFetchCodeunitOf(1, p_target, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitStoreFirstCodeunitOf(OXTStringRef p_value, OXTStringRef& x_target)
{
    OXTCodeunitStoreCodeunitOf(p_value, 1, x_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitFetchLastCodeunitOf(OXTStringRef p_target, OXTStringRef& r_output)
{
    OXTCodeunitFetchCodeunitOf(-1, p_target, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitStoreLastCodeunitOf(OXTStringRef p_value, OXTStringRef& x_target)
{
    OXTCodeunitStoreCodeunitOf(p_value, -1, x_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitExecDeleteCodeunitRangeOf(index_t p_start, index_t p_finish, OXTStringRef& x_target)
{
    OXTCodeunitStoreCodeunitRangeOf(kOXTEmptyString, p_start, p_finish, x_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitExecDeleteCodeunitOf(index_t p_index, OXTStringRef& x_target)
{
    OXTCodeunitStoreCodeunitOf(kOXTEmptyString, p_index, x_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitExecDeleteFirstCodeunitOf(OXTStringRef& x_target)
{
    OXTCodeunitExecDeleteCodeunitOf(1, x_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTCodeunitExecDeleteLastCodeunitOf(OXTStringRef& x_target)
{
    OXTCodeunitExecDeleteCodeunitOf(-1, x_target);
}

// Iterate syntax methods have special calling convention at the moment:
//
// Post assignment of out / inout variables only occurs if the method returns true.
// If the method returns false, then it means iteration has finished *not* that an
// error has been thrown.
//
// This means that the iterand out binding will not be updated on the final test
// of the loop which means that:
//   repeat for each char tCodeunit in tVar
//   end repeat
// Will result in tCodeunit containing the value it had at the point of end repeat.
extern "C" OXT_DLLEXPORT_DEF bool OXTCodeunitRepeatForEachCodeunit(void*& x_iterator, OXTStringRef& r_iterand, OXTStringRef p_string)
{
    uintptr_t t_offset;
    t_offset = (uintptr_t)x_iterator;
    
    if (t_offset == OXTStringGetLength(p_string))
        return false;
    
    if (!OXTStringCopySubstring(p_string, OXTRangeMake(t_offset, 1), r_iterand))
        return false;
    
    x_iterator = (void *)(t_offset + 1);
    
    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_codeunit_Initialize(void)
{
    return true;
}

extern "C" void com_livecode_codeunit_Finalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////
