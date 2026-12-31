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

//
// OXTFunction class declarations
//
#ifndef	FUNCTIONS_H
#define	FUNCTIONS_H

#include "express.h"
#include "executionerrors.h"
#include "parseerrors.h"

#include "exec.h"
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
	Parse_stat parsetarget(OXTScriptPoint &spt, Boolean the,
	                       Boolean needone, OXTChunk *&chunk);
    bool params_to_doubles(OXTExecContext& ctxt, OXTParameter *p_params, real64_t*& r_doubles, uindex_t& r_count);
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

////////////////////////////////////////////////////////////////////////////////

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

////////////////////////////////////////////////////////////////////////////////

class OXTArrayDecode: public OXTUnaryFunctionCtxt<OXTDataRef, OXTArrayRef, OXTArraysEvalArrayDecode, EE_ARRAYDECODE_BADSOURCE, PE_ARRAYDECODE_BADPARAM>
{
public:
    OXTArrayDecode(){}
    virtual ~OXTArrayDecode(){}

    // OXT-Beyond: bytes that arrayEncode did not make can stand for a number,
    // a text or nothing, and a script gets that. What wants an array of it
    // ("the keys of arrayDecode(tBytes)") has to see that it is none: it went
    // through it as if it were one.
    virtual void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value)
    {
        OXTUnaryFunctionCtxt::eval_ctxt(ctxt, r_value);
        if (!ctxt . HasError() &&
            OXTValueGetTypeCode(r_value . arrayref_value) != kOXTValueTypeCodeArray)
            r_value . type = kOXTExecValueTypeValueRef;
    }
};

class OXTArrayEncode: public OXTFunction
{
    OXTExpression *source;
    OXTExpression *version;
public:
    OXTArrayEncode()
    {
        source = version = NULL;
    }

    virtual ~OXTArrayEncode();
    virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTBase64Decode : public OXTUnaryFunctionCtxt<OXTStringRef, OXTDataRef, OXTFiltersEvalBase64Decode, EE_BASE64DECODE_BADSOURCE, PE_BASE64DECODE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTBase64Decode() {}
    virtual ~OXTBase64Decode(){}
};

class OXTBase64Encode : public OXTUnaryFunctionCtxt<OXTDataRef, OXTStringRef, OXTFiltersEvalBase64Encode, EE_BASE64ENCODE_BADSOURCE, PE_BASE64ENCODE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTBase64Encode(){}
    virtual ~OXTBase64Encode(){}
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

