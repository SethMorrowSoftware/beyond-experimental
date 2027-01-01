/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "keywords.h"
#include "operator.h"
#include "valuefuncs.h"

#include "newobj.h"

////////////////////////////////////////////////////////////////////////////////

// What the language makes itself, because it is all the language's own (newobj.h). nil: it is
// not, so that the rest of the engine is asked

static OXTStatement *NewStatementOfLanguage(int2 which)
{
	switch (which)
	{
	case S_BREAK:
		return new OXTBreak;
	case S_CONSTANT:
		return new OXTLocalConstant;
	case S_EXIT:
		return new OXTExit;
	case S_GET:
		return new OXTGet;
	case S_GLOBAL:
		return new OXTGlobal;
	case S_IF:
		return new OXTIf;
	case S_LOCAL:
		return new OXTLocalVariable;
	case S_NEXT:
		return new OXTNext;
	case S_PASS:
		return new OXTPass;
	case S_REPEAT:
		return new OXTRepeat;
	case S_RETURN:
		return new OXTReturn;
	case S_SWITCH:
		return new OXTSwitch;
	case S_THROW:
		return new OXTThrowKeyword;
	case S_TRY:
		return new OXTTry;
	default:
		return nil;
	}
}

static OXTExpression *NewFunctionOfLanguage(int2 which)
{
	switch (which)
	{
	case F_ABS:
		return new OXTAbsFunction;
	case F_ACOS:
		return new OXTAcos;
	case F_ANNUITY:
		return new OXTAnnuity;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'arithmeticMean' (was average)
	case F_ARI_MEAN:
		return new OXTArithmeticMean;
	case F_ASIN:
		return new OXTAsin;
	case F_ATAN2:
		return new OXTAtan2;
	case F_ATAN:
		return new OXTAtan;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'averageDeviation'
	case F_AVG_DEV:
		return new OXTAvgDev;
	case F_BASE_CONVERT:
		return new OXTBaseConvert;
	// AL-2014-10-17: [[ BiDi ]] Returns the result of applying the bi-directional algorithm to text
	case F_BIDI_DIRECTION:
		return new OXTBidiDirection;
	case F_BYTE_OFFSET:
		return new OXTByteOffset;
	case F_CHAR_TO_NUM:
		return new OXTCharToNum;
	case F_BYTE_TO_NUM:
		return new OXTByteToNum;
	case F_CODEPOINT_OFFSET:
		return new OXTCodepointOffset;
	case F_CODEUNIT_OFFSET:
		return new OXTCodeunitOffset;
	case F_COMPOUND:
		return new OXTCompound;
	case F_COS:
		return new OXTCos;
	case F_DATE:
		return new OXTDate;
	case F_DATE_FORMAT:
		return new OXTDateFormat;
	case F_EXP:
		return new OXTExp;
	case F_EXP1:
		return new OXTExp1;
	case F_EXP10:
		return new OXTExp10;
	case F_EXP2:
		return new OXTExp2;
	case F_EXTENTS:
		return new OXTExtents;
	case F_FORMAT:
		return new OXTFormat;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'geometricMean'
	case F_GEO_MEAN:
		return new OXTGeometricMean;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'harmonicMean'
	case F_HAR_MEAN:
		return new OXTHarmonicMean;
	case F_ITEM_OFFSET:
		return new OXTItemOffset;
	case F_LENGTH:
		return new OXTLength;
	case F_LINE_OFFSET:
		return new OXTLineOffset;
	case F_LN1:
		return new OXTLn1;
	case F_LN:
		return new OXTLn;
	case F_LOG10:
		return new OXTLog10;
	case F_LOG2:
		return new OXTLog2;
	case F_MATCH_CHUNK:
		return new OXTMatchChunk;
	case F_MATCH_TEXT:
		return new OXTMatchText;
	case F_MATRIX_MULTIPLY:
		return new OXTMatrixMultiply;
	case F_MAX:
		return new OXTMaxFunction;
	case F_MEDIAN:
		return new OXTMedian;
	case F_MERGE:
		return new OXTMerge;
	case F_MICROSECS:
		return new OXTMicrosecs;
	case F_MILLISECS:
		return new OXTMillisecs;
	case F_MIN:
		return new OXTMinFunction;
	case F_MONTH_NAMES:
		return new OXTMonthNames;
	case F_NATIVE_CHAR_TO_NUM:
		return new OXTNativeCharToNum;
	case F_NUM_TO_CHAR:
		return new OXTNumToChar;
	case F_NUM_TO_NATIVE_CHAR:
		return new OXTNumToNativeChar;
	case F_NUM_TO_UNICODE_CHAR:
		return new OXTNumToUnicodeChar;
	case F_NUM_TO_BYTE:
		return new OXTNumToByte;
	case F_OFFSET:
		return new OXTOffset;
	case F_PARAGRAPH_OFFSET:
		return new OXTParagraphOffset;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'populationStdDev'
	case F_POP_STD_DEV:
			return new OXTPopulationStdDev;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'populationVariance'
	case F_POP_VARIANCE:
		return new OXTPopulationVariance;
	case F_RANDOM:
		return new OXTRandom;
	case F_REPLACE_TEXT:
		return new OXTReplaceText;
	case F_ROUND:
		return new OXTRound;
	case F_SECONDS:
		return new OXTSeconds;
	case F_SENTENCE_OFFSET:
		return new OXTSentenceOffset;
	case F_SIN:
		return new OXTSin;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'sampleStdDev' (was stdDev)
	case F_SMP_STD_DEV:
		return new OXTSampleStdDev;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'sampleVariance'
	case F_SMP_VARIANCE:
		return new OXTSampleVariance;
	case F_SQRT:
		return new OXTSqrt;
	case F_STAT_ROUND:
		return new OXTStatRound;
	case F_SUM:
		return new OXTSum;
	case F_TAN:
		return new OXTTan;
	case F_TEXT_DECODE:
		return new OXTTextDecode;
	case F_TEXT_ENCODE:
		return new OXTTextEncode;
	case F_TICKS:
		return new OXTTicks;
	case F_TIME:
		return new OXTTheTime;
	case F_TOKEN_OFFSET:
		return new OXTTokenOffset;
	case F_TO_LOWER:
		return new OXTToLower;
	case F_TO_UPPER:
		return new OXTToUpper;
	case F_TRANSPOSE:
		return new OXTTranspose;
	case F_TRUEWORD_OFFSET:
		return new OXTTrueWordOffset;
	case F_TRUNC:
		return new OXTTrunc;
	case F_UNICODE_CHAR_TO_NUM:
		return new OXTUnicodeCharToNum;
	// MDW-2014-08-23 : [[ feature_floor ]]
	case F_FLOOR:
		return new OXTFloor;
	// MDW-2014-08-23 : [[ feature_floor ]]
	case F_CEIL:
		return new OXTCeil;
	case F_VECTOR_DOT_PRODUCT:
		return new OXTVectorDotProduct;
	case F_WEEK_DAY_NAMES:
		return new OXTWeekDayNames;
	case F_WORD_OFFSET:
		return new OXTWordOffset;
	case F_NORMALIZE_TEXT:
		return new OXTNormalizeText;
	case F_CODEPOINT_PROPERTY:
		return new OXTCodepointProperty;
	default:
		return nil;
	}
}

