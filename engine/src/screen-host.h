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

#ifndef __MC_SCREEN_HOST__
#define __MC_SCREEN_HOST__

class MCPrinter;

// What a screen asks of the rest of the engine, for which knowing the classes of the objects is not
// enough. The engine's own is in screen-host.cpp, and a test can have another.
class MCScreenHost
{
public:
	// At each turn of a wait that lets messages through: sends the next one that waits in the
	// engine's own queue of events (eventqueue.h). False if there was none
	virtual bool DispatchEvent(void) = 0;

	// At each turn of every wait: what this kind of the engine has to tell scripts (mode.h)
	virtual void QueueEvents(void) = 0;

	// Of a system that the engine does not print on, and of an engine without windows
	virtual MCPrinter *CreateNullPrinter(void) = 0;

protected:
	// (nobody deletes one)
	~MCScreenHost(void) = default;
};

// As long as there is none, a wait sends no such events, and there is no such printer
void MCScreenSetHost(MCScreenHost *p_host);

// The engine puts its own there. X_clear_globals calls this
void MCEngineConnectScreen(void);

#endif
