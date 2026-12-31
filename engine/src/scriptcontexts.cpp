/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "scriptcontexts.h"

////////////////////////////////////////////////////////////////////////////////

OXTExecContext *OXTScriptContexts::s_contexts[OXTScriptContexts::kMost];
uindex_t OXTScriptContexts::s_count = 0;
uindex_t OXTScriptContexts::s_debugged = UINDEX_MAX;

OXTExecContext *OXTScriptCaller::s_caller = nullptr;

////////////////////////////////////////////////////////////////////////////////

OXTExecContext *OXTScriptContexts::GetDebugged(void)
{
	return s_debugged < s_count ? s_contexts[s_debugged] : nullptr;
}

void OXTScriptContexts::SetDebugged(uindex_t p_index)
{
	s_debugged = p_index;
}

void OXTScriptContexts::SetNoneDebugged(void)
{
	s_debugged = UINDEX_MAX;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTScriptCaller::IsScript(void)
{
	// (A page of the server's has no handler, but it has a list of them)
	return s_caller != nullptr &&
			(s_caller->GetHandler() != nullptr || s_caller->GetHandlerList() != nullptr);
}

OXTMessageCaller::OXTMessageCaller(OXTObject *p_target)
	: m_target(OXTScriptCaller::Get() == nullptr ? new OXTExecContext(p_target, nullptr, nullptr) : nullptr),
	  m_ctxt(m_target ? **m_target : *OXTScriptCaller::Get()),
	  m_caller(m_ctxt)
{
}

////////////////////////////////////////////////////////////////////////////////
