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
   Seth Morrow (2026), Emily-Elizabeth Howard (2026) and Tom Perry (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "currentstacks.h"
#include "debug.h"
#include "exec.h"
#include "globals.h"
#include "handler.h"
#include "hndlrlst.h"
#include "lockmessages.h"
#include "oxterror.h"
#include "messagepath.h"
#include "object.h"
#include "osspec.h"
#include "param.h"
#include "scriptcontexts.h"
#include "scriptflow.h"
#include "scriptresult.h"
#include "scrollmessages.h"
#include "stack.h"
#include "toolstate.h"
#include "uidc.h"
#include "uncaughterror.h"

////////////////////////////////////////////////////////////////////////////////

// The messages that an object is sent: whether it gets them now, and what a message sets while
// it is on its way (the target, the default stack). Which handler takes it is found by handle(),
// which each kind of object has its own of.

void OXTObject::allowmessages(Boolean allow)
{
	if (allow)
		state &= ~CS_NO_MESSAGES;
	else
		state |= CS_NO_MESSAGES;
}

bool OXTObject::hashandler(uint32_t p_flag)
{
	// MW-2013-08-06: [[ Bug 11084 ]] Restructured to loop through object and
	//   its behavior chain.
	for (OXTObject *t_object = this; t_object != nil; t_object = t_object -> m_script . GetBehaviorObject())
	{
		// Make sure the script is parsed.
		t_object -> parsescript(true);
		if (t_object -> hasownhandler(p_flag))
			return true;
	}

	return false;
}

Exec_stat OXTObject::conditionalmessage(uint32_t p_flag, OXTNameRef p_message)
{
	return hashandler(p_flag) ? message(p_message) : ES_NORMAL;
}

Exec_stat OXTObject::dispatch(Handler_type p_type, OXTNameRef p_message, OXTParameter *p_params, bool p_change_default)
{
	// Fetch current default stack and target settings
	OXTDefaultStackBefore t_default_before;
	
	// Cache the current 'this stack' (used to see if we should switch back
	// the default stack).
	OXTStack *t_this_stack;
	t_this_stack = getstack();
	
	// Retarget this stack and the target to be relative to the target object
	// OXT-Beyond: unless the caller keeps the default stack, as a command's
	//   message keeps it: a doMenu of a HyperCard stack, whose handlers act on
	//   the stack its script went to ("go home", then "doMenu "Paste Button"")
	if (p_change_default)
		OXTDefaultStackSet(t_this_stack);
	OXTMessageTarget t_target(this);

	// Dispatch the message
	Exec_stat t_stat;
	t_stat = OXTMessagePathHandleInFront(p_type, p_message, p_params);
	OXTMessagePathStart t_start(true);
	if (t_stat == ES_PASS || t_stat == ES_NOT_HANDLED)
    {
        /* If the target object was deleted in the frontscript, prevent
         * normal message dispatch as if the frontscript did not pass the
         * message. */
        if (OXTMessagePathGetTarget().IsValid())
        {
            // MAY-DELETE: Handle the message - this might be unbound after this call
            // if it is deleted.
            t_stat = handle(p_type, p_message, p_params, this);
        }
        else
        {
            t_stat = ES_NORMAL;
        }
    }

	// Reset the default stack pointer and target - note that we use 'send'esque
	// semantics here. i.e. If the default stack has been changed, the change sticks.
	// OXT-Beyond: (one that was kept was not changed here, so a handler's
	//   change of it sticks whatever it is)
	if (p_change_default)
		t_default_before.givebackfrom(t_this_stack);

	return t_stat;
}

// Whether the object gets a message now, and not one that is deleted or while messages are
// locked. What has scrolled meanwhile says so before, and that can delete the object. (Not a part
// of message(), which is on the stack for each handler that runs: OXT_NOT_DURING_CALLS)
static OXT_NOT_DURING_CALLS bool OXTObjectGetsMessages(OXTObject *p_object, bool p_also_when_disabled)
{
	// (The message before may have deleted it)
	if (p_object -> isdeleted())
		return false;

	if (OXTScrollMessagesAreWaiting() && !OXTMessagesAreLocked())
	{
		OXTObjectKeeper t_keeper(p_object);
		OXTScrollMessagesSend();
		return OXTObjectGetsMessages(p_object, p_also_when_disabled);
	}

	OXTStack *t_stack;
	t_stack = p_object -> getstack();
	if (OXTMessagesAreLocked() || OXTExitToTop::IsAsked() || p_object -> getstate(CS_NO_MESSAGES) || p_object -> getparent() == nil ||
		(p_object -> getflag(F_DISABLED) && t_stack -> gettool(p_object) == T_BROWSE && !p_also_when_disabled))
		return false;

	OXTscreen -> flush(t_stack -> getw());
	return true;
}

Exec_stat OXTObject::message(OXTNameRef mess, OXTParameter *paramptr, Boolean changedefault, Boolean send, Boolean p_is_debug_message)
{
	OXTScrollMessagesDoNotWait t_do_not_wait;
	if (!OXTObjectGetsMessages(this, send || p_is_debug_message))
		return ES_NOT_HANDLED;

	OXTStackHandle t_stack = getstack();

	// Object's cannot be deleted whilst they are executing script. However,
	// this method will run script when script in the object is *not* running
	// i.e. during front scripts and passed handlers after the object handler.
	// Due to this, we need to make sure that the object will not be destroyed
	// whilst this method is running, but it should still be possible to use
	// the delete command to delete the target whilst the script which is not
	// in the object runs. To do this we ask the deleted objects system to
	// suspend destruction of the object during this method.
	void *t_deletion_cookie;
	OXTDeletedObjectsOnObjectSuspendDeletion(this, t_deletion_cookie);
	OXTOwnersKeeper t_owners_keeper(this);
	
	OXTDefaultStackBefore t_default_before;
	if (changedefault)
		OXTDefaultStackSet(t_stack);
	OXTMessageTarget t_target(changedefault ? this : nullptr);
	OXTMessagePathStart t_start(false);
	Exec_stat stat = ES_NOT_HANDLED;
	if (OXTscreen->abortkey())
	{
		OXTErrorsSetObject(GetHandle());
		stat = ES_ERROR;
	}
	else
	{
        /* Take a handle to self.  This will be used to check if the
         * frontscripts deleted the object. */
        OXTObjectHandle t_self_handle(this);

		OXTS_alarm(CHECK_INTERVAL);
		OXTScriptContexts::SetNoneDebugged();
		stat = OXTMessagePathHandleInFront(HT_MESSAGE, mess, paramptr);
		
		if (t_stack.IsValid())
		{
			if ((stat == ES_NOT_HANDLED || stat == ES_PASS)
					&& (OXTDebugger::GetWindow() == nil
						|| t_stack->getw() != OXTDebugger::GetWindow()))
			{
                /* If the object was deleted in the frontscript,
                 * prevent normal message dispatch as if the
                 * frontscript did not pass the message. */
                if (t_self_handle)
                {
                    // MAY-DELETE: Handle the message - this might be unbound after
                    // this call if it is deleted.
                    Exec_stat oldstat = stat;
                    stat = handle(HT_MESSAGE, mess, paramptr, this);
                    if (oldstat == ES_PASS && stat == ES_NOT_HANDLED)
                        stat = ES_PASS;
                }
                else
                {
                    stat = ES_NORMAL;
                }
			}
		}
	}
	if (!send || !changedefault)
		t_default_before.giveback();
	else if (t_stack.IsValid())
		t_default_before.givebackfrom(t_stack);

	t_target.giveback();
	
	OXTDeletedObjectsOnObjectResumeDeletion(this, t_deletion_cookie);
	
	if (stat == ES_ERROR && !OXTErrorsLocked::Any() && OXTOpenTry::Count() == 0)
	{
		OXTUncaughtErrorOfMessage(this, send);
		return ES_ERROR;
	}
	if (!send)
		OXTScriptResultClear();
	return stat;
}

Exec_stat OXTObject::message_with_valueref_args(OXTNameRef mess, OXTValueRef v1)
{
	OXTParameter p1;
	p1.setvalueref_argument(v1);
	return message(mess, &p1);
}

Exec_stat OXTObject::message_with_valueref_args(OXTNameRef mess, OXTValueRef v1, OXTValueRef v2)
{
	OXTParameter p1, p2;
	p1.setvalueref_argument(v1);
	p1.setnext(&p2);
	p2.setvalueref_argument(v2);
	return message(mess, &p1);
}

Exec_stat OXTObject::message_with_valueref_args(OXTNameRef mess, OXTValueRef v1, OXTValueRef v2, OXTValueRef v3)
{
	OXTParameter p1, p2, p3;
	p1.setvalueref_argument(v1);
	p1.setnext(&p2);
	p2.setvalueref_argument(v2);
	p2.setnext(&p3);
	p3.setvalueref_argument(v3);
	return message(mess, &p1);
}

Exec_stat OXTObject::message_with_valueref_args(OXTNameRef mess, OXTValueRef v1, OXTValueRef v2, OXTValueRef v3, OXTValueRef v4)
{
	OXTParameter p1, p2, p3, p4;
	p1.setvalueref_argument(v1);
	p1.setnext(&p2);
	p2.setvalueref_argument(v2);
	p2.setnext(&p3);
	p3.setvalueref_argument(v3);
	p3.setnext(&p4);
	p4.setvalueref_argument(v4);
	return message(mess, &p1);
}
Exec_stat OXTObject::message_with_args(OXTNameRef mess, int4 v1)
{
	OXTParameter p1;
	p1.setn_argument((real8)v1);
	return message(mess, &p1);
}

Exec_stat OXTObject::message_with_args(OXTNameRef mess, int4 v1, int4 v2)
{
	OXTParameter p1, p2;
	p1.setn_argument((real8)v1);
	p1.setnext(&p2);
	p2.setn_argument((real8)v2);
	return message(mess, &p1);
}

Exec_stat OXTObject::message_with_args(OXTNameRef mess, int4 v1, int4 v2, int4 v3)
{
	OXTParameter p1, p2, p3;
	p1.setn_argument((real8)v1);
	p1.setnext(&p2);
	p2.setn_argument((real8)v2);
	p2.setnext(&p3);
	p3.setn_argument((real8)v3);
	return message(mess, &p1);
}

Exec_stat OXTObject::message_with_args(OXTNameRef mess, int4 v1, int4 v2, int4 v3, int4 v4)
{
	OXTParameter p1, p2, p3, p4;
	p1.setn_argument((real8)v1);
	p1.setnext(&p2);
	p2.setn_argument((real8)v2);
	p2.setnext(&p3);
	p3.setn_argument((real8)v3);
	p3.setnext(&p4);
	p4.setn_argument((real8)v4);
	return message(mess, &p1);
}

void OXTObject::senderror()
{
	OXTUncaughtErrorSendDialog(this);
}

void OXTObject::sendmessage(Handler_type htype, OXTNameRef m, Boolean h)
{
	static const char *htypes[] =	{
		"undefined",
		"message",
		"function",
		"getprop",
		"setprop",
		"before",
		"after",
		"private"
	};
	enum { max_htype = (sizeof(htypes)/sizeof(htypes[0])) - 1 };
    
	OXTAssert(htype <= Handler_type(max_htype));
	OXTStaticAssert(Handler_type(max_htype) == HT_MAX);

	// (What this leads to is not told)
	OXTMessageWatcher::SetIsTold(false);

	OXTScriptResultKeeper t_result;

	if (h)
		message_with_valueref_args(OXTM_message_handled, OXTSTR(htypes[htype]), m);
	else
		message_with_valueref_args(OXTM_message_not_handled, OXTSTR(htypes[htype]), m);

	OXTMessageWatcher::SetIsTold(true);
}

bool OXTObject::handlesmessage(OXTNameRef p_message)
{
	for (OXTObject *t_object = this; t_object != nil; t_object = t_object -> m_script . GetBehaviorObject())
		if (t_object -> m_script . Hears(p_message))
			return true;

	return false;
}

////////////////////////////////////////////////////////////////////////////////
