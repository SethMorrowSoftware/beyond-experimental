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

#include "dskw32program.h"

#include <string.h>

////////////////////////////////////////////////////////////////////////////////

void OXTWindowsHandle::Set(HANDLE p_handle)
{
	Close();
	m_handle = p_handle;
}

void OXTWindowsHandle::Close(void)
{
	if (m_handle == NULL)
		return;

	DWORD t_error = GetLastError();
	CloseHandle(m_handle);
	SetLastError(t_error);
	m_handle = NULL;
}

HANDLE OXTWindowsHandle::Take(void)
{
	HANDLE t_handle = m_handle;
	m_handle = NULL;
	return t_handle;
}

////////////////////////////////////////////////////////////////////////////////

// Makes a pipe between the engine and a program, which gets its end when it is
// started
static bool __OpenPipe(OXTWindowsHandle& r_read, OXTWindowsHandle& r_write, const OXTWindowsHandle& p_ours, DWORD p_size)
{
	SECURITY_ATTRIBUTES t_inherited;
	t_inherited.nLength = sizeof(t_inherited);
	t_inherited.lpSecurityDescriptor = NULL;
	t_inherited.bInheritHandle = TRUE;

	HANDLE t_read, t_write;
	if (!CreatePipe(&t_read, &t_write, &t_inherited, p_size))
		return false;
	r_read.Set(t_read);
	r_write.Set(t_write);

	// MW-2012-08-06: [[ Bug 10161 ]] Make sure our ends of the pipes are not
	//   inherited into the child.
	return SetHandleInformation(p_ours.Get(), HANDLE_FLAG_INHERIT, 0) != FALSE;
}

bool OXTWindowsStartProgram(wchar_t *x_command_line, bool p_hidden, OXTWindowsProgram& r_program)
{
	// The program's ends. With the size that Windows gives a pipe when none is
	// asked for, 4096 bytes, a program that writes a lot waits all the time for
	// the engine to read.
	OXTWindowsHandle t_input, t_output, t_errors;
	if (!__OpenPipe(t_input, r_program.input, r_program.input, 0) ||
		!__OpenPipe(r_program.output, t_output, r_program.output, 65536))
		return false;

	// (its errors have a handle of their own: it can close one of the two)
	HANDLE t_this = GetCurrentProcess();
	HANDLE t_copy;
	if (!DuplicateHandle(t_this, t_output.Get(), t_this, &t_copy, 0, TRUE, DUPLICATE_SAME_ACCESS))
		return false;
	t_errors.Set(t_copy);

	STARTUPINFOW t_start;
	memset(&t_start, 0, sizeof(t_start));
	t_start.cb = sizeof(t_start);
	t_start.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
	t_start.wShowWindow = p_hidden ? SW_HIDE : SW_SHOW;
	t_start.hStdInput = t_input.Get();
	t_start.hStdOutput = t_output.Get();
	t_start.hStdError = t_errors.Get();

	PROCESS_INFORMATION t_process;
	if (!CreateProcessW(NULL, x_command_line, NULL, NULL, TRUE, CREATE_NEW_CONSOLE, NULL, NULL, &t_start, &t_process))
		return false;
	CloseHandle(t_process.hThread);
	r_program.process.Set(t_process.hProcess);
	r_program.id = t_process.dwProcessId;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

OXTWindowsOutputReader::OXTWindowsOutputReader(void)
	: m_process(NULL), m_pipe(NULL), m_when_done(nullptr), m_stop(false), m_done(false)
{
}

OXTWindowsOutputReader::~OXTWindowsOutputReader(void)
{
	Stop();
}

bool OXTWindowsOutputReader::Start(const OXTWindowsProgram& p_program, void (*p_when_done)(void))
{
	m_process = p_program.process.Get();
	m_pipe = p_program.output.Get();
	m_when_done = p_when_done;

	DWORD t_id;
	m_thread.Set(CreateThread(NULL, 0, Run, this, 0, &t_id));
	if (m_thread.Get() == NULL)
		return false;
	SetThreadPriority(m_thread.Get(), THREAD_PRIORITY_HIGHEST);
	return true;
}

void OXTWindowsOutputReader::Stop(void)
{
	if (m_thread.Get() == NULL)
		return;
	m_stop = true;
	WaitForSingleObject(m_thread.Get(), INFINITE);
	m_thread.Close();
}

DWORD WINAPI OXTWindowsOutputReader::Run(void *p_reader)
{
	OXTWindowsOutputReader *t_reader = static_cast<OXTWindowsOutputReader *>(p_reader);
	t_reader->ReadAll();
	t_reader->m_done = true;
	if (t_reader->m_when_done != nullptr)
		t_reader->m_when_done();
	return 0;
}

void OXTWindowsOutputReader::ReadAll(void)
{
	// A read waits for as long as anything has the other end of the pipe open,
	// so this only reads what it sees there. Between two looks it waits longer
	// each time that nothing came, and wakes up when the program ends.
	DWORD t_wait = 0;
	bool t_ended = false;
	while (!m_stop)
	{
		DWORD t_available = 0;
		if (!PeekNamedPipe(m_pipe, NULL, 0, NULL, &t_available, NULL))
			return;

		if (t_available > 0)
		{
			char *t_room = m_output.MakeRoom(t_available);
			DWORD t_read = 0;
			if (t_room == nullptr ||
				!ReadFile(m_pipe, t_room, t_available, &t_read, NULL) || t_read == 0)
				return;
			m_output.Added(t_read);
			t_wait = 0;
			continue;
		}

		// (once more after its end, for what it wrote just before that)
		if (t_ended)
			return;
		t_ended = WaitForSingleObject(m_process, t_wait) != WAIT_TIMEOUT;
		t_wait = t_wait < 50 ? t_wait * 2 + 1 : 100;
	}
}

////////////////////////////////////////////////////////////////////////////////
