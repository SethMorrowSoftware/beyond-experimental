/*                                                                     -*-c++-*-
Copyright (C) 2015 LiveCode Ltd.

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

#include <foundation.h>
#include <foundation-system.h>

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF void
OXTStreamExecWriteToStream(OXTDataRef p_data,
                        OXTStreamRef p_stream)
{
	/* FIXME This check should be handled by OXTStreamWrite */
	if (!OXTStreamIsWritable (p_stream))
	{
		OXTErrorCreateAndThrow (kOXTGenericErrorTypeInfo, "reason", OXTSTR("stream is not writable"), NULL);
		return;
	}

	if (!OXTStreamWrite (p_stream,
	                    OXTDataGetBytePtr (p_data), OXTDataGetLength (p_data)))
	{
		return; /* Error should already have been set */
	}
}

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF void
OXTStreamExecGetStandardOutput (OXTStreamRef & r_stream)
{
	OXTSStreamGetStandardOutput (r_stream);
}

extern "C" OXT_DLLEXPORT_DEF void
OXTStreamExecGetStandardError (OXTStreamRef & r_stream)
{
	OXTSStreamGetStandardError (r_stream);
}

////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_stream_Initialize (void)
{
	return true;
}

extern "C" void com_livecode_stream_Finalize (void)
{
}

////////////////////////////////////////////////////////////////
