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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026) and
   Emily-Elizabeth Howard (2026); its Git history and CHANGELOG.md say what
   changed. */

#ifndef __OXT_VALUE_FUNCTIONS__
#define __OXT_VALUE_FUNCTIONS__

// The functions of the script language that only work something out, from numbers, texts, lists,
// arrays and dates: round, max, offset, matchText, textEncode and so on. They need nothing of
// the engine but the language, which makes them itself (syntaxfactory.cpp). The other functions, which
// ask an object, a file, the screen or the system, are in funcs.h.

#include "express.h"
#include "executionerrors.h"
#include "parseerrors.h"

#include "exec-array.h"
#include "exec-datetime.h"
#include "exec-math.h"
#include "exec-strings.h"
#include "exec-traits.h"
#include "param.h"
#include "scriptpt.h"

////////////////////////////////////////////////////////////////////////////////

class OXTFunction : public OXTExpression
{
public:
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);

	// OXT-Beyond: whether the function reads nothing but its parameters
	// (and the local properties, which a constant's value is worked out
	// with at their defaults), so that a constant's value may use it
	// (OXTExpression::findnonstatic). The classes of the functions on that
	// list say so; every other function is refused.
	virtual bool ispure(void) const { return false; }
	// (This one is in funcs.cpp: it reads an object, for those that are about one)
	Parse_stat parsetarget(OXTScriptPoint &spt, Boolean the,
	                       Boolean needone, OXTChunk *&chunk);
};

// Helper class that simplifies compiling of functions not taking any arguments.
class OXTConstantFunction: public OXTFunction
{
public:
};

// Helper class that simplifies compiling of functions taking one arguments.
class OXTUnaryFunction: public OXTFunction
{
public:
};

// Helper class that simplifies compiling of functions taking a variable number of of OXTParameters.
class OXTParamFunction: public OXTFunction
{
public:
    bool params_to_doubles(OXTExecContext &ctxt, real64_t *&r_doubles, uindex_t &r_count);

	// OXT-Beyond: OXTExpression::findnonstatic, for a function on the list
	// (ispure) whose parameters are a constant's value's parts
	virtual OXTExpression *findnonstatic(void);

protected:
    OXTParameter* params;
};

// Helper class that simplifies evaluation of functions not taking any arguments.
template<typename ReturnType, void (*EvalFunction)(OXTExecContext&, typename OXTExecValueTraits<ReturnType>::out_type)>
class OXTConstantFunctionCtxt: public OXTConstantFunction
{
public:
	void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value)
	{
		ReturnType t_result;
		EvalFunction(ctxt, t_result);
		if (!ctxt . HasError())
			OXTExecValueTraits<ReturnType>::set(r_value, t_result);
	}
};

template<typename ParamType,
         typename ReturnType,
         void (*EvalFunction)(OXTExecContext&, typename OXTExecValueTraits<ParamType>::in_type, typename OXTExecValueTraits<ReturnType>::out_type),
         Exec_errors EvalError,
         Parse_errors ParseError>
class OXTUnaryFunctionCtxt: public OXTUnaryFunction
{
public:
    OXTUnaryFunctionCtxt() { m_expression = nil; }

    virtual ~OXTUnaryFunctionCtxt() { delete m_expression; }

    virtual Parse_stat parse(OXTScriptPoint &sp, Boolean the)
    {
        if (sp.is_eol())
        {
            sp.adderror(PE_FACTOR_NOOF);
            return PS_ERROR;
        }

        if (get1param(sp, &m_expression, the) != PS_NORMAL)
        {
            sp.adderror(ParseError);
            return PS_ERROR;
        }

        return PS_NORMAL;
    }

