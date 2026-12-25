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

#ifndef __DSKW32PROGRAM_H__
#define __DSKW32PROGRAM_H__

#include <windows.h>

#include <atomic>

#include "processoutput.h"

////////////////////////////////////////////////////////////////////////////////

// How the Windows engine starts a program and reads what it writes.
//
// Nothing of the engine is used here, so that its C++ tests can start programs
// without one (test/test_windows_program.cpp).

////////////////////////////////////////////////////////////////////////////////

// A handle that is closed at the end
class MCWindowsHandle
{
public:
	MCWindowsHandle(void) : m_handle(NULL) {}
	~MCWindowsHandle(void) { Close(); }

	HANDLE Get(void) const { return m_handle; }
	void Set(HANDLE p_handle);

	// GetLastError() is as it was after this
	void Close(void);

	// The handle is the caller's from now on
	HANDLE Take(void);

private:
	MCWindowsHandle(const MCWindowsHandle&);
	MCWindowsHandle& operator=(const MCWindowsHandle&);

	HANDLE m_handle;
};

////////////////////////////////////////////////////////////////////////////////

// A program that was started
struct MCWindowsProgram
{
	MCWindowsHandle process;
	DWORD id = 0;
	// Writes to what the program reads
	MCWindowsHandle input;
	// Reads what the program writes, its errors too
	MCWindowsHandle output;
};

// Starts a program by its command line, which CreateProcess may change. With
// p_hidden its window is not shown. No program that is started later gets the
// handles that this gives.
//
// False when it cannot be started, and GetLastError() says why.
bool MCWindowsStartProgram(wchar_t *x_command_line, bool p_hidden, MCWindowsProgram& r_program);

////////////////////////////////////////////////////////////////////////////////

// Reads what a program writes, on a thread of its own, until the program has
// ended or has closed its output.
//
// A program that it has started can run on, with the same output. That one is
// not waited for.
class MCWindowsOutputReader
{
public:
	MCWindowsOutputReader(void);
	// Stops the thread
	~MCWindowsOutputReader(void);

	// The program's handles are the caller's still, and have to be there until
	// the thread has stopped. p_when_done is called on the thread, when there
	// is no more to read. False when there can be no thread.
	bool Start(const MCWindowsProgram& p_program, void (*p_when_done)(void));

	bool IsDone(void) const { return m_done; }

	// Ends the thread, if need be before it has read all
	void Stop(void);

	// What was read, once the thread has stopped
	MCProcessOutput& GetOutput(void) { return m_output; }

private:
	MCWindowsOutputReader(const MCWindowsOutputReader&);
	MCWindowsOutputReader& operator=(const MCWindowsOutputReader&);

	static DWORD WINAPI Run(void *p_reader);
	void ReadAll(void);

	HANDLE m_process;
	HANDLE m_pipe;
	void (*m_when_done)(void);
	MCWindowsHandle m_thread;
	std::atomic<bool> m_stop;
	std::atomic<bool> m_done;
	MCProcessOutput m_output;
};

////////////////////////////////////////////////////////////////////////////////

#endif
