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

#include "exec-logic.h"

////////////////////////////////////////////////////////////////////////////////

// Two numbers are equal if they are the same, or differ by less than
// OXT_EPSILON relative to the smaller of them.
static inline bool OXTLogicNumbersAreEqual(real64_t p_left, real64_t p_right)
{
    if (p_left == p_right)
        return true;
    
    real64_t t_dleft, t_dright;
    t_dleft = fabs(p_left);
    t_dright = fabs(p_right);
    
    real64_t t_min;
    t_min = OXTMin(t_dleft, t_dright);
    
    if (t_min < OXT_EPSILON)
        return fabs(p_left - p_right) < OXT_EPSILON;
    
    return fabs(p_left - p_right) / t_min < OXT_EPSILON;
}

// Order two numbers, treating them as the same if they are equal in the
// sense above.
static inline compare_t OXTLogicCompareNumbers(real64_t p_left, real64_t p_right)
{
    if (OXTLogicNumbersAreEqual(p_left, p_right))
        return 0;
    
    return p_left < p_right ? -1 : 1;
}

bool OXTLogicIsNumberEqualTo(real64_t p_left, real64_t p_right)
{
    return OXTLogicNumbersAreEqual(p_left, p_right);
}

bool OXTLogicIsNumberNotEqualTo(real64_t p_left, real64_t p_right)
{
    return !OXTLogicNumbersAreEqual(p_left, p_right);
}

bool OXTLogicIsNumberGreaterThan(real64_t p_left, real64_t p_right)
{
    return OXTLogicCompareNumbers(p_left, p_right) > 0;
}

bool OXTLogicIsNumberGreaterThanOrEqualTo(real64_t p_left, real64_t p_right)
{
    return OXTLogicCompareNumbers(p_left, p_right) >= 0;
}

bool OXTLogicIsNumberLessThan(real64_t p_left, real64_t p_right)
{
    return OXTLogicCompareNumbers(p_left, p_right) < 0;
}

bool OXTLogicIsNumberLessThanOrEqualTo(real64_t p_left, real64_t p_right)
{
    return OXTLogicCompareNumbers(p_left, p_right) <= 0;
}

static bool OXTLogicIsEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result);

static bool OXTLogicIsFilledArray(OXTValueRef p_value)
{
	return OXTValueGetTypeCode(p_value) == kOXTValueTypeCodeArray && !OXTArrayIsEmpty((OXTArrayRef)p_value);
}

// OXT-Beyond: Arrays in two arrays are compared after them, not while they are: arrays in each
//   other can be more than fit on the stack one in the other.
static bool OXTLogicArraysAreEqual(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, bool& r_result)
{
	struct Pair
	{
		OXTArrayRef left;
		OXTArrayRef right;
	};
	OXTAutoArray<Pair> t_nested;

	Pair t_pair = {p_left, p_right};
	do
	{
		if (OXTArrayGetCount(t_pair . left) != OXTArrayGetCount(t_pair . right))
		{
			r_result = false;
			return true;
		}

		OXTNameRef t_key;
		OXTValueRef t_value;
		uintptr_t t_iterator;
		t_iterator = 0;
		while(OXTArrayIterate(t_pair . left, t_iterator, t_key, t_value))
		{
			bool t_result;
			t_result = false;

			OXTValueRef t_other_value;
			if (OXTArrayFetchValue(t_pair . right, ctxt . GetCaseSensitive(), t_key, t_other_value))
			{
				if (t_value != t_other_value && OXTLogicIsFilledArray(t_value) && OXTLogicIsFilledArray(t_other_value))
				{
					Pair t_other_pair = {(OXTArrayRef)t_value, (OXTArrayRef)t_other_value};
					if (!t_nested . Push(t_other_pair))
						return false;
					continue;
				}

				if (!OXTLogicIsEqualTo(ctxt, t_value, t_other_value, t_result))
					t_result = false;
			}

			if (!t_result)
			{
				r_result = false;
				return true;
			}
		}
	}
	while(t_nested . Pop(t_pair));

	r_result = true;
	return true;
}

