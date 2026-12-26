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

#include "startup.h"

////////////////////////////////////////////////////////////////////////////////

struct MCStartupState
{
	MCStringRef engine_path = nil;
	MCStringRef code_path = nil;
	// Of strings. There is none until there is a stack
	MCProperListRef stacks = nil;
	bool has_ui = true;
	bool maps_files = true;
};

static MCStartupState s_startup;

////////////////////////////////////////////////////////////////////////////////

void MCStartupInitialize(void)
{
	s_startup = MCStartupState();
}

void MCStartupFinalize(void)
{
	MCValueRelease(s_startup . stacks);
	s_startup . stacks = nil;

	// OXT-Beyond: the crash handler (dsklnx.cpp, print_crash_message) reads the path of
	// the engine to name it, and a crash can come after this point (a library's
	// destructor, as exit() runs). Left pointing at the freed string, it made the
	// handler crash in its turn about one time in three: no "exiting on signal" line,
	// and the status of a second SIGSEGV (139) in place of a crash's 255. Nothing else
	// reads the paths after this
	MCStringRef t_engine_path, t_code_path;
	t_engine_path = s_startup . engine_path;
	t_code_path = s_startup . code_path;
	s_startup . engine_path = nil;
	s_startup . code_path = nil;
	MCValueRelease(t_code_path);
	MCValueRelease(t_engine_path);
}

////////////////////////////////////////////////////////////////////////////////

MCStringRef MCStartupGetEnginePath(void)
{
	return s_startup . engine_path;
}

void MCStartupSetEnginePath(MCStringRef p_path)
{
	MCValueAssign(s_startup . engine_path, p_path);
}

MCStringRef MCStartupGetCodePath(void)
{
	return s_startup . code_path;
}

void MCStartupSetCodePath(MCStringRef p_path)
{
	MCValueAssign(s_startup . code_path, p_path);
}

bool MCStartupHasUI(void)
{
	return s_startup . has_ui;
}

void MCStartupSetHasUI(bool p_has_ui)
{
	s_startup . has_ui = p_has_ui;
}

bool MCStartupMapsFiles(void)
{
	return s_startup . maps_files;
}

void MCStartupSetMapsFiles(bool p_maps_files)
{
	s_startup . maps_files = p_maps_files;
}

////////////////////////////////////////////////////////////////////////////////

void MCStartupAddStack(MCStringRef p_path)
{
	if (s_startup . stacks == nil)
	{
		/* UNCHECKED */ MCProperListCreateMutable(s_startup . stacks);
	}
	/* UNCHECKED */ MCProperListPushElementOntoBack(s_startup . stacks, p_path);
}

uindex_t MCStartupCountStacks(void)
{
	return s_startup . stacks != nil ? MCProperListGetLength(s_startup . stacks) : 0;
}

MCStringRef MCStartupGetStack(uindex_t p_index)
{
	return static_cast<MCStringRef>(MCProperListFetchElementAtIndex(s_startup . stacks, p_index));
}

void MCStartupRemoveStack(void)
{
	/* UNCHECKED */ MCProperListRemoveElement(s_startup . stacks, 0);
}

bool MCStartupHadStacks(void)
{
	return s_startup . stacks != nil;
}
