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

#ifndef __OXT_SCRIPT_CALLS__
#define __OXT_SCRIPT_CALLS__

#include "exec-context.h"

class OXTHandler;
class OXTParameter;

// What the script language asks when a script calls a handler: to run what the name stands for.
//
// A call is a message. If the script has no private handler of that name it goes from the
// object along the message path, to scripts that the language knows nothing of. The
// parameters are worked out before (exec-keywords.h).

////////////////////////////////////////////////////////////////////////////////

// The private handler of this name in the script that runs, or nil if it has none. Each place
// that calls asks once, and keeps it
void OXTKeywordsExecResolveCommandOrFunction(OXTExecContext& ctxt, OXTNameRef p_name, bool is_function, OXTHandler*& r_handler);

// The call. handler is the private one, or nil: then the name finds what it can.
// global_handler: the engine may have a handler of that name itself (OXTIsGlobalHandler), which
// runs if no script has one
void OXTKeywordsExecCommandOrFunction(OXTExecContext& ctxt, OXTHandler *handler, OXTParameter *params, OXTNameRef name, uint2 line, uint2 pos, bool global_handler, bool is_function);

// Whether the engine has a handler of this name itself: those of the mobile systems, and of
// the libraries that come with it (hooks.h)
bool OXTIsGlobalHandler(OXTNameRef name);

////////////////////////////////////////////////////////////////////////////////

// Who does that: the first two functions above, for the language. The engine's own are in
// scriptcalls.cpp, and a test can have others.
//
// (These are no functions of a class, as the other things are that the language asks for. A
// call waits on the stack while the handler runs, and "the recursionLimit" counts what it
// takes there. With the same parameters it is a jump, which takes nothing.)
struct OXTScriptCallHost
{
	void (*resolve)(OXTExecContext& ctxt, OXTNameRef p_name, bool is_function, OXTHandler*& r_handler);
	void (*call)(OXTExecContext& ctxt, OXTHandler *handler, OXTParameter *params, OXTNameRef name, uint2 line, uint2 pos, bool global_handler, bool is_function);
};

// As long as there is none, a name finds nothing: a call is an error
void OXTScriptCallSetHost(const OXTScriptCallHost *p_host);

////////////////////////////////////////////////////////////////////////////////

#endif
