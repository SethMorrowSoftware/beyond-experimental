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

#ifndef __OXT_SERVER_OUTPUT__
#define __OXT_SERVER_OUTPUT__

// What the server engine writes as its answer: the text that a script puts, in the
// outputTextEncoding and with the outputLineEndings (OXTS_set_outputtextencoding and
// OXTS_set_outputlineendings in osspec.h), and the headers and cookies that go before it.
//
// The headers and cookies are kept here until the first text is written: srvcgi.cpp sends them
// then. A script can put one at any time, but after that it is too late and changes nothing.

void OXTServerPutOutput(OXTStringRef p_text);
void OXTServerPutBinaryOutput(OXTDataRef p_data);
void OXTServerPutContent(OXTStringRef p_text);
void OXTServerPutMarkup(OXTStringRef p_text);

// A header takes the place of the last one with its name, unless it is a new one. Text without
// a colon is no header and is left out.
void OXTServerPutHeader(OXTStringRef p_header, bool p_new);

uint32_t OXTServerGetHeaderCount(void);
const char *OXTServerGetHeader(uint32_t p_index);

// OXT-Beyond: the values of the sessionCookieSameSite (the SameSite attribute
// of the session cookie); None leaves the attribute out, as before.
enum OXTServerCookieSameSite
{
	kOXTServerCookieSameSiteNone,
	kOXTServerCookieSameSiteLax,
	kOXTServerCookieSameSiteStrict,
	kOXTServerCookieSameSiteCrossSite,
};

struct OXTServerCookie
{
	char *name;
	char *value;
	char *path;
	char *domain;
	uint32_t expires;
	bool secure;
	bool http_only;
	// OXT-Beyond: a OXTServerCookieSameSite (zero: no SameSite attribute)
	intenum_t same_site;
};

bool OXTServerSetCookie(OXTStringRef p_name, OXTStringRef p_value, uint32_t p_expires, OXTStringRef p_path, OXTStringRef p_domain, bool p_secure, bool p_http_only);

// The session's cookie, with what the script set for it (srvsession.h).
bool OXTServerSetSessionCookie(OXTStringRef p_name, OXTStringRef p_value, uint32_t p_expires);

uint32_t OXTServerGetCookieCount(void);
const OXTServerCookie &OXTServerGetCookie(uint32_t p_index);

#endif