static bool OXTLogicIsEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result)
{    
	// If the two value ptrs are the same, we are done.
	if (p_left == p_right)
	{
		r_result = true;
		return true;
	}
    
	bool t_left_array, t_right_array;
	t_left_array = OXTLogicIsFilledArray(p_left);
	t_right_array = OXTLogicIsFilledArray(p_right);
	
	// MW-2012-12-11: [[ ArrayComp ]] If both are arrays and non-empty then
	//   compare as arrays; otherwise if either is an array they become empty
	//   in string context and as such are less (or more) than whatever the
	//   otherside has.
	if (t_left_array != t_right_array)
	{
		r_result = false;
		return true;
	}
	
	// If both are arrays, then compare them as that.
	if (t_left_array)
	{
		return OXTLogicArraysAreEqual(ctxt, (OXTArrayRef)p_left, (OXTArrayRef)p_right, r_result);
	}
    
	// MW-2014-01-28: Only compare as numbers if both values are non-empty.
	bool t_left_is_empty, t_right_is_empty;
	t_left_is_empty = OXTValueIsEmpty(p_left);
	t_right_is_empty = OXTValueIsEmpty(p_right);
    
    bool t_left_converted;
    real64_t t_left_num;
    if (p_left == kOXTNull || !t_left_is_empty)
    {
        if (!ctxt . TryToConvertToReal(p_left, t_left_converted, t_left_num))
            return false;
    }
    else
        t_left_converted = false;
    
    bool t_right_converted;
    real64_t t_right_num;
    if (p_right == kOXTNull || !t_right_is_empty)
    {
        if (!ctxt . TryToConvertToReal(p_right, t_right_converted, t_right_num))
            return false;
    }
    else
        t_right_converted = false;

    // OXT-Beyond: in a stack whose hyperTalkCompatible is true, a NAN is
    //   compared as text, as HyperCard compared it, so that x is
    //   "NAN(037)" is true when x is the NAN that (-8)^(1/3) gives there
    //   (exec-math.cpp, OXTMathHyperTalkResult). As a number, a NAN is
    //   equal to nothing, itself included.
    if (t_left_converted && t_right_converted &&
            (OXTS_isnan(t_left_num) || OXTS_isnan(t_right_num)) &&
            ctxt . IsHyperTalkCompatible())
        t_left_converted = t_right_converted = false;

    if (t_left_converted && t_right_converted)
    {
        r_result = OXTLogicNumbersAreEqual(t_left_num, t_right_num);
        return true;
    }
    
    // AL-2014-06-12: [[ Bug 12195 ]] If one is empty and the other not,
    //  by the time we're here, then we don't have equality.
    if (t_left_is_empty != t_right_is_empty)
    {
        r_result = false;
        return true;
    }
    
    // AL-2014-06-12: [[ Bug 12195 ]] If left and right are data, compare as data
    if (OXTValueGetTypeCode(p_left) == kOXTValueTypeCodeData &&
        OXTValueGetTypeCode(p_right) == kOXTValueTypeCodeData)
    {
        r_result = OXTDataIsEqualTo((OXTDataRef)p_left, (OXTDataRef)p_right);
        return true;
    }
    
	// Otherwise, convert both to strings and compare.
	OXTAutoStringRef t_left_str, t_right_str;
	if (ctxt . ForceToString(p_left, &t_left_str) &&
		ctxt . ForceToString(p_right, &t_right_str))
	{
		r_result = OXTStringIsEqualTo(*t_left_str, *t_right_str, ctxt . GetStringComparisonType());
		return true;
	}

	return false;
}

