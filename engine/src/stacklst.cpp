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
#include "parsedef.h"
#include "objdefs.h"


#include "dispatch.h"
#include "stack.h"
#include "button.h"
#include "card.h"
#include "group.h"
#include "stacklst.h"
#include "util.h"

#include "mcerror.h"
#include "globals.h"
#include "currentstacks.h"
#include "interface-settings.h"
#include "exec.h"

#include <algorithm>

////////////////////////////////////////////////////////////////////////////////

// The first is in front of the others. (A stack closes before it is deleted, and is taken out
// then)
static std::vector<MCStack *> s_stacks;

static bool s_active = true;

void MCOpenStacksInitialize(void)
{
	s_stacks . clear();
	s_active = true;
}

void MCOpenStacksFinalize(void)
{
	s_stacks . clear();
}

////////////////////////////////////////////////////////////////////////////////

uindex_t MCOpenStacksGetCount(void)
{
	return (uindex_t)s_stacks . size();
}

MCStack *MCOpenStacksGet(uindex_t p_index)
{
	return p_index < s_stacks . size() ? s_stacks[p_index] : nil;
}

bool MCOpenStacksHas(MCStack *p_stack)
{
	return std::find(s_stacks . begin(), s_stacks . end(), p_stack) != s_stacks . end();
}

std::vector<MCStackHandle> MCOpenStacksGetAll(void)
{
	std::vector<MCStackHandle> t_stacks;
	for (MCStack *t_stack : s_stacks)
		t_stacks . push_back(t_stack -> GetHandle());
	return t_stacks;
}

void MCOpenStacksReopenWindows(void)
{
	// MW-2014-05-15: [[ Bug 12414 ]] Go backwards through the list to stop infinite loopage.
	// (A window that is opened again can come to the front, and messages can be sent)
	std::vector<MCStackHandle> t_stacks = MCOpenStacksGetAll();
	for (size_t i = t_stacks . size(); i > 0; i--)
	{
		const MCStackHandle& t_stack = t_stacks[i - 1];
		if (t_stack . IsValid() && t_stack -> getopened() && t_stack -> getwindow() != nil)
			t_stack -> reopenwindow();
	}
}

// A menu, or a stack of the engine's own
static bool is_menu(MCStack *p_stack)
{
	return p_stack -> getparent() -> gettype() == CT_BUTTON ||
	       MCdispatcher -> is_transient_stack(p_stack);
}

MCStack *MCOpenStacksGetNumber(uint2 p_number)
{
	// OXT-Beyond: with no stack open (an engine run with -ui before its
	// script opens one) topStack(1), topWindow(1) and currentWindow(1) crashed
	// the engine (LiveCode Community 9.6.3 too). No stack, as for a number past
	// the list's end.
	MCStack *t_stack;
	t_stack = MCOpenStacksGet(p_number > 0 ? p_number - 1 : 0);
	return t_stack != nil && !is_menu(t_stack) ? t_stack : nil;
}

bool MCOpenStacksGetProperties(MCExecContext& ctxt, Properties p_property, MCListRef& r_list)
{
	// SN-2015-01-05: [[ Bug 14330 ]] Return if there is no open stacks
	if (s_stacks . empty())
	{
		r_list = MCValueRetain(kMCEmptyList);
		return true;
	}

	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
		return false;

	for (uindex_t i = 0; i < MCOpenStacksGetCount(); i++)
	{
		MCStack *t_stack = MCOpenStacksGet(i);
		if (is_menu(t_stack))
			continue;

		MCAutoStringRef t_string;
		t_stack -> getstringprop(ctxt, 0, p_property, True, &t_string);
		if (ctxt . HasError())
			return false;
		if (!MCListAppend(*t_list, *t_string))
			return false;
	}

	return MCListCopy(*t_list, r_list);
}

////////////////////////////////////////////////////////////////////////////////

#ifdef _WINDOWS
static bool stack_is_above(MCStack *p_stack_a, MCStack *p_stack_b)
{
	int t_mode_a, t_mode_b;

	t_mode_a = MCOpenStacksGetWindowMode(p_stack_a);
	t_mode_b = MCOpenStacksGetWindowMode(p_stack_b);

	if (t_mode_a == WM_SHEET && t_mode_b == WM_MODAL)
		return false;
	else if (t_mode_a == WM_MODAL && t_mode_b == WM_SHEET)
		return true;

	return t_mode_a > t_mode_b;
}
#endif /* _WINDOWS */

// Which stack is the top stack now. When none is open any more, it stays the last one that was
static void find_top_stack(void)
{
	if (s_stacks . empty())
		return;

	for (uint2 t_mode = WM_TOP_LEVEL; t_mode != WM_LAST; t_mode++)
		for (MCStack *t_stack : s_stacks)
			if (t_stack -> getmode() == t_mode && !t_stack -> getstate(CS_DELETE_STACK))
			{
				MCTopStackSet(t_stack);
				return;
			}

	MCTopStackSet(nil);
}

