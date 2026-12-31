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
   Seth Morrow (2026), Mark Wieder (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "parsedef.h"
#include "filedefs.h"

#include "scriptpt.h"
#include "chunk.h"

#include "exec-files.h"
#include "exec-interface-functions.h"

#include "thereis.h"

////////////////////////////////////////////////////////////////////////////////

OXTThere::~OXTThere()
{
	delete object;
}

Parse_stat OXTThere::parse(OXTScriptPoint &sp, Boolean the)
{
	Symbol_type type;
	const LT *te;

	initpoint(sp);
	if (sp.skip_token(SP_FACTOR, TT_BINOP, O_IS) != PS_NORMAL)
	{
		sp.adderror(PE_THERE_NOIS);
		return PS_ERROR;
	}
	if (sp.skip_token(SP_FACTOR, TT_UNOP, O_NOT) == PS_NORMAL)
		form = IT_NOT;
	sp.skip_token(SP_VALIDATION, TT_UNDEFINED, IV_UNDEFINED);
	if (sp.next(type) != PS_NORMAL)
	{
		sp.adderror(PE_THERE_NOOBJECT);
		return PS_ERROR;
	}
	if (sp.lookup(SP_THERE, te) != PS_NORMAL)
	{
		sp.backup();
		object = new (nothrow) OXTChunk(False);
		if (object->parse(sp, False) != PS_NORMAL)
		{
			sp.adderror(PE_THERE_NOOBJECT);
			return PS_ERROR;
		}
		right = new (nothrow) OXTExpression(); // satisfy check in scriptpt.parse
	}
	else
	{
		mode = (There_mode)te->which;
		if (sp.parseexp(True, False, &right) != PS_NORMAL)
		{
			sp.adderror(PE_THERE_BADFILE);
			return PS_ERROR;
		}
	}
	return PS_BREAK;
}

void OXTThere::eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value)
{
	bool t_result;

	if (object == NULL)
	{
        OXTAutoStringRef t_string;

        if (!ctxt . EvalExprAsStringRef(right, EE_THERE_BADSOURCE, &t_string))
            return;

		switch (mode)
		{
		case TM_PROCESS:
			if (form == IT_NORMAL)
				OXTFilesEvalThereIsAProcess(ctxt, *t_string, t_result);
			else
				OXTFilesEvalThereIsNotAProcess(ctxt, *t_string, t_result);
			break;
		case TM_FILE:
			if (form == IT_NORMAL)
				OXTFilesEvalThereIsAFile(ctxt, *t_string, t_result);
			else
				OXTFilesEvalThereIsNotAFile(ctxt, *t_string, t_result);
			break;
        // AL-2014-10-02: [[ Bug 13579 ]] Default behavior is to check if there is a folder.
        // In particular, this is the codepath for 'there is a url' for some reason.
		case TM_DIRECTORY:
        default:
			if (form == IT_NORMAL)
				OXTFilesEvalThereIsAFolder(ctxt, *t_string, t_result);
			else
				OXTFilesEvalThereIsNotAFolder(ctxt, *t_string, t_result);
			break;
		}
	}
	else
	{
		if (form == IT_NORMAL)
			OXTInterfaceEvalThereIsAnObject(ctxt, object, t_result);
		else
			OXTInterfaceEvalThereIsNotAnObject(ctxt, object, t_result);
	}

    if (!ctxt.HasError())
        OXTExecValueTraits<bool>::set(r_value, t_result);
}

////////////////////////////////////////////////////////////////////////////////
