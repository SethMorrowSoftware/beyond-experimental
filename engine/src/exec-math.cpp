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
   Seth Morrow (2026) and Stam Kapetanakis (2026); its Git history and
   CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "osspec.h"
#include "util.h"
#include "randomnumbers.h"

#include "exec-math.h"

#include "foundation-math.h"

////////////////////////////////////////////////////////////////////////////////

void OXTMathEvalBaseConvert(OXTExecContext& ctxt, OXTStringRef p_source, integer_t p_source_base, integer_t p_dest_base, OXTStringRef& r_result)
{
	if (p_source_base < 2 || p_source_base > 36)
	{
		ctxt . LegacyThrow(EE_BASECONVERT_BADSOURCEBASE);
		return;
	}

	if (p_dest_base < 2 || p_dest_base > 36)
	{
		ctxt . LegacyThrow(EE_BASECONVERT_BADDESTBASE);
		return;
	}

    bool t_negative;
    uinteger_t t_digits;
    bool t_error;
    if (!OXTMathConvertToBase10(p_source, p_source_base, t_negative, t_digits, t_error))
    {
        if (t_error)
            ctxt . LegacyThrow(EE_BASECONVERT_CANTCONVERT, p_source);
        else
            // Memory error
            ctxt . Throw();
		return;
	}

    if (!OXTMathConvertFromBase10(t_digits, t_negative, p_dest_base, r_result))
    {
		ctxt . Throw();
		return;
	}
}

////////////////////////////////////////////////////////////////////////////////

void OXTMathEvalAbs(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
	r_result = fabs(p_in);
}

void OXTMathEvalRoundToPrecision(OXTExecContext& ctxt, real64_t p_number, real64_t p_precision, real64_t& r_result)
{
	real64_t t_factor;
	// eliminate precision error by using more than exact power of 10,
	// 6.0 is empirically derived on Intel.  Other rounding algorithms
	// don't work with negative numbers and/or are very slow.
	t_factor = pow(10 + DBL_EPSILON * 6.0, p_precision);

	r_result = p_number * t_factor;
	if (r_result < 0.0)
		r_result = ceil(r_result - 0.5);
	else
		r_result = floor(r_result + 0.5);
	r_result /= t_factor;
}

void OXTMathEvalRound(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result)
{
	// OXT-Beyond: in a stack whose hyperTalkCompatible is true, a number
	//   halfway between two integers rounds to the even one, as statRound
	//   rounds it and as HyperCard's round did ("odd integers plus exactly
	//   0.5 round up; even integers (or 0) plus exactly 0.5 round down", and
	//   a negative number as its absolute value): round(2.5) is 2 there and
	//   3 elsewhere. round with a precision, which HyperCard did not have,
	//   is the same in every stack (OXTMathEvalRoundToPrecision).
	if (ctxt . IsHyperTalkCompatible())
	{
		OXTMathEvalStatRound(ctxt, p_number, r_result);
		return;
	}
	OXTMathEvalRoundToPrecision(ctxt, p_number, 0.0, r_result);
}

void OXTMathEvalStatRoundToPrecision(OXTExecContext& ctxt, real64_t p_number, real64_t p_precision, real64_t& r_result)
{
	real64_t t_factor;
	// eliminate precision error by using more than exact power of 10,
	// 6.0 is empirically derived on Intel.  Other rounding algorithms
	// don't work with negative numbers and/or are very slow.
	t_factor = pow(10 + DBL_EPSILON * 6.0, p_precision);

	r_result = p_number * t_factor;
	if (r_result < 0.0)
	{
		r_result -= 0.5;
		if (fmod(r_result, 2.0) == -1.0)
			r_result += 1.0;
		else
			r_result = ceil(r_result);
	}
	else
	{
		r_result += 0.5;
		if (fmod(r_result, 2.0) == 1.0)
			r_result -= 1.0;
		else
			r_result = floor(r_result);
	}
	r_result /= t_factor;
}

void OXTMathEvalStatRound(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result)
{
	OXTMathEvalStatRoundToPrecision(ctxt, p_number, 0.0, r_result);
}

void OXTMathEvalTrunc(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result)
{
	if (p_number < 0.0)
		r_result = ceil(p_number);
	else
		r_result = floor(p_number);
}

void OXTMathEvalFloor(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result)
{
	r_result = floor(p_number);
}

void OXTMathEvalCeil(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result)
{
	r_result = ceil(p_number);
}

//////////

static bool OXTMathCheckBinaryResult(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t p_result)
{
    // If the result is finite, we're fine
    if (OXTS_isfinite(p_result))
    {
        return true;
    }
    
    // Otherwise, if any of the inputs were not finite, we just allow
    // whatever result was obtained to flow through
    if (!OXTS_isfinite(p_left) || !OXTS_isfinite(p_right))
    {
        return true;
    }

    return false;
}

