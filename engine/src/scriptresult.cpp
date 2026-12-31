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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtstring.h"
#include "oxtutility.h"

#include "exec-context.h"
#include "scriptresult.h"
#include "variable.h"

////////////////////////////////////////////////////////////////////////////////

// How the last handler has returned the result. Whatever else sets it leaves this as it
// is, unless it comes from an OXTExecContext
enum OXTExecResultMode
{
    kOXTExecResultModeReturn,
    kOXTExecResultModeReturnValue,
    kOXTExecResultModeReturnError,
};

static OXTVariable *s_result = nil;
static OXTExecResultMode s_mode = kOXTExecResultModeReturn;

////////////////////////////////////////////////////////////////////////////////

bool OXTScriptResultInitialize(void)
{
	OXTScriptResultFinalize();
	return OXTVariable::createwithname(OXTNAME("MCresult"), s_result);
}

void OXTScriptResultFinalize(void)
{
	delete s_result;
	s_result = nil;
	s_mode = kOXTExecResultModeReturn;
}

void OXTScriptResultClear(void)
{
	s_result->clear();
}

void OXTScriptResultSet(const OXTString& p_text)
{
	s_result->copysvalue(p_text);
}

bool OXTScriptResultSetValue(OXTValueRef p_value)
{
	return s_result->setvalueref(p_value);
}

void OXTScriptResultSetNumber(double p_number)
{
	s_result->setnvalue(p_number);
}

bool OXTScriptResultIsClear(void)
{
	return s_result->isclear();
}

bool OXTScriptResultIsEmpty(void)
{
	return s_result->isempty();
}

OXTValueRef OXTScriptResultGet(void)
{
	return s_result->getvalueref();
}

bool OXTScriptResultCopy(OXTValueRef& r_value)
{
	return s_result != nil && s_result->copyasvalueref(r_value);
}

OXTVariable *OXTScriptResultGetVariable(void)
{
	return s_result;
}

////////////////////////////////////////////////////////////////////////////////

void OXTExecContext::SetTheResultToEmpty(void)
{
	s_result->clear();
	s_mode = kOXTExecResultModeReturn;
}

void OXTExecContext::SetTheResultToValue(OXTValueRef p_value)
{
	s_result->setvalueref(p_value);
	s_mode = kOXTExecResultModeReturn;
}

void OXTExecContext::SetTheResultToStaticCString(const char *p_cstring)
{
	s_result->copysvalue(p_cstring);
	s_mode = kOXTExecResultModeReturn;
}

void OXTExecContext::SetTheResultToNumber(real64_t p_value)
{
	s_result->setnvalue(p_value);
	s_mode = kOXTExecResultModeReturn;
}

void OXTExecContext::GiveCStringToResult(char *p_cstring)
{
	s_result->grab(p_cstring, OXTCStringLength(p_cstring));
	s_mode = kOXTExecResultModeReturn;
}

void OXTExecContext::SetTheResultToCString(const char *p_string)
{
	s_result->copysvalue(p_string);
	s_mode = kOXTExecResultModeReturn;
}

void OXTExecContext::SetTheResultToBool(bool p_bool)
{
	s_result->copysvalue(p_bool ? OXTtruestring : OXTfalsestring);
	s_mode = kOXTExecResultModeReturn;
}

void OXTExecContext::SetTheReturnError(OXTValueRef p_value)
{
	s_result->setvalueref(p_value);
	s_mode = kOXTExecResultModeReturnError;
}

void OXTExecContext::SetTheReturnValue(OXTValueRef p_value)
{
	s_result->setvalueref(p_value);
	s_mode = kOXTExecResultModeReturnValue;
}

////////////////////////////////////////////////////////////////////////////////

void OXTScriptResultFinishCommand(OXTExecContext& ctxt)
{
	if (s_mode == kOXTExecResultModeReturnValue)
	{
		OXTAutoValueRef t_value;
		if (!s_result->copyasvalueref(&t_value))
		{
			ctxt.Throw();
			return;
		}

		ctxt.SetItToValue(*t_value);
		ctxt.SetTheResultToEmpty();
	}
	else if (s_mode == kOXTExecResultModeReturnError)
	{
		ctxt.SetItToEmpty();
		s_mode = kOXTExecResultModeReturn;
	}
}

void OXTScriptResultFinishFunction(OXTExecContext& ctxt, OXTExecValue& r_value)
{
	if (s_mode == kOXTExecResultModeReturnError)
	{
		OXTExecTypeSetValueRef(r_value, OXTValueRetain(kOXTEmptyString));
		s_mode = kOXTExecResultModeReturn;
		return;
	}

	// OXT-Beyond: the compile step's call protocol (OXT_FAST_PATHS). A
	//   result that holds a number (see OXTReturn::exec_ctxt) is the
	//   function's value as it is, where eval made a number value of it
	//   (OXTNumberCreateWithReal), which is what the caller makes of it
	//   when it needs a value. Every other result goes through eval.
	double t_number;
	if (s_mode == kOXTExecResultModeReturn && OXTfastpaths && s_result->fetchdouble(t_number))
	{
		r_value . double_value = t_number;
		r_value . type = kOXTExecValueTypeDouble;
		return;
	}

	if (!s_result->copyasvalueref(r_value . valueref_value))
	{
		ctxt.Throw();
		return;
	}
	r_value . type = kOXTExecValueTypeValueRef;

	if (s_mode == kOXTExecResultModeReturnValue)
		ctxt.SetTheResultToEmpty();
}

////////////////////////////////////////////////////////////////////////////////

OXTScriptResultKeeper::OXTScriptResultKeeper(void)
	: m_mode(s_mode)
{
	m_value . type = kOXTExecValueTypeNone;
	if (s_result == nil)
		return;

	// (The value is set aside, not the variable: externals are given the result as the
	// variable it was when the first of them asked, OXTExternalContextQuery)
	s_result->exchangevalue(m_value);
	s_mode = kOXTExecResultModeReturn;
}

OXTScriptResultKeeper::~OXTScriptResultKeeper(void)
{
	if (s_result != nil)
	{
		s_result->exchangevalue(m_value);
		s_mode = static_cast<OXTExecResultMode>(m_mode);
	}
	OXTExecTypeRelease(m_value);
}

////////////////////////////////////////////////////////////////////////////////