static OXTExpression *NewOperatorOfLanguage(int2 which)
{
	switch (which)
	{
	case O_AND:
		return new OXTAnd;
	case O_AND_BITS:
		return new OXTAndBits;
	case O_CONCAT:
		return new OXTConcat;
	case O_CONCAT_SPACE:
		return new OXTConcatSpace;
	case O_CONTAINS:
		return new OXTContains;
	case O_DIV:
		return new OXTDiv;
	case O_EQ:
		return new OXTEqual;
	case O_GE:
		return new OXTGreaterThanEqual;
	case O_GROUPING:
		return new OXTGrouping;
	case O_GT:
		return new OXTGreaterThan;
	case O_IS:
		return new OXTIs;
	case O_LE:
		return new OXTLessThanEqual;
	case O_LT:
		return new OXTLessThan;
	case O_MINUS:
		return new OXTMinus;
	case O_MOD:
		return new OXTMod;
	case O_WRAP:
		return new OXTWrap;
	case O_NE:
		return new OXTNotEqual;
	case O_NOT:
		return new OXTNot;
	case O_NOT_BITS:
		return new OXTNotBits;
	case O_OR:
		return new OXTOr;
	case O_OR_BITS:
		return new OXTOrBits;
	case O_OVER:
		return new OXTOver;
	case O_PLUS:
		return new OXTPlus;
	case O_POW:
		return new OXTPow;
	case O_TIMES:
		return new OXTTimes;
	case O_XOR_BITS:
		return new OXTXorBits;
	case O_BEGINS_WITH:
		return new OXTBeginsWith;
	case O_ENDS_WITH:
		return new OXTEndsWith;
	default:
		return nil;
	}
}

////////////////////////////////////////////////////////////////////////////////

static OXTSyntaxFactory *s_factory = nil;

void OXTSyntaxSetFactory(OXTSyntaxFactory *p_factory)
{
	s_factory = p_factory;
}

OXTStatement *OXTN_new_statement(int2 which)
{
	OXTStatement *t_statement = NewStatementOfLanguage(which);
	if (t_statement != nil)
		return t_statement;

	if (s_factory == nil)
		return new OXTStatement;
	return s_factory -> NewStatement(which);
}

OXTExpression *OXTN_new_function(int2 which)
{
	OXTExpression *t_function = NewFunctionOfLanguage(which);
	if (t_function != nil)
		return t_function;

	if (s_factory == nil)
		return nil;
	return s_factory -> NewFunction(which);
}

OXTExpression *OXTN_new_operator(int2 which)
{
	OXTExpression *t_operator = NewOperatorOfLanguage(which);
	if (t_operator != nil)
		return t_operator;

	if (s_factory == nil)
		return new OXTExpression;
	return s_factory -> NewOperator(which);
}

OXTExpression *OXTN_new_chunk(void)
{
	if (s_factory == nil)
		return new OXTExpression;
	return s_factory -> NewChunk();
}

OXTExpression *OXTN_new_property(void)
{
	if (s_factory == nil)
		return new OXTExpression;
	return s_factory -> NewProperty();
}

////////////////////////////////////////////////////////////////////////////////
