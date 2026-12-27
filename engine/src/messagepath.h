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

#ifndef __MC_MESSAGE_PATH__
#define __MC_MESSAGE_PATH__

// A message goes to the scripts that were inserted into the front, then to the object
// that it is for and to those that this one is in, then to the stacks in use and at
// last to the scripts that were inserted into the back. What is in this path besides
// the object itself and its owners is kept here (messagepath.cpp).
//
// All of it is on the thread that scripts run on, and any of it can change while a
// message is on its way.

////////////////////////////////////////////////////////////////////////////////

class MCObjectList;

void MCMessagePathInitialize(void);
void MCMessagePathFinalize(void);

////////////////////////////////////////////////////////////////////////////////

// The inserted scripts. The one that was inserted last gets a message first. One that
// is there already comes to that place.
void MCMessagePathInsertScript(MCObject *p_object, bool p_in_front);
void MCMessagePathRemoveScript(MCObject *p_object, bool p_in_front);
void MCMessagePathRemoveAllScripts(bool p_in_front);

// The first of them, to go through with next() until it comes again, or nil. Those that
// were removed are still in this ring, and say so (getremoved): a message can be on its
// way through it. MCMessagePathClean takes them out, when no script runs.
MCObjectList *MCMessagePathGetScripts(bool p_in_front);
void MCMessagePathClean(void);

// (for an engine that starts again without a new process: respring.cpp)
void MCMessagePathForgetScripts(void);

////////////////////////////////////////////////////////////////////////////////

// The stacks in use. The one that came into use last gets a message first. One that is
// in use already comes to that place.
void MCMessagePathStartUsing(MCStack *p_stack);
void MCMessagePathStopUsing(MCStack *p_stack);

// (the last one is the one that came into use last)
uindex_t MCMessagePathCountStacksInUse(void);
MCStack *MCMessagePathGetStackInUse(uindex_t p_index);

////////////////////////////////////////////////////////////////////////////////

// p_object is being deleted, so its script is in nobody's path any more. (A stack ends
// its own use as well.)
void MCMessagePathForgetObject(MCObject *p_object);

////////////////////////////////////////////////////////////////////////////////

// Sends a message to the scripts in front...
Exec_stat MCMessagePathHandleInFront(Handler_type p_type, MCNameRef p_message, MCParameter *p_params);
// ...and to the stacks in use and the scripts in back. Each says ES_NOT_HANDLED when
// none of them has a handler for it, ES_PASS when each that has one passes it on
Exec_stat MCMessagePathHandleInBack(Handler_type p_type, MCNameRef p_message, MCParameter *p_params);

////////////////////////////////////////////////////////////////////////////////

#endif
