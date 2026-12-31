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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_EXTENSION__
#define __OXT_EXEC_EXTENSION__

// Libraries and widgets written in xTalk Builder.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

bool OXTExtensionInitialize(void);
void OXTExtensionFinalize(void);

bool OXTExtensionConvertToScriptType(OXTExecContext& ctxt, OXTValueRef& x_value);
bool OXTExtensionConvertFromScriptType(OXTExecContext& ctxt, OXTTypeInfoRef p_type, OXTValueRef& x_value);

Exec_stat OXTExtensionCatchError(OXTExecContext& ctxt);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_EXTENSION__
