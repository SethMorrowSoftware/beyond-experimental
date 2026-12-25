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
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "socket.h"
#include "socket_list.h"

////////////////////////////////////////////////////////////////////////////////

MCSocketList MCsockets;

bool MCSocketList::Add(MCSocket *p_socket)
{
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

////////////////////////////////////////////////////////////////////////////////
