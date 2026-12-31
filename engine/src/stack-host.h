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

#ifndef __OXT_STACK_HOST__
#define __OXT_STACK_HOST__

// What stacks ask of the rest of the engine: of the script language, the files that stacks are in,
// and the events that wait. (What a stack asks as the owner of its cards and their controls, the
// tooltip for one, is in card-host.h, control-host.h and object-host.h.) The engine's own is in
// stack-host.cpp, and a test can have another.
class OXTStackHost
{
public:
	// The object that an expression of a script names, as it stands in "find ... in field 1", and
	// the id of the card that it is on, if it belongs to one. False if there is none, and then the
	// reason is with the errors of the script
	virtual bool GetObject(OXTChunk *p_expression, OXTExecContext& ctxt, OXTObject*& r_object, uint32_t& r_card_id) = 0;

	// The main stack of a stack file, which is one of those in memory after it. A file that is not
	// where the name says is looked for by its last part: where the engine is, on the PATH and in
	// the folder of the user. False if there is no such file, or if it is not a stack's
	virtual bool LoadStack(OXTStringRef p_filename, OXTStack*& r_stack) = 0;

	// The stack closes for good: the events that wait for its turn go, and none of them comes
	// after it. (Not on the Mac, which has no such queue)
	virtual void ForgetEvents(OXTStack *p_stack) = 0;

protected:
	// (nobody deletes one)
	~OXTStackHost(void) = default;
};

void OXTStackSetHost(OXTStackHost *p_host);
OXTStackHost *OXTStackGetHost(void);

// The engine puts its own there. X_clear_globals calls this
void OXTEngineConnectStacks(void);

#endif
