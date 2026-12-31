/* Copyright (C) 2003-2016 LiveCode Ltd.
 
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

#include <algorithm>

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "scriptresult.h"
#include "osspec.h"
#include "variable.h"

// What scripts get of QuickTime, which only a 32-bit Mac engine had: no
// effects, no recording and version 0.0

// The result says that nothing can be recorded, in the words of LiveCode's engines
static void cannot_record(void)
{
#ifdef _MAC_DESKTOP
    OXTScriptResultSet("could not initialize quicktime");
#else
    OXTScriptResultSet("not supported");
#endif
}

// A Mac's engine said so of these too, which it made its recorder for. (It did not
// for the loudness, and said nothing there)
static void cannot_make_recorder(void)
{
#ifdef _MAC_DESKTOP
    cannot_record();
#endif
}

void OXTQTEffectsList(OXTStringRef &r_list)
{
    r_list = OXTValueRetain(kOXTEmptyString);
}

Boolean OXTQTEffectsDialog(OXTStringRef &r_value)
{
    r_value = OXTValueRetain(kOXTEmptyString);
    return True;
}

void OXTQTRecordSound(OXTStringRef file)
{
    cannot_record();
}

void OXTQTGetRecordLoudness(integer_t &r_loudness)
{
#ifndef _MAC_DESKTOP
    cannot_record();
#endif
    r_loudness = 0;
}

void OXTQTGetRecordCompressionList(OXTStringRef &r_compression_list)
{
    cannot_record();
    r_compression_list = OXTValueRetain(kOXTEmptyString);
}

intenum_t OXTQTGetRecordFormatId(OXTStringRef p_string)
{
    cannot_make_recorder();
    return 0;
}
    
OXTStringRef OXTQTGetRecordFormatLabel(intenum_t p_id)
{
    cannot_make_recorder();
    return kOXTEmptyString;
}
        
bool OXTQTGetRecordFormatList(OXTStringRef &r_format_list)
{
    cannot_record();
    r_format_list = OXTValueRetain(kOXTEmptyString);
    return true;
}

void OXTQTStopRecording(void)
{
}

void OXTQTRecordDialog()
{
    cannot_make_recorder();
}

void OXTQTRecordPause(void)
{
}

void OXTQTRecordResume(void)
{
}

void OXTQTGetVersion(OXTStringRef& r_version)
{
    r_version = OXTValueRetain(OXTSTR("0.0"));  //indicates that no QT installed
}
