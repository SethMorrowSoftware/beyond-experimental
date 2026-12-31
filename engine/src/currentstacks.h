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

#ifndef __OXT_CURRENT_STACKS__
#define __OXT_CURRENT_STACKS__

#include "object.h"
#include "stack.h"

// The stack that is meant when nothing says which. There are three, and there can be none:
//
// The default stack is the one that a script means ("card 2", "go next", "the defaultStack").
// While a handler runs it is the stack that the handler's object is on, until the script sets
// another. When no handler runs it is the one that was set for good.
//
// The top stack is the one in front of the others ("the topStack"). The list of the open
// stacks says which that is (OXTOpenStacksTop).
//
// The focused stack is the one that has the keyboard.
//
// None of the three keeps its stack: a stack that has been deleted is not one of them.
//
// All of it is on the thread that scripts run on.

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTDefaultStackGet(void);

// For now
void OXTDefaultStackSet(OXTStack *p_stack);

// For now, and for when no handler runs any more
void OXTDefaultStackSetForGood(OXTStack *p_stack);

// Only for when no handler runs any more
void OXTDefaultStackSetForLater(OXTStack *p_stack);

// No handler runs any more
void OXTDefaultStackReset(void);

// The default stack at the time this is made, for what sets another for a while. It has to say
// itself when it gives it back, as it depends on what was done whether a script's own "set the
// defaultStack" stays.
//
// (These are on the stack while handlers call each other. They are one pointer there.)
class OXTDefaultStackBefore
{
public:
	OXTDefaultStackBefore(void);

	// It is the default stack again, whatever a script has set. Not when it has been deleted
	void giveback(void);

	// Only if p_stack is the default stack. If it is not, a script has set another, and that stays
	void givebackfrom(OXTStack *p_stack);

private:
	OXTStackHandle m_stack;
};

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTTopStackGet(void);
void OXTTopStackSet(OXTStack *p_stack);

OXTStack *OXTFocusedStackGet(void);
void OXTFocusedStackSet(OXTStack *p_stack);

////////////////////////////////////////////////////////////////////////////////

// This stack is being deleted. If it was one of them, the next one in front is the top stack,
// and that, or else the home stack, is the default stack (stacklst.cpp, which knows the stacks
// that are open)
void OXTCurrentStacksForget(OXTStack *p_stack);

// Its two steps. Whether this was the top stack: then there is none
bool OXTTopStackForget(OXTStack *p_stack);
// If this was the default stack, that is the one that p_get_next gives. (It is only asked then:
// some stacks are deleted when the engine ends, after the home stack.)
void OXTDefaultStackForget(OXTStack *p_stack, OXTStack *(*p_get_next)(OXTStack *p_deleted));

// There is none (as when the engine starts, and when it starts anew)
void OXTCurrentStacksForgetAll(void);

////////////////////////////////////////////////////////////////////////////////

#endif
