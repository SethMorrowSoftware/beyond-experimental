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

#include "srvdebug.h"

////////////////////////////////////////////////////////////////////////

// OXT-Beyond: a server has no debugger. What was here was for one of LiveCode's
// own hosting service, which no build had.

void OXTServerDebugInterrupt(void)
{
}

void OXTServerDebugTrace(OXTExecContext &ctxt, uint2 p_row, uint2 p_col)
{
}

void OXTServerDebugBreak(OXTExecContext &ctxt, uint2 p_row, uint2 p_col)
{
}

void OXTServerDebugError(OXTExecContext& ctxt, uint2 p_row, uint2 p_col, uint2 p_id)
{
}
