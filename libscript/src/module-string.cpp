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

#include <foundation-locale.h>

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalConcatenate(OXTStringRef p_left, OXTStringRef p_right, OXTStringRef& r_output)
{
	if (!OXTStringCreateWithStrings(r_output, p_left, p_right))
		return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringExecPutStringBefore(OXTStringRef p_source, OXTStringRef& x_target)
{
    OXTAutoStringRef t_string;
    OXTStringEvalConcatenate(p_source, x_target == (OXTStringRef)kOXTNull ? kOXTEmptyString : x_target, &t_string);
    
    if (OXTErrorIsPending())
        return;
    
    OXTValueAssign(x_target, *t_string);
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringExecPutStringAfter(OXTStringRef p_source, OXTStringRef& x_target)
{
    OXTAutoStringRef t_string;
    OXTStringEvalConcatenate(x_target == (OXTStringRef)kOXTNull ? kOXTEmptyString : x_target, p_source, &t_string);
    
    if (OXTErrorIsPending())
        return;
    
    OXTValueAssign(x_target, *t_string);
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringExecReplace(OXTStringRef p_pattern, OXTStringRef p_replacement, OXTStringRef& x_target)
{
    OXTAutoStringRef t_string;
    if (!OXTStringMutableCopy(x_target, &t_string))
        return;
    
    OXTStringFindAndReplace(*t_string, p_pattern, p_replacement, kOXTStringOptionCompareExact);
    
    OXTAutoStringRef t_new_string;
    if (!OXTStringCopy(*t_string, &t_new_string))
        return;
    
    OXTValueAssign(x_target, *t_new_string);
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalConcatenateWithSpace(OXTStringRef p_left, OXTStringRef p_right, OXTStringRef& r_output)
{
	if (!OXTStringCreateWithStringsAndSeparator(r_output, ' ', p_left, p_right))
		return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalLowercaseOf(OXTStringRef p_source, OXTStringRef& r_output)
{
    OXTAutoStringRef t_string;
    if (!OXTStringMutableCopy(p_source, &t_string))
        return;
    
    if (!OXTStringLowercase(*t_string, kOXTLocaleBasic))
        return;
    
    if (!OXTStringCopy(*t_string, r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalUppercaseOf(OXTStringRef p_source, OXTStringRef& r_output)
{
    OXTAutoStringRef t_string;
    if (!OXTStringMutableCopy(p_source, &t_string))
        return;
    
    if (!OXTStringUppercase(*t_string, kOXTLocaleBasic))
        return;
    
    if (!OXTStringCopy(*t_string, r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalIsEqualTo(OXTStringRef p_left, OXTStringRef p_right, bool& r_result)
{
    r_result = OXTStringIsEqualTo(p_left, p_right, kOXTStringOptionCompareExact);
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalIsNotEqualTo(OXTStringRef p_left, OXTStringRef p_right, bool& r_result)
{
    r_result = !OXTStringIsEqualTo(p_left, p_right, kOXTStringOptionCompareExact);
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalIsLessThan(OXTStringRef p_left, OXTStringRef p_right, bool& r_result)
{
    r_result = OXTStringCompareTo(p_left, p_right, kOXTStringOptionCompareExact) < 0;
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalIsGreaterThan(OXTStringRef p_left, OXTStringRef p_right, bool& r_result)
{
    r_result = OXTStringCompareTo(p_left, p_right, kOXTStringOptionCompareExact) > 0;
}

extern "C" OXT_DLLEXPORT_DEF void OXTStringEvalEmpty(OXTStringRef& r_output)
{
    r_output = OXTValueRetain(kOXTEmptyString);
}

////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_string_Initialize (void)
{
	return true;
}

extern "C" void com_livecode_string_Finalize (void)
{
}

////////////////////////////////////////////////////////////////
