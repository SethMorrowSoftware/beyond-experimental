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
   Seth Morrow (2026), Emily-Elizabeth Howard (2026) and Tom Perry (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "exec.h"
#include "handler.h"
#include "hndlrlst.h"
#include "mcerror.h"
#include "messagepath.h"
#include "object.h"
#include "scriptresult.h"

#include "mcstring.h"

////////////////////////////////////////////////////////////////////////////////

// Script that an object runs and that is not its own: statements, as "do" and "send" have them,
// and an expression

Exec_stat MCObject::domess(MCStringRef sptr, MCParameter* p_args, bool p_ignore_errors, MCStringRef *r_parse_errors)
{
	// What runs may delete the object
	MCObjectKeeper t_keeper(this, MCObjectKeeper::kIsFreed);

	MCAutoStringRef t_temp_script;
	/* UNCHECKED */ MCStringFormat(&t_temp_script, "on message\n%@\nend message\n", sptr);
	
	MCHandlerlist *handlist = new (nothrow) MCHandlerlist;
	// SMR 1947, suppress parsing errors, unless the caller wants them; then
	// they are collected on their own and the parse error list is restored.
	Parse_stat t_parse_stat;
	if (r_parse_errors != nil)
	{
		MCAutoStringRef t_old_parse_errors;
		/* UNCHECKED */ MCperror->copyasstringref(&t_old_parse_errors);
		MCperror->clear();
		t_parse_stat = handlist->parse(this, *t_temp_script);
		if (t_parse_stat != PS_NORMAL)
			/* UNCHECKED */ MCperror->copyasstringref(*r_parse_errors);
		MCperror->copystringref(*t_old_parse_errors, False);
	}
	else
	{
		MCErrorsLocked t_locked;
		t_parse_stat = handlist->parse(this, *t_temp_script);
	}
	if (t_parse_stat != PS_NORMAL)
	{
		delete handlist;
		return ES_ERROR;
	}
	MCMessageTarget t_target(this);
	MCHandler *hptr;
    handlist->findhandler(HT_MESSAGE, MCM_message, hptr);

    MCExecContext ctxt(this, handlist, hptr);
	Exec_stat stat;
	{
		MCErrorDialogsLocked t_locked;
		stat = hptr->exec(ctxt, p_args);
	}
	delete handlist;
	if (stat == ES_NORMAL)
		return ES_NORMAL;
    else
    {
        if (p_ignore_errors)
            MCeerror->clear(); // clear out bogus error messages
        return ES_ERROR;
    }
}

void MCObject::eval(MCExecContext &ctxt, MCStringRef p_script, MCValueRef &r_value)
{
	MCAutoStringRef t_temp_script;
	/* UNCHECKED */ MCStringFormat(&t_temp_script, "on eval\nreturn %@\nend eval\n", p_script);
	
	MCHandlerlist *handlist = new (nothrow) MCHandlerlist;
	if (handlist->parse(this, *t_temp_script) != PS_NORMAL)
	{
		r_value = MCSTR("Error parsing expression\n");
		delete handlist;
		ctxt.Throw();
		return;
	}
	MCMessageTarget t_target(this);
	MCHandler *hptr;
	MCHandler *oldhandler = ctxt.GetHandler();
	MCHandlerlist *oldhlist = ctxt.GetHandlerList();
	handlist->findhandler(HT_MESSAGE, MCM_eval, hptr);
	ctxt.SetHandlerList(handlist);
	ctxt.SetHandler(hptr);
	
    MCObjectExecutionLock t_self_lock(this);
	{
		MCErrorDialogsLocked t_locked;
		if (hptr->exec(ctxt, NULL) != ES_NORMAL)
		{
			r_value = MCSTR("Error parsing expression\n");
			ctxt.Throw();
		}
		else
		{
			MCScriptResultCopy(r_value);
		}
	}
	ctxt.SetHandlerList(oldhlist);
	ctxt.SetHandler(oldhandler);
	delete handlist;
}
