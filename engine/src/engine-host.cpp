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

#include "engine-host.h"
#include "currentstacks.h"
#include "globals.h"
#include "osspec.h"
#include "param.h"
#include "scriptresult.h"
#include "stack.h"
#include "uidc.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

namespace
{

class EngineHost : public MCScriptHost
{
public:
	bool Wait(double p_seconds, bool p_until_something) override
	{
		return MCscreen->wait(p_seconds, False, p_until_something);
	}

	void KeepPlaying(void) override
	{
		MCU_play();
	}

#if defined(_WINDOWS_DESKTOP) || defined(_WINDOWS_SERVER)
	// That of the default stack
	void *GetWindow(void) override
	{
		MCStack *t_stack = MCDefaultStackGet();
		return t_stack != nil ? t_stack->getrealwindow() : nullptr;
	}
#endif

	void SetResult(const char *p_text) override
	{
		MCScriptResultSet(p_text);
	}

	void ClearResult(void) override
	{
		MCScriptResultClear();
	}

	bool IsResultClear(void) override
	{
		return MCScriptResultIsClear();
	}

	void Send(MCObject *p_object, MCNameRef p_message, MCStringRef p_first, MCStringRef p_second) override
	{
		MCscreen->delaymessage(p_object, p_message, p_first, p_second);
	}

	void SendData(MCObject *p_object, MCNameRef p_message, MCNameRef p_from, MCDataRef p_data, MCNameRef p_to) override
	{
		MCParameter *t_from = new (nothrow) MCParameter;
		t_from->setvalueref_argument(p_from);
		MCParameter *t_data = new (nothrow) MCParameter;
		t_data->setvalueref_argument(p_data);
		t_from->setnext(t_data);
		if (p_to != nullptr)
		{
			MCParameter *t_to = new (nothrow) MCParameter;
			t_to->setvalueref_argument(p_to);
			t_data->setnext(t_to);
		}
		// (They came before now: they count from the time that was read last)
		MCscreen->addmessage(p_object, p_message, MCS_lasttime(), t_from);
	}
};

} // namespace

MCScriptHost *MCEngineGetHost(void)
{
	static EngineHost s_engine_host;
	return &s_engine_host;
}

////////////////////////////////////////////////////////////////////////////////
