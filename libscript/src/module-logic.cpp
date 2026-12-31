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

#include "foundation.h"

extern "C" OXT_DLLEXPORT_DEF void OXTLogicEvalNot(bool p_bool, bool& r_result)
{
    r_result = !p_bool;
}

extern "C" OXT_DLLEXPORT_DEF void OXTLogicEvalIsEqualTo(bool p_left, bool p_right, bool& r_result)
{
    r_result = (p_left == p_right);
}

extern "C" OXT_DLLEXPORT_DEF void OXTLogicEvalIsNotEqualTo(bool p_left, bool p_right, bool& r_result)
{
    r_result = (p_left != p_right);
}

// AL-2015-02-10: [[ Bug 14538 ]] Native function named incorrectly
extern "C" OXT_DLLEXPORT_DEF OXTStringRef OXTLogicExecFormatBoolAsString(bool p_operand)
{
    return OXTValueRetain(p_operand ? kOXTTrueString : kOXTFalseString);
}

extern "C" OXT_DLLEXPORT_DEF OXTValueRef OXTLogicExecParseStringAsBool(OXTStringRef p_operand)
{
    if (OXTStringIsEqualTo(p_operand, kOXTTrueString, kOXTStringOptionCompareCaseless))
        return OXTValueRetain(kOXTTrue);
    else if (OXTStringIsEqualTo(p_operand, kOXTFalseString, kOXTStringOptionCompareCaseless))
        return OXTValueRetain(kOXTFalse);
    else
        return OXTValueRetain(kOXTNull);
}

// AL-2015-02-10: [[ Bug 14538 ]] Native function named incorrectly
extern "C" OXT_DLLEXPORT_DEF void OXTLogicEvalBoolFormattedAsString(bool p_operand, OXTStringRef& r_output)
{
    r_output = OXTLogicExecFormatBoolAsString(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTLogicEvalStringParsedAsBool(OXTStringRef p_operand, OXTValueRef& r_output)
{
    r_output = OXTLogicExecParseStringAsBool(p_operand);
}

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_logic_Initialize(void)
{
    return true;
}

extern "C" void com_livecode_logic_Finalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////
