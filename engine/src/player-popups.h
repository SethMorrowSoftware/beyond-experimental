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

#ifndef __OXT_PLAYER_POPUPS__
#define __OXT_PLAYER_POPUPS__

// What a player on macOS and Windows asks of the rest of the engine, besides what all controls do
// (control-host.h): the two windows that open from its controller. The engine's own is in
// player-popups.cpp, and a test can have another.
class OXTPlayerPopups
{
public:
	// How loud it plays: opens from the button with the loudspeaker. There is one such window,
	// and it closes when any player does. (It tells its player as it closes, popup_closed)
	virtual void OpenVolume(OXTPlayer *p_player) = 0;
	virtual void CloseVolume(void) = 0;

	// How fast it plays, and which way: opens from the buttons that go back and on, with the
	// shift key down
	virtual void OpenRate(OXTPlayer *p_player) = 0;

protected:
	// (nobody deletes one)
	~OXTPlayerPopups(void) = default;
};

void OXTPlayerSetPopups(OXTPlayerPopups *p_popups);

// The engine puts its own there. X_clear_globals calls this
void OXTEngineConnectPlayerPopups(void);

#endif
