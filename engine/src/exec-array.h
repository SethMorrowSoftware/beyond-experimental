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

#ifndef __OXT_EXEC_ARRAY__
#define __OXT_EXEC_ARRAY__

// Arrays: their keys, split and combine, union and intersect.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTArraysEvalKeys(OXTExecContext& ctxt, OXTArrayRef p_array, OXTStringRef& r_string);
void OXTArraysEvalExtents(OXTExecContext& ctxt, OXTArrayRef p_array, OXTStringRef& r_string);
void OXTArraysExecCombine(OXTExecContext& ctxt, OXTArrayRef p_array, OXTStringRef p_element_delimiter, OXTStringRef p_key_delimiter, OXTStringRef& r_string);
// SN-2014-09-01: [[ Bug 13297 ]] Combining by column deserves its own function as it is too
// different from combining by row
void OXTArraysExecCombineByRow(OXTExecContext& ctxt, OXTArrayRef p_array, OXTStringRef &r_string);
void OXTArraysExecCombineByColumn(OXTExecContext& ctxt, OXTArrayRef p_array, OXTStringRef& r_string);
void OXTArraysExecCombineAsSet(OXTExecContext& ctxt, OXTArrayRef p_array, OXTStringRef p_element_delimiter, OXTStringRef& r_string);
void OXTArraysExecSplit(OXTExecContext& ctxt, OXTStringRef p_string, OXTStringRef p_element_delimiter, OXTStringRef p_key_delimiter, OXTArrayRef& r_array);
void OXTArraysExecSplitByColumn(OXTExecContext& ctxt, OXTStringRef p_string, OXTArrayRef& r_array);
void OXTArraysExecSplitAsSet(OXTExecContext& ctxt, OXTStringRef p_string, OXTStringRef p_element_delimiter, OXTArrayRef& r_array);
void OXTArraysExecUnion(OXTExecContext& ctxt, OXTValueRef p_dst, OXTValueRef p_src, OXTValueRef& r_result);
void OXTArraysExecUnionRecursively(OXTExecContext& ctxt, OXTValueRef p_dst, OXTValueRef p_src, OXTValueRef& r_result);
void OXTArraysExecIntersect(OXTExecContext& ctxt, OXTValueRef p_dst, OXTValueRef p_src, OXTValueRef& r_result);
void OXTArraysExecIntersectRecursively(OXTExecContext& ctxt, OXTValueRef p_dst, OXTValueRef p_src, OXTValueRef& r_result);
void OXTArraysExecDifference(OXTExecContext& ctxt, OXTValueRef p_dst, OXTValueRef p_src, OXTValueRef& r_result);
void OXTArraysExecSymmetricDifference(OXTExecContext& ctxt, OXTValueRef p_dst, OXTValueRef p_src, OXTValueRef& r_result);
void OXTArraysEvalMatrixMultiply(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, OXTArrayRef& r_result);
void OXTArraysEvalTransposeMatrix(OXTExecContext& ctxt, OXTArrayRef p_matrix, OXTArrayRef& r_result);
void OXTArraysEvalVectorDotProduct(OXTExecContext& ctxt, OXTArrayRef p_left, OXTArrayRef p_right, double& r_result);

void OXTArraysEvalIsAnArray(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTArraysEvalIsNotAnArray(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
// OXT-Beyond: LiveCode 11's sequences and dictionaries (OXTArrayKindMark)
void OXTArraysEvalIsASequence(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTArraysEvalIsADictionary(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTArraysEvalIsANumericSequence(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTArraysEvalIsStrictlyASequence(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTArraysEvalIsStrictlyADictionary(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTArraysEvalIsAmongTheKeysOf(OXTExecContext& ctxt, OXTNameRef p_key, OXTArrayRef p_array, bool& r_result);
void OXTArraysEvalIsNotAmongTheKeysOf(OXTExecContext& ctxt, OXTNameRef p_key, OXTArrayRef p_array, bool& r_result);

void OXTArraysExecFilterWildcard(OXTExecContext& ctxt, OXTArrayRef p_source, OXTStringRef p_pattern, bool p_without, bool p_lines, OXTArrayRef &r_result);
void OXTArraysExecFilterRegex(OXTExecContext& ctxt, OXTArrayRef p_source, OXTStringRef p_pattern, bool p_without, bool p_lines, OXTArrayRef &r_result);
void OXTArraysExecFilterExpression(OXTExecContext& ctxt, OXTArrayRef p_source, OXTExpression* p_expression, bool p_without, bool p_lines, OXTArrayRef &r_result);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_ARRAY__