    virtual void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value)
    {
        ReturnType t_result;
        ParamType t_param;

        if (!OXTExecValueTraits<ParamType>::eval(ctxt, m_expression, EvalError, t_param))
            return;

        EvalFunction(ctxt, t_param, t_result);

        OXTExecValueTraits<ParamType>::release(t_param);

        if (!ctxt . HasError())
            OXTExecValueTraits<ReturnType>::set(r_value, t_result);
    }

	// OXT-Beyond: OXTExpression::findnonstatic, for a function on the list
	// (ispure) whose parameter is a constant's value's part
	virtual OXTExpression *findnonstatic(void)
	{
		if (!ispure())
			return this;
		return m_expression != nil ? m_expression -> findnonstatic() : nil;
	}

protected:
    OXTExpression *m_expression;
};

template<void (*EvalExprMethod)(OXTExecContext &, real64_t*, uindex_t, real64_t&),
         Exec_errors EvalError,
         Parse_errors ParseError>
class OXTParamFunctionCtxt: public OXTParamFunction
{
public:
    OXTParamFunctionCtxt()
    {
        params = nil;
    }

    virtual ~OXTParamFunctionCtxt()
    {
        while (params != nil)
        {
            OXTParameter *tparams = params;
            params = params->getnext();
            delete tparams;
        }
    }

    virtual Parse_stat parse(OXTScriptPoint &sp, Boolean the)
    {
        initpoint(sp);

        if (getparams(sp, &params) != PS_NORMAL)
        {
            sp.adderror(ParseError, line, pos);
            return PS_ERROR;
        }
        return PS_NORMAL;
    }

    void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value)
    {
        OXTAutoArray<real64_t> t_values;
        real64_t t_result;

        if (!params_to_doubles(ctxt, t_values.PtrRef(), t_values.SizeRef()))
        {
            ctxt . LegacyThrow(EvalError);
            return;
        }

        EvalExprMethod(ctxt, t_values.Ptr(), t_values.Size(), t_result);

        if (!ctxt . HasError())
        {
            r_value . double_value = t_result;
            r_value . type = kOXTExecValueTypeDouble;
        }
    }
};

class OXTBaseConvert : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *sourcebase;
    OXTExpression *destbase;
public:
	OXTBaseConvert()
	{
		source = sourcebase = destbase = NULL;
	}
	virtual ~OXTBaseConvert();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
	// OXT-Beyond: on the list of functions a constant's value may use
	// (OXTExpression::findnonstatic)
	virtual OXTExpression *findnonstatic(void);
};

// AL-2014-10-17: [[ BiDi ]] Returns the result of applying the bi-directional algorithm to text
class OXTBidiDirection : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTStringsEvalBidiDirection, EE_BIDIDIRECTION_BADSOURCE, PE_BIDIDIRECTION_BADPARAM>
{
public:
    OXTBidiDirection(){}
    virtual ~OXTBidiDirection(){}
};

class OXTCharToNum : public OXTUnaryFunctionCtxt<OXTValueRef, OXTValueRef, OXTStringsEvalCharToNum, EE_CHARTONUM_BADSOURCE, PE_CHARTONUM_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTCharToNum(){}
    virtual ~OXTCharToNum(){}
};

class OXTByteToNum : public OXTUnaryFunctionCtxt<OXTStringRef, integer_t, OXTStringsEvalByteToNum, EE_BYTETONUM_BADSOURCE, PE_BYTETONUM_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTByteToNum(){}
    virtual ~OXTByteToNum(){}
};

class OXTChunkOffset : public OXTFunction
{
	OXTExpression *part;
	OXTExpression *whole;
	OXTExpression *offset;
protected:
	Chunk_term delimiter;
public:
	OXTChunkOffset()
	{
		part = whole = offset = NULL;
	}
	virtual ~OXTChunkOffset();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
	// OXT-Beyond: on the list of functions a constant's value may use
	// (OXTExpression::findnonstatic)
	virtual OXTExpression *findnonstatic(void);
};

class OXTItemOffset : public OXTChunkOffset
{
public:
	OXTItemOffset()
	{
		delimiter = CT_ITEM;
	}
};