void MCOpenStacksAdd(MCStack *p_stack)
{
	s_stacks . push_back(p_stack);
	MCOpenStacksTop(p_stack);
}

void MCOpenStacksRemove(MCStack *p_stack)
{
	auto t_place = std::find(s_stacks . begin(), s_stacks . end(), p_stack);
	if (t_place == s_stacks . end())
		return;

	s_stacks . erase(t_place);
	find_top_stack();
}

void MCOpenStacksTop(MCStack *p_stack)
{
	// MW-2012-03-29: [[ LobsterCrash ]] It looks like it is possible for top() to be called
	//   (from restackwindows()) with an sptr not in the stacks list.
	auto t_place = std::find(s_stacks . begin(), s_stacks . end(), p_stack);
	if (t_place != s_stacks . end())
	{
		auto t_front = s_stacks . begin();
#ifdef _WINDOWS
		// It is behind the last of those that stay above it
		// MW-2007-04-02: Bug 3916 - having an invisible palette causes things to become out of order
		for (auto t_other = s_stacks . begin(); t_other != s_stacks . end(); t_other++)
			if ((*t_other) -> getmode() >= (MCInterfaceWindowSettings() . raise_palettes ? WM_PALETTE : WM_MODAL) &&
			    stack_is_above(*t_other, p_stack))
				t_front = t_other + 1;
#endif
		if (t_front <= t_place)
			std::rotate(t_front, t_place, t_place + 1);
		else
			std::rotate(t_place, t_place + 1, t_front);
	}

	find_top_stack();
}

void MCOpenStacksMovePalettesToFront(void)
{
	size_t t_count = s_stacks . size();

	// In the same order. (So do dialogs and menus, unless one was in front of all others)
	std::vector<MCStack *> t_raised, t_others;
	for (size_t i = 0; i < t_count; i++)
	{
		Window_mode t_mode = s_stacks[i] -> getrealmode();
		if (s_stacks[i] -> isvisible() &&
		    (t_mode == WM_PALETTE || (t_mode > WM_PALETTE && (i > 0 || t_count == 1))))
			t_raised . push_back(s_stacks[i]);
		else
			t_others . push_back(s_stacks[i]);
	}
	t_raised . insert(t_raised . end(), t_others . begin(), t_others . end());
	s_stacks = t_raised;
}

void MCOpenStacksCloseAll(void)
{
	while (!s_stacks . empty())
		s_stacks . front() -> close();
}

////////////////////////////////////////////////////////////////////////////////

void MCOpenStacksMarkActive(bool p_active)
{
	s_active = p_active;
}

bool MCOpenStacksIsActive(void)
{
	return s_active;
}

////////////////////////////////////////////////////////////////////////////////

void MCOpenStacksRestartIdle(void)
{
	for (MCStack *t_stack : s_stacks)
	{
		MCscreen -> cancelmessageobject(t_stack, MCM_idle);
		MCscreen -> addtimer(t_stack, MCM_idle, MCInterfaceRateSettings() . idle_rate);
		MCscreen -> cancelmessageobject(t_stack -> getcurcard(), MCM_idle);
		MCscreen -> addtimer(t_stack -> getcurcard(), MCM_idle, MCInterfaceRateSettings() . idle_rate);
	}
}

void MCOpenStacksPutOnBackdrop(void)
{
	for (uindex_t i = 0; i < MCOpenStacksGetCount(); i++)
	{
		MCStack *t_stack = MCOpenStacksGet(i);
		if (t_stack -> getwindow() != NULL)
			MCscreen -> assignbackdrop(t_stack -> getmode(), t_stack -> getwindow());
	}
}

void MCOpenStacksPurgeFonts(void)
{
	for (MCStack *t_stack : s_stacks)
		t_stack -> purgefonts();
}

////////////////////////////////////////////////////////////////////////////////

// When no window is open there is no top stack (an engine that runs with -ui, or a standalone
// that has closed all of its windows). There has to be a default stack all the same, as many
// statements use it without asking whether there is one
static MCStack *get_next_default_stack(MCStack *p_deleted)
{
	if (MCTopStackGet() != nil)
		return MCTopStackGet();

	MCStack *t_home;
	t_home = MCdispatcher != nil ? MCdispatcher -> gethome() : nil;
	return t_home != p_deleted ? t_home : nil;
}

// (currentstacks.h)
void MCCurrentStacksForget(MCStack *p_stack)
{
	if (MCTopStackForget(p_stack))
		MCOpenStacksTop(nil);

	MCDefaultStackForget(p_stack, get_next_default_stack);
}
