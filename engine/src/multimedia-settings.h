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

#ifndef __MC_MULTIMEDIA_SETTINGS__
#define __MC_MULTIMEDIA_SETTINGS__

// What scripts set for sound that is recorded, and for players. The functions of
// these global properties, in exec-multimedia.cpp, keep it: the rest of the
// engine can only read it, here. All of it is on the thread that scripts run on.
//
// A setting begins as it says here, and does so again when an engine starts in a
// process that had one before (MCMultimediaInitialize).

////////////////////////////////////////////////////////////////////////////////

struct MCRecordSettings
{
	// 8 or 16 bits
	uint2 sample_size = 8;
	// 1 or 2
	uint2 channels = 1;
	// In thousands of samples a second
	real8 rate = 22.050;
};

const MCRecordSettings& MCMultimediaRecordSettings(void);

bool MCMultimediaDontUseQT(void);

////////////////////////////////////////////////////////////////////////////////

#endif