class OXTBinaryEncode : public OXTFunction
{
	OXTParameter *params;
public:
	OXTBinaryEncode()
	{
		params = NULL;
	}
	virtual ~OXTBinaryEncode();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTBinaryDecode : public OXTFunction
{
	OXTParameter *params;
public:
	OXTBinaryDecode()
	{
		params = NULL;
	}
	virtual ~OXTBinaryDecode();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTBuildNumber : public OXTConstantFunctionCtxt<integer_t, OXTEngineEvalBuildNumber>
{
public:
};

class OXTCachedUrls : public OXTConstantFunctionCtxt<OXTStringRef, OXTNetworkEvalCachedUrls>
{
public:
};

class OXTCapsLockKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalCapsLockKey>
{
public:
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

class OXTClipboardFunc : public OXTConstantFunctionCtxt<OXTNameRef, OXTPasteboardEvalClipboard>
{
public:
};

class OXTCompress : public OXTUnaryFunctionCtxt<OXTDataRef, OXTDataRef, OXTFiltersEvalCompress, EE_COMPRESS_BADSOURCE, PE_COMPRESS_BADPARAM>
{
public:
    OXTCompress(){}
    virtual ~OXTCompress(){}
};

class OXTConstantNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalConstantNames>
{
public:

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

class OXTClickChar : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalClickChar>
{
public:
};

class OXTClickCharChunk : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalClickCharChunk>
{
public:
};

class OXTClickChunk : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalClickChunk>
{
public:
};

class OXTClickField : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalClickField>
{
public:
};

class OXTClickH : public OXTConstantFunctionCtxt<integer_t, OXTInterfaceEvalClickH>
{
public:
};

class OXTClickLine : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalClickLine>
{
public:
};

class OXTCommandArguments : public OXTFunction
{
    OXTAutoPointer<OXTExpression> argument_index;
public:
    OXTCommandArguments() :
        argument_index(nullptr)
    {
    }
    virtual Parse_stat parse(OXTScriptPoint &sp, Boolean the);
    virtual void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
};

class OXTCommandName : public OXTFunction
{
public:
    virtual void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
};

class OXTClickLoc : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalClickLoc>
{
public:
};

class OXTClickStack : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalClickStack>
{
public:
};

class OXTClickText : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalClickText>
{
public:
};

class OXTClickV : public OXTConstantFunctionCtxt<integer_t, OXTInterfaceEvalClickV>
{
public:
};

class OXTColorNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalColorNames>
{
public:

};

class OXTCommandNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalCommandNames>
{
public:

};

class OXTCommandKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalCommandKey>
{
public:
};

class OXTControlKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalControlKey>
{
public:
};

class OXTDate : public OXTConstantFunctionCtxt<OXTStringRef, OXTDateTimeEvalDate>
{
public:
};

class OXTDateFormat : public OXTConstantFunctionCtxt<OXTStringRef, OXTDateTimeEvalDateFormat>
{
public:
};

class OXTDecompress : public OXTUnaryFunctionCtxt<OXTDataRef, OXTDataRef, OXTFiltersEvalDecompress, EE_DECOMPRESS_BADSOURCE, PE_DECOMPRESS_BADPARAM>
{
public:
    OXTDecompress(){}
    virtual ~OXTDecompress(){}
};

class OXTDiskSpace : public OXTConstantFunctionCtxt<double, OXTFilesEvalDiskSpace>
{
public:
};

class OXTDNSServers : public OXTConstantFunctionCtxt<OXTStringRef, OXTNetworkEvalDNSServers>
{
public:
};

class OXTDragDestination: public OXTConstantFunctionCtxt<OXTStringRef, OXTPasteboardEvalDragDestination>
{
public:
};

class OXTDragSource: public OXTConstantFunctionCtxt<OXTStringRef, OXTPasteboardEvalDragSource>
{
public:
};

class OXTDriverNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTFilesEvalDriverNames>
{
	OXTExpression *type;
public:
	OXTDriverNames()
	{
		type = NULL;
	}
	virtual ~OXTDriverNames();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
};

class OXTDrives : public OXTConstantFunctionCtxt<OXTStringRef, OXTFilesEvalDrives>
{
	OXTExpression *type;
public:
	OXTDrives()
	{
		type = NULL;
	}
	virtual ~OXTDrives();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
};

class OXTDropChunk: public OXTConstantFunctionCtxt<OXTStringRef, OXTPasteboardEvalDropChunk>
{
public:
};

class OXTQTEffects : public OXTConstantFunctionCtxt<OXTStringRef, OXTMultimediaEvalQTEffects>
{
public:
};

class OXTRecordCompressionTypes: public OXTConstantFunctionCtxt<OXTStringRef, OXTMultimediaEvalRecordCompressionTypes>
{
public:
};

class OXTRecordFormats: public OXTConstantFunctionCtxt<OXTStringRef, OXTMultimediaEvalRecordFormats>
{
public:
};

class OXTRecordLoudness : public OXTConstantFunctionCtxt<integer_t, OXTMultimediaEvalRecordLoudness>
{
public:
};

class OXTEnvironment : public OXTConstantFunctionCtxt<OXTNameRef, OXTEngineEvalEnvironment>
{
public:
};

class OXTEncrypt : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTSecurityEvalEncrypt, EE_ENCRYPT_BADSOURCE, PE_ENCRYPT_BADPARAM>
{
public:
    OXTEncrypt(){}
    virtual ~OXTEncrypt(){}
};

class OXTEventCapsLockKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalEventCapsLockKey>
{
public:
};

class OXTEventCommandKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalEventCommandKey>
{
public:
};

class OXTEventControlKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalEventControlKey>
{
public:
};

class OXTEventOptionKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalEventOptionKey>
{
public:
};

class OXTEventShiftKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalEventShiftKey>
{
public:
};

class OXTExists : public OXTFunction
{
	OXTChunk *object;
public:
	OXTExists()
	{
		object = NULL;
	}
	virtual ~OXTExists();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTExtents : public OXTUnaryFunctionCtxt<OXTArrayRef, OXTStringRef, OXTArraysEvalExtents, EE_EXTENTS_BADSOURCE, PE_EXTENTS_BADPARAM>
{
public:
    OXTExtents(){}
    virtual ~OXTExtents(){}
};

class OXTFileItems : public OXTFunction
{
public:
	OXTFileItems(bool p_files) : m_folder(nil), m_kind(nullptr), m_files(p_files)  {}
	virtual ~OXTFileItems();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean p_is_the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
private:
	OXTExpression *m_folder;
    OXTExpression *m_kind;
    bool m_files;
};

class OXTFlushEvents : public OXTUnaryFunctionCtxt<OXTNameRef, OXTStringRef, OXTInterfaceEvalFlushEvents, EE_FLUSHEVENTS_BADTYPE, PE_FLUSHEVENTS_BADPARAM>
{
public:
    OXTFlushEvents(){}
    virtual ~OXTFlushEvents(){}
};

class OXTFocusedObject : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalFocusedObject>
{
public:
};

class OXTFontNames : public OXTUnaryFunction
{
	OXTExpression *type;
public:
	OXTFontNames()
	{
		type = NULL;
	}
	virtual ~OXTFontNames();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
    virtual void eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value);
};

class OXTFontLanguage : public OXTUnaryFunctionCtxt<OXTStringRef, OXTNameRef, OXTTextEvalFontLanguage, EE_FONTLANGUAGE_BADFONTNAME, PE_FONTLANGUAGE_BADPARAM>
{
public:
    OXTFontLanguage(){}
    virtual ~OXTFontLanguage(){}
};


class OXTFontSizes : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTTextEvalFontSizes, EE_FONTSIZES_BADFONTNAME, PE_FONTSIZES_BADPARAM>
{
public:
    OXTFontSizes(){}
    virtual ~OXTFontSizes(){}
};

class OXTFontStyles : public OXTFunction
{
	OXTExpression *fontname;
	OXTExpression *fontsize;
	// OXT-Beyond: the optional third parameter, "faces"
	OXTExpression *kind;
public:
	OXTFontStyles()
	{
		fontname = fontsize = kind = NULL;
	}
	virtual ~OXTFontStyles();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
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

class OXTFoundChunk : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalFoundChunk>
{
public:
};

class OXTFoundField : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalFoundField>
{
public:
};

class OXTFoundLine : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalFoundLine>
{
public:
};

class OXTFoundLoc : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalFoundLoc>
{
public:
};

class OXTFoundText : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalFoundText>
{
public:
};

class OXTFunctionNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalFunctionNames>
{
public:
};

class OXTGlobalLoc : public OXTUnaryFunctionCtxt<OXTPoint, OXTPoint, OXTInterfaceEvalGlobalLoc, EE_GLOBALLOC_NAP, PE_GLOBALLOC_BADPOINT>
{
public:
    OXTGlobalLoc(){}
    virtual ~OXTGlobalLoc(){}
};

class OXTGlobals : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalGlobalNames>
{
public:
};

class OXTHasMemory : public OXTUnaryFunctionCtxt<uinteger_t, bool, OXTLegacyEvalHasMemory, EE_HASMEMORY_BADAMOUNT, PE_HASMEMORY_BADPARAM>
{
public:
    OXTHasMemory(){}
    virtual ~OXTHasMemory(){}
};

class OXTHeapSpace : public OXTConstantFunctionCtxt<integer_t, OXTLegacyEvalHeapSpace>
{
public:
};

class OXTHostAddress : public OXTUnaryFunctionCtxt<OXTNameRef, OXTStringRef, OXTNetworkEvalHostAddress, EE_HOSTADDRESS_BADSOCKET, PE_HOSTADDRESS_BADSOCKET>
{
public:
    OXTHostAddress(){}
    virtual ~OXTHostAddress(){}
};

class OXTHostAtoN : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTNetworkEvalHostAddressToName, EE_HOSTATON_BADADDRESS, PE_HOSTATON_BADADDRESS>
{
public:
    OXTHostAtoN(){}
    virtual ~OXTHostAtoN(){}
};

class OXTHostName : public OXTConstantFunctionCtxt<OXTStringRef, OXTNetworkEvalHostName>
{
public:
};

class OXTHostNtoA : public OXTFunction
{
	OXTExpression *name;
	OXTExpression *message;
public:
	OXTHostNtoA()
	{
		name = NULL;
		message = NULL;
	}
	virtual ~OXTHostNtoA();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTInsertScripts : public OXTConstantFunction
{
protected:
	Boolean front;
public:
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTBackScripts : public OXTInsertScripts
{
public:
	OXTBackScripts()
	{
		front = False;
	}
};

class OXTFrontScripts : public OXTInsertScripts
{
public:
	OXTFrontScripts()
	{
		front = True;
	}
};

class OXTInterrupt : public OXTConstantFunctionCtxt<bool, OXTEngineEvalInterrupt>
{
public:
};

class OXTIntersect : public OXTFunction
{
	OXTChunk *o1;
	OXTChunk *o2;
	// MW-2011-09-23: [[ Collision ]] The threshold value to use for alpha -> sharp conversion.
	OXTExpression *threshold;
public:
	OXTIntersect()
	{
		o1 = o2 = NULL;
		threshold = NULL;
	}
	virtual ~OXTIntersect();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTIsoToMac : public OXTUnaryFunctionCtxt<OXTDataRef, OXTDataRef, OXTFiltersEvalIsoToMac, EE_ISOTOMAC_BADSOURCE, PE_ISOTOMAC_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTIsoToMac(){}
    virtual ~OXTIsoToMac(){}
};

class OXTIsNumber : public OXTUnaryFunctionCtxt<OXTStringRef, bool, OXTLegacyEvalIsNumber, EE_ISNUMBER_BADSOURCE, PE_ISNUMBER_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTIsNumber(){}
    virtual ~OXTIsNumber(){}
};

class OXTKeys : public OXTFunction
{
	OXTExpression *source;
	Properties which;
public:
	OXTKeys()
	{
		source = NULL;
		which = P_UNDEFINED;
	}
	virtual ~OXTKeys();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTKeysDown : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalKeysDown>
{
public:
};

class OXTLength : public OXTUnaryFunctionCtxt<OXTStringRef, integer_t, OXTStringsEvalLength, EE_LENGTH_BADSOURCE, PE_LENGTH_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTLength(){}
    virtual ~OXTLength(){}
};

class OXTLicensed : public OXTConstantFunctionCtxt<bool, OXTLegacyEvalLicensed>
{
	OXTExpression *source;
public:
	OXTLicensed()
	{
		source = NULL;
	}
	virtual ~OXTLicensed();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
};

class OXTLocalLoc : public OXTUnaryFunctionCtxt<OXTPoint, OXTPoint, OXTInterfaceEvalLocalLoc, EE_LOCALLOC_NAP, PE_LOCALLOC_BADPOINT>
{
public:
    OXTLocalLoc(){}
    virtual ~OXTLocalLoc(){}
};

class OXTLocals : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalLocalNames>
{
public:
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
};

class OXTMachine : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalMachine>
{
public:
};

class OXTMacToIso : public OXTUnaryFunctionCtxt<OXTDataRef, OXTDataRef, OXTFiltersEvalMacToIso, EE_MACTOISO_BADSOURCE, PE_MACTOISO_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTMacToIso(){}
    virtual ~OXTMacToIso(){}
};

class OXTMainStacks : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMainStacks>
{
public:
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


class OXTMe : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalMe>
{
public:
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
};

class OXTMenuObject : public OXTConstantFunctionCtxt<OXTStringRef, OXTLegacyEvalMenuObject>
{
public:
};

class OXTMenus : public OXTConstantFunctionCtxt<OXTStringRef, OXTLegacyEvalMenus>
{
public:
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

class OXTMouse : public OXTFunction
{
	OXTExpression *which;
public:
	OXTMouse()
	{
		which = NULL;
	}
	virtual ~OXTMouse();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTMouseChar : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMouseChar>
{
public:
};

class OXTMouseCharChunk : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMouseCharChunk>
{
public:
};

class OXTMouseChunk : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMouseChunk>
{
public:
};

class OXTMouseClick : public OXTConstantFunctionCtxt<bool, OXTInterfaceEvalMouseClick>
{
public:
};

class OXTMouseColor : public OXTConstantFunctionCtxt<OXTColor, OXTInterfaceEvalMouseColor>
{
public:
};

class OXTMouseControl : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMouseControl>
{
public:
};

class OXTMouseH : public OXTConstantFunctionCtxt<integer_t, OXTInterfaceEvalMouseH>
{
public:
};

class OXTMouseLine : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMouseLine>
{
public:
};

class OXTMouseLoc : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMouseLoc>
{
public:
};

class OXTMouseStack : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMouseStack>
{
public:
};

class OXTMouseText : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMouseText>
{
public:
};

class OXTMouseV : public OXTConstantFunctionCtxt<integer_t, OXTInterfaceEvalMouseV>
{
public:
};

class OXTMovie : public OXTConstantFunctionCtxt<OXTStringRef, OXTMultimediaEvalMovie>
{
public:
};

class OXTMovingControls : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalMovingControls>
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

class OXTOpenFiles : public OXTConstantFunctionCtxt<OXTStringRef, OXTFilesEvalOpenFiles>
{
public:
};

class OXTOpenProcesses : public OXTConstantFunctionCtxt<OXTStringRef, OXTFilesEvalOpenProcesses>
{
public:
};

class OXTOpenProcessIds : public OXTConstantFunctionCtxt<OXTStringRef, OXTFilesEvalOpenProcessesIds>
{
public:
};

class OXTOpenSockets : public OXTConstantFunctionCtxt<OXTStringRef, OXTNetworkEvalOpenSockets>
{
public:
};

class OXTOpenStacks : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalOpenStacks>
{
public:
};

class OXTOptionKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalOptionKey>
{
public:
};

class OXTParam : public OXTUnaryFunctionCtxt<integer_t, OXTValueRef, OXTEngineEvalParam, EE_PARAM_BADINDEX, PE_PARAM_BADPARAM>
{
public:
    OXTParam(){}
    virtual ~OXTParam(){}
};

class OXTParamCount : public OXTConstantFunctionCtxt<integer_t, OXTEngineEvalParamCount>
{
public:
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
};

class OXTParams : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalParams>
{
public:
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
};

class OXTPeerAddress : public OXTUnaryFunctionCtxt<OXTNameRef, OXTStringRef, OXTNetworkEvalPeerAddress, EE_HOSTADDRESS_BADSOCKET, PE_PEERADDRESS_BADSOCKET>
{
public:
    OXTPeerAddress(){}
    virtual ~OXTPeerAddress(){}
};

class OXTPendingMessages : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalPendingMessages>
{
public:
};

class OXTPid : public OXTConstantFunctionCtxt<integer_t, OXTFilesEvalProcessId>
{
public:
};

class OXTPlatform : public OXTConstantFunctionCtxt<OXTNameRef, OXTEngineEvalPlatform>
{
public:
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

class OXTProcessor : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalProcessor>
{
public:
};

class OXTPropertyNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalPropertyNames>
{
public:
};

class OXTQTVersion : public OXTConstantFunctionCtxt<OXTStringRef, OXTMultimediaEvalQTVersion>
{
public:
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

class OXTTheResult : public OXTConstantFunctionCtxt<OXTValueRef, OXTEngineEvalResult>
{
public:
};

class OXTScreenColors : public OXTConstantFunctionCtxt<double, OXTInterfaceEvalScreenColors>
{
public:
};

class OXTScreenDepth : public OXTConstantFunctionCtxt<integer_t, OXTInterfaceEvalScreenDepth>
{
public:
};

class OXTScreenLoc : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalScreenLoc>
{
public:
};

class OXTScreenName : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalScreenName>
{
public:
};

class OXTScreenRect : public OXTFunction
{
	bool f_plural;
public:
	OXTScreenRect(bool p_plural)
		: f_plural(p_plural)
	{
	}

	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTScreenType : public OXTConstantFunctionCtxt<OXTNameRef, OXTLegacyEvalScreenType>
{
public:
};

class OXTScreenVendor : public OXTConstantFunctionCtxt<OXTNameRef, OXTLegacyEvalScreenVendor>
{
public:
};

class OXTScriptLimits : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalScriptLimits>
{
public:
};

class OXTSeconds : public OXTConstantFunctionCtxt<double, OXTDateTimeEvalSeconds>
{
public:
};

class OXTSelectedButton : public OXTFunction
{
	OXTExpression *family;
	OXTChunk *object;
	Boolean bg;
public:
	OXTSelectedButton()
	{
		family = NULL;
		object = NULL;
		bg = False;
	}
	virtual ~OXTSelectedButton();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTSelectedChunk : public OXTFunction
{
	OXTChunk *object;
public:
	OXTSelectedChunk()
	{
		object = NULL;
	}
	virtual ~OXTSelectedChunk();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTSelectedField : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalSelectedField>
{
public:
};

class OXTSelectedImage : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalSelectedImage>
{
public:
};

class OXTSelectedLine : public OXTFunction
{
	OXTChunk *object;
public:
	OXTSelectedLine()
	{
		object = NULL;
	}
	virtual ~OXTSelectedLine();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTSelectedLoc : public OXTFunction
{
	OXTChunk *object;
public:
	OXTSelectedLoc()
	{
		object = NULL;
	}
	virtual ~OXTSelectedLoc();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTSelectedObject : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalSelectedObject>
{
public:
};

class OXTSelectedText : public OXTFunction
{
	OXTChunk *object;
public:
	OXTSelectedText()
	{
		object = NULL;
	}
	virtual ~OXTSelectedText();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTShell : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTFilesEvalShell, EE_SHELL_BADSOURCE, PE_SHELL_BADPARAM>
{
public:
    OXTShell(){}
    virtual ~OXTShell(){}
};

class OXTShiftKey : public OXTConstantFunctionCtxt<OXTNameRef, OXTInterfaceEvalShiftKey>
{
public:
};

class OXTSound : public OXTConstantFunctionCtxt<OXTStringRef, OXTMultimediaEvalSound>
{
public:
};

class OXTStacks : public OXTConstantFunctionCtxt<OXTStringRef, OXTInterfaceEvalStacks>
{
public:
};

class OXTStackSpace : public OXTConstantFunctionCtxt<integer_t, OXTLegacyEvalStackSpace>
{
public:
};

class OXTSysError : public OXTConstantFunctionCtxt<uinteger_t, OXTEngineEvalSysError>
{
public:
};

class OXTSystemVersion : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalSystemVersion>
{
public:
};

class OXTTarget : public OXTConstantFunction
{
	Boolean contents;
public:
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

// MW-2008-11-05: [[ Owner Reference ]] The owner function syntax class.
class OXTOwner : public OXTFunction
{
	OXTChunk *object;
public:
	OXTOwner(void)
	{
		object = NULL;
	}
	~OXTOwner(void);
	virtual Parse_stat parse(OXTScriptPoint&, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTTempName : public OXTConstantFunctionCtxt<OXTStringRef, OXTFilesEvalTempName>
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

class OXTTopStack : public OXTFunction
{
	OXTExpression *which;
public:
	OXTTopStack()
	{
		which = NULL;
	}
	virtual ~OXTTopStack();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTUnicodeCharToNum : public OXTUnaryFunctionCtxt<OXTStringRef, uinteger_t, OXTStringsEvalUnicodeCharToNum,
    EE_CHARTONUM_BADSOURCE, PE_CHARTONUM_BADPARAM> // FIXME
{
public:
    virtual bool ispure(void) const { return true; }
    OXTUnicodeCharToNum(){}
    virtual ~OXTUnicodeCharToNum(){}
};

class OXTUniDecode : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *language;
public:
	OXTUniDecode()
	{
		source = NULL;
		language = NULL;
	}
	virtual ~OXTUniDecode();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTUniEncode : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *language;
public:
	OXTUniEncode()
	{
		source = NULL;
		language = NULL;
	}
	virtual ~OXTUniEncode();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTUrlDecode : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTFiltersEvalUrlDecode, EE_URLDECODE_BADSOURCE, PE_URLDECODE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTUrlDecode(){}
    virtual ~OXTUrlDecode(){}
};

class OXTUrlEncode : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTFiltersEvalUrlEncode, EE_URLENCODE_BADSOURCE, PE_URLENCODE_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTUrlEncode(){}
    virtual ~OXTUrlEncode(){}
};

class OXTUrlStatus : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTNetworkEvalUrlStatus, EE_URLSTATUS_BADSOURCE, PE_URLSTATUS_BADPARAM>
{
public:
    OXTUrlStatus(){}
    virtual ~OXTUrlStatus(){}
};

class OXTValue : public OXTFunction
{
	OXTExpression *source;
	OXTChunk *object;
public:
	OXTValue()
	{
		source = NULL;
		object = NULL;
	}
	virtual ~OXTValue();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTVariables : public OXTConstantFunctionCtxt<OXTStringRef, OXTEngineEvalVariableNames>
{
public:
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
};

class OXTVersion : public OXTConstantFunctionCtxt<OXTNameRef, OXTEngineEvalVersion>
{
public:
};

class OXTWaitDepth : public OXTConstantFunctionCtxt<integer_t, OXTInterfaceEvalWaitDepth>
{
public:
};

class OXTWeekDayNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTDateTimeEvalWeekDayNames>
{
public:
};

class OXTWithin : public OXTFunction
{
	OXTChunk *object;
	OXTExpression *point;
public:
	OXTWithin()
	{
		object = NULL;
		point = NULL;
	}
	virtual ~OXTWithin();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
    virtual void eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value);
};

// platform specific functions in funcs.cpp

class OXTMacSetIcon : public OXTFunction
{
	OXTExpression *m_icon_path;
	OXTExpression *m_file_path;
public:
	OXTMacSetIcon()
	{
		m_icon_path = m_file_path = NULL;
	}
	virtual ~OXTMacSetIcon();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTMCISendString : public OXTFunction
{
	OXTExpression *string;
public:
	OXTMCISendString()
	{
		string = NULL;
	}
	virtual ~OXTMCISendString();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
    virtual void eval_ctxt(OXTExecContext& ctxt, OXTExecValue &r_value);
};

class OXTDeleteRegistry : public OXTUnaryFunctionCtxt<OXTStringRef, bool, OXTFilesEvalDeleteRegistry, EE_SETREGISTRY_BADEXP, PE_SETREGISTRY_BADPARAM>
{
public:
    OXTDeleteRegistry(){}
    virtual ~OXTDeleteRegistry(){}
};

class OXTListRegistry : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTFilesEvalListRegistry, EE_SETREGISTRY_BADEXP, PE_SETREGISTRY_BADPARAM>
{
public:
    OXTListRegistry(){}
    virtual ~OXTListRegistry(){}
};

class OXTQueryRegistry : public OXTFunction
{
	OXTExpression *key;
	OXTExpression *type;
public:
	OXTQueryRegistry()
	{
		key = type = NULL;
	}
	virtual ~OXTQueryRegistry();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTSetRegistry : public OXTFunction
{
	OXTExpression *key;
	OXTExpression *value;
	OXTExpression *type;
public:
	OXTSetRegistry()
	{
		key = value = type = NULL;
	}
	virtual ~OXTSetRegistry();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTCopyResource : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *dest;
	OXTExpression *type;
	OXTExpression *name;
	OXTExpression *newid;
public:
	OXTCopyResource()
	{
		source = dest = type = name = newid = NULL;
	}
	virtual ~OXTCopyResource();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTDeleteResource : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *type;
	OXTExpression *name;
public:
	OXTDeleteResource()
	{
		source = type = name = NULL;
	}
	virtual ~OXTDeleteResource();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTGetResource : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *type;
	OXTExpression *name;
public:
	OXTGetResource()
	{
		source = type = name = NULL;
	}
	virtual ~OXTGetResource();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTGetResources : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *type;
public:
	OXTGetResources()
	{
		source = type = NULL;
	}
	virtual ~OXTGetResources();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &e);
};

class OXTSetResource : public OXTFunction
{
	OXTExpression *source;
	OXTExpression *type;
	OXTExpression *id;
	OXTExpression *name;
	OXTExpression *flags;
	OXTExpression *value;
public:
	OXTSetResource()
	{
		source = type = id = name = flags = value = NULL;
	}
	virtual ~OXTSetResource();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTSpecialFolderPath : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTFilesEvalSpecialFolderPath, EE_SPECIALFOLDERPATH_BADPARAM, PE_SPECIALFOLDERPATH_BADTYPE>
{
public:
    OXTSpecialFolderPath(){}
    virtual ~OXTSpecialFolderPath(){}
};

class OXTShortFilePath : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTFilesEvalShortFilePath, EE_SHORTFILEPATH_BADSOURCE, PE_SHORTFILEPATH_BADPARAM>
{
public:
    OXTShortFilePath(){}
    virtual ~OXTShortFilePath(){}
};

class OXTLongFilePath : public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTFilesEvalLongFilePath, EE_LONGFILEPATH_BADSOURCE, PE_LONGFILEPATH_BADPARAM>
{
public:
    OXTLongFilePath(){}
    virtual ~OXTLongFilePath(){}
};

class OXTAlternateLanguages : public OXTConstantFunctionCtxt<OXTStringRef, OXTScriptingEvalAlternateLanguages>
{
public:
};

class OXTAliasReference: public OXTUnaryFunctionCtxt<OXTStringRef, OXTStringRef, OXTFilesEvalAliasReference, EE_ALIASREFERENCE_BADSOURCE, PE_ALIASREFERENCE_BADPARAM>
{
public:
    OXTAliasReference(){}
    virtual ~OXTAliasReference(){}
};

class OXTCipherNames : public OXTConstantFunctionCtxt<OXTStringRef, OXTSecurityEvalCipherNames>
{
public:
};

// Math functions in funcsm.cpp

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

class OXTMD5Digest : public OXTUnaryFunctionCtxt<OXTDataRef, OXTDataRef, OXTFiltersEvalMD5Digest, EE_MD5DIGEST_BADSOURCE, PE_MD5DIGEST_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTMD5Digest(){}
	virtual ~OXTMD5Digest(){}
};

class OXTSHA1Digest : public OXTUnaryFunctionCtxt<OXTDataRef, OXTDataRef, OXTFiltersEvalSHA1Digest, EE_SHA1DIGEST_BADSOURCE, PE_SHA1DIGEST_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
	OXTSHA1Digest(){}
	virtual ~OXTSHA1Digest(){}
};

class OXTMessageDigestFunc: public OXTFunction
{
	OXTAutoPointer<OXTExpression> m_data;
	OXTAutoPointer<OXTExpression> m_type;

public:
	virtual ~OXTMessageDigestFunc(void) {};
	virtual Parse_stat parse(OXTScriptPoint &sp, Boolean the);
    virtual void eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value);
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

class OXTStdDev : public OXTParamFunctionCtxt<OXTMathEvalSampleStdDev, EE_STDDEV_BADSOURCE, PE_STDDEV_BADPARAM>
{
public:
    virtual bool ispure(void) const { return true; }
    OXTStdDev(){}
    virtual ~OXTStdDev(){}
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

class OXTTextHeightSum : public OXTFunction
{
	OXTChunk *object;
public:
	OXTTextHeightSum()
	{
		object = NULL;
	}
	virtual ~OXTTextHeightSum();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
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
// MDW-2014-08-23 : [[ feature_floor ]]

class OXTHTTPProxyForURL: public OXTFunction
{
	OXTExpression *url;
	OXTExpression *host;
	OXTExpression *pac;

public:
	OXTHTTPProxyForURL(void)
	{
		url = NULL;
		host = NULL;
		pac = NULL;
	}

	virtual ~OXTHTTPProxyForURL(void);

	virtual Parse_stat parse(OXTScriptPoint& sp, Boolean the);
	virtual void eval_ctxt(OXTExecContext &, OXTExecValue &);
};

class OXTRandomBytes: public OXTUnaryFunctionCtxt<uinteger_t, OXTDataRef, OXTSecurityEvalRandomBytes, EE_RANDOMBYTES_BADCOUNT, PE_RANDOMBYTES_BADPARAM>
{
public:
    OXTRandomBytes(void){}
    virtual ~OXTRandomBytes(void){}
};

// MW-2012-10-08: [[ HitTest ]] controlAtLoc and controlAtScreenLoc function.
class OXTControlAtLoc: public OXTUnaryFunction
{
    OXTExpression *location;
	bool is_screen : 1;
	
public:
    OXTControlAtLoc(bool p_is_screen)
    {
        location = NULL;
		is_screen = p_is_screen;
	}
	
    virtual ~OXTControlAtLoc();
    Parse_stat parse(OXTScriptPoint &sp, Boolean the);
    virtual void eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value);
};

// MW-20113-05-08: [[ Uuid ]] The uuid generation function.
class OXTUuidFunc: public OXTFunction
{
	OXTExpression *type;
	OXTExpression *namespace_id;
	OXTExpression *name;
	
public:
	OXTUuidFunc(void)
	{
		type = nil;
		namespace_id = nil;
		name = nil;
	}
	
	virtual ~OXTUuidFunc(void);
	virtual Parse_stat parse(OXTScriptPoint &sp, Boolean the);
    virtual void eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value);
};

// MERG-2013-08-14: [[ MeasureText ]] Measure text relative to the effective font on an object
class OXTMeasureText: public OXTFunction
{
    OXTChunk *m_object;
    OXTExpression *m_text;
    OXTExpression *m_mode;
    bool m_is_unicode;
    
public:
    OXTMeasureText(bool p_is_unicode)
    {
        m_object = nil;
        m_text = nil;
        m_mode = nil;
        m_is_unicode = p_is_unicode;
    }
    
    virtual ~OXTMeasureText(void);
	virtual Parse_stat parse(OXTScriptPoint &sp, Boolean the);
    virtual void eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value);
};

#endif



