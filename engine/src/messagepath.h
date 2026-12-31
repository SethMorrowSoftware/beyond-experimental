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

#ifndef __OXT_MESSAGE_PATH__
#define __OXT_MESSAGE_PATH__

#include "object.h"

// A message goes to the scripts that were inserted into the front, then to the object
// that it is for and to those that this one is in, then to the stacks in use and at
// last to the scripts that were inserted into the back. What is in this path besides
// the object itself and its owners is kept here (messagepath.cpp).
//
// All of it is on the thread that scripts run on, and any of it can change while a
// message is on its way.

////////////////////////////////////////////////////////////////////////////////

class OXTObjectList;

void OXTMessagePathInitialize(void);
void OXTMessagePathFinalize(void);

////////////////////////////////////////////////////////////////////////////////

// The inserted scripts. The one that was inserted last gets a message first. One that
// is there already comes to that place.
void OXTMessagePathInsertScript(OXTObject *p_object, bool p_in_front);
void OXTMessagePathRemoveScript(OXTObject *p_object, bool p_in_front);
void OXTMessagePathRemoveAllScripts(bool p_in_front);

// The first of them, to go through with next() until it comes again, or nil. Those that
// were removed are still in this ring, and say so (getremoved): a message can be on its
// way through it. OXTMessagePathClean takes them out, when no script runs.
OXTObjectList *OXTMessagePathGetScripts(bool p_in_front);
void OXTMessagePathClean(void);

// (for an engine that starts again without a new process: respring.cpp)
void OXTMessagePathForgetScripts(void);

////////////////////////////////////////////////////////////////////////////////

// The stacks in use. The one that came into use last gets a message first. One that is
// in use already comes to that place.
void OXTMessagePathStartUsing(OXTStack *p_stack);
void OXTMessagePathStopUsing(OXTStack *p_stack);

// (the last one is the one that came into use last)
uindex_t OXTMessagePathCountStacksInUse(void);
OXTStack *OXTMessagePathGetStackInUse(uindex_t p_index);

////////////////////////////////////////////////////////////////////////////////

// The dynamic path, from HyperCard. A handler in a stack whose dynamicPaths is true can go
// to another card, and what it calls or dispatches from then on goes to that card too, in
// place of the stack that it has come up to (OXTStack::handle).
//
// The card that was gone to last, or nil. It is forgotten when no script runs
// (OXTU_resetprops).
OXTCard *OXTMessagePathGetDynamicCard(void);
void OXTMessagePathSetDynamicCard(OXTCard *p_card);

// Whether the message that is on its way has yet to go to that card. It has not if the
// card has been deleted meanwhile
bool OXTMessagePathIsDynamic(void);
// It goes there now
void OXTMessagePathEndDynamic(void);

// For as long as one of these is there, a message is on its way. What a script calls or
// dispatches goes to that card, if there is one. What the engine sends does not, nor does
// what a script sends. After that, the message that was on its way before goes on as it
// did.
class OXTMessagePathStart
{
public:
	explicit OXTMessagePathStart(bool p_to_dynamic_card);
	~OXTMessagePathStart(void);

private:
	bool m_before;

	OXTMessagePathStart(const OXTMessagePathStart&) = delete;
	OXTMessagePathStart& operator = (const OXTMessagePathStart&) = delete;
};

////////////////////////////////////////////////////////////////////////////////

// The target: the object that the message was sent to, which a script gets as "the target".
// It stays that one while the message goes on to other objects. Nil when no message is on
// its way, and when the object has been deleted.
const OXTObjectPartHandle& OXTMessagePathGetTarget(void);

// For as long as one of these is there, or until it gives back the one from before,
// another object is the target.
class OXTMessageTarget
{
public:
	explicit OXTMessageTarget(const OXTObjectPartHandle& p_target);
	// (nullptr: it stays the one that it is)
	explicit OXTMessageTarget(OXTObject *p_target);
	~OXTMessageTarget(void);

	void giveback(void);

private:
	OXTObjectPartHandle m_before;
	bool m_is_back;

	OXTMessageTarget(const OXTMessageTarget&) = delete;
	OXTMessageTarget& operator = (const OXTMessageTarget&) = delete;
};

////////////////////////////////////////////////////////////////////////////////

// "the messageMessages": as long as it is true, the object that a message is for is told of
// each handler that runs for it (messageHandled), and that a message has found none
// (messageNotHandled). The IDE's Message Watcher shows them.
class OXTMessageWatcher
{
public:
	static bool IsTold(void) { return s_is_told; }
	static void SetIsTold(bool p_is_told) { s_is_told = p_is_told; }

private:
	static bool s_is_told;
};

////////////////////////////////////////////////////////////////////////////////

// p_object is being deleted, so its script is in nobody's path any more. (A stack ends
// its own use as well.)
void OXTMessagePathForgetObject(OXTObject *p_object);

////////////////////////////////////////////////////////////////////////////////

// Sends a message to the scripts in front...
Exec_stat OXTMessagePathHandleInFront(Handler_type p_type, OXTNameRef p_message, OXTParameter *p_params);
// ...and to the stacks in use and the scripts in back. Each says ES_NOT_HANDLED when
// none of them has a handler for it, ES_PASS when each that has one passes it on
Exec_stat OXTMessagePathHandleInBack(Handler_type p_type, OXTNameRef p_message, OXTParameter *p_params);

////////////////////////////////////////////////////////////////////////////////

#endif