static bool OXTMathCheckUnaryResult(OXTExecContext& ctxt, real64_t p_operand, real64_t p_result)
{
    // If the result is finite, we're fine
    if (OXTS_isfinite(p_result))
    {
        return true;
    }
    
    // Otherwise, if the input not finite, we just allow whatever result was
    // obtained to flow through
    if (!OXTS_isfinite(p_operand))
    {
        return true;
    }
    
    return false;
}

static bool OXTMathCheckNaryResult(OXTExecContext& ctxt, real64_t* p_values, uindex_t p_count, real64_t p_result)
{
    // If the result is finite, we're fine
    if (OXTS_isfinite(p_result))
    {
        return true;
    }
    
    // Otherwise, if any inputs are not finite, we just allow whatever result was
    // obtained to flow through
    for (uindex_t i = 0; i < p_count; i++)
    {
        if (!OXTS_isfinite(p_values[i]))
        {
            return true;
        }
    }
    
    return false;
}

// OXT-Beyond: HyperCard's arithmetic, in a stack whose hyperTalkCompatible
//   is true (OXTExecContext::IsHyperTalkCompatible). HyperCard's numbers
//   were SANE's, which had infinities and NANs: where this engine stops a
//   script because a division by zero, or a number out of a function's
//   domain or range, gave no number (1/0, ln(0), sqrt(-1), 10^400),
//   HyperCard went on with IEEE's result, INF, -INF or a NAN. A NAN made
//   so keeps the code SANE gave it for what made it, which HyperCard
//   showed after it (sqrt(-1) was -NAN(001), ln(-1) NAN(036)):
//   OXTExecContext::ConvertToString shows it so. div and mod by zero
//   stopped a script in HyperCard too ("can't div by zero"), so they
//   still do (kOXTMathHyperTalkRefusesZero).
enum
{
	kOXTMathHyperTalkNoCode = 0,
	kOXTMathHyperTalkSqrt = 1,
	kOXTMathHyperTalkDivide = 4,
	kOXTMathHyperTalkInverseTrig = 34,
	kOXTMathHyperTalkLog = 36,
	kOXTMathHyperTalkPower = 37,
	kOXTMathHyperTalkFinancial = 38,
	// not a code: a zero divisor stops the script, as in HyperCard
	kOXTMathHyperTalkRefusesZero = 256,
};

// Whether p_result, which this engine refuses, is the result in this
//   stack, as it was in HyperCard; if so r_result is the number, with
//   p_code in its payload if it is a NAN (negative for a square root, as
//   SANE's was)
static bool OXTMathHyperTalkResult(OXTExecContext& ctxt, real64_t p_result, int p_code, real64_t& r_result)
{
	if (!ctxt . IsHyperTalkCompatible())
		return false;
	if (OXTS_isnan(p_result) && p_code > kOXTMathHyperTalkNoCode && p_code < 256)
	{
		uint64_t t_bits = 0x7FF8000000000000ULL | (uint64_t)p_code;
		if (p_code == kOXTMathHyperTalkSqrt)
			t_bits |= 0x8000000000000000ULL;
		memcpy(&p_result, &t_bits, sizeof(p_result));
	}
	r_result = p_result;
	return true;
}

static void OXTMathThrowFloatingPointException(OXTExecContext& ctxt, real64_t p_result)
{
    if (OXTS_isnan(p_result))
    {
        ctxt.LegacyThrow(EE_MATH_DOMAIN);
    }
    else
    {
        ctxt.LegacyThrow(EE_MATH_RANGE);
    }
}

template <real64_t (*Func)(real64_t)>
void OXTMathEvalCheckedUnaryFunction(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result, int p_hypertalk_code = kOXTMathHyperTalkNoCode)
{
    real64_t t_result = Func(p_in);
    if (!OXTMathCheckUnaryResult(ctxt, p_in, t_result))
    {
        // OXT-Beyond: HyperCard's result (OXTMathHyperTalkResult)
        if (OXTMathHyperTalkResult(ctxt, t_result, p_hypertalk_code, r_result))
            return;
        OXTMathThrowFloatingPointException(ctxt, t_result);
        return;
    }
    r_result = t_result;
}

template <real64_t (*Func)(real64_t), bool (*CheckDivideByZero)(real64_t)>
void OXTMathEvalCheckedUnaryFunction(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result, int p_hypertalk_code = kOXTMathHyperTalkNoCode)
{
    real64_t t_result = Func(p_in);
    if (!OXTMathCheckUnaryResult(ctxt, p_in, t_result))
    {
        // OXT-Beyond: HyperCard's result (OXTMathHyperTalkResult)
        if (OXTMathHyperTalkResult(ctxt, t_result, p_hypertalk_code, r_result))
            return;
        if (CheckDivideByZero(p_in))
        {
            ctxt.LegacyThrow(EE_MATH_ZERO);
        }
        else
        {
            OXTMathThrowFloatingPointException(ctxt, t_result);
        }
    }
    r_result = t_result;
}

