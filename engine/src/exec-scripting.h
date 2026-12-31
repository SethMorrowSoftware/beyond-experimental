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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_SCRIPTING__
#define __OXT_EXEC_SCRIPTING__

// do as: other scripting languages.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTScriptingEvalAlternateLanguages(OXTExecContext& ctxt, OXTStringRef& r_list);
void OXTScriptingExecDoAsAlternateLanguage(OXTExecContext& ctxt, OXTStringRef p_script, OXTStringRef p_language);

void OXTScriptingExecSendToProgram(OXTExecContext& ctxt, OXTStringRef message, OXTStringRef program, OXTStringRef event_type, bool wait_for_reply);
void OXTScriptingExecReplyError(OXTExecContext& ctxt, OXTStringRef message);
void OXTScriptingExecReply(OXTExecContext& ctxt, OXTStringRef message, OXTStringRef keyword);
void OXTScriptingExecRequestAppleEvent(OXTExecContext& ctxt, int type, OXTStringRef program);
void OXTScriptingExecRequestFromProgram(OXTExecContext& ctxt, OXTStringRef message, OXTStringRef program);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_SCRIPTING__
