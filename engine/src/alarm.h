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

#ifndef __ALARM_H__
#define __ALARM_H__

////////////////////////////////////////////////////////////////////////////////

// While scripts run, the alarm goes off a few times in each second (OXTS_alarm). It
// says that it is time to look whether Control-period was pressed: looking for
// events takes longer than most statements do.

// Called where the platform's timer says so: in the handler of a signal, or on a
// thread of its own.
void OXTAlarmGoesOff(void);

// Whether it has gone off since this was asked last.
bool OXTAlarmHasGoneOff(void);

////////////////////////////////////////////////////////////////////////////////

#endif
