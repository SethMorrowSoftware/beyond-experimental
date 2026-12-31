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

#ifndef __USERSIGNALS_H__
#define __USERSIGNALS_H__

////////////////////////////////////////////////////////////////////////////////

// The signals USR1 and USR2 are for scripts: the current card of the defaultStack
// gets "signal" for each that comes, with 1 or 2.

// One has come: p_number is 1 or 2. This is called in the handler of the signal, so
// it only counts it.
void OXTUserSignalCame(int p_number);

// Sends the message for each that has come, where a script may run. Whether there
// was one.
bool OXTUserSignalsAnswer(void);

////////////////////////////////////////////////////////////////////////////////

#endif
