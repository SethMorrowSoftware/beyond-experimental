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

#include "dskw32wait.h"
#include "socket.h"
#include "socket_events.h"
#include "wakeup.h"

#include <math.h>

////////////////////////////////////////////////////////////////////////////////

// (It is never closed, as another thread can be about to set it just then.)
static HANDLE s_wake_up = nullptr;

bool OXTWakeUpInitialize(void)
{
	if (s_wake_up == nullptr)
		s_wake_up = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	return s_wake_up != nullptr;
}

void OXTWakeUp(void)
{
	SetEvent(s_wake_up);
}

HANDLE OXTWindowsGetWakeUpEvent(void)
{
	return s_wake_up;
}

////////////////////////////////////////////////////////////////////////////////

static void sleep_until_woken(double p_seconds)
{
	HANDLE t_handles[2];
	DWORD t_count = 0;
	if (s_wake_up != nullptr)
		t_handles[t_count++] = s_wake_up;
	if (OXTWindowsGetSocketEvent() != nullptr)
		t_handles[t_count++] = OXTWindowsGetSocketEvent();

	// Whole milliseconds, rounded up so that a short wait still waits; a wait of
	// INFINITE would never end.
	double t_milliseconds = ceil(OXTMax(p_seconds, 0.0) * 1000.0);
	DWORD t_timeout = t_milliseconds < double(INFINITE - 1) ? DWORD(t_milliseconds) : INFINITE - 1;
	if (t_count != 0)
		WaitForMultipleObjects(t_count, t_handles, FALSE, t_timeout);
	else
		Sleep(t_timeout);
}

bool OXTWindowsWait(double p_seconds)
{
	// The sockets set their event once for all that has come, so they are asked
	// before the sleep as well as after it. (select() cannot do the sleeping: it
	// fails at once when it is asked about no socket, and no other thread ends it.)
	bool t_handled = OXTSocketsHandleAsked();
	// A wait of no time takes what has woken the engine too, as on macOS and Linux.
	// What it left ended the next wait at once.
	if (!t_handled && !OXTSocketsAnyReady())
		sleep_until_woken(p_seconds);
	return OXTSocketsHandleReady() || t_handled;
}

////////////////////////////////////////////////////////////////////////////////
