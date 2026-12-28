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
#include "mcio.h"

#include "exec.h"
#include "object.h"
#include "param.h"
#include "scriptresult.h"
#include "uidc.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// The messages that are to be sent later (send ... in, and those that the engine sends itself a
// while after), each with the object that gets it and the time when it is due. MCUIDC has the
// list, in the order of these times, and sends a message when its time has come
// (MCUIDC::handlepending in uidc.cpp). Here is what puts one there, moves it, takes it back and
// lists them (the pendingMessages).

MCPendingMessagesList::~MCPendingMessagesList()
{
    // Delete all messages remaining on the queue
    for (size_t i = GetCount(); i > 0; i--)
        DeleteMessage(i - 1, true);
    
    MCMemoryDelete(m_array);
}

void MCPendingMessage::DeleteParameters()
{
    while (m_params != NULL)
    {
        MCParameter *t_param = m_params;
        m_params = m_params->getnext();
        delete t_param;
    }
}

// OXT-Beyond: move the messages down to the start of the array. Only done
// when there is at least as much room before them as they take, so each
// message is moved about once however many come and go.
void MCPendingMessagesList::Compact()
{
    for (size_t i = 0; i < m_count; i++)
    {
        m_array[i] = m_array[m_first + i];
        m_array[m_first + i] = MCPendingMessage();
    }
    m_first = 0;
}

bool MCPendingMessagesList::InsertMessageAtIndex(size_t p_index, const MCPendingMessage& p_msg)
{
    MCAssert(p_index <= m_count);
    
    // No room after the last message: move them down to the start if the
    // room before them is as large as they are, otherwise make the array
    // twice as large
    if (m_first + m_count + 1 > m_capacity && m_first > 0 && m_first >= m_count)
        Compact();
    if (m_first + m_count + 1 > m_capacity)
    {
        size_t t_capacity = m_capacity * 2;
        if (t_capacity < 16)
            t_capacity = 16;
        if (t_capacity < m_first + m_count + 1)
            t_capacity = m_first + m_count + 1;
        
        if (!MCMemoryReallocate(m_array, t_capacity * sizeof(MCPendingMessage), m_array))
            return false;
        
        // Ensure that the memory has been initialised
        for (size_t i = m_capacity; i < t_capacity; i++)
            new (&m_array[i]) MCPendingMessage;
        
        m_capacity = t_capacity;
    }
    
    // Move all the messages in the range [p_index, m_count) up one
    for (size_t i = m_count; i > p_index; i--)
    {
        m_array[m_first + i] = m_array[m_first + i - 1];
    }
    
    // Insert the message into the newly-created space
    m_array[m_first + p_index] = p_msg;
    m_count += 1;
    return true;
}

void MCPendingMessagesList::DeleteMessage(size_t p_index, bool p_delete_params)
{
    MCAssert(p_index < m_count);
    
    if (p_delete_params)
        m_array[m_first + p_index].DeleteParameters();
    
    if (p_index < m_count / 2)
    {
        // Nearer the front: move the messages before it up one, and the
        // list starts one later
        for (size_t i = p_index; i > 0; i--)
        {
            m_array[m_first + i] = m_array[m_first + i - 1];
        }
        m_array[m_first] = MCPendingMessage();
        m_first += 1;
    }
    else
    {
        // Shift the remaining messages to cover the hole
        for (size_t i = p_index; i < m_count - 1; i++)
        {
            m_array[m_first + i] = m_array[m_first + i + 1];
        }
        
        // Clear the vacated entry at the end
        m_array[m_first + m_count - 1] = MCPendingMessage();
    }
    
    m_count -= 1;
    if (m_count == 0)
        m_first = 0;
}

