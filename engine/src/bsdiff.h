/* Copyright (C) 2003-2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#ifndef __OXT_BSDIFF__
#define __OXT_BSDIFF__

struct OXTBsDiffInputStream
{
	virtual bool Measure(uint32_t& r_size) = 0;
	virtual bool ReadBytes(void *buffer, uint32_t count) = 0;
	virtual bool ReadInt32(int32_t& r_value) = 0;
};

struct OXTBsDiffOutputStream
{
	virtual bool Rewind(void) = 0;
	virtual bool WriteBytes(const void *buffer, uint32_t count) = 0;
	virtual bool WriteInt32(int32_t value) = 0;
};

bool OXTBsDiffBuild(OXTBsDiffInputStream *old_stream, OXTBsDiffInputStream *new_stream, OXTBsDiffOutputStream *patch_stream);
bool OXTBsDiffApply(OXTBsDiffInputStream *patch_stream, OXTBsDiffInputStream *input_stream, OXTBsDiffOutputStream *output_stream);

#endif
