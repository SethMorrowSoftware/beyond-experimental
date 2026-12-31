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
#include "oxtio.h"

#include "handler.h"

#include "mblsyntax.h"
#include "exec.h"

////////////////////////////////////////////////////////////////////////////////

static OXTExecEnumTypeElementInfo _kOXTBusyIndicatorElementInfo[] =
{
	{ "in line", kOXTBusyIndicatorInLine, false },
	{ "square", kOXTBusyIndicatorSquare, false },
	{ "keyboard", kOXTBusyIndicatorKeyboard, false },
};

static OXTExecEnumTypeInfo _kOXTBusyIndicatorTypeInfo =
{
    "BusyIndicator.BusyIndicator",
    sizeof(_kOXTBusyIndicatorElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
    _kOXTBusyIndicatorElementInfo
};

OXTExecEnumTypeInfo *kOXTBusyIndicatorTypeInfo = &_kOXTBusyIndicatorTypeInfo;

static OXTExecEnumTypeElementInfo _kOXTActivityIndicatorElementInfo[] =
{
	{ "white", kOXTActivityIndicatorWhite, false },
	{ "large white", kOXTActivityIndicatorWhiteLarge, false },
	{ "gray", kOXTActivityIndicatorGray, false },
};

static OXTExecEnumTypeInfo _kOXTActivityIndicatorTypeInfo =
{
    "BusyIndicator.ActivityIndicator",
    sizeof(_kOXTActivityIndicatorElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
    _kOXTActivityIndicatorElementInfo
};

OXTExecEnumTypeInfo* kOXTActivityIndicatorTypeInfo = &_kOXTActivityIndicatorTypeInfo;

////////////////////////////////////////////////////////////////////////////////

// MM-2013-02-04: [[ Bug 10642 ]] Added new optional opacity parameter to busy indicator.
void OXTBusyIndicatorExecStartBusyIndicator(OXTExecContext& ctxt, intenum_t p_indicator, OXTStringRef p_label, int32_t p_opacity)
{
    if(OXTSystemBusyIndicatorStart(p_indicator, p_label, p_opacity))
        return;
    
    ctxt.Throw();
}

void OXTBusyIndicatorExecStopBusyIndicator(OXTExecContext& ctxt)
{
    if(OXTSystemBusyIndicatorStop())
        return;
    
    ctxt.Throw();
}

void OXTBusyIndicatorExecStartActivityIndicator(OXTExecContext& ctxt, intenum_t p_indicator, integer_t* p_location_x, integer_t* p_location_y)
{
    // Check whether the location is provided
    if (p_location_x == nil || p_location_y == nil)
        OXTSystemActivityIndicatorStart(p_indicator, -1, -1);
    else
        OXTSystemActivityIndicatorStart(p_indicator, *p_location_x, *p_location_y);
}

void OXTBusyIndicatorExecStopActivityIndicator(OXTExecContext& ctxt)
{
    OXTSystemActivityIndicatorStop ();
}