void MCPendingMessagesList::ShiftMessageTo(size_t p_to, size_t p_from, real64_t p_newtime)
{
    MCAssert(p_to < m_count);
    MCAssert(p_from < m_count);
    
    // Capture the message that needs moving
    MCPendingMessage t_msg = m_array[m_first + p_from];
    
    // Move all messages in the range [from + 1, to) down one
    for (size_t i = p_from; i < p_to; i++)
    {
        m_array[m_first + i] = m_array[m_first + i + 1];
    }
    
    // Move the message into place
    m_array[m_first + p_to] = t_msg;
    m_array[m_first + p_to].m_time = p_newtime;
}

////////////////////////////////////////////////////////////////////////////////

// MW-2014-04-16: [[ Bug 11690 ]] Pending message list is now sorted by time, all
//   pending message generation functions use 'doaddmessage()' to insert the
//   message in the right place.
void MCUIDC::doaddmessage(MCObject *optr, MCNameRef mptr, real8 time, uint4 id, MCParameter *params)
{
    // Find where in the list to insert the pending message.
    // OXT-Beyond: looked for from the end, after the last message due no
    // later than this one. The list is sorted by time, so this is the place
    // the search from the start found (before the first message due later),
    // and a new message nearly always goes at the end: from the start, each
    // message took longer to add than the last while thousands waited.
    size_t t_index;
    t_index = m_messages.GetCount();
    while (t_index > 0 && m_messages[t_index - 1].m_time > time)
        t_index--;

    m_messages.InsertMessageAtIndex(t_index, MCPendingMessage(optr, mptr, time, params, id));
}

// MW-2014-04-16: [[ Bug 11690 ]] Shift a message to a new time in the future.
size_t MCUIDC::doshiftmessage(size_t index, real8 newtime)
{
    // Find the first message after the new time.
    size_t t_index;
    for(t_index = index; t_index < m_messages.GetCount() - 1; t_index++)
        if (m_messages[t_index + 1].m_time > newtime)
            break;
    
    // OXT-Beyond: a message already in its place still takes its new time
    // (ShiftMessageTo moves nothing then). Kept at its old time, the idle
    // message that a wait without messages shifts here stayed due, so
    // handlepending gave the wait no later time to sleep until, and
    // MCUIDC::wait, which reads the clock only after it sleeps, never
    // ended: a headless engine hung in "wait 1 second" while an object
    // with an idle handler was open
    m_messages.ShiftMessageTo(t_index, index, newtime);
    
    return t_index;
}

void MCUIDC::delaymessage(MCObject *optr, MCNameRef mptr, MCStringRef p1, MCStringRef p2)
{
	MCParameter *params = NULL;
	if (p1 != NULL)
	{
		params = new (nothrow) MCParameter;
		params->setvalueref_argument(p1);
		if (p2 != NULL)
		{
			params->setnext(new MCParameter);
			params->getnext()->setvalueref_argument(p2);
		}
	}
    
    doaddmessage(optr, mptr, clocktime(), ++messageid, params);
}

void MCUIDC::addmessage(MCObject *optr, MCNameRef mptr, real8 time, MCParameter *params)
{
    uint4 t_id;
    t_id = ++messageid;
    doaddmessage(optr, mptr, time, t_id, params);
    
    // MW-2014-05-28: [[ Bug 12463 ]] Previously the result would have been set here which is
    //   incorrect as engine pending messages should not set the result.
}

void MCUIDC::addtimer(MCObject *optr, MCNameRef mptr, uint4 delay)
{
    // Remove existing message from the queue.
    cancelmessageobject(optr, mptr);
    
    doaddmessage(optr, mptr, clocktime() + delay / 1000.0, 0);
}

void MCUIDC::addsubtimer(MCObject *optr, MCValueRef suboptr, MCNameRef mptr, uint4 delay)
{
    cancelmessageobject(optr, mptr, suboptr);
    
    MCParameter *t_param;
    t_param = new (nothrow) MCParameter;
    t_param -> setvalueref_argument(suboptr);
    doaddmessage(optr, mptr, clocktime() + delay / 1000.0, 0, t_param);
}

