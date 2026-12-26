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

#ifndef __MC_URL_RESULT__
#define __MC_URL_RESULT__

// What the last request for a URL gave: the value of "url x", the "it" of a post and
// the urlResponse. The engine's own requests say it, and so does a script that makes
// them in its place, as libURL does ("return ... with urlResult ..."). It is one value
// for all, kept in exec-network.cpp, on the thread that scripts run on.

// (X_open and X_close call these)
void MCUrlResultInitialize(void);
void MCUrlResultFinalize(void);

void MCUrlResultClear(void);
bool MCUrlResultSet(MCValueRef p_value);
// What comes of it piece by piece
void MCUrlResultAppend(MCStringRef p_text);

// Not the caller's
MCValueRef MCUrlResultGet(void);
// The caller's; an array is copied
bool MCUrlResultCopy(MCValueRef& r_value);

#endif
