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
    MCScriptResultSet("could not initialize quicktime");
#else
    MCScriptResultSet("not supported");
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

void MCQTEffectsList(MCStringRef &r_list)
{
    r_list = MCValueRetain(kMCEmptyString);
}

Boolean MCQTEffectsDialog(MCStringRef &r_value)
{
    r_value = MCValueRetain(kMCEmptyString);
    return True;
}

void MCQTRecordSound(MCStringRef file)
{
    cannot_record();
}

void MCQTGetRecordLoudness(integer_t &r_loudness)
{
#ifndef _MAC_DESKTOP
    cannot_record();
#endif
    r_loudness = 0;
}

void MCQTGetRecordCompressionList(MCStringRef &r_compression_list)
{
    cannot_record();
    r_compression_list = MCValueRetain(kMCEmptyString);
}

intenum_t MCQTGetRecordFormatId(MCStringRef p_string)
{
    cannot_make_recorder();
    return 0;
}
    
MCStringRef MCQTGetRecordFormatLabel(intenum_t p_id)
{
    cannot_make_recorder();
    return kMCEmptyString;
}
        
bool MCQTGetRecordFormatList(MCStringRef &r_format_list)
{
    cannot_record();
    r_format_list = MCValueRetain(kMCEmptyString);
    return true;
}

void MCQTStopRecording(void)
{
}

void MCQTRecordDialog()
{
    cannot_make_recorder();
}

void MCQTRecordPause(void)
{
}

void MCQTRecordResume(void)
{
}

void MCQTGetVersion(MCStringRef& r_version)
{
    r_version = MCValueRetain(MCSTR("0.0"));  //indicates that no QT installed
}
