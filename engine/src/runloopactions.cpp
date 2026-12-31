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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "globals.h"
#include "module-engine.h"
#include "notify.h"
#include "uidc.h"

////////////////////////////////////////////////////////////////////////////////

// What is called at each turn of the engine's wait (OXTUIDC::wait of each platform): an external
// or the browser gives a function for it, and can wait itself, or end the wait that is on.

bool OXTUIDC::FindRunloopAction(OXTRunloopActionCallback p_callback, void *p_context, OXTRunloopActionRef &r_action)
{
	for (OXTRunloopAction *t_action = m_runloop_actions; t_action != nil; t_action = t_action->next)
	{
		if (t_action->callback == p_callback && t_action->context == p_context)
		{
			r_action = t_action;
			return true;
		}
	}
	
	return false;
}

// IM-2014-03-06: [[ revBrowserCEF ]] Add callback & context to runloop action list
bool OXTUIDC::AddRunloopAction(OXTRunloopActionCallback p_callback, void *p_context, OXTRunloopActionRef &r_action)
{
	OXTRunloopAction *t_action;
	t_action = nil;

	if (FindRunloopAction(p_callback, p_context, t_action))
	{
		r_action = t_action;
		r_action->references++;
		
		return true;
	}
	
	if (!OXTMemoryNew(t_action))
		return false;

	t_action->callback = p_callback;
	t_action->context = p_context;

	t_action->references = 1;
	t_action->next = m_runloop_actions;
	
	m_runloop_actions = t_action;

	r_action = t_action;

	return true;
}

// IM-2014-03-06: [[ revBrowserCEF ]] Remove action from runloop action list
void OXTUIDC::RemoveRunloopAction(OXTRunloopActionRef p_action)
{
	if (p_action == nil)
		return;

	if (p_action->references > 1)
	{
		p_action->references--;
		return;
	}
	
	OXTRunloopAction *t_remove_action;
	t_remove_action = nil;

	if (p_action == m_runloop_actions)
	{
		t_remove_action = m_runloop_actions;
		m_runloop_actions = p_action->next;
	}
	else
	{
		OXTRunloopAction *t_action;
		t_action = m_runloop_actions;

		while (t_action != nil && t_remove_action == nil)
		{
			if (t_action->next == p_action)
			{
				t_remove_action = p_action;
				t_action->next = p_action->next;
			}

			t_action = t_action->next;
		}
	}

	if (t_remove_action != nil)
		OXTMemoryDelete(t_remove_action);
}

// IM-2014-03-06: [[ revBrowserCEF ]] Call runloop action callbacks
void OXTUIDC::DoRunloopActions(void)
{
	OXTRunloopAction *t_action;
	t_action = m_runloop_actions;

	while (t_action != nil)
	{
		// IM-2014-05-06: [[ Bug 12364 ]] Guard against runloop action deletion within callback
		OXTRunloopAction *t_next;
		t_next = t_action->next;

		t_action->callback(t_action->context);
		t_action = t_next;
	}
}

bool OXTUIDC::HasRunloopActions()
{
	return m_runloop_actions != nil;
}

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF bool OXTEngineAddRunloopAction(OXTRunloopActionCallback p_callback, void *p_context, OXTRunloopActionRef &r_action)
{
	return OXTscreen->AddRunloopAction(p_callback, p_context, r_action);
}

extern "C" OXT_DLLEXPORT_DEF void OXTEngineRemoveRunloopAction(OXTRunloopActionRef p_action)
{
	OXTscreen->RemoveRunloopAction(p_action);
}

extern "C" OXT_DLLEXPORT_DEF bool OXTEngineRunloopWait()
{
	OXTscreen->wait(60.0, True, True);
	return true;
}

#if defined(FEATURE_NOTIFY)
static void break_no_op(void*)
{
}
#endif

extern "C" OXT_DLLEXPORT_DEF void OXTEngineRunloopBreakWait()
{
#if defined(FEATURE_NOTIFY)
	// IM-2016-07-21: [[ Bug 17633 ]] Need to give notify dispatch something
	//    to do as just pinging the queue doesn't break out of the wait loop.
	OXTNotifyPush(break_no_op, nil, false, true);
#endif
}

////////////////////////////////////////////////////////////////////////////////
