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

#include "globals.h"
#include "exec.h"
#include "mcerror.h"
#include "object.h"
#include "uncaughterror.h"
#include "uidc.h"

#include <stdio.h>

////////////////////////////////////////////////////////////////////////////////

// "<command>: Script execution error at line 2, column 1 in button "a""
static void write_to_terminal(MCObject *p_object)
{
	MCAutoMallocPointer<char> t_mccmd;
	if (!MCStringConvertToCString(MCcmd, &t_mccmd))
		return;

	uint2 line, pos;
	MCeerror->geterrorloc(line, pos);

	MCAutoValueRef t_object;
	if (!p_object->names(P_NAME, &t_object))
		return;

	MCAutoMallocPointer<char> t_object_name;
	if (!MCStringConvertToCString((MCStringRef)*t_object, &t_object_name))
		return;

	fprintf(stderr, "%s: Script execution error at line %d, column %d in %s\n",
	        *t_mccmd, line, pos, *t_object_name);
}

void MCUncaughtErrorOfMessage(MCObject *p_object, bool p_sender_tells)
{
	// (The error stays, for a sender that tells of it too, or that fails because
	// of it and has more to say)
	if (MCnoui)
		write_to_terminal(p_object);
	else if (!p_sender_tells)
		MCUncaughtErrorSendDialog(p_object);
}

void MCUncaughtErrorOfPendingMessage(MCObject *p_object, MCNameRef p_message)
{
	// An error in an errorDialog handler is told to nobody, or that would never
	// end
	if (MCNameIsEqualToCaseless(p_message, MCM_error_dialog))
		MCUncaughtErrorForget();
	else
		MCUncaughtErrorSendDialog(p_object);
}

void MCUncaughtErrorOfRepeatedMessage(MCObject *p_object)
{
	if (!MCeerror->isclear())
		MCUncaughtErrorSendDialog(p_object);
}

void MCUncaughtErrorSendDialog(MCObject *p_object)
{
	if (!MCerrorptr)
		MCerrorptr = p_object;

	MCAutoStringRef t_perror;
	if (!MCperror->isempty())
	{
		MCExecContext ctxt(p_object, nil, nil);
		MCAutoStringRef t_id;
		MCerrorptr->getstringprop(ctxt, 0, P_LONG_ID, False, &t_id);
		MCperror->add(PE_OBJECT_NAME, 0, 0, *t_id);
		/* UNCHECKED */ MCperror->copyasstringref(&t_perror);
		MCperror->clear();
	}

	MCAutoStringRef t_eerror;
	/* UNCHECKED */ MCeerror->copyasstringref(&t_eerror);
	MCscreen->delaymessage(MCerrorlockptr ? MCerrorlockptr : MCerrorptr, MCM_error_dialog, *t_eerror, *t_perror);
	MCeerror->clear();
	MCerrorptr = nil;
}

void MCUncaughtErrorForget(void)
{
	MCeerror->clear();
	MCperror->clear();
}

////////////////////////////////////////////////////////////////////////////////
