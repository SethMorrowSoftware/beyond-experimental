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
// OXTExpression class declarations
//
#ifndef	EXPRESSION_H
#define	EXPRESSION_H

#define MAX_EXP 7

#ifndef __OXT_EXEC__
#include "exec-context.h"
#include "exec-traits.h"
#endif

// OXT-Beyond: the compiled tier (operator.h)
class OXTExpressionCompiler;

class OXTExpression
{
	// OXT-Beyond: it takes the operators of a long expression out of each other
	friend class OXTOperatorChain;

protected:
	uint2 line;
	uint2 pos;
	Factor_rank rank;
	OXTExpression *root;
	OXTExpression *left;
	OXTExpression *right;

public:
	OXTExpression();
	virtual ~OXTExpression();
	
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);

	
	// Evaluate the expression as its natural type basic type (note that
	// execvalue's cannot be set/enum/custom, they should all be resolved
	// to the appropriate basic type first!). This form should be used for
	// descendents of OXTExpression which are an umbrella for many syntax forms
	// and thus have variant return type (such as OXTProperty).

	virtual void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
	
	// Evaluate the expression as a container, and place the reference to
	// the container's value in r_ref.
    // EP-less version of evaluation functions
    virtual bool evalcontainer(OXTExecContext& ctxt, OXTContainer& r_container);

	// OXT-Beyond: Where the pointer is to the side that is worked out first and always is,
	// or nil when no side is. An operator with only one side has it on the right.
	virtual OXTExpression **getfirst(void);

	// Return the var-ref which lies at the root of this expression. 
	// A return value of NULL means that there is no root variable.
	// The purpose of this call is to analyze (after parsing) whether the
	// left and right hand side of an variable mutation command share the
	// same variable. It is designed to be used at parse-time, not exec-time.
	virtual OXTVarref *getrootvarref(void);

	// OXT-Beyond: constant expressions ("constant kMsg = "a" & return &
	// "b"", OXTLocaltoken::parse). A constant's value is worked out once,
	// when the script is compiled, so it may be made only of what gives the
	// same value whenever and wherever that is: literals, constants, the
	// operators, and the functions on a written list (those that read
	// nothing but their parameters). This returns the first part of the
	// expression that is none of those, or nil if there is none. The
	// default is the expression itself: an expression is refused unless its
	// class says otherwise, so that a function that reads the clock, a
	// file, the screen or the platform can never freeze a value that holds
	// on one computer at one moment into a script.
	virtual OXTExpression *findnonstatic(void);

	// Where the expression begins in the script, as initpoint set it (0, 0
	// if it never did)
	void getpoint(uint2 &r_line, uint2 &r_pos) const
	{
		r_line = line;
		r_pos = pos;
	}
	
	// OXT-Beyond: the compiled tier (operator.h, OXTcompiledexpressions;
	// operator.cpp). Add to p_compiler the instructions that work out what
	// eval_ctxt gives, as a number, or as true or false when p_truth is
	// true, while the values they meet are ones they take, and return true;
	// or return false, as here, for an expression the tier does not compile.
	virtual bool compile(OXTExpressionCompiler& p_compiler, bool p_truth)
	{
		return false;
	}
	
	//////////
	
	template <typename T>
	void eval(OXTExecContext& ctxt, T& r_value)
	{
		eval_typed(ctxt, OXTExecValueTraits<T>::type_enum, &r_value);
    }
	
	// This method evaluates the the OXTExpression as the specified type. The
	// value ptr should be a pointer to the appropriate native value to store
	// the result.
	void eval_typed(OXTExecContext& ctxt, OXTExecValueType return_type, void* return_value);
	
	//////////
	
	void setrank(Factor_rank newrank)
	{
		rank = newrank;
	}
	void setroot(OXTExpression *newroot)
	{
		root = newroot;
	}
	void setleft(OXTExpression *newleft)
	{
		left = newleft;
	}
	void setright(OXTExpression *newright)
	{
		right = newright;
	}
	Factor_rank getrank()
	{
		return rank;
	}
	OXTExpression *getroot()
	{
		return root;
	}
	OXTExpression *getleft()
	{
		return left;
	}
	OXTExpression *getright()
	{
		return right;
	}
	Parse_stat getexps(OXTScriptPoint &sp, OXTExpression *earray[], uint2 &ecount);
	void freeexps(OXTExpression *earray[], uint2 ecount);
	Parse_stat get0params(OXTScriptPoint &);
	Parse_stat get0or1param(OXTScriptPoint &sp, OXTExpression **exp, Boolean the);
	Parse_stat get1param(OXTScriptPoint &, OXTExpression **exp, Boolean the);
    Parse_stat get0or1or2params(OXTScriptPoint &, OXTExpression **e1,
                                OXTExpression **e2, Boolean the);
	Parse_stat get1or2params(OXTScriptPoint &, OXTExpression **e1,
	                         OXTExpression **e2, Boolean the);
	Parse_stat get2params(OXTScriptPoint &, OXTExpression **e1, OXTExpression **e2);
	Parse_stat get2or3params(OXTScriptPoint &, OXTExpression **exp1,
	                         OXTExpression **exp2, OXTExpression **exp3);
	Parse_stat get3params(OXTScriptPoint &, OXTExpression **exp1,
	                      OXTExpression **exp2, OXTExpression **exp3);
	Parse_stat get4or5params(OXTScriptPoint &, OXTExpression **exp1,
	                         OXTExpression **exp2, OXTExpression **exp3,
	                         OXTExpression **exp4, OXTExpression **exp5);
	Parse_stat get6params(OXTScriptPoint &, OXTExpression **exp1,
	                      OXTExpression **exp2, OXTExpression **exp3,
	                      OXTExpression **exp4, OXTExpression **exp5,
	                      OXTExpression **exp6);
	Parse_stat getvariableparams(OXTScriptPoint &sp, uint32_t p_min_params, uint32_t p_param_count, ...);
	Parse_stat getparams(OXTScriptPoint &spt, OXTParameter **params);
	void initpoint(OXTScriptPoint &);

	// OXT-Beyond: findnonstatic for an expression made of its operands (left
	// and right) alone, as the operators are
	OXTExpression *findnonstaticoperands(void);

	static bool compare_array_element(void *context, OXTArrayRef array, OXTNameRef key, OXTValueRef value);
    
private:
    /* The single parameter is parsed to the 'single' argument of parseexp -
     * for 0 param fetches this is False, for others this is True. */
    Parse_stat gettheparam(OXTScriptPoint& sp, Boolean single, OXTExpression** exp);
};

#endif
