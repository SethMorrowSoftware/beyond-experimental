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

#ifndef __OXT_MULTIMEDIA_SETTINGS__
#define __OXT_MULTIMEDIA_SETTINGS__

// What scripts set for players: the dontUseQT that a new one begins with (it is kept in
// player.cpp). Only the functions of this global property, in exec-multimedia.cpp, change it. All
// of it is on the thread that scripts run on.
//
// It begins as true, and does so again when an engine starts in a process that had
// one before (OXTMultimediaInitialize).
bool OXTMultimediaDontUseQT(void);
void OXTMultimediaChangeDontUseQT(bool p_value);

////////////////////////////////////////////////////////////////////////////////

#endif
