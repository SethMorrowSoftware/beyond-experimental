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

static bool OXTProperListCombine(void *context, OXTValueRef p_value)
{
    OXTListRef t_list = *(OXTListRef *)context;
    
    if (OXTValueGetTypeCode(p_value) != kOXTValueTypeCodeString)
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("cannot combine list with non-string elements"), nil);
        return false;
    }
    
    return OXTListAppend(t_list, p_value);
}

extern "C" OXT_DLLEXPORT_DEF OXTProperListRef OXTTypeConvertExecSplitStringByDelimiter(OXTStringRef p_target, OXTStringRef p_delimiter)
{
    OXTAutoProperListRef t_list;
    if (!OXTStringSplitByDelimiter(p_target, p_delimiter, kOXTStringOptionCompareExact, &t_list))
        return nil;
    
    return OXTValueRetain(*t_list);
}

extern "C" OXT_DLLEXPORT_DEF OXTStringRef OXTTypeConvertExecCombineListWithDelimiter(OXTProperListRef p_target, OXTStringRef p_delimiter)
{
    OXTListRef t_list;
    if (!OXTListCreateMutable(p_delimiter, t_list))
        return nil;
    
    if (!OXTProperListApply(p_target, OXTProperListCombine, &t_list))
    {
        OXTValueRelease(t_list);
        return nil;
    }
   
    OXTAutoStringRef t_string;
    if (!OXTListCopyAsStringAndRelease(t_list, &t_string))
    {
        OXTValueRelease(t_list);
        return nil;
    }
    
    return OXTValueRetain(*t_string);
}

////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_typeconvert_Initialize (void)
{
	return true;
}

extern "C" void com_livecode_typeconvert_Finalize (void)
{
}

////////////////////////////////////////////////////////////////
