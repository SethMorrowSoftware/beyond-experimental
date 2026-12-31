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

#ifndef __OXT_PROCESS_TABLE__
#define __OXT_PROCESS_TABLE__

#include <atomic>

#include "filedefs.h"

class OXTCommandHost;

////////////////////////////////////////////////////////////////////////////////

// The programs that the engine has started: those of "open process" and shell(),
// and of "launch" on macOS. One stays here until it has ended and has no more
// to be read (IO_cleanprocesses).
class OXTProcessTable
{
public:
	constexpr OXTProcessTable(void)
		: m_processes(nullptr), m_count(0), m_host(nullptr), m_changing(false), m_check_put_off(false)
	{
	}

	// The engine, as far as the commands that start programs need it. It is the
	// caller's
	void SetHost(OXTCommandHost *p_host) { m_host = p_host; }
	OXTCommandHost *GetHost(void) const { return m_host; }

	uindex_t GetCount(void) const { return m_count; }
	Streamnode& operator [] (uindex_t p_index) { return m_processes[p_index]; }

	// Adds a process, after all others. Until it is told otherwise it has not
	// been started: its ID is 0, and it has no streams. False when there is no
	// memory left.
	bool Add(OXTNameRef p_name, Open_mode p_mode, uindex_t& r_index);

	// Takes a process out, and those after it move up by one. Its streams are
	// the caller's to close.
	void Remove(uindex_t p_index);

	// Takes all of them out
	void Clear(void);

	// The process of that name that was started last
	bool Find(OXTNameRef p_name, uindex_t& r_index) const;

	// The engine looks which processes have ended (OXTS_checkprocesses) in the
	// handler of a signal, too, which can come in the middle of a change. Then
	// this is true, and the look is taken after the change.
	bool PutOffCheck(void);

private:
	OXTProcessTable(const OXTProcessTable&);
	OXTProcessTable& operator = (const OXTProcessTable&);

	void BeginChange(void);
	void EndChange(void);

	Streamnode *m_processes;
	uindex_t m_count;
	OXTCommandHost *m_host;
	std::atomic<bool> m_changing;
	std::atomic<bool> m_check_put_off;
};

extern OXTProcessTable OXTprocesses;

////////////////////////////////////////////////////////////////////////////////

#endif
