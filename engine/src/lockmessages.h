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

#ifndef __OXT_LOCK_MESSAGES__
#define __OXT_LOCK_MESSAGES__

// Whether objects are told what happens to them: "lock messages" and the lockMessages of a
// script. While messages are locked none is sent to an object, and a custom property is set
// and got without its handlers.
//
// The engine locks them too, when its own work would tell objects of what no script has asked
// for, as when it prints a card. And it unlocks them for what a script itself sends.
//
// The lock is a yes or a no, it is not counted: one "unlock messages" ends it. What a script
// that waits is told of comes with the lock off, and it ends when no script runs any more
// (OXTU_saveprops, OXTU_resetprops).
//
// All of it is on the thread that scripts run on.

////////////////////////////////////////////////////////////////////////////////

bool OXTMessagesAreLocked(void);

// From now on, as when a script says it
void OXTMessagesSetLocked(bool p_locked);

// While there is one of these, messages are locked. Then the lock is what it was before, also
// when a handler has set it meanwhile.
//
// (These two are on the stack while handlers call each other. All of it is written here so
// that they take no more room there than the bool.)
class OXTMessagesLocked
{
public:
	OXTMessagesLocked(void)
		: m_before(OXTMessagesAreLocked())
	{
		OXTMessagesSetLocked(true);
	}

	~OXTMessagesLocked(void)
	{
		OXTMessagesSetLocked(m_before);
	}

private:
	OXTMessagesLocked(const OXTMessagesLocked&);
	OXTMessagesLocked& operator=(const OXTMessagesLocked&);

	bool m_before;
};

// And while there is one of these, they are sent
class OXTMessagesUnlocked
{
public:
	OXTMessagesUnlocked(void)
		: m_before(OXTMessagesAreLocked())
	{
		OXTMessagesSetLocked(false);
	}

	~OXTMessagesUnlocked(void)
	{
		OXTMessagesSetLocked(m_before);
	}

private:
	OXTMessagesUnlocked(const OXTMessagesUnlocked&);
	OXTMessagesUnlocked& operator=(const OXTMessagesUnlocked&);

	bool m_before;
};

////////////////////////////////////////////////////////////////////////////////

#endif