template <real64_t (*Func)(real64_t, real64_t)>
void OXTMathEvalCheckedBinaryFunction(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result, int p_hypertalk_code = kOXTMathHyperTalkNoCode)
{
    real64_t t_result = Func(p_left, p_right);
    if (!OXTMathCheckBinaryResult(ctxt, p_left, p_right, t_result))
    {
        // OXT-Beyond: HyperCard's result (OXTMathHyperTalkResult)
        if (OXTMathHyperTalkResult(ctxt, t_result, p_hypertalk_code, r_result))
            return;
        OXTMathThrowFloatingPointException(ctxt, t_result);
        return;
    }
    r_result = t_result;
}

template <real64_t (*Func)(real64_t, real64_t), bool (*CheckDivideByZero)(real64_t, real64_t)>
void OXTMathEvalCheckedBinaryFunction(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result, int p_hypertalk_code = kOXTMathHyperTalkNoCode)
{
    real64_t t_result = Func(p_left, p_right);
    if (!OXTMathCheckBinaryResult(ctxt, p_left, p_right, t_result))
    {
        // OXT-Beyond: HyperCard's result (OXTMathHyperTalkResult), but for
        //   div and mod by zero
        bool t_zero = CheckDivideByZero(p_left, p_right);
        if (!(t_zero && p_hypertalk_code == kOXTMathHyperTalkRefusesZero)
                && OXTMathHyperTalkResult(ctxt, t_result, p_hypertalk_code, r_result))
            return;
        if (t_zero)
        {
            ctxt.LegacyThrow(EE_MATH_ZERO);
        }
        else
        {
            OXTMathThrowFloatingPointException(ctxt, t_result);
        }
        return;
    }
    r_result = t_result;
}

template <real64_t (*Func)(real64_t*, uindex_t)>
void OXTMathEvalCheckedNaryFunction(OXTExecContext& ctxt, real64_t* p_values, uindex_t p_count, real64_t& r_result)
{
    if (p_count == 0)
    {
        r_result = 0.0;
        return;
    }
    
    real64_t t_result = Func(p_values, p_count);
    if (!OXTMathCheckNaryResult(ctxt, p_values, p_count, t_result))
    {
        // OXT-Beyond: HyperCard's result (OXTMathHyperTalkResult)
        if (OXTMathHyperTalkResult(ctxt, t_result, kOXTMathHyperTalkNoCode, r_result))
            return;
        OXTMathThrowFloatingPointException(ctxt, t_result);
        return;
    }
    r_result = t_result;
}

void OXTMathEvalAcos(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<acos>(ctxt, p_in, r_result, kOXTMathHyperTalkInverseTrig);
}

void OXTMathEvalAsin(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<asin>(ctxt, p_in, r_result, kOXTMathHyperTalkInverseTrig);
}

void OXTMathEvalAtan(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
	OXTMathEvalCheckedUnaryFunction<atan>(ctxt, p_in, r_result);
}

void OXTMathEvalAtan2(OXTExecContext& ctxt, real64_t p_y, real64_t p_x, real64_t& r_result)
{
	OXTMathEvalCheckedBinaryFunction<atan2>(ctxt, p_y, p_x, r_result);
}

void OXTMathEvalCos(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
	OXTMathEvalCheckedUnaryFunction<cos>(ctxt, p_in, r_result);
}

void OXTMathEvalSin(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
	OXTMathEvalCheckedUnaryFunction<sin>(ctxt, p_in, r_result);
}

void OXTMathEvalTan(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
	OXTMathEvalCheckedUnaryFunction<tan>(ctxt, p_in, r_result);
}

//////////

void OXTMathEvalExp(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<exp>(ctxt, p_in, r_result);
}

void OXTMathEvalExp1(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<expm1>(ctxt, p_in, r_result);
}

void OXTMathEvalExp2(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<exp2>(ctxt, p_in, r_result);
}

void OXTMathEvalExp10(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<pow>(ctxt, 10.0, p_in, r_result);
}

//////////

static bool mc_log_check_divide_by_zero(real64_t p_in)
{
    return (p_in == 0);
}

static bool mc_log1_check_divide_by_zero(real64_t p_in)
{
    return (p_in == -1);
}

static real64_t mc_log2(real64_t p_in)
{
#ifdef TARGET_SUBPLATFORM_ANDROID
    return (log(p_in) / log(2.0));
#else
    return log2(p_in);
#endif
}