void MCUIDC::cancelsubtimer(MCObject *optr, MCNameRef mptr, MCValueRef suboptr)
{
    cancelmessageobject(optr, mptr, suboptr);
}

void MCUIDC::cancelmessageindex(size_t i, bool dodelete)
{
	m_messages.DeleteMessage(i, dodelete);
}

void MCUIDC::cancelmessageid(uint4 id)
{
	for(size_t i = 0 ; i < m_messages.GetCount(); i++)
    {
		if (m_messages[i].m_id == id)
		{
			cancelmessageindex(i, True);
			return;
		}
    }
}

void MCUIDC::cancelmessageobject(MCObject *optr, MCNameRef mptr, MCValueRef subobject)
{
    // MW-2014-05-14: [[ Bug 12294 ]] Cancel list in reverse order to minimize movement.
	for (size_t i = m_messages.GetCount(); i > 0; i--)
    {
        const MCPendingMessage& t_msg = m_messages[i - 1];
        
	// If this message refers to a dead object, take this opportunity to
	// prune it from the pending queue
	if (!t_msg.m_object.IsValid())
	{
	    cancelmessageindex(i - 1, true);
	    continue;
	}
        
        if (t_msg.m_object.Get() == optr
		        && (mptr == NULL || MCNameIsEqualToCaseless(*t_msg.m_message, mptr))
                && (subobject == NULL || (t_msg.m_params != nil &&
                                          t_msg.m_params -> getvalueref_argument() == subobject)))
			cancelmessageindex(i - 1, true);
    }
}

bool MCUIDC::listmessages(MCExecContext& ctxt, MCListRef& r_list)
{
	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
		return false;

	for (size_t i = 0; i < m_messages.GetCount(); i++)
	{
		const MCPendingMessage& t_msg = m_messages[i];
        
        if (t_msg.m_id != 0)
		{
			MCAutoListRef t_msg_info;
			MCAutoValueRef t_id_string;
			MCAutoStringRef t_time_string;

            if (!t_msg.m_object.IsValid())
                continue;

			if (!MCListCreateMutable(',', &t_msg_info))
				return false;

			if (!MCListAppendUnsignedInteger(*t_msg_info, t_msg.m_id))
				return false;

			if (!ctxt.FormatReal(t_msg.m_time, &t_time_string)
				|| !MCListAppend(*t_msg_info, *t_time_string))
				return false;

			if (!MCListAppend(*t_msg_info, *t_msg.m_message))
				return false;

			if (!t_msg.m_object->names(P_LONG_ID, &t_id_string) ||
				!MCListAppend(*t_msg_info, *t_id_string))
				return false;

			if (!MCListAppend(*t_list, *t_msg_info))
				return false;
		}
	}

	return MCListCopy(*t_list, r_list);
}

// MW-2014-05-28: [[ Bug 12463 ]] This is called by 'send in time' to queue a user defined message.
//   It puts a limit on the number of script sent messages of 64k which should be enough for any
//   reasonable app. Note that the engine's internal / sent messages are still allowed beyond this
//   limit as they definitely do not have a double-propagation problem that could cause engine lock-up.
bool MCUIDC::addusermessage(MCObject* optr, MCNameRef name, real8 time, MCParameter *params)
{
    // Arbitrary limit on the number of pending messages
    if (m_messages.GetCount() >= UINT16_MAX)
        return false;
    
    addmessage(optr, name, time, params);
    
    // MW-2014-05-28: [[ Bug 12463 ]] Set the result to the pending message id.
	char buffer[U4L];
	sprintf(buffer, "%u", messageid);
	MCScriptResultSet(buffer);
    
    return true;
}

bool MCUIDC::hasmessagestodispatch(void)
{
    if (m_messages.GetCount() == 0)
    {
        return false;
    }
    
    return m_messages[0].m_time <= clocktime();
}

////////////////////////////////////////////////////////////////////////////////