class OXTLineOffset : public OXTChunkOffset
{
public:
	OXTLineOffset()
	{
		delimiter = CT_LINE;
	}
};

class OXTOffset : public OXTChunkOffset
{
public:
	OXTOffset()
	{
		delimiter = CT_CHARACTER;
	}
};

class OXTWordOffset : public OXTChunkOffset
{
public:
	OXTWordOffset()
	{
		delimiter = CT_WORD;
	}
};

class OXTParagraphOffset : public OXTChunkOffset
{
public:
	OXTParagraphOffset()
	{
		delimiter = CT_PARAGRAPH;
	}
};

class OXTSentenceOffset : public OXTChunkOffset
{
public:
	OXTSentenceOffset()
	{
		delimiter = CT_SENTENCE;
	}
};

class OXTTrueWordOffset : public OXTChunkOffset
{
public:
	OXTTrueWordOffset()
	{
		delimiter = CT_TRUEWORD;
	}
};

class OXTCodepointOffset : public OXTChunkOffset
{
public:
	OXTCodepointOffset()
	{
		delimiter = CT_CODEPOINT;
	}
};

class OXTCodeunitOffset : public OXTChunkOffset
{
public:
	OXTCodeunitOffset()
	{
		delimiter = CT_CODEUNIT;
	}
};

class OXTByteOffset : public OXTChunkOffset
{
public:
	OXTByteOffset()
	{
		delimiter = CT_BYTE;
	}
};

class OXTTokenOffset : public OXTChunkOffset
{
public:
    OXTTokenOffset()
    {
        delimiter = CT_TOKEN;
    }
};

class OXTDate : public OXTConstantFunctionCtxt<OXTStringRef, OXTDateTimeEvalDate>
{
public:
};

class OXTDateFormat : public OXTConstantFunctionCtxt<OXTStringRef, OXTDateTimeEvalDateFormat>
{
public:
};

class OXTExtents : public OXTUnaryFunctionCtxt<OXTArrayRef, OXTStringRef, OXTArraysEvalExtents, EE_EXTENTS_BADSOURCE, PE_EXTENTS_BADPARAM>
{
public:
    OXTExtents(){}
    virtual ~OXTExtents(){}
};

class OXTFormat : public OXTFunction
{
	OXTParameter *params;
public:
	OXTFormat()
	{
		params = NULL;
	}
	virtual ~OXTFormat();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
	// OXT-Beyond: on the list of functions a constant's value may use
	// (OXTExpression::findnonstatic)
	virtual OXTExpression *findnonstatic(void);
};

class OXTLength : public OXTUnaryFunctionCtxt<OXTStringRef, integer_t, OXTStringsEvalLength, EE_LENGTH_BADSOURCE, PE_LENGTH_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTLength(){}
    virtual ~OXTLength(){}
};

class OXTMatch : public OXTFunction
{
	OXTParameter *params;
protected:
	Boolean chunk;
public:
	OXTMatch()
	{
		params = NULL;
	}
	virtual ~OXTMatch();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTMatchChunk : public OXTMatch
{
public:
	OXTMatchChunk()
	{
		chunk = True;
	}
};

class OXTMatchText : public OXTMatch
{
public:
	OXTMatchText()
	{
		chunk = False;
	}
};

class OXTMerge : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTStringsEvalMerge, EE_MERGE_BADSOURCE, PE_MERGE_BADPARAM>
{
public:
    OXTMerge(){}
    virtual ~OXTMerge(){}
};

class OXTMillisecs : public OXTConstantFunctionCtxt<double, OXTDateTimeEvalMilliseconds>
{
public:
};

// OXT-Beyond: HyperXTalk's "the microseconds", the microseconds since
// midnight GMT, January 1, 1970 (OXTS_microseconds)
// (Its names are no keywords: OXTScriptPoint::token_is_microseconds)
class OXTMicrosecs : public OXTConstantFunctionCtxt<double, OXTDateTimeEvalMicroseconds>
{
public:
};

class OXTMonthNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTDateTimeEvalMonthNames>
{
public:
};

class OXTNativeCharToNum : public OXTUnaryFunctionCtxt<OXTStringRef, uinteger_t, OXTStringsEvalNativeCharToNum, EE_CHARTONUM_BADSOURCE, PE_CHARTONUM_BADPARAM> // FIXME
{
public:
    virtual bool ispure(void) const { return true; }
    OXTNativeCharToNum(){}
    virtual ~OXTNativeCharToNum(){}
};

class OXTNumToChar: public OXTUnaryFunctionCtxt<uinteger_t, OXTValueRef, OXTStringsEvalNumToChar, EE_NUMTOCHAR_BADSOURCE, PE_NUMTOCHAR_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTNumToChar(){}
    virtual ~OXTNumToChar(){}
};

