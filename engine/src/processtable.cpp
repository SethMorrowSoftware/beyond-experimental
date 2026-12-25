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

#include "osspec.h"
#include "processtable.h"

////////////////////////////////////////////////////////////////////////////////

MCProcessTable MCprocesses;

void MCProcessTable::BeginChange(void)
{
	m_changing = true;
}

void MCProcessTable::EndChange(void)
{
	m_changing = false;
	if (m_check_put_off.exchange(false))
		MCS_checkprocesses();
}

bool MCProcessTable::PutOffCheck(void)
{
	if (!m_changing)
		return false;
	m_check_put_off = true;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

bool MCProcessTable::Add(MCNameRef p_name, Open_mode p_mode, uindex_t& r_index)
{
	Streamnode *t_processes = new (nothrow) Streamnode[m_count + 1];
	if (t_processes == nullptr)
		return false;

	t_processes[m_count] = Streamnode();
	t_processes[m_count].name = MCValueRetain(p_name);
	t_processes[m_count].mode = p_mode;

	Streamnode *t_before = m_processes;
	BeginChange();
	for (uindex_t i = 0; i < m_count; i++)
		t_processes[i] = t_before[i];
	m_processes = t_processes;
	r_index = m_count++;
	EndChange();

	delete[] t_before;
	return true;
}

void MCProcessTable::Remove(uindex_t p_index)
{
	MCNameRef t_name = m_processes[p_index].name;
	BeginChange();
	m_count--;
	for (uindex_t i = p_index; i < m_count; i++)
		m_processes[i] = m_processes[i + 1];
	EndChange();
	MCValueRelease(t_name);
}

void MCProcessTable::Clear(void)
{
	while (m_count > 0)
		Remove(m_count - 1);
	delete[] m_processes;
	m_processes = nullptr;
}

bool MCProcessTable::Find(MCNameRef p_name, uindex_t& r_index) const
{
	for (uindex_t i = m_count; i > 0; i--)
		if (MCNameIsEqualTo(p_name, m_processes[i - 1].name, kMCStringOptionCompareExact))
		{
			r_index = i - 1;
			return true;
		}
	return false;
}

////////////////////////////////////////////////////////////////////////////////
