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

#include "actions.h"
#include "language-host.h"
#include "object.h"
#include "osspec.h"
#include "redraw.h"

////////////////////////////////////////////////////////////////////////////////

namespace
{

// What a statement has made necessary (actions.h)
class EngineActions : public MCActionsHost
{
public:
	void DrainDeletedObjects(void) override
	{
		MCDeletedObjectsDoDrain();
	}

	void UpdateScreen(void) override
	{
		MCRedrawDoUpdateScreen();
	}

	void AnswerEndSignal(void) override
	{
#if defined(_LINUX_DESKTOP) || defined(_LINUX_SERVER)
		MCS_answerendsignalafterstatement();
#endif
	}

	bool IsScreenUpdateDue(void) override
	{
		return MCRedrawIsScreenUpdateDue();
	}
};

} // namespace

void MCEngineConnectLanguage(void)
{
	static EngineActions s_actions;
	MCActionsSetHost(&s_actions);
}

////////////////////////////////////////////////////////////////////////////////
