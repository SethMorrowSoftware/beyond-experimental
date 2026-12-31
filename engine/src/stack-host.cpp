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

#include "chunk.h"
#include "dispatch.h"
#include "eventqueue.h"
#include "exec.h"
#include "stack.h"
#include "stack-host.h"

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as stacks know it (stack-host.h)

namespace
{

class EngineStackHost : public OXTStackHost
{
public:
	bool GetObject(OXTChunk *p_expression, OXTExecContext& ctxt, OXTObject*& r_object, uint32_t& r_card_id) override
	{
		return p_expression -> getobj(ctxt, r_object, r_card_id, True);
	}

	bool LoadStack(OXTStringRef p_filename, OXTStack*& r_stack) override
	{
		return OXTdispatcher -> loadfile(p_filename, r_stack) == IO_NORMAL;
	}

	void ForgetEvents(OXTStack *p_stack) override
	{
#ifndef _MAC_DESKTOP
		OXTEventQueueFlush(p_stack);
#endif
	}
};

} // namespace

void OXTEngineConnectStacks(void)
{
	static EngineStackHost s_stacks;
	OXTStackSetHost(&s_stacks);
}

////////////////////////////////////////////////////////////////////////////////
