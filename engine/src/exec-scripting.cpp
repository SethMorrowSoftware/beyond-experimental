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
#include "oxtio.h"

#include "globals.h"
#include "util.h"

#include "osspec.h"
#include "securemode.h"

#include "exec.h"

////////////////////////////////////////////////////////////////////////////////

void OXTScriptingEvalAlternateLanguages(OXTExecContext& ctxt, OXTStringRef& r_list)
{
	if (!OXTSecureModeCanAccessDoAlternate())
	{
		r_list = OXTValueRetain(kOXTEmptyString);
		return;
	}
	
	OXTAutoListRef t_list;
	if (OXTS_alternatelanguages(&t_list) && OXTListCopyAsString(*t_list, r_list))
		return;
	
	ctxt.Throw();
}

////////////////////////////////////////////////////////////////////////////////

void OXTScriptingExecDoAsAlternateLanguage(OXTExecContext& ctxt, OXTStringRef p_script, OXTStringRef p_language)
{
	if (OXTSecureModeCheckDoAlternate())
	{
		OXTS_doalternatelanguage(p_script, p_language);
		return;
	}

	ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////

void OXTScriptingExecSendToProgram(OXTExecContext& ctxt, OXTStringRef p_message, OXTStringRef p_program, OXTStringRef p_event_type, bool p_wait_for_reply)
{
	if (p_event_type != nil &&
		OXTStringGetLength(p_event_type) != 8)
	{
		ctxt . LegacyThrow(EE_SEND_BADEXP);
		return;
	}
	
	if (!OXTSecureModeCanStartProcesses())
	{
		ctxt . LegacyThrow(EE_PROCESS_NOPERM);
		return;
	}
	
	OXTS_send(p_message, p_program, p_event_type, p_wait_for_reply);
}

void OXTScriptingExecReply(OXTExecContext& ctxt, OXTStringRef message, OXTStringRef keyword)
{
	OXTS_reply(message, keyword != nil ? keyword : nil, False);
}

void OXTScriptingExecReplyError(OXTExecContext& ctxt, OXTStringRef message)
{
	OXTS_reply(message, nil, True);
}

void OXTScriptingExecRequestAppleEvent(OXTExecContext& ctxt, int p_type, OXTStringRef p_program)
{
	OXTAutoStringRef t_result_value;
	if (p_program != nil)
		OXTS_request_ae(p_program, p_type, &t_result_value);
	else
		OXTS_request_ae(kOXTEmptyString, p_type, &t_result_value);
	
	ctxt . SetItToValue(*t_result_value);
}

void OXTScriptingExecRequestFromProgram(OXTExecContext& ctxt, OXTStringRef p_message, OXTStringRef p_program)
{
	OXTAutoStringRef t_result;
	OXTS_request_program(p_message, p_program, &t_result);
	
	ctxt . SetItToValue(*t_result);
}

////////////////////////////////////////////////////////////////////////////////