void OXTMathEvalLn(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<log,mc_log_check_divide_by_zero>(ctxt, p_in, r_result, kOXTMathHyperTalkLog);
}

void OXTMathEvalLn1(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<log1p,mc_log1_check_divide_by_zero>(ctxt, p_in, r_result, kOXTMathHyperTalkLog);
}

void OXTMathEvalLog2(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<mc_log2,mc_log_check_divide_by_zero>(ctxt, p_in, r_result, kOXTMathHyperTalkLog);
}

void OXTMathEvalLog10(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<log10,mc_log_check_divide_by_zero>(ctxt, p_in, r_result, kOXTMathHyperTalkLog);
}

//////////

void OXTMathEvalSqrt(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
    OXTMathEvalCheckedUnaryFunction<sqrt>(ctxt, p_in, r_result, kOXTMathHyperTalkSqrt);
}

////////////////////////////////////////////////////////////////////////////////

static real64_t mc_annuity(real64_t p_rate, real64_t p_periods)
{
    if (p_rate == 0)
        return p_periods;
    return (1.0 - pow(1.0 + p_rate, -p_periods)) / p_rate;
}

static bool mc_annuity_check_divide_by_zero(real64_t p_rate, real64_t p_periods)
{
    return (p_rate == -1 && p_periods > 0);
}

static real64_t mc_compound(real64_t p_rate, real64_t p_periods)
{
    return pow(1.0 + p_rate, p_periods);
}

static bool mc_compound_check_divide_by_zero(real64_t p_rate, real64_t p_periods)
{
    return (p_rate == -1 && p_periods < 0);
}

void OXTMathEvalAnnuity(OXTExecContext& ctxt, real64_t p_rate, real64_t p_periods, real64_t& r_result)
{
	OXTMathEvalCheckedBinaryFunction<mc_annuity,mc_annuity_check_divide_by_zero>(ctxt, p_rate, p_periods, r_result, kOXTMathHyperTalkFinancial);
}

void OXTMathEvalCompound(OXTExecContext& ctxt, real64_t p_rate, real64_t p_periods, real64_t& r_result)
{
	OXTMathEvalCheckedBinaryFunction<mc_compound,mc_compound_check_divide_by_zero>(ctxt, p_rate, p_periods, r_result, kOXTMathHyperTalkFinancial);
}

////////////////////////////////////////////////////////////////////////////////

static real64_t mc_arithmetic_mean(real64_t *p_values, uindex_t p_count)
{
    real64_t t_total = 0.0;
    for (uindex_t i = 0; i < p_count; i++)
    {
        t_total += p_values[i];
    }
    return t_total / p_count;
}

static real64_t mc_geometric_mean(real64_t *p_values, uindex_t p_count)
{
    real64_t t_result = 1.0;
    real64_t t_exponent = 1.0 / p_count;
    for (uindex_t i = 0; i < p_count; i++)
    {
        t_result *= pow(p_values[i], t_exponent);
    }
    
    return t_result;
}

static real64_t mc_harmonic_mean(real64_t *p_values, uindex_t p_count)
{
    real64_t t_total = 0.0;
    for (uindex_t i = 0; i < p_count; i++)
    {
        t_total += 1 / p_values[i];
    }
    return p_count / t_total;
}

int cmp_real64_t(const void* a, const void* b)
{
    real64_t t_a, t_b;
    t_a = *(real64_t*)a;
    t_b = *(real64_t*)b;
    return (t_a > t_b) - (t_a < t_b);
}

static real64_t mc_median(real64_t *p_values, uindex_t p_count)
{
    qsort((void*)p_values, p_count, sizeof(real64_t), cmp_real64_t);
    uindex_t t_index = p_count / 2;
    if (p_count & 1) // odd
        return p_values[t_index];
    else // even, return avg of two nearest-to-centre values
        return (p_values[t_index - 1] + p_values[t_index]) / 2.0;
}

static real64_t mc_min(real64_t *p_values, uindex_t p_count)
{
    real64_t t_result = p_values[0];
    for (uindex_t i = 1; i < p_count; i++)
    {
        if (p_values[i] < t_result)
            t_result = p_values[i];
    }
    return t_result;
}

static real64_t mc_max(real64_t *p_values, uindex_t p_count)
{
    real64_t t_result = p_values[0];
    for (uindex_t i = 1; i < p_count; i++)
    {
        if (p_values[i] > t_result)
            t_result = p_values[i];
    }
    return t_result;
}

static real64_t mc_sum(real64_t *p_values, uindex_t p_count)
{
    real64_t t_total = 0.0;
    for (uindex_t i = 0; i < p_count; i++)
        t_total += p_values[i];
    
    return t_total;
}

