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

#ifndef __OXT_EXEC_LOGIC__
#define __OXT_EXEC_LOGIC__

// Comparing, and what is joined with and, or and not.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTLogicEvalIsEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result);
void OXTLogicEvalIsNotEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result);
void OXTLogicEvalIsGreaterThan(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result);
void OXTLogicEvalIsGreaterThanOrEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result);
void OXTLogicEvalIsLessThan(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result);
void OXTLogicEvalIsLessThanOrEqualTo(OXTExecContext& ctxt, OXTValueRef p_left, OXTValueRef p_right, bool& r_result);

// The comparisons above as they apply when both sides are numbers.
bool OXTLogicIsNumberEqualTo(real64_t p_left, real64_t p_right);
bool OXTLogicIsNumberNotEqualTo(real64_t p_left, real64_t p_right);
bool OXTLogicIsNumberGreaterThan(real64_t p_left, real64_t p_right);
bool OXTLogicIsNumberGreaterThanOrEqualTo(real64_t p_left, real64_t p_right);
bool OXTLogicIsNumberLessThan(real64_t p_left, real64_t p_right);
bool OXTLogicIsNumberLessThanOrEqualTo(real64_t p_left, real64_t p_right);

void OXTLogicEvalAnd(OXTExecContext& ctxt, bool p_a, bool p_b, bool& r_result);
void OXTLogicEvalOr(OXTExecContext& ctxt, bool p_a, bool p_b, bool& r_result);
void OXTLogicEvalNot(OXTExecContext& ctxt, bool p_bool, bool& r_result);

void OXTLogicEvalIsABoolean(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTLogicEvalIsNotABoolean(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);

// Whether a value can be read as a color, a point or a rectangle
void OXTGraphicsEvalIsAColor(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTGraphicsEvalIsNotAColor(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTGraphicsEvalIsAPoint(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTGraphicsEvalIsNotAPoint(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTGraphicsEvalIsARectangle(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTGraphicsEvalIsNotARectangle(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);

void OXTGraphicsEvalIsWithin(OXTExecContext& ctxt, OXTPoint point, OXTRectangle rectangle, bool& r_result);
void OXTGraphicsEvalIsNotWithin(OXTExecContext& ctxt, OXTPoint point, OXTRectangle rectangle, bool& r_result);

// Whether a value is one of these as it is, before anything is read into it ("is strictly")
void OXTEngineEvalIsStrictlyNothing(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsNotStrictlyNothing(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsStrictlyABoolean(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsNotStrictlyABoolean(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsStrictlyAnInteger(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsNotStrictlyAnInteger(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsStrictlyAReal(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsNotStrictlyAReal(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsStrictlyAString(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsNotStrictlyAString(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsStrictlyABinaryString(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsNotStrictlyABinaryString(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsStrictlyAnArray(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);
void OXTEngineEvalIsNotStrictlyAnArray(OXTExecContext& ctxt, OXTValueRef value, bool& r_result);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_LOGIC__
