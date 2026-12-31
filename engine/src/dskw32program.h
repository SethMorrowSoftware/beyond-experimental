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
class OXTWindowsHandle
{
public:
	OXTWindowsHandle(void) : m_handle(NULL) {}
	~OXTWindowsHandle(void) { Close(); }

	HANDLE Get(void) const { return m_handle; }
	void Set(HANDLE p_handle);

	// GetLastError() is as it was after this
	void Close(void);

	// The handle is the caller's from now on
	HANDLE Take(void);

private:
	OXTWindowsHandle(const OXTWindowsHandle&);
	OXTWindowsHandle& operator=(const OXTWindowsHandle&);

	HANDLE m_handle;
};

////////////////////////////////////////////////////////////////////////////////

// A program that was started
struct OXTWindowsProgram
{
	OXTWindowsHandle process;
	DWORD id = 0;
	// Writes to what the program reads
	OXTWindowsHandle input;
	// Reads what the program writes, its errors too
	OXTWindowsHandle output;
};

// Starts a program by its command line, which CreateProcess may change. With
// p_hidden its window is not shown. No program that is started later gets the
// handles that this gives.
//
// False when it cannot be started, and GetLastError() says why.
bool OXTWindowsStartProgram(wchar_t *x_command_line, bool p_hidden, OXTWindowsProgram& r_program);

////////////////////////////////////////////////////////////////////////////////

// Reads what a program writes, on a thread of its own, until the program has
// ended or has closed its output.
//
// A program that it has started can run on, with the same output. That one is
// not waited for.
class OXTWindowsOutputReader
{
public:
	OXTWindowsOutputReader(void);
	// Stops the thread
	~OXTWindowsOutputReader(void);

	// The program's handles are the caller's still, and have to be there until
	// the thread has stopped. p_when_done is called on the thread, when there
	// is no more to read. False when there can be no thread.
	bool Start(const OXTWindowsProgram& p_program, void (*p_when_done)(void));

	bool IsDone(void) const { return m_done; }

	// Ends the thread, if need be before it has read all
	void Stop(void);

	// What was read, once the thread has stopped
	OXTProcessOutput& GetOutput(void) { return m_output; }

private:
	OXTWindowsOutputReader(const OXTWindowsOutputReader&);
	OXTWindowsOutputReader& operator=(const OXTWindowsOutputReader&);

	static DWORD WINAPI Run(void *p_reader);
	void ReadAll(void);

	HANDLE m_process;
	HANDLE m_pipe;
	void (*m_when_done)(void);
	OXTWindowsHandle m_thread;
	std::atomic<bool> m_stop;
	std::atomic<bool> m_done;
	OXTProcessOutput m_output;
};

////////////////////////////////////////////////////////////////////////////////

#endif