class OXTNumToNativeChar : public OXTUnaryFunctionCtxt<uinteger_t, OXTStringRef, OXTStringsEvalNumToNativeChar,
    EE_NUMTOCHAR_BADSOURCE, PE_NUMTOCHAR_BADPARAM> // FIXME
{
public:
    virtual bool ispure(void) const { return true; }
    OXTNumToNativeChar(){}
    virtual ~OXTNumToNativeChar(){}
};

class OXTNumToUnicodeChar : public OXTUnaryFunctionCtxt<uinteger_t, OXTStringRef, OXTStringsEvalNumToUnicodeChar,
    EE_NUMTOCHAR_BADSOURCE, PE_NUMTOCHAR_BADPARAM> // FIXME
{
public:
    virtual bool ispure(void) const { return true; }
    OXTNumToUnicodeChar(){}
    virtual ~OXTNumToUnicodeChar(){}
};

// AL-2014-10-21: [[ Bug 13740 ]] numToByte should return a DataRef
class OXTNumToByte: public OXTUnaryFunctionCtxt<integer_t, OXTDataRef, OXTStringsEvalNumToByte, EE_NUMTOBYTE_BADSOURCE, PE_NUMTOBYTE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTNumToByte(void){}
    virtual ~OXTNumToByte(){}
};

// JS-2013-06-19: [[ StatsFunctions ]] Definition of populationStdDev
class OXTPopulationStdDev : public OXTParamFunctionCtxt<OXTMathEvalPopulationStdDev, EE_POP_STDDEV_BADSOURCE, PE_POP_STDDEV_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTPopulationStdDev(){}
    virtual ~OXTPopulationStdDev(){}
};

// JS-2013-06-19: [[ StatsFunctions ]] Definition of populationVariance
class OXTPopulationVariance : public OXTParamFunctionCtxt<OXTMathEvalPopulationVariance, EE_POP_VARIANCE_BADSOURCE, PE_POP_VARIANCE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTPopulationVariance(){}
    virtual ~OXTPopulationVariance(){}
};

class OXTReplaceText : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *pattern;
	OXTExpression *replacement;
public:
	OXTReplaceText()
	{
		source = pattern = replacement = NULL;
	}
	virtual ~OXTReplaceText();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
	// OXT-Beyond: on the list of functions a constant's value may use
	// (OXTExpression::findnonstatic)
	virtual OXTExpression *findnonstatic(void);
};

class OXTSeconds : public OXTConstantFunctionCtxt<double, OXTDateTimeEvalSeconds>
{
public:
};

class OXTTextDecode : public OXTFunction
{
    OXTExpression *m_data;
    OXTExpression *m_encoding;
public:
    OXTTextDecode()
    {
        m_data = m_encoding = NULL;
    }
    virtual ~OXTTextDecode();
    virtual Parse_stat parse(OXTScriptPoint&, Boolean the);
    virtual void eval_ctxt(OXTExecContext&, OXTExecValue&);
    // OXT-Beyond: on the list of functions a constant's value may use
    // (OXTExpression::findnonstatic)
    virtual OXTExpression *findnonstatic(void);
};

