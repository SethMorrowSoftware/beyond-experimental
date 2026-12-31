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

#ifndef SRVSESSION_H
#define SRVSESSION_H

// session
typedef struct
{
	char*		id;
	char*		ip;
	char*		filename;
	real64_t	expires;
	
	OXTSystemFileHandle * filehandle;
	
	// session data
	uint32_t	data_length;
	char *		data;
} OXTSession, *OXTSessionRef;

// OXT-Beyond: p_known_only (the sessionStrictMode, when the id came from the
// request's cookie): an id that names no session that has not expired, for
// this address, gets a new id instead of a session of its own
bool OXTSessionStart(OXTStringRef p_session_id, bool p_known_only, OXTSessionRef &r_session);

bool OXTSessionCommit(OXTSessionRef p_session);
void OXTSessionDiscard(OXTSessionRef p_session);
bool OXTSessionExpire(OXTStringRef p_id);

bool OXTSessionCleanup(void);

// What a script set for sessions. Every engine has the three properties, and only the server
// engine has sessions that they are for: exec-server.cpp keeps them.
struct OXTServerSessionSettings
{
	// The sessionCookieSecure: whether the session's cookie has the Secure attribute.
	bool cookie_secure;
	// The sessionCookieSameSite, a OXTServerCookieSameSite (srvoutput.h).
	intenum_t cookie_same_site;
	// The sessionStrictMode: whether "start session" takes the id that a request's cookie
	// names only for a session that there is (OXTSessionStart).
	bool strict_mode;
};

const OXTServerSessionSettings &OXTServerGetSessionSettings(void);

#endif//SRVSESSION_H