void OXTMathEvalArithmeticMean(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedNaryFunction<mc_arithmetic_mean>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalGeometricMean(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedNaryFunction<mc_geometric_mean>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalHarmonicMean(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedNaryFunction<mc_harmonic_mean>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalMedian(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedNaryFunction<mc_median>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalMin(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedNaryFunction<mc_min>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalMax(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedNaryFunction<mc_max>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalSum(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedNaryFunction<mc_sum>(ctxt, p_values, p_count, r_result);
}

////////////////////////////////////////////////////////////////////////////////

void OXTMathEvalRandom(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result)
{
	p_in = floor(p_in + 0.5);
	// MW-2007-07-03: [[ Bug 4506 ]] - Large integers result in negative numbers
	// being generated.
	if (p_in < 1.0 || p_in > DBL_INT_MAX)
	{
		ctxt.LegacyThrow(EE_RANDOM_BADSOURCE);
		return;
	}

	r_result = floor(p_in * OXTrandomnumbers.Next()) + 1;
}

////////////////////////////////////////////////////////////////////////////////

void OXTMathEvalBitwiseAnd(OXTExecContext& ctxt, uinteger_t p_left, uinteger_t p_right, uinteger_t& r_result)
{
	r_result = p_left & p_right;
}

void OXTMathEvalBitwiseNot(OXTExecContext& ctxt, uinteger_t p_right, uinteger_t& r_result)
{
	r_result = ~p_right;
}

void OXTMathEvalBitwiseOr(OXTExecContext& ctxt, uinteger_t p_left, uinteger_t p_right, uinteger_t& r_result)
{
	r_result = p_left | p_right;
}

void OXTMathEvalBitwiseXor(OXTExecContext& ctxt, uinteger_t p_left, uinteger_t p_right, uinteger_t& r_result)
{
	r_result = p_left ^ p_right;
}

////////////////////////////////////////////////////////////////////////////////

static real64_t mc_div(real64_t p_left, real64_t p_right)
{
    real64_t t_result = p_left / p_right;
    if (t_result < 0.0)
        return ceil(t_result);
    else
        return floor(t_result);
}

static bool mc_mod_check_divide_by_zero(real64_t p_left, real64_t p_right)
{
    return (p_right == 0);
}

// fmod, with the usual case of two whole numbers done in integer arithmetic.
// Every whole number up to 2^53 in magnitude converts to an integer exactly,
// and the integer remainder is the value fmod gives: it takes the sign of the
// dividend, including when it is zero.
static real64_t mc_mod(real64_t p_left, real64_t p_right)
{
    if (p_left >= -9007199254740992.0 && p_left <= 9007199254740992.0 &&
        p_right >= -9007199254740992.0 && p_right <= 9007199254740992.0)
    {
        int64_t t_left, t_right;
        t_left = (int64_t)p_left;
        t_right = (int64_t)p_right;
        if (t_right != 0 &&
            (real64_t)t_left == p_left && (real64_t)t_right == p_right)
        {
            int64_t t_remainder;
            t_remainder = t_left % t_right;
            if (t_remainder == 0)
                return copysign(0.0, p_left);
            return (real64_t)t_remainder;
        }
    }
    
    return fmod(p_left, p_right);
}

static bool mc_over_check_divide_by_zero(real64_t p_left, real64_t p_right)
{
    return (p_right == 0);
}

void OXTMathEvalDiv(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<mc_div,mc_over_check_divide_by_zero>(ctxt, p_left, p_right, r_result, kOXTMathHyperTalkRefusesZero);
}

void OXTMathEvalMod(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<mc_mod,mc_mod_check_divide_by_zero>(ctxt, p_left, p_right, r_result, kOXTMathHyperTalkRefusesZero);
}

void OXTMathEvalWrap(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<OXTU_fwrap,mc_mod_check_divide_by_zero>(ctxt, p_left, p_right, r_result, kOXTMathHyperTalkRefusesZero);
}

////////////////////////////////////////////////////////////////////////////////

static real64_t mc_minus(real64_t p_left, real64_t p_right)
{
    return p_left - p_right;
}

static real64_t mc_over(real64_t p_left, real64_t p_right)
{
    return p_left / p_right;
}

static real64_t mc_plus(real64_t p_left, real64_t p_right)
{
    return p_left + p_right;
}

static real64_t mc_multiply(real64_t p_left, real64_t p_right)
{
    return p_left * p_right;
}

static bool mc_pow_check_divide_by_zero(real64_t p_left, real64_t p_right)
{
    return (p_left == 0 && p_right < 0);
}

void OXTMathEvalSubtract(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<mc_minus>(ctxt, p_left, p_right, r_result);
}

void OXTMathEvalOver(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<mc_over,mc_over_check_divide_by_zero>(ctxt, p_left, p_right, r_result, kOXTMathHyperTalkDivide);
}

void OXTMathEvalAdd(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<mc_plus>(ctxt, p_left, p_right, r_result);
}

void OXTMathEvalMultiply(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<mc_multiply>(ctxt, p_left, p_right, r_result);
}

void OXTMathEvalPower(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    OXTMathEvalCheckedBinaryFunction<pow, mc_pow_check_divide_by_zero>(ctxt, p_left, p_right, r_result, kOXTMathHyperTalkPower);
}

//////////

// OXT-Beyond: the compiled tier's arithmetic (exec.h, OXTMathComputeFunctionFor).
//   Both forms of OXTMathEvalCheckedBinaryFunction give Func's result when
//   OXTMathCheckBinaryResult passes it, and throw an error or give
//   HyperCard's answer when it does not. This gives the result in the first
//   case, by the same function and the same check, and returns false in the
//   second, for its caller to go the way that does the rest.
template <real64_t (*Func)(real64_t, real64_t)>
static bool OXTMathComputeChecked(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result)
{
    real64_t t_result = Func(p_left, p_right);
    if (!OXTMathCheckBinaryResult(ctxt, p_left, p_right, t_result))
        return false;
    r_result = t_result;
    return true;
}

// Each OXTMathEval function's Func, as it is above
OXTMathComputeFunction OXTMathComputeFunctionFor(void (*p_eval)(OXTExecContext&, real64_t, real64_t, real64_t&))
{
    if (p_eval == OXTMathEvalAdd)
        return OXTMathComputeChecked<mc_plus>;
    if (p_eval == OXTMathEvalSubtract)
        return OXTMathComputeChecked<mc_minus>;
    if (p_eval == OXTMathEvalMultiply)
        return OXTMathComputeChecked<mc_multiply>;
    if (p_eval == OXTMathEvalOver)
        return OXTMathComputeChecked<mc_over>;
    if (p_eval == OXTMathEvalDiv)
        return OXTMathComputeChecked<mc_div>;
    if (p_eval == OXTMathEvalMod)
        return OXTMathComputeChecked<mc_mod>;
    if (p_eval == OXTMathEvalWrap)
        return OXTMathComputeChecked<OXTU_fwrap>;
    return nil;
}

//////////

void OXTMathArrayApplyOperationWithNumber(OXTExecContext& ctxt, OXTArrayRef p_array, Operators p_op, real64_t p_number, OXTArrayRef& r_result)
{
	OXTAutoArrayRef t_array;
	if (OXTArrayGetCount(p_array) == 0)
	{
		r_result = OXTValueRetain(kOXTEmptyArray);
		return;
	}

	if (!OXTArrayCreateMutable(&t_array))
	{
		ctxt.Throw();
		return;
	}

	OXTNameRef t_key;
	OXTValueRef t_value;
	uintptr_t t_index = 0;

	OXTS_seterrno(0);
	while (OXTArrayIterate(p_array, t_index, t_key, t_value))
	{
		real64_t t_number;
		if (!ctxt.ConvertToReal(t_value, t_number))
		{
			ctxt.Throw();
			return;
		}

		switch (p_op)
		{
		case O_PLUS:
			OXTMathEvalAdd(ctxt, t_number, p_number, t_number);
			break;
		case O_MINUS:
			OXTMathEvalSubtract(ctxt, t_number, p_number, t_number);
			break;
		case O_TIMES:
			OXTMathEvalMultiply(ctxt, t_number, p_number, t_number);
			break;
		case O_DIV:
			OXTMathEvalDiv(ctxt, t_number, p_number, t_number);
			break;
		case O_MOD:
			OXTMathEvalMod(ctxt, t_number, p_number, t_number);
			break;
		case O_WRAP:
			OXTMathEvalWrap(ctxt, t_number, p_number, t_number);
			break;
		case O_OVER:
			OXTMathEvalOver(ctxt, t_number, p_number, t_number);
			break;
		default:
			OXTUnreachable();
			break;
		}
		if (ctxt.HasError())
			return;

		OXTAutoNumberRef t_numberref;
		if (!OXTNumberCreateWithReal(t_number, &t_numberref) ||
			!OXTArrayStoreValue(*t_array, ctxt.GetCaseSensitive(), t_key, *t_numberref))
		{
			ctxt.Throw();
			return;
		}
	}

	if (!OXTArrayCopy(*t_array, r_result))
		ctxt.Throw();
}


void OXTMathArrayApplyOperationWithArray(OXTExecContext& ctxt,
										OXTArrayRef p_left,
										Operators p_op,
										OXTArrayRef p_right,
										Exec_errors p_error,
										OXTArrayRef& r_result)
{
	OXTAutoArrayRef t_array;
	if (OXTArrayGetCount(p_left) == 0)
	{
		r_result = OXTValueRetain(kOXTEmptyArray);
		return;
	}

	if (!OXTArrayMutableCopy(p_left, &t_array))
	{
		ctxt.LegacyThrow(p_error);
		return;
	}

	OXTNameRef t_key;
	OXTValueRef t_value_left, t_value_right;
	uintptr_t t_index = 0;

	OXTS_seterrno(0);
	while (OXTArrayIterate(p_right, t_index, t_key, t_value_right))
	{
		real64_t t_double_left, t_double_right;
		if (!OXTArrayFetchValue(p_left, ctxt.GetCaseSensitive(), t_key, t_value_left) ||
			!ctxt.ConvertToReal(t_value_left, t_double_left) ||
			!ctxt.ConvertToReal(t_value_right, t_double_right))
		{
			ctxt.LegacyThrow(p_error);
			return;
		}

		switch (p_op)
		{
		case O_PLUS:
			OXTMathEvalAdd(ctxt, t_double_left, t_double_right, t_double_left);
			break;
		case O_MINUS:
			OXTMathEvalSubtract(ctxt, t_double_left, t_double_right, t_double_left);
			break;
		case O_TIMES:
			OXTMathEvalMultiply(ctxt, t_double_left, t_double_right, t_double_left);
			break;
		case O_DIV:
			OXTMathEvalDiv(ctxt, t_double_left, t_double_right, t_double_left);
			break;
		case O_MOD:
			OXTMathEvalMod(ctxt, t_double_left, t_double_right, t_double_left);
			break;
		case O_WRAP:
			OXTMathEvalWrap(ctxt, t_double_left, t_double_right, t_double_left);
			break;
		case O_OVER:
			OXTMathEvalOver(ctxt, t_double_left, t_double_right, t_double_left);
			break;
		default:
			OXTUnreachable();
			break;
		}
		if (ctxt.HasError())
			return;

		OXTAutoNumberRef t_number;
		if (!OXTNumberCreateWithReal(t_double_left, &t_number) ||
			!OXTArrayStoreValue(*t_array, ctxt.GetCaseSensitive(), t_key, *t_number))
		{
			ctxt.LegacyThrow(p_error);
			return;
		}
	}

	if (!OXTArrayCopy(*t_array, r_result))
		ctxt.LegacyThrow(p_error);
}

//////////

void OXTMathEvalDivArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithNumber(ctxt, p_array, O_DIV, p_number, r_result);
}

void OXTMathEvalDivArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithArray(ctxt, p_left, O_DIV, p_right, EE_DIVIDE_BADARRAY, r_result);
}

//////////

void OXTMathEvalSubtractNumberFromArray(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithNumber(ctxt, p_array, O_MINUS, p_number, r_result);
}

void OXTMathEvalSubtractArrayFromArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithArray(ctxt, p_left, O_MINUS, p_right, EE_MINUS_BADARRAY, r_result);
}

//////////

void OXTMathEvalModArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithNumber(ctxt, p_array, O_MOD, p_number, r_result);
}

void OXTMathEvalModArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithArray(ctxt, p_left, O_MOD, p_right, EE_TIMES_BADARRAY, r_result);
}

//////////

void OXTMathEvalWrapArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithNumber(ctxt, p_array, O_WRAP, p_number, r_result);
}

void OXTMathEvalWrapArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithArray(ctxt, p_left, O_WRAP, p_right, EE_WRAP_BADARRAY, r_result);
}

//////////

void OXTMathEvalOverArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithNumber(ctxt, p_array, O_OVER, p_number, r_result);
}

void OXTMathEvalOverArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithArray(ctxt, p_left, O_OVER, p_right, EE_OVER_BADARRAY, r_result);
}

//////////

void OXTMathEvalAddNumberToArray(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithNumber(ctxt, p_array, O_PLUS, p_number, r_result);
}

void OXTMathEvalAddArrayToArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithArray(ctxt, p_left, O_PLUS, p_right, EE_ADD_BADARRAY, r_result);
}

//////////

void OXTMathEvalMultiplyArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithNumber(ctxt, p_array, O_TIMES, p_number, r_result);
}

void OXTMathEvalMultiplyArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result)
{
	OXTMathArrayApplyOperationWithArray(ctxt, p_left, O_TIMES, p_right, EE_MULTIPLY_BADARRAY, r_result);
}

////////////////////////////////////////////////////////////////////////////////

void OXTMathEvalIsAnInteger(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTAutoNumberRef t_number;
	if (!OXTValueIsEmpty(p_value) && ctxt.ConvertToNumber(p_value, &t_number))
	{
		if (OXTNumberIsInteger(*t_number))
			r_result = true;
		else
		{
			real64_t t_double;
			t_double = OXTNumberFetchAsReal(*t_number);
			r_result = t_double == floor(t_double);
		}
	}
	else
		r_result = false;
}