class OXTTextEncode : public OXTFunction
{
    OXTExpression *m_string;
    OXTExpression *m_encoding;
public:
    OXTTextEncode()
    {
        m_string = m_encoding = NULL;
    }
    virtual ~OXTTextEncode();
    virtual Parse_stat parse(OXTScriptPoint&, Boolean the);
    virtual void eval_ctxt(OXTExecContext&, OXTExecValue&);
    // OXT-Beyond: on the list of functions a constant's value may use
    // (OXTExpression::findnonstatic)
    virtual OXTExpression *findnonstatic(void);
};

class OXTNormalizeText : public OXTFunction
{
    OXTExpression *m_text;
    OXTExpression *m_form;
public:
    OXTNormalizeText()
    {
        m_text = m_form = NULL;
    }
    virtual ~OXTNormalizeText();
    virtual Parse_stat parse(OXTScriptPoint&, Boolean the);
    virtual void eval_ctxt(OXTExecContext&, OXTExecValue&);
};

class OXTCodepointProperty : public OXTFunction
{
    OXTExpression *m_codepoint;
    OXTExpression *m_property;
public:
    OXTCodepointProperty()
    {
        m_codepoint = m_property = NULL;
    }
    virtual ~OXTCodepointProperty();
    virtual Parse_stat parse(OXTScriptPoint&, Boolean the);
    virtual void eval_ctxt(OXTExecContext&, OXTExecValue&);
};

class OXTTicks : public OXTConstantFunctionCtxt<double, OXTDateTimeEvalTicks>
{
public:
};

class OXTTheTime : public OXTConstantFunctionCtxt<OXTStringRef, OXTDateTimeEvalTime>
{
public:
};

class OXTToLower : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTStringsEvalToLower, EE_TOLOWER_BADSOURCE, PE_TOLOWER_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTToLower(){}
    virtual ~OXTToLower(){}
};

class OXTToUpper : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTStringsEvalToUpper, EE_TOUPPER_BADSOURCE, PE_TOUPPER_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTToUpper(){}
    virtual ~OXTToUpper(){}
};

class OXTUnicodeCharToNum : public OXTUnaryFunctionCtxt<OXTStringRef, uinteger_t, OXTStringsEvalUnicodeCharToNum,
    EE_CHARTONUM_BADSOURCE, PE_CHARTONUM_BADPARAM> // FIXME
{
public:
    virtual bool ispure(void) const { return true; }
    OXTUnicodeCharToNum(){}
    virtual ~OXTUnicodeCharToNum(){}
};

class OXTWeekDayNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTDateTimeEvalWeekDayNames>
{
public:
};

class OXTAbsFunction : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalAbs, EE_ABS_BADSOURCE, PE_ABS_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTAbsFunction(){}
    virtual ~OXTAbsFunction(){}
};

class OXTAcos : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalAcos, EE_ACOS_BADSOURCE, PE_ACOS_BADPARAM>
{
	public:
	virtual bool ispure(void) const { return true; }
	OXTAcos(){}	
	virtual ~OXTAcos(){}
};

class OXTAnnuity : public OXTFunction
{
	OXTExpression *rate;
	OXTExpression *periods;
public:
	OXTAnnuity()
	{
		rate = periods = NULL;
	}
	virtual ~OXTAnnuity();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

// JS-2013-06-19: [[ StatsFunctions ]] Definition of arithmeticMean
class OXTArithmeticMean : public OXTParamFunctionCtxt<OXTMathEvalArithmeticMean, EE_AVERAGE_BADSOURCE, PE_AVERAGE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTArithmeticMean(){}
    virtual ~OXTArithmeticMean(){}
};

class OXTAsin : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalAsin, EE_ASIN_BADSOURCE, PE_ASIN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTAsin(){}
	virtual ~OXTAsin(){}
};

