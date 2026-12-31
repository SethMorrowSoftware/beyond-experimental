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
#include "foundation-math.h"
#include <foundation-system.h>

#include <float.h>
#include <errno.h>

#ifndef _WIN32
#  include <fenv.h>
#endif

// Older versions of MSVC don't supply "trunc"
#ifdef _WIN32
double trunc(double f) { return f < 0 ? ceil(f) : floor(f); }
#  define isnan(x) _isnan(x)
#endif

////////////////////////////////////////////////////////////////

OXTTypeInfoRef kOXTMathDomainErrorTypeInfo;

////////////////////////////////////////////////////////////////

static inline bool
__OXTMathPropagateNanUnary (double p_in, double p_out)
{
    if (isnan (p_out) && !isnan (p_in))
        return false;
    return true;
}

static inline bool
__OXTMathPropagateNanBinary (double p_left, double p_right, double p_out)
{
    if (isnan (p_out) && (!(isnan (p_left) || isnan (p_right))))
        return false;
    return true;
}

////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalRealToPowerOfReal(double p_left, double p_right, double& r_output)
{
    r_output = pow(p_left, p_right);

    if (__OXTMathPropagateNanBinary (p_left, p_right, r_output))
        return;

    OXTErrorCreateAndThrow (kOXTMathDomainErrorTypeInfo, nil);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalNumberToPowerOfNumber(OXTNumberRef p_left, OXTNumberRef p_right, OXTNumberRef& r_output)
{
    double t_left, t_right;
    t_left = OXTNumberFetchAsReal(p_left);
    t_right = OXTNumberFetchAsReal(p_right);
    
    double t_result;
    OXTMathEvalRealToPowerOfReal(t_left, t_right, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalBase10LogReal(double p_operand, double& r_output)
{
    r_output = log10(p_operand);

    // The log of 0 is minus infinity: a domain error, as in LiveCode Script
    // (bug 14678).
    if (p_operand != 0 &&
        __OXTMathPropagateNanUnary (p_operand, r_output))
        return;

    OXTErrorCreateAndThrow (kOXTMathDomainErrorTypeInfo, nil);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalBase10LogNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalBase10LogReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalNaturalLogReal(double p_operand, double& r_output)
{
    r_output = log(p_operand);

    // The log of 0 is minus infinity: a domain error, as in LiveCode Script
    // (bug 14678).
    if (p_operand != 0 &&
        __OXTMathPropagateNanUnary (p_operand, r_output))
        return;

    OXTErrorCreateAndThrow (kOXTMathDomainErrorTypeInfo, nil);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalNaturalLogNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalNaturalLogReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalExpReal(double p_operand, double& r_output)
{
    r_output = exp(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalExpNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalExpReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalSinReal(double p_operand, double& r_output)
{
    r_output = sin(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalSinNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalSinReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalCosReal(double p_operand, double& r_output)
{
    r_output = cos(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalCosNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalCosReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalTanReal(double p_operand, double& r_output)
{
    r_output = tan(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalTanNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalTanReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAsinReal(double p_operand, double& r_output)
{
    r_output = asin(p_operand);

    if (__OXTMathPropagateNanUnary (p_operand, r_output))
        return;

    OXTErrorCreateAndThrow (kOXTMathDomainErrorTypeInfo, nil);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAsinNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalAsinReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAcosReal(double p_operand, double& r_output)
{
    r_output = acos(p_operand);

    if (__OXTMathPropagateNanUnary (p_operand, r_output))
        return;

    OXTErrorCreateAndThrow (kOXTMathDomainErrorTypeInfo, nil);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAcosNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalAcosReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAtanReal(double p_operand, double& r_output)
{
    r_output = atan(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAtanNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalAtanReal(t_operand, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAtan2Real(double p_first, double p_second, double& r_output)
{
    r_output = atan2(p_first, p_second);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAtan2Number(OXTNumberRef p_first, OXTNumberRef p_second, OXTNumberRef& r_output)
{
    double t_first, t_second;
    t_first = OXTNumberFetchAsReal(p_first);
    t_second = OXTNumberFetchAsReal(p_second);
    
    double t_result;
    OXTMathEvalAtan2Real(t_first, t_second, t_result);
    
    // if (!ctxt . HasError())
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAbsInteger(integer_t p_operand, integer_t& r_output)
{
    r_output = OXTAbs(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAbsReal(double p_operand, double& r_output)
{
    r_output = OXTAbs(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalAbsNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    if (OXTNumberIsInteger(p_operand))
    {
        integer_t t_abs;
        OXTMathEvalAbsInteger(OXTNumberFetchAsInteger(p_operand), t_abs);
        OXTNumberCreateWithInteger(t_abs, r_output);
        return;
    }
    
    double t_abs_real;
    OXTMathEvalAbsReal(OXTNumberFetchAsReal(p_operand), t_abs_real);
    OXTNumberCreateWithReal(t_abs_real, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalTruncInteger(integer_t p_operand, integer_t& r_output)
{
    r_output = p_operand;
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalTruncReal(double p_operand, double& r_output)
{
    r_output = trunc(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalTruncNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    if (OXTNumberIsInteger(p_operand))
    {
        integer_t t_abs;
        OXTMathEvalTruncInteger(OXTNumberFetchAsInteger(p_operand), t_abs);
        OXTNumberCreateWithInteger(t_abs, r_output);
        return;
    }
    
    double t_abs_real;
    OXTMathEvalTruncReal(OXTNumberFetchAsReal(p_operand), t_abs_real);
    OXTNumberCreateWithReal(t_abs_real, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalMinInteger(integer_t p_left, integer_t p_right, integer_t& r_output)
{
    r_output = OXTMin(p_left, p_right);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalMinReal(double p_left, double p_right, double& r_output)
{
    r_output = OXTMin(p_left, p_right);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalMinNumber(OXTNumberRef p_left, OXTNumberRef p_right, OXTNumberRef& r_output)
{
    double t_left, t_right, t_result;
    t_left = OXTNumberFetchAsReal(p_left);
    t_right = OXTNumberFetchAsReal(p_right);
    
    OXTMathEvalMinReal(t_left, t_right, t_result);
    
    OXTNumberCreateWithReal(t_result, r_output);
}

static void OXTMathEvalMinMaxList(OXTProperListRef p_list, bool p_is_min, OXTNumberRef& r_output)
{
    if (OXTProperListIsEmpty(p_list))
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("list must be non-empty"), nil);
        return;
    }
    
    if (!OXTProperListIsListOfType(p_list, kOXTValueTypeCodeNumber))
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("list must be numeric"), nil);
        return;
    }

    double t_minmax, t_cur_real;
    t_cur_real = OXTNumberFetchAsReal((OXTNumberRef)OXTProperListFetchElementAtIndex(p_list, 0));
    t_minmax = t_cur_real;
    
    bool t_replace;
    for (uindex_t i = 1; i < OXTProperListGetLength(p_list); i++)
    {
        t_cur_real = OXTNumberFetchAsReal((OXTNumberRef)OXTProperListFetchElementAtIndex(p_list, i));
        t_replace = p_is_min ? t_cur_real < t_minmax : t_cur_real > t_minmax;

        if (t_replace)
            t_minmax = t_cur_real;
    }
    
    OXTNumberCreateWithReal(t_minmax, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalMinList(OXTProperListRef p_list, OXTNumberRef& r_output)
{
    OXTMathEvalMinMaxList(p_list, true, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalMaxList(OXTProperListRef p_list, OXTNumberRef& r_output)
{
    OXTMathEvalMinMaxList(p_list, false, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalMaxInteger(integer_t p_left, integer_t p_right, integer_t& r_output)
{
    r_output = OXTMax(p_left, p_right);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalMaxReal(double p_left, double p_right, double& r_output)
{
    r_output = OXTMax(p_left, p_right);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalMaxNumber(OXTNumberRef p_left, OXTNumberRef p_right, OXTNumberRef& r_output)
{
    double t_left, t_right, t_result;
    t_left = OXTNumberFetchAsReal(p_left);
    t_right = OXTNumberFetchAsReal(p_right);
    
    OXTMathEvalMaxReal(t_left, t_right, t_result);
    
    OXTNumberCreateWithReal(t_result, r_output);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalRandomReal(double& r_output)
{
    r_output = OXTSRandomReal();
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalSqrtReal(double p_operand, double& r_output)
{
    r_output = sqrt(p_operand);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalSqrtNumber(OXTNumberRef p_operand, OXTNumberRef& r_output)
{
    double t_operand;
    t_operand = OXTNumberFetchAsReal(p_operand);
    
    double t_result;
    OXTMathEvalSqrtReal(t_operand, t_result);
    
    OXTNumberCreateWithReal(t_result, r_output);
}

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalConvertToBase10(OXTStringRef p_operand, integer_t p_source_base, integer_t& r_output)
{
    if (p_source_base < 2 || p_source_base > 32)
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("source base must be between 2 and 32"), nil);
        return;
    }
    
    bool t_negative;
    uinteger_t t_result;
    bool t_error = false;
    if (OXTMathConvertToBase10(p_operand, p_source_base, t_negative, t_result, t_error))
    {
        // An integer_t holds -2^31 to 2^31 - 1.
        if ((t_negative && t_result > (uinteger_t)INTEGER_MAX + 1) || (!t_negative && t_result > (uinteger_t)INTEGER_MAX))
            OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("integer overflow"), nil);
        else
            r_output = t_negative ? (integer_t)-(int64_t)t_result : (integer_t)t_result;
    }
	else if (t_error)
	{
		OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("integer overflow, or invalid character in source"), nil);
	}
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalConvertFromBase10(integer_t p_operand, integer_t p_dest_base, OXTStringRef& r_output)
{
    // A base below 2 makes OXTMathConvertFromBase10 divide by zero or loop
    // forever, so return after throwing.
    if (p_dest_base < 2 || p_dest_base > 32)
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("destination base must be between 2 and 32"), nil);
        return;
    }
    
    if (p_operand < 0)
    {
        if (OXTMathConvertFromBase10((uinteger_t)-(int64_t)p_operand, true, p_dest_base, r_output))
            return;
    }
    else
    {
        if (OXTMathConvertFromBase10(p_operand, false, p_dest_base, r_output))
            return;
    }
    
//    ctxt . Throw();
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathEvalConvertBase(OXTStringRef p_operand, integer_t p_source_base, integer_t p_dest_base, OXTStringRef& r_output)
{
    
    if (p_source_base < 2 || p_source_base > 32)
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("source base must be between 2 and 32"), nil);
        return;
    }
    
    if (p_dest_base < 2 || p_dest_base > 32)
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("destination base must be between 2 and 32"), nil);
        return;
    }
    
    bool t_negative;
    uinteger_t t_result;
    bool t_error;
    if (OXTMathConvertToBase10(p_operand, p_source_base, t_negative, t_result, t_error))
    {
        if (OXTMathConvertFromBase10(t_result, t_negative, p_dest_base, r_output))
            return;
    }
    
    // If t_error is false then we failed because of a memory error, so no need to throw
    if (t_error)
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("integer overflow, or invalid character in source"), nil);
}

////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_math_Initialize (void)
{
	if (!OXTNamedErrorTypeInfoCreate (OXTNAME("com.livecode.math.DomainError"), OXTNAME("math"), OXTSTR("mathematical function domain error"), kOXTMathDomainErrorTypeInfo))
		return false;

	return true;
}

extern "C" void com_livecode_math_Finalize (void)
{
	OXTValueRelease (kOXTMathDomainErrorTypeInfo);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
