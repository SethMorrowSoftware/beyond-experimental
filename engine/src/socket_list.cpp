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
#include "objdefs.h"
#include "parsedef.h"

#include "clock.h"
#include "command-host.h"
#include "mcio.h"
#include "mcstring.h"
#include "network-settings.h"
#include "osspec.h"
#include "socket.h"
#include "socket_list.h"

////////////////////////////////////////////////////////////////////////////////

MCSocketList MCsockets;

bool MCSocketList::Add(MCSocket *p_socket)
{
	// (FindNumber relies on it)
	MCAssert(m_count == 0 || m_sockets[m_count - 1]->number < p_socket->number);
	if (!MCMemoryResizeArray(m_count + 1, m_sockets, m_count))
		return false;
	m_sockets[m_count - 1] = p_socket;
	return true;
}

void MCSocketList::Remove(uindex_t p_index)
{
	MCSocket *t_socket = m_sockets[p_index];
	m_count--;
	for (uindex_t i = p_index; i < m_count; i++)
		m_sockets[i] = m_sockets[i + 1];
	delete t_socket;
}

void MCSocketList::Clear(void)
{
	while (m_count > 0)
		Remove(m_count - 1);
	MCMemoryDeleteArray(m_sockets);
	m_sockets = nullptr;
}

bool MCSocketList::Find(MCNameRef p_name, uindex_t& r_index) const
{
	for (uindex_t i = 0; i < m_count; i++)
		if (MCNameIsEqualToCaseless(p_name, m_sockets[i]->name))
		{
			r_index = i;
			return true;
		}
	return false;
}

bool MCSocketList::FindNumber(uint64_t p_number, uindex_t& r_index) const
{
	// (each socket has a higher number than those before it)
	uindex_t t_from = 0, t_to = m_count;
	while (t_from < t_to)
	{
		uindex_t t_middle = t_from + (t_to - t_from) / 2;
		if (m_sockets[t_middle]->number < p_number)
			t_from = t_middle + 1;
		else
			t_to = t_middle;
	}
	if (t_from == m_count || m_sockets[t_from]->number != p_number)
		return false;
	r_index = t_from;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

real8 IO_cleansockets(real8 ctime)
{
	real8 etime = ctime + kMCMaxWait;
	uindex_t i = 0;
	while (i < MCsockets.GetCount())
		if (!MCsockets[i]->waiting && MCsockets[i]->fd == 0
			&& MCsockets[i]->nread == 0 && MCsockets[i]->resolve_state != kMCSocketStateResolving)
            MCSocketsRemoveFromSocketList(i);
		else
		{
			MCSocket *s = MCsockets[i++];
			if (!s->waiting && !s->accepting
			    && ((!s->connected && ctime > s->timeout)
			        || (s->wevents != NULL && ctime > s->wevents->timeout)
			        || (s->revents != NULL && ctime > s->revents->timeout)))
			{
				if (!s->connected)
					s->timeout = ctime  + MCNetworkConnectionSettings() . socket_timeout;
				if (s->revents != NULL)
					s->revents->timeout = ctime + MCNetworkConnectionSettings() . socket_timeout;
				if (s->wevents != NULL)
					s->wevents->timeout = ctime + MCNetworkConnectionSettings() . socket_timeout;
                
                if (s->object.IsValid())
                    MCsockets.GetScriptHost()->Send(s->object, MCM_socket_timeout, MCNameGetString(s->name));
			}
			if (s->wevents != NULL && s->wevents->timeout < etime)
				etime = s->wevents->timeout;
			if (s->revents != NULL && s->revents->timeout < etime)
				etime = s->revents->timeout;
		}
	return etime;
}

bool IO_findsocket(MCNameRef p_name, uindex_t& r_index)
{
	IO_cleansockets(MCS_time());
	return MCsockets.Find(p_name, r_index);
}

void IO_freeobject(MCObject *o)
{
	IO_cleansockets(MCS_time());
	uindex_t i = 0;
	while (i < MCsockets.GetCount())
#if 1
	{
		if (!MCsockets[i]->object.IsValid() ||
            MCsockets[i]->object == o)
			MCsockets[i]->doclose();
		i++;
	}
#else
		if (MCsockets[i]->object == o)
            MCSocketsRemoveFromSocketList(i);
		else
			i++;
#endif
}

////////////////////////////////////////////////////////////////////////////////