class OXTAtan : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalAtan, EE_ATAN_BADSOURCE, PE_ATAN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTAtan(){}
	virtual ~OXTAtan(){}
};

class OXTAtan2 : public OXTFunction
{
	OXTExpression *s1;
	OXTExpression *s2;
public:
	OXTAtan2()
	{
		s1 = s2 = NULL;
	}
	virtual ~OXTAtan2();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
	// OXT-Beyond: on the list of functions a constant's value may use
	// (OXTExpression::findnonstatic)
	virtual OXTExpression *findnonstatic(void);
};

// JS-2013-06-19: [[ StatsFunctions ]] Definition of averageDev (was average)
class OXTAvgDev : public OXTParamFunctionCtxt<OXTMathEvalAverageDeviation, EE_AVERAGE_BADSOURCE, PE_AVERAGE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTAvgDev(){}
    virtual ~OXTAvgDev(){}
};

class OXTCompound : public OXTFunction
{
	OXTExpression *rate;
	OXTExpression *periods;
public:
	OXTCompound()
	{
		rate = periods = NULL;
	}
	virtual ~OXTCompound();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTCos : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalCos, EE_COS_BADSOURCE, PE_COS_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTCos(){}
	virtual ~OXTCos(){}
};

class OXTExp : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalExp, EE_EXP_BADSOURCE, PE_EXP_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTExp(){}
	virtual ~OXTExp(){}
};

class OXTExp1 : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalExp1, EE_EXP1_BADSOURCE, PE_EXP1_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTExp1(){}
	virtual ~OXTExp1(){}
};

class OXTExp2 : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalExp2, EE_EXP2_BADSOURCE, PE_EXP2_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTExp2(){}
	virtual ~OXTExp2(){}
};

class OXTExp10 : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalExp10, EE_EXP10_BADSOURCE, PE_EXP10_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTExp10(){}
	virtual ~OXTExp10(){}
};

// JS-2013-06-19: [[ StatsFunctions ]] Definition of geometricMean
class OXTGeometricMean : public OXTParamFunctionCtxt<OXTMathEvalGeometricMean, EE_GEO_MEAN_BADSOURCE, PE_GEO_MEAN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTGeometricMean(){}
    virtual ~OXTGeometricMean(){}
};

// JS-2013-06-19: [[ StatsFunctions ]] Definition of harmonicMean
class OXTHarmonicMean : public OXTParamFunctionCtxt<OXTMathEvalHarmonicMean, EE_HAR_MEAN_BADSOURCE, PE_HAR_MEAN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTHarmonicMean(){}
    virtual ~OXTHarmonicMean(){}
};

class OXTLn : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalLn, EE_LN_BADSOURCE, PE_LN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTLn(){}
	virtual ~OXTLn(){}
};

class OXTLn1 : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalLn1, EE_LN1_BADSOURCE, PE_LN1_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTLn1(){}
	virtual ~OXTLn1(){}
};

class OXTLog2 : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalLog2, EE_LOG2_BADSOURCE, PE_LOG2_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTLog2(){}
	virtual ~OXTLog2(){}
};

class OXTLog10 : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalLog10, EE_LOG10_BADSOURCE, PE_LOG10_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTLog10(){}
	virtual ~OXTLog10(){}
};

class OXTMatrixMultiply : public OXTFunction
{
	OXTExpression *dest;
	OXTExpression *source;
public:
	OXTMatrixMultiply()
	{
		source = NULL;
		dest = NULL;
	}
	virtual ~OXTMatrixMultiply();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTVectorDotProduct : public OXTFunction
{
	OXTExpression *first;
	OXTExpression *second;
public:
	OXTVectorDotProduct(void)
	{
		first = NULL;
		second = NULL;
	}
	virtual ~OXTVectorDotProduct();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTMaxFunction : public OXTParamFunctionCtxt<OXTMathEvalMax, EE_MAX_BADSOURCE, PE_MAX_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTMaxFunction(){}
    virtual ~OXTMaxFunction(){}
};

class OXTMedian : public OXTParamFunctionCtxt<OXTMathEvalMedian, EE_MEDIAN_BADSOURCE, PE_MEDIAN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTMedian(){}
    virtual ~OXTMedian(){}
};

