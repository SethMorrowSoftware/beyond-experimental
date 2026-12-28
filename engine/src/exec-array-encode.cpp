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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "objectstream.h"
#include "variable.h"
#include "mcio.h"

#include "exec-array-encode.h"
#include "exec-interface.h"

#include "stackfileformat.h"

////////////////////////////////////////////////////////////////////////////////

// The version that a script gives, for the arrayEncode function and for the stackFileVersion
// (exec-interface.h)
void MCInterfaceStackFileVersionParse(MCExecContext& ctxt, MCStringRef p_input, MCInterfaceStackFileVersion& r_version)
{
	uint4 major = 0, minor = 0, revision = 0, version = 0;
	uint4 count;
	// MW-2006-03-24: This should be snscanf - except it doesn't exist on BSD!!
	char *t_version;
	/* UNCHECKED */ MCStringConvertToCString(p_input, t_version);
    count = sscanf(t_version, "%d.%d.%d", &major, &minor, &revision);
    MCMemoryDeleteArray(t_version);
	
	version = major * 1000 + minor * 100 + revision * 10;
	
	// MW-2012-03-04: [[ StackFile5500 ]] Allow versions up to 5500 to be set.
	// MW-2013-12-05: [[ UnicodeFileFormat ]] Allow versions up to 7000 to be set.
    // MW-2014-12-17: [[ Widgets ]] Allow versions up to 8000 to be set.
	if (count < 2 || version < kMCStackFileFormatMinimumExportVersion || version > kMCStackFileFormatCurrentVersion)
	{
		ctxt . LegacyThrow(EE_PROPERTY_STACKFILEBADVERSION);
		return;
	}
    
    r_version . version = version;
}

////////////////////////////////////////////////////////////////////////////////

void MCArraysEvalArrayEncode(MCExecContext& ctxt, MCArrayRef p_array, MCStringRef p_version, MCDataRef& r_encoding)
{
	bool t_success;
	t_success = true;

	IO_handle t_stream_handle;
	t_stream_handle = nil;
	if (t_success)
	{
		t_stream_handle = MCS_fakeopenwrite();
		if (t_stream_handle == nil)
			t_success = false;
	}

    // AL-2014-05-15: [[ Bug 12203 ]] Add version parameter to arrayEncode, to allow
    //  version 7.0 variant to preserve unicode. 
    // OXT-Beyond: the Parse sets no version when it throws
    MCInterfaceStackFileVersion t_version;
    t_version . version = kMCStackFileFormatCurrentVersion;
    if (p_version != nil)
        MCInterfaceStackFileVersionParse(ctxt, p_version, t_version);
    
    // AL-2014-05-22: [[ Bug 12547 ]] Make arrayEncode encode in 7.0 format by default.
    bool t_legacy;
    t_legacy = p_version != nil && t_version . version < kMCStackFileFormatVersion_7_0;
    
    if (t_legacy)
    {
        MCObjectOutputStream *t_stream;
        t_stream = nil;
        if (t_success)
        {
            t_stream = new (nothrow) MCObjectOutputStream(t_stream_handle);
            if (t_stream == nil)
                t_success = false;
        }
        
        if (t_success)
        {
            if (t_stream -> WriteU8(kMCEncodedValueTypeLegacyArray) != IO_NORMAL)
                t_success = false;
        }
        
        if (t_success)
            if (MCArraySaveToStreamLegacy(p_array, false, *t_stream) != IO_NORMAL)
                t_success = false;
        
        if (t_success)
            t_stream -> Flush(true);
        
        delete t_stream;
    }
    else
    {
        if (t_success)
            if (IO_write_uint1(kMCEncodedValueTypeArray, t_stream_handle) != IO_NORMAL)
                t_success = false;
        
        if (t_success)
            if (IO_write_valueref_new(p_array, t_stream_handle) != IO_NORMAL)
                t_success = false;
    }
	
	//////////

	void *t_buffer;
	size_t t_length;
	t_buffer = nil;
	t_length = 0;
	if (MCS_closetakingbuffer(t_stream_handle, t_buffer, t_length) != IO_NORMAL)
		t_success = false;

	if (t_success)
		t_success = MCDataCreateWithBytes((const byte_t *)t_buffer, t_length, r_encoding);

	free(t_buffer);

	if (t_success)
		return;

	ctxt . Throw();
}

void MCArraysEvalArrayDecode(MCExecContext& ctxt, MCDataRef p_encoding, MCArrayRef& r_array)
{
	bool t_success;
	t_success = true;

	IO_handle t_stream_handle;
	t_stream_handle = nil;
    if (t_success)
    {
        t_stream_handle = MCS_fakeopen(MCDataGetBytePtr(p_encoding), MCDataGetLength(p_encoding));
		if (t_stream_handle == nil)
			t_success = false;
	}

    uint8_t t_type;
    t_type = kMCEncodedValueTypeUndefined;
	if (t_success)
		if (IO_read_uint1(&t_type, t_stream_handle) != IO_NORMAL)
			t_success = false;
        
    // AL-2014-05-01: [[ Bug 11989 ]] If the type is 'empty' then just return the empty array.
	if (t_success && t_type == kMCEncodedValueTypeEmpty)
    {
        MCS_close(t_stream_handle);
        r_array = MCValueRetain(kMCEmptyArray);
        return;
    }
    
    // AL-2014-05-15: [[ Bug 12203 ]] Check initial byte for version 7.0 encoded array.
    bool t_legacy;
    t_legacy = t_type < kMCEncodedValueTypeArray;

    MCArrayRef t_array = nil;
	if (t_legacy)
    {
        if (t_success)
            t_success = MCArrayCreateMutable(t_array);
        
        if (t_success)
            if (MCS_putback(t_type, t_stream_handle) != IO_NORMAL)
                t_success = false;
        
        MCObjectInputStream *t_stream;
        t_stream = nil;
        if (t_success)
        {
            t_stream = new (nothrow) MCObjectInputStream(t_stream_handle, MCDataGetLength(p_encoding), false);
            if (t_stream == nil)
                t_success = false;
        }
        
        if (t_success)
            if (t_stream -> ReadU8(t_type) != IO_NORMAL)
                t_success = false;
        
        if (t_success)
            if (MCArrayLoadFromStreamLegacy(t_array, *t_stream) != IO_NORMAL)
                t_success = false;
        
        if (t_success)
        {
            if (!MCArrayCopyAndRelease(t_array, t_array))
                t_success = false;
        }
        
        delete t_stream;
    }
    else
    {
        // OXT-Beyond: this can be any value, not only an array, when
        // arrayEncode did not make the bytes. MCArrayDecode minds that.
        if (t_success)
            if (IO_read_valueref_new((MCValueRef &)t_array, t_stream_handle) != IO_NORMAL)
                t_success = false;
    }
    
	MCS_close(t_stream_handle);

	if (t_success)
	{
		r_array = t_array;
		return;
	}

	// OXT-Beyond: what was made before the bytes ended or were wrong
	if (t_array != nil)
		MCValueRelease(t_array);

	ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////
