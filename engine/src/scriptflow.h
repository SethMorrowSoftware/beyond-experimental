/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR
A PARTICULAR PURPOSE.  See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#ifndef __OXT_SCRIPT_FLOW__
#define __OXT_SCRIPT_FLOW__

// What every loop, handler and message looks at to know how it goes on.
//
// All of it is on the thread that scripts run on. What is looked at after every statement is
// written here.

////////////////////////////////////////////////////////////////////////////////

// All scripts end now, because of "exit to top" or as the engine quits: every loop,
// handler and message that sees this leaves, without an error. Whoever has started the
// first handler ends it.
class OXTExitToTop
{
public:
	static bool IsAsked(void)
	{
		return s_asked;
	}

	static void SetAsked(bool p_asked)
	{
		s_asked = p_asked;
	}

private:
	static bool s_asked;
};

////////////////////////////////////////////////////////////////////////////////

// Whether the user has pressed the keys that stop a script (Control-period, Control-Break or,
// on a Mac, Command-period), and this one may be stopped. Whoever asks ends the script with an
// error then: once they are told of, the keys are gone. Each call asks, and each turn of a
// loop. Where there is no screen, nobody can press them (currentscreen.cpp)
bool OXTScriptsAreStoppedByUser(void);

////////////////////////////////////////////////////////////////////////////////

// A "try" is open for as long as there is one of these. While any is open, in whatever
// message, a message that the engine has sent leaves its error for it (OXTObject::message).
class OXTOpenTry
{
public:
	OXTOpenTry(void)
	{
		s_count++;
	}

	~OXTOpenTry(void)
	{
		s_count--;
	}

	// How many there are, in all messages together
	static int Count(void)
	{
		return s_count;
	}

private:
	OXTOpenTry(const OXTOpenTry&);
	OXTOpenTry& operator=(const OXTOpenTry&);

	static int s_count;
};

////////////////////////////////////////////////////////////////////////////////

#endif
