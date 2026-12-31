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

#include "files-settings.h"
#include "oxtio.h"
#include "osspec.h"
#include "processtable.h"

////////////////////////////////////////////////////////////////////////////////

OXTProcessTable OXTprocesses;

void OXTProcessTable::BeginChange(void)
{
	m_changing = true;
}

void OXTProcessTable::EndChange(void)
{
	m_changing = false;
	if (m_check_put_off.exchange(false))
		OXTS_checkprocesses();
}

bool OXTProcessTable::PutOffCheck(void)
{
	if (!m_changing)
		return false;
	m_check_put_off = true;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTProcessTable::Add(OXTNameRef p_name, Open_mode p_mode, uindex_t& r_index)
{
	Streamnode *t_processes = new (nothrow) Streamnode[m_count + 1];
	if (t_processes == nullptr)
		return false;

	t_processes[m_count] = Streamnode();
	t_processes[m_count].name = OXTValueRetain(p_name);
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

void OXTProcessTable::Remove(uindex_t p_index)
{
	OXTNameRef t_name = m_processes[p_index].name;
	BeginChange();
	m_count--;
	for (uindex_t i = p_index; i < m_count; i++)
		m_processes[i] = m_processes[i + 1];
	EndChange();
	OXTValueRelease(t_name);
}

void OXTProcessTable::Clear(void)
{
	while (m_count > 0)
		Remove(m_count - 1);
	delete[] m_processes;
	m_processes = nullptr;
}

bool OXTProcessTable::Find(OXTNameRef p_name, uindex_t& r_index) const
{
	for (uindex_t i = m_count; i > 0; i--)
		if (OXTNameIsEqualTo(p_name, m_processes[i - 1].name, kOXTStringOptionCompareExact))
		{
			r_index = i - 1;
			return true;
		}
	return false;
}

////////////////////////////////////////////////////////////////////////////////

bool IO_findprocess(OXTNameRef p_name, uindex_t& r_index)
{
	/* TODO - update processes to use OXTNameRef */
	IO_cleanprocesses();
	return OXTprocesses.Find(p_name, r_index);
}

void IO_cleanprocesses()
{
	OXTS_checkprocesses();
	uindex_t i = 0;
	while (i < OXTprocesses.GetCount())
		// OXT-Beyond: OXTS_eof compares a stream's position with its size,
		// and a pipe has neither (on Linux and macOS ftell gives -1), so a
		// process with a stream to read from stayed here after it ended
		// until "close process", as it has since LiveCode 7 (LiveCode 6
		// asked feof). On Windows the two come out equal, so such a process
		// already went once it ended with its output read. Scripts may rely on that (a process ID of 0 says it
		// ended), so it is kept by default; with the closeEndedProcesses
		// set, a process goes once a read has taken its output to the end.
		if (OXTprocesses[i].pid == 0
		        && (OXTprocesses[i].ihandle == NULL
		            || OXTS_eof(OXTprocesses[i].ihandle)
		            || (OXTFilesProcessSettings() . close_ended_processes && OXTprocesses[i].read_to_end)))
		{
			if (OXTprocesses[i].ihandle != NULL)
				OXTS_close(OXTprocesses[i].ihandle);
			if (OXTprocesses[i].ohandle != NULL)
				OXTS_close(OXTprocesses[i].ohandle);
			OXTprocesses.Remove(i);
		}
		else
			i++;
}

////////////////////////////////////////////////////////////////////////////////