void OXTMathEvalIsNotAnInteger(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTMathEvalIsAnInteger(ctxt, p_value, r_result);
	r_result = !r_result;
}

void OXTMathEvalIsANumber(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTAutoNumberRef t_number;
	r_result = !OXTValueIsEmpty(p_value) && ctxt.ConvertToNumber(p_value, &t_number);
}

void OXTMathEvalIsNotANumber(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTMathEvalIsANumber(ctxt, p_value, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////

void OXTMathGetRandomSeed(OXTExecContext& ctxt, integer_t& r_value)
{
	r_value = OXTrandomnumbers.GetSeed();
}

void OXTMathSetRandomSeed(OXTExecContext& ctxt, integer_t p_value)
{
	OXTrandomnumbers.SetSeed(p_value);
}

////////////////////////////////////////////////////////////////////////////////

static real64_t OXTMathEvaluateStatsFunction(Functions p_func, real64_t *p_values, uindex_t p_count)
{
    if ((p_func == F_SMP_STD_DEV || p_func == F_SMP_VARIANCE)
        && p_count == 1)
    {
        return 0;
    }
    
    real64_t t_mean = mc_arithmetic_mean(p_values, p_count);
    
    real64_t t_result = 0.0;
    for (uindex_t i = 0; i < p_count; i++)
    {
        real64_t t_value = p_values[i] - t_mean;
        switch (p_func)
        {
                // JS-2013-06-19: [[ StatsFunctions ]] Support for 'averageDeviation'
            case F_AVG_DEV:
                // IM-2014-02-28: [[ Bug 11778 ]] Make sure we're using the floating-point version of 'abs'
                t_result += fabs(t_value);
                break;
                // JS-2013-06-19: [[ StatsFunctions ]] Support for 'populationStdDev', 'populationVariance', 'sampleStdDev' (was stdDev), 'sampleVariance'
            case F_POP_STD_DEV:
            case F_POP_VARIANCE:
            case F_SMP_STD_DEV:
            case F_SMP_VARIANCE:
                t_result += t_value * t_value;
                break;
            default:
                OXTUnreachableReturn(0.0);
                break;
        }
    }
    
    switch (p_func)
    {
            // JS-2013-06-19: [[ StatsFunctions ]] Support for averageDeviation
        case F_AVG_DEV:
            t_result /= p_count;
            break;
            // JS-2013-06-19: [[ StatsFunctions ]] Support for populationStandardDeviation
        case F_POP_STD_DEV:
            t_result = sqrt(t_result/p_count);
            break;
            // JS-2013-06-19: [[ StatsFunctions ]] Support for populationVariance
        case F_POP_VARIANCE:
            t_result /= p_count;
            break;
            // JS-2013-06-19: [[ StatsFunctions ]] Support for sampleStandardDeviation (was stdDev)
        case F_SMP_STD_DEV:
            t_result = sqrt(t_result/(p_count - 1));
            break;
            // JS-2013-06-19: [[ StatsFunctions ]] Support for sampleVariance
        case F_SMP_VARIANCE:
            t_result /= p_count - 1;
            break;
        default:
            OXTUnreachableReturn(0.0);
            break;
    }
    return t_result;
}

template <Functions Function>
void OXTMathEvalCheckedStatsFunction(OXTExecContext& ctxt, real64_t* p_values, uindex_t p_count, real64_t& r_result)
{
    if (p_count == 0)
    {
        r_result = 0.0;
        return;
    }
    
    real64_t t_result = OXTMathEvaluateStatsFunction(Function, p_values, p_count);
    if (!OXTMathCheckNaryResult(ctxt, p_values, p_count, t_result))
    {
        // OXT-Beyond: HyperCard's result (OXTMathHyperTalkResult)
        if (OXTMathHyperTalkResult(ctxt, t_result, kOXTMathHyperTalkNoCode, r_result))
            return;
        OXTMathThrowFloatingPointException(ctxt, t_result);
        return;
    }
    r_result = t_result;
}

// IM-2012-08-16: Note: this computes the sample standard deviation rather than
// the population standard deviation, hence the division by n - 1 rather than n.
void OXTMathEvalSampleStdDev(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedStatsFunction<F_SMP_STD_DEV>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalAverageDeviation(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedStatsFunction<F_AVG_DEV>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalPopulationStdDev(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedStatsFunction<F_POP_STD_DEV>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalPopulationVariance(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedStatsFunction<F_POP_VARIANCE>(ctxt, p_values, p_count, r_result);
}

void OXTMathEvalSampleVariance(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result)
{
    OXTMathEvalCheckedStatsFunction<F_SMP_VARIANCE>(ctxt, p_values, p_count, r_result);
}
