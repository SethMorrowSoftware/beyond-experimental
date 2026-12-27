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

#include "command-host.h"
#include "engine-host.h"
#include "globals.h"
#include "scriptresult.h"
#include "uidc.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

namespace
{

class EngineHost : public MCCommandHost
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

	void SetResult(const char *p_text) override
	{
		MCScriptResultSet(p_text);
	}

	void ClearResult(void) override
	{
		MCScriptResultClear();
	}
};

} // namespace

MCCommandHost *MCEngineGetHost(void)
{
	static EngineHost s_engine_host;
	return &s_engine_host;
}

////////////////////////////////////////////////////////////////////////////////
