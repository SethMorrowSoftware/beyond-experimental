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

#ifndef __OXT_PROCESS_OUTPUT__
#define __OXT_PROCESS_OUTPUT__

#include <stddef.h>

////////////////////////////////////////////////////////////////////////////////

// What a program has written: its bytes, as they come. How they are read is in
// dskunxprocess.h and dskw32program.h.
//
// Nothing of the engine is used here, so that the C++ tests of those can be
// built without one.
class OXTProcessOutput
{
public:
	OXTProcessOutput(void);
	~OXTProcessOutput(void);

	const char *GetBytes(void) const { return m_bytes; }
	size_t GetLength(void) const { return m_length; }

	// Where p_count more bytes can be put, or nullptr when there is no memory
	// left for them. Added() is then told how many were.
	char *MakeRoom(size_t p_count);
	void Added(size_t p_count) { m_length += p_count; }

	// The bytes are the caller's from now on, for free(). nullptr only when
	// there is no memory left.
	char *Take(size_t& r_length);

private:
	OXTProcessOutput(const OXTProcessOutput&);
	OXTProcessOutput& operator=(const OXTProcessOutput&);

	char *m_bytes;
	size_t m_length;
	size_t m_capacity;
};

////////////////////////////////////////////////////////////////////////////////

#endif