static bool OXTLogicCompareTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, compare_t& r_result)
{
	// If both can be numbers, then compare them as that.
	bool t_left_converted, t_right_converted;
	real64_t t_left_num, t_right_num;
	if (!ctxt . TryToConvertToReal(p_left, t_left_converted, t_left_num) ||
		!ctxt . TryToConvertToReal(p_right, t_right_converted, t_right_num))
		return false;
		
	if (t_left_converted && t_right_converted)
	{
		r_result = OXTLogicCompareNumbers(t_left_num, t_right_num);
		return true;
	}

	// Otherwise, convert both to strings and compare.
	OXTAutoStringRef t_left_str, t_right_str;
	if (ctxt . ForceToString(p_left, &t_left_str) &&
		ctxt . ForceToString(p_right, &t_right_str))
	{
		r_result = OXTStringCompareTo(*t_left_str, *t_right_str, ctxt . GetStringComparisonType());
		return true;
	}

	return false;
}

void OXTLogicEvalIsEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result)
{
	if (OXTLogicIsEqualTo(ctxt, p_left, p_right, r_result))
		return;

	ctxt . Throw();
}

void OXTLogicEvalIsNotEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result)
{
	if (OXTLogicIsEqualTo(ctxt, p_left, p_right, r_result))
	{
		r_result = !r_result;
		return;
	}

	ctxt . Throw();
}

void OXTLogicEvalIsGreaterThan(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result)
{
	compare_t t_order;
	if (OXTLogicCompareTo(ctxt, p_left, p_right, t_order))
	{
		r_result = t_order > 0;
		return;
	}

	ctxt . Throw();
}

void OXTLogicEvalIsGreaterThanOrEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result)
{
	compare_t t_order;
	if (OXTLogicCompareTo(ctxt, p_left, p_right, t_order))
	{
		r_result = t_order >= 0;
		return;
	}

	ctxt . Throw();
}

void OXTLogicEvalIsLessThan(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result)
{
	compare_t t_order;
	if (OXTLogicCompareTo(ctxt, p_left, p_right, t_order))
	{
		r_result = t_order < 0;
		return;
	}

	ctxt . Throw();
}

void OXTLogicEvalIsLessThanOrEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result)
{
	compare_t t_order;
	if (OXTLogicCompareTo(ctxt, p_left, p_right, t_order))
	{
		r_result = t_order <= 0;
		return;
	}

	ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////

void OXTLogicEvalAnd(OXTExecContext& ctxt, bool p_a, bool p_b, bool& r_result)
{
	r_result = p_a && p_b;
}

void OXTLogicEvalOr(OXTExecContext& ctxt, bool p_a, bool p_b, bool& r_result)
{
	r_result = p_a || p_b;
}

void OXTLogicEvalNot(OXTExecContext& ctxt, bool p_bool, bool& r_result)
{
	r_result = !p_bool;
}

////////////////////////////////////////////////////////////////////////////////

void OXTLogicEvalIsABoolean(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTAutoBooleanRef t_boolean;
	r_result = ctxt.ConvertToBoolean(p_value, &t_boolean);
}

void OXTLogicEvalIsNotABoolean(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTLogicEvalIsABoolean(ctxt, p_value, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////

void OXTGraphicsEvalIsAColor(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTColor t_color;
	if (ctxt . TryToConvertToLegacyColor(p_value, r_result, t_color))
		return;
		
	ctxt . Throw();
	
	/*OXTAutoStringRef t_string;
	OXTColor t_color;
	r_result = ctxt.ConvertToString(p_value, &t_string) && OXTStringGetLength(*t_string) > 0 &&
		OXTscreen->parsecolor(*t_string, t_color);*/
}

void OXTGraphicsEvalIsNotAColor(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTGraphicsEvalIsAColor(ctxt, p_value, r_result);
	r_result = !r_result;
}

void OXTGraphicsEvalIsAPoint(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTPoint t_point;
	if (ctxt . TryToConvertToLegacyPoint(p_value, r_result, t_point))
		return;
		
	ctxt . Throw();
	
	/*OXTAutoStringRef t_string;
	int16_t t_int16;
	r_result = ctxt.ConvertToString(p_value, &t_string) && OXTU_stoi2x2(*t_string, t_int16, t_int16);*/
}

void OXTGraphicsEvalIsNotAPoint(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTGraphicsEvalIsAPoint(ctxt, p_value, r_result);
	r_result = !r_result;
}

void OXTGraphicsEvalIsARectangle(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTRectangle t_rectangle;
	if (ctxt . TryToConvertToLegacyRectangle(p_value, r_result, t_rectangle))
		return;
		
	ctxt . Throw();

	/*OXTAutoStringRef t_string;
	int16_t t_int16;
	r_result = ctxt.ConvertToString(p_value, &t_string) && OXTU_stoi2x4(*t_string, t_int16, t_int16, t_int16, t_int16);*/
}

void OXTGraphicsEvalIsNotARectangle(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result)
{
	OXTGraphicsEvalIsARectangle(ctxt, p_value, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////

void OXTGraphicsEvalIsWithin(OXTExecContext& ctxt, OXTPoint p_point, OXTRectangle p_rect, bool& r_result)
{
	r_result = p_point . x >= p_rect . x && p_point . x < p_rect . x + p_rect . width &&
		p_point . y >= p_rect . y && p_point . y < p_rect . y + p_rect . height;
}

void OXTGraphicsEvalIsNotWithin(OXTExecContext& ctxt, OXTPoint p_point, OXTRectangle p_rect, bool& r_result)
{
	OXTGraphicsEvalIsWithin(ctxt, p_point, p_rect, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////

void OXTEngineEvalIsStrictlyNothing(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) == kOXTValueTypeCodeNull;
}

void OXTEngineEvalIsNotStrictlyNothing(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) != kOXTValueTypeCodeNull;
}

void OXTEngineEvalIsStrictlyABoolean(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) == kOXTValueTypeCodeBoolean;
}

void OXTEngineEvalIsNotStrictlyABoolean(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) != kOXTValueTypeCodeBoolean;
}

void OXTEngineEvalIsStrictlyAnInteger(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) == kOXTValueTypeCodeNumber &&
                OXTNumberIsInteger((OXTNumberRef)value);
}

void OXTEngineEvalIsNotStrictlyAnInteger(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = !(OXTValueGetTypeCode(value) == kOXTValueTypeCodeNumber &&
                 OXTNumberIsInteger((OXTNumberRef)value));
}

void OXTEngineEvalIsStrictlyAReal(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) == kOXTValueTypeCodeNumber &&
                OXTNumberIsReal((OXTNumberRef)value);
}

void OXTEngineEvalIsNotStrictlyAReal(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = !(OXTValueGetTypeCode(value) == kOXTValueTypeCodeNumber &&
                 OXTNumberIsReal((OXTNumberRef)value));
}

void OXTEngineEvalIsStrictlyAString(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) == kOXTValueTypeCodeString ||
                OXTValueGetTypeCode(value) == kOXTValueTypeCodeName;
}

void OXTEngineEvalIsNotStrictlyAString(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = !(OXTValueGetTypeCode(value) == kOXTValueTypeCodeString ||
                 OXTValueGetTypeCode(value) == kOXTValueTypeCodeName);
}

void OXTEngineEvalIsStrictlyABinaryString(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) == kOXTValueTypeCodeData;
}

void OXTEngineEvalIsNotStrictlyABinaryString(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) != kOXTValueTypeCodeData;
}

void OXTEngineEvalIsStrictlyAnArray(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) == kOXTValueTypeCodeArray;
}

void OXTEngineEvalIsNotStrictlyAnArray(OXTExecContext& ctxt, OXTValueRef value, bool& r_result)
{
    r_result = OXTValueGetTypeCode(value) != kOXTValueTypeCodeArray;
}

////////////////////////////////////////////////////////////////////////////////
