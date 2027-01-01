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

//
// Keyword class declarations
//
#ifndef	KEYWORDS_H
#define	KEYWORDS_H

#include "statemnt.h"
#include "express.h"

class OXTScriptPoint;
class OXTExpression;

class OXTGlobal : public OXTStatement
{
public:
	virtual Parse_stat parse(OXTScriptPoint &);
    virtual void exec_ctxt(OXTExecContext &ctxt)
    {
	}
	virtual uint4 linecount()
	{
		return 0;
	}
};

class OXTLocaltoken : public OXTStatement
{
protected:
	Boolean constant;
public:
	virtual Parse_stat parse(OXTScriptPoint &);
    virtual void exec_ctxt(OXTExecContext &ctxt)
    {
	}
	virtual uint4 linecount()
	{
		return 0;
	}
};

class OXTLocalVariable : public OXTLocaltoken
{
public:
	OXTLocalVariable()
	{
		constant = False;
	}
};

class OXTLocalConstant : public OXTLocaltoken
{
public:
	OXTLocalConstant()
	{
		constant = True;
	}
};

class OXTIf : public OXTStatement
{
	OXTExpression *cond;
	OXTStatement *thenstatements;
	OXTStatement *elsestatements;
	// OXT-Beyond: whether there is an "if" in it, which can have another in it
	bool m_has_if;
public:
	OXTIf()
	{
		cond = NULL;
		thenstatements = NULL;
		elsestatements = NULL;
		m_has_if = false;
	}
	~OXTIf();
	virtual Parse_stat parse(OXTScriptPoint &);
	virtual void exec_ctxt(OXTExecContext &ctxt);
	virtual uint4 linecount();
};

class OXTRepeat : public OXTStatement
{
	Repeat_form form;
	OXTExpression *startcond;
	OXTExpression *endcond;
	OXTVarref *loopvar;
	real8 stepval;
	OXTExpression *step;
	OXTStatement *statements;
	File_unit each;
	// OXT-Beyond: the compile step's choice for the "with" form (parse).
	bool m_fast_counter;
public:
	OXTRepeat();
	~OXTRepeat();
	virtual Parse_stat parse(OXTScriptPoint &);
	virtual void exec_ctxt(OXTExecContext&);
	virtual uint4 linecount();
};

class OXTExit : public OXTStatement
{
	Exec_stat exit;
public:
	virtual Parse_stat parse(OXTScriptPoint &sp);
	virtual void exec_ctxt(OXTExecContext&);
	virtual uint4 linecount();
};

class OXTNext : public OXTStatement
{
public:
	virtual Parse_stat parse(OXTScriptPoint &sp);
	virtual void exec_ctxt(OXTExecContext&);
	virtual uint4 linecount();
};

class OXTPass : public OXTStatement
{
	Boolean all;
public:
	OXTPass()
	{
		all = False;
	}
	virtual Parse_stat parse(OXTScriptPoint &sp);
	virtual void exec_ctxt(OXTExecContext&);
	virtual uint4 linecount();
};

class OXTBreak : public OXTStatement
{
public:
	virtual void exec_ctxt(OXTExecContext&);
	virtual uint4 linecount();
};

// OXT-Beyond: A case of a switch: what is compared, and the number of the
//   statements before it.
struct OXTSwitchCase
{
	OXTExpression *value;
	uindex_t offset;
};

class OXTSwitch : public OXTStatement
{
	OXTExpression *cond;
	OXTSwitchCase *cases;
	OXTStatement *statements;
	// (The number of the statements before it, or -1.)
	index_t defaultcase;
	uindex_t ncases;
	uindex_t m_case_room;
public:
	OXTSwitch()
	{
		cond = NULL;
		cases = NULL;
		statements = NULL;
		defaultcase = -1;
		ncases = 0;
		m_case_room = 0;
	}
	~OXTSwitch();
	virtual Parse_stat parse(OXTScriptPoint &sp);
	virtual void exec_ctxt(OXTExecContext &);
	virtual uint4 linecount();
};

class OXTThrowKeyword : public OXTStatement
{
	OXTExpression *error;
public:
	OXTThrowKeyword()
	{
		error = NULL;
	}
	~OXTThrowKeyword();
	virtual Parse_stat parse(OXTScriptPoint &sp);
	virtual void exec_ctxt(OXTExecContext &);
	virtual uint4 linecount();
};

class OXTTry : public OXTStatement
{
	OXTStatement *trystatements;
	OXTStatement *catchstatements;
	OXTStatement *finallystatements;
	OXTVarref *errorvar;
public:
	OXTTry()
	{
		trystatements = catchstatements = finallystatements = NULL;
		errorvar = NULL;
	}
	~OXTTry();
	virtual Parse_stat parse(OXTScriptPoint &);
	virtual void exec_ctxt(OXTExecContext&);
	virtual uint4 linecount();
};

////////////////////////////////////////////////////////////////////////////////

class OXTGet : public OXTStatement
{
	OXTExpression *value;
public:
	OXTGet()
	{
		value = NULL;
	}
	virtual ~OXTGet();
	virtual Parse_stat parse(OXTScriptPoint &);
	virtual void exec_ctxt(OXTExecContext&);
};

class OXTReturn : public OXTStatement
{
    enum Kind
    {
        kReturn,
        kReturnValue,
        kReturnError,
        kReturnWithUrlResult,
    };
	OXTExpression *source;
	OXTExpression *extra_source;
    Kind kind;
public:
	OXTReturn()
	{
        source = NULL;
        extra_source = NULL;
        kind = kReturn;
	}
	virtual ~OXTReturn();
	virtual Parse_stat parse(OXTScriptPoint &);
    virtual void exec_ctxt(OXTExecContext &ctxt);
	virtual uint4 linecount();
};

class OXTHandref
{
    OXTNewAutoNameRef name;
    OXTParameter *params;
    OXTHandler *handler;
    struct
    {
        unsigned container_count : 16;
        bool resolved : 1;
        bool global_handler : 1;
    };

public:
    OXTHandref(OXTNameRef name);
    ~OXTHandref(void);
    
    OXTParameter** getparams(void) { return &params; }
    
    void parse(void);
    void exec(OXTExecContext& ctxt, uint2 line, uint2 pos, bool is_function);
};

class OXTComref : public OXTStatement
{
    OXTHandref command;
public:
    OXTComref(OXTNameRef n);
    virtual ~OXTComref();
    virtual Parse_stat parse(OXTScriptPoint &);
    virtual void exec_ctxt(OXTExecContext&);
};

class OXTFuncref : public OXTExpression
{
    OXTHandref function;
public:
    OXTFuncref(OXTNameRef);
    virtual ~OXTFuncref();
    virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
    void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
};

////////////////////////////////////////////////////////////////////////////////

#endif
