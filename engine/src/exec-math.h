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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_MATH__
#define __OXT_EXEC_MATH__

// Numbers.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTMathEvalBaseConvert(OXTExecContext& ctxt, OXTStringRef p_source, integer_t p_source_base, integer_t p_dest_base, OXTStringRef& r_result);

void OXTMathEvalAbs(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalRoundToPrecision(OXTExecContext& ctxt, real64_t p_number, real64_t p_precision, real64_t& r_result);
void OXTMathEvalRound(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result);
void OXTMathEvalStatRoundToPrecision(OXTExecContext& ctxt, real64_t p_number, real64_t p_precision, real64_t& r_result);
void OXTMathEvalStatRound(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result);
void OXTMathEvalTrunc(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result);
void OXTMathEvalFloor(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result);
void OXTMathEvalCeil(OXTExecContext& ctxt, real64_t p_number, real64_t& r_result);

void OXTMathEvalAcos(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalAsin(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalAtan(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalAtan2(OXTExecContext& ctxt, real64_t p_y, real64_t p_x, real64_t& r_result);
void OXTMathEvalCos(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalSin(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalTan(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);

void OXTMathEvalExp(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalExp1(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalExp2(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalExp10(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalLn(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalLn1(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalLog2(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalLog10(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);
void OXTMathEvalSqrt(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);

void OXTMathEvalAnnuity(OXTExecContext& ctxt, real64_t p_rate, real64_t p_periods, real64_t& r_result);
void OXTMathEvalCompound(OXTExecContext& ctxt, real64_t p_rate, real64_t p_periods, real64_t& r_result);

void OXTMathEvalArithmeticMean(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalMedian(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalMin(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalMax(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalSampleStdDev(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalSum(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);

void OXTMathEvalAverageDeviation(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalGeometricMean(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalHarmonicMean(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalPopulationStdDev(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalPopulationVariance(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);
void OXTMathEvalSampleVariance(OXTExecContext& ctxt, real64_t *p_values, uindex_t p_count, real64_t& r_result);

void OXTMathEvalRandom(OXTExecContext& ctxt, real64_t p_in, real64_t& r_result);

void OXTMathEvalBitwiseAnd(OXTExecContext& ctxt, uinteger_t p_left, uinteger_t p_right, uinteger_t& r_result);
void OXTMathEvalBitwiseNot(OXTExecContext& ctxt, uinteger_t p_right, uinteger_t& r_result);
void OXTMathEvalBitwiseOr(OXTExecContext& ctxt, uinteger_t p_left, uinteger_t p_right, uinteger_t& r_result);
void OXTMathEvalBitwiseXor(OXTExecContext& ctxt, uinteger_t p_left, uinteger_t p_right, uinteger_t& r_result);

void OXTMathEvalDiv(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);
void OXTMathEvalDivArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result);
void OXTMathEvalDivArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result);
void OXTMathEvalSubtract(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);
void OXTMathEvalSubtractNumberFromArray(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result);
void OXTMathEvalSubtractArrayFromArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result);
void OXTMathEvalMod(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);
void OXTMathEvalModArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result);
void OXTMathEvalModArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result);
void OXTMathEvalWrap(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);
void OXTMathEvalWrapArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result);
void OXTMathEvalWrapArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result);
void OXTMathEvalOver(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);
void OXTMathEvalOverArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result);
void OXTMathEvalOverArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result);
void OXTMathEvalAdd(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);
void OXTMathEvalAddNumberToArray(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result);
void OXTMathEvalAddArrayToArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result);
void OXTMathEvalMultiply(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);
void OXTMathEvalMultiplyArrayByNumber(OXTExecContext& ctxt, OXTArrayRef p_array, real64_t p_number, OXTArrayRef& r_result);
void OXTMathEvalMultiplyArrayByArray(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result);

void OXTMathEvalPower(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);

// OXT-Beyond: the compiled tier's arithmetic (exec-math.cpp, operator.cpp,
//   OXT_COMPILE). The function that gives the number p_eval gives, one of
//   OXTMathEvalAdd, Subtract, Multiply, Over, Div, Mod and Wrap, when p_eval
//   gives it with no error and not as HyperCard's answer, and that returns
//   false, throwing nothing, where p_eval would do either; nil for any
//   other p_eval
typedef bool (*OXTMathComputeFunction)(OXTExecContext& ctxt, real64_t p_left, real64_t p_right, real64_t& r_result);
OXTMathComputeFunction OXTMathComputeFunctionFor(void (*p_eval)(OXTExecContext&, real64_t, real64_t, real64_t&));

void OXTMathEvalIsAnInteger(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTMathEvalIsNotAnInteger(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTMathEvalIsANumber(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTMathEvalIsNotANumber(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);

void OXTMathGetRandomSeed(OXTExecContext& ctxt, integer_t& r_value);
void OXTMathSetRandomSeed(OXTExecContext& ctxt, integer_t p_value);
                            
#define OXTMathExecAddNumberToNumber(ctxt, a, b, r) OXTMathEvalAdd(ctxt, a, b, r)
#define OXTMathExecAddNumberToArray(ctxt, a, b, r) OXTMathEvalAddNumberToArray(ctxt, b, a, r)
#define OXTMathExecAddArrayToArray(ctxt, a, b, r) OXTMathEvalAddArrayToArray(ctxt, a, b, r)
#define OXTMathExecSubtractNumberFromNumber(ctxt, a, b, r) OXTMathEvalSubtract(ctxt, b, a, r)
#define OXTMathExecSubtractNumberFromArray(ctxt, a, b, r) OXTMathEvalSubtractNumberFromArray(ctxt, b, a, r)
#define OXTMathExecSubtractArrayFromArray(ctxt, a, b, r) OXTMathEvalSubtractArrayFromArray(ctxt, b, a, r)
#define OXTMathExecDivideNumberByNumber(ctxt, a, b, r) OXTMathEvalOver(ctxt, a, b, r)
#define OXTMathExecDivideArrayByNumber(ctxt, a, b, r) OXTMathEvalOverArrayByNumber(ctxt, a, b, r)
#define OXTMathExecDivideArrayByArray(ctxt, a, b, r) OXTMathEvalOverArrayByArray(ctxt, a, b, r)
#define OXTMathExecMultiplyNumberByNumber(ctxt, a, b, r) OXTMathEvalMultiply(ctxt, a, b, r)
#define OXTMathExecMultiplyArrayByNumber(ctxt, a, b, r) OXTMathEvalMultiplyArrayByNumber(ctxt, a, b, r)
#define OXTMathExecMultiplyArrayByArray(ctxt, a, b, r) OXTMathEvalMultiplyArrayByArray(ctxt, a, b, r)

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_MATH__
