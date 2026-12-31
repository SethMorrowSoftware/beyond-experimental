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

#ifndef __OXT_COMMAND_HOST__
#define __OXT_COMMAND_HOST__

class OXTObject;

// The engine as the programs and the sockets of scripts see it: what does the work of
// a command, and knows nothing else of the engine, waits and answers the script
// through this. The table of the programs holds the one that they use
// (processtable.h), as the list of the sockets does for them (socket_list.h), so that
// a test can give them another. The engine's own is in engine-host.cpp.
class OXTCommandHost
{
public:
	virtual ~OXTCommandHost(void) {}

	// Lets the engine do its other work while the command waits, but for the pending
	// messages of scripts: for a number of seconds or, if that is asked for, until
	// something has happened. Whether the command has to stop, as Control-period was
	// pressed or the engine quits.
	virtual bool Wait(double p_seconds, bool p_until_something) = 0;

	// Goes on with what the play command plays, which can end now. (A command calls
	// this before it waits.)
	virtual void KeepPlaying(void) = 0;

	// The window that a question of the system comes in front of, as the system knows
	// it: Windows asks whether a program may have the rights of an administrator. Or
	// none
	virtual void *GetWindow(void) { return nullptr; }

	// What the command has to say to the script: the result
	virtual void SetResult(const char *p_text) = 0;
	virtual void ClearResult(void) = 0;
};

// Sockets also have something to say when no command waits. Then a message for the
// script of an object goes to the others that are pending.
class OXTScriptHost : public OXTCommandHost
{
public:
	// Whether nobody has set the result since it was cleared
	virtual bool IsResultClear(void) = 0;

	// A message with one or two parameters
	virtual void Send(OXTObject *p_object, OXTNameRef p_message, OXTStringRef p_first, OXTStringRef p_second = nullptr) = 0;

	// The message that a script has asked for, now that there are data for it. Its
	// parameters are whom they are from, the data and, of a datagram, the socket that
	// it came to.
	virtual void SendData(OXTObject *p_object, OXTNameRef p_message, OXTNameRef p_from, OXTDataRef p_data, OXTNameRef p_to = nullptr) = 0;
};

#endif
