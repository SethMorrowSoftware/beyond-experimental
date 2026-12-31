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

extern "C" OXT_DLLEXPORT_DEF void OXTBinaryEvalConcatenateBytes(OXTDataRef p_left, OXTDataRef p_right, OXTDataRef& r_output)
{
    OXTAutoDataRef t_data;
    if (!OXTDataMutableCopy(p_left, &t_data))
        return;
    
    if (!OXTDataAppend(*t_data, p_right))
        return;
    
    if (!OXTDataCopy(*t_data, r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTBinaryExecPutBytesBefore(OXTDataRef p_source, OXTDataRef& x_target)
{
    OXTAutoDataRef t_data;
    OXTBinaryEvalConcatenateBytes(p_source, x_target == (OXTDataRef)kOXTNull ? kOXTEmptyData : x_target, &t_data);
    
    if (OXTErrorIsPending())
        return;
    
    OXTValueAssign(x_target, *t_data);
}

extern "C" OXT_DLLEXPORT_DEF void OXTBinaryExecPutBytesAfter(OXTDataRef p_source, OXTDataRef& x_target)
{
    OXTAutoDataRef t_data;
    OXTBinaryEvalConcatenateBytes(x_target == (OXTDataRef)kOXTNull ? kOXTEmptyData : x_target, p_source, &t_data);
    
    if (OXTErrorIsPending())
        return;
    
    OXTValueAssign(x_target, *t_data);
}

extern "C" OXT_DLLEXPORT_DEF void OXTBinaryEvalIsEqualTo(OXTDataRef p_left, OXTDataRef p_right, bool& r_result)
{
    r_result = OXTDataIsEqualTo(p_left, p_right);
}

extern "C" OXT_DLLEXPORT_DEF void OXTBinaryEvalIsNotEqualTo(OXTDataRef p_left, OXTDataRef p_right, bool& r_result)
{
    r_result = !OXTDataIsEqualTo(p_left, p_right);
}

extern "C" OXT_DLLEXPORT_DEF void OXTBinaryEvalIsLessThan(OXTDataRef p_left, OXTDataRef p_right, bool& r_result)
{
    r_result = OXTDataCompareTo(p_left, p_right) < 0;
}

extern "C" OXT_DLLEXPORT_DEF void OXTBinaryEvalIsGreaterThan(OXTDataRef p_left, OXTDataRef p_right, bool& r_result)
{
    r_result = OXTDataCompareTo(p_left, p_right) > 0;
}

extern "C" OXT_DLLEXPORT_DEF void OXTDataEvalEmpty(OXTDataRef& r_output)
{
    r_output = OXTValueRetain(kOXTEmptyData);
}

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_binary_Initialize(void)
{
    return true;
}

extern "C" void com_livecode_binary_Finalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////
