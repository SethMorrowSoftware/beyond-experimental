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

#ifndef __OXT_EXEC_SERVER__
#define __OXT_EXEC_SERVER__

// What a page of a server says and is asked.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

extern OXTExecEnumTypeInfo *kOXTServerErrorModeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTServerOutputLineEndingsTypeInfo;
extern OXTExecEnumTypeInfo *kOXTServerOutputTextEncodingTypeInfo;
extern OXTExecEnumTypeInfo *kOXTServerSessionCookieSameSiteTypeInfo;

void OXTServerExecPutHeader(OXTExecContext& ctxt, OXTStringRef value, bool as_new);
void OXTServerExecPutBinaryOutput(OXTExecContext& ctxt, OXTDataRef value);
void OXTServerExecPutContent(OXTExecContext& ctxt, OXTStringRef value);
void OXTServerExecPutContentUnicode(OXTExecContext& ctxt, OXTDataRef value);
void OXTServerExecPutMarkup(OXTExecContext& ctxt, OXTStringRef value);
void OXTServerExecPutMarkupUnicode(OXTExecContext& ctxt, OXTDataRef value);
void OXTServerExecPutCookie(OXTExecContext& ctxt, OXTStringRef name, OXTStringRef value, uinteger_t expires, OXTStringRef path, OXTStringRef domain, bool is_secure, bool http_only);

void OXTServerExecDeleteSession(OXTExecContext& ctxt);
void OXTServerExecStartSession(OXTExecContext& ctxt);
void OXTServerExecStopSession(OXTExecContext& ctxt);

void OXTServerExecInclude(OXTExecContext& ctxt, OXTStringRef filename, bool is_require);
void OXTServerExecEcho(OXTExecContext& ctxt, OXTStringRef data);

void OXTServerGetErrorMode(OXTExecContext& ctxt, intenum_t& r_value);
void OXTServerSetErrorMode(OXTExecContext& ctxt, intenum_t p_value);
void OXTServerGetOutputLineEnding(OXTExecContext& ctxt, intenum_t& r_value);
void OXTServerSetOutputLineEnding(OXTExecContext& ctxt, intenum_t p_value);
void OXTServerGetOutputTextEncoding(OXTExecContext& ctxt, intenum_t& r_value);
void OXTServerSetOutputTextEncoding(OXTExecContext& ctxt, intenum_t p_value);
void OXTServerGetSessionSavePath(OXTExecContext& ctxt, OXTStringRef &r_value);
void OXTServerSetSessionSavePath(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTServerGetSessionLifetime(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTServerSetSessionLifetime(OXTExecContext& ctxt, uinteger_t p_value);
void OXTServerGetSessionCookieName(OXTExecContext& ctxt, OXTStringRef &r_value);
void OXTServerSetSessionCookieName(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTServerGetSessionId(OXTExecContext& ctxt, OXTStringRef &r_value);
void OXTServerSetSessionId(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTServerGetSessionCookieSecure(OXTExecContext& ctxt, bool& r_value);
void OXTServerSetSessionCookieSecure(OXTExecContext& ctxt, bool p_value);
void OXTServerGetSessionCookieSameSite(OXTExecContext& ctxt, intenum_t& r_value);
void OXTServerSetSessionCookieSameSite(OXTExecContext& ctxt, intenum_t p_value);
void OXTServerGetSessionStrictMode(OXTExecContext& ctxt, bool& r_value);
void OXTServerSetSessionStrictMode(OXTExecContext& ctxt, bool p_value);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_SERVER__