class OXTMinFunction : public OXTParamFunctionCtxt<OXTMathEvalMin, EE_MIN_BADSOURCE, PE_MIN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTMinFunction(){}
    virtual ~OXTMinFunction(){}
};

class OXTRandom : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalRandom, EE_RANDOM_BADSOURCE, PE_RANDOM_BADPARAM>
{
public:
	OXTRandom(){}
	virtual ~OXTRandom(){}
};

class OXTRound : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *digit;
public:
	OXTRound()
	{
		source = digit = NULL;
	}
	virtual ~OXTRound();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value);
	// OXT-Beyond: on the list of functions a constant's value may use
	// (OXTExpression::findnonstatic)
	virtual OXTExpression *findnonstatic(void);
};

class OXTSin : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalSin, EE_SIN_BADSOURCE, PE_SIN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTSin(){}
	virtual ~OXTSin(){}
};

// JS-2013-06-19: [[ StatsFunctions ]] Definition of sampleStdDev (was stdDev)
class OXTSampleStdDev : public OXTParamFunctionCtxt<OXTMathEvalSampleStdDev, EE_STDDEV_BADSOURCE, PE_STDDEV_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTSampleStdDev(){}
    virtual ~OXTSampleStdDev(){}
};

// JS-2013-06-19: [[ StatsFunctions ]] Definition of sampleVariance
class OXTSampleVariance : public OXTParamFunctionCtxt<OXTMathEvalSampleVariance, EE_VARIANCE_BADSOURCE, PE_VARIANCE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTSampleVariance(){}
    virtual ~OXTSampleVariance(){}
};

class OXTSqrt : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalSqrt, EE_SQRT_BADSOURCE, PE_SQRT_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTSqrt(){}
	virtual ~OXTSqrt(){}
};

class OXTStatRound : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *digit;
public:
	OXTStatRound()
	{
		source = digit = NULL;
	}
	virtual ~OXTStatRound();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
	// OXT-Beyond: on the list of functions a constant's value may use
	// (OXTExpression::findnonstatic)
	virtual OXTExpression *findnonstatic(void);
};

class OXTSum : public OXTParamFunctionCtxt<OXTMathEvalSum, EE_SUM_BADSOURCE, PE_SUM_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTSum(){}
    virtual ~OXTSum(){}
};

class OXTTan : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalTan, EE_TAN_BADSOURCE, PE_TAN_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTTan(){}
	virtual ~OXTTan(){}
};

class OXTTranspose : public OXTUnaryFunctionCtxt<OXTArrayRef, OXTArrayRef, OXTArraysEvalTransposeMatrix, EE_TRANSPOSE_BADSOURCE, PE_TRANSPOSE_BADPARAM>
{
public:
	OXTTranspose(){}
	virtual ~OXTTranspose(){}
};

class OXTTrunc : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalTrunc, EE_TRUNC_BADSOURCE, PE_TRUNC_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTTrunc(){}
    virtual ~OXTTrunc(){}
};

// MDW-2014-08-23 : [[ feature_floor ]]
class OXTFloor : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalFloor, EE_FLOOR_BADSOURCE, PE_FLOOR_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTFloor(){}
	virtual ~OXTFloor(){}
};

class OXTCeil : public OXTUnaryFunctionCtxt<double, double, OXTMathEvalCeil, EE_CEIL_BADSOURCE, PE_CEIL_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTCeil(){}
	virtual ~OXTCeil(){}
};

////////////////////////////////////////////////////////////////////////////////

#endif
