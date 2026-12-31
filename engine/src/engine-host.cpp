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

class EngineHost : public OXTScriptHost
{
public:
	bool Wait(double p_seconds, bool p_until_something) override
	{
		return OXTscreen->wait(p_seconds, False, p_until_something);
	}

	void KeepPlaying(void) override
	{
		OXTU_play();
	}

#if defined(_WINDOWS_DESKTOP) || defined(_WINDOWS_SERVER)
	// That of the default stack
	void *GetWindow(void) override
	{
		OXTStack *t_stack = OXTDefaultStackGet();
		return t_stack != nil ? t_stack->getrealwindow() : nullptr;
	}
#endif

	void SetResult(const char *p_text) override
	{
		OXTScriptResultSet(p_text);
	}

	void ClearResult(void) override
	{
		OXTScriptResultClear();
	}

	bool IsResultClear(void) override
	{
		return OXTScriptResultIsClear();
	}

	void Send(OXTObject *p_object, OXTNameRef p_message, OXTStringRef p_first, OXTStringRef p_second) override
	{
		OXTscreen->delaymessage(p_object, p_message, p_first, p_second);
	}

	void SendData(OXTObject *p_object, OXTNameRef p_message, OXTNameRef p_from, OXTDataRef p_data, OXTNameRef p_to) override
	{
		OXTParameter *t_from = new (nothrow) OXTParameter;
		t_from->setvalueref_argument(p_from);
		OXTParameter *t_data = new (nothrow) OXTParameter;
		t_data->setvalueref_argument(p_data);
		t_from->setnext(t_data);
		if (p_to != nullptr)
		{
			OXTParameter *t_to = new (nothrow) OXTParameter;
			t_to->setvalueref_argument(p_to);
			t_data->setnext(t_to);
		}
		// (They came before now: they count from the time that was read last)
		OXTscreen->addmessage(p_object, p_message, OXTS_lasttime(), t_from);
	}
};

} // namespace

OXTScriptHost *OXTEngineGetHost(void)
{
	static EngineHost s_engine_host;
	return &s_engine_host;
}

////////////////////////////////////////////////////////////////////////////////
