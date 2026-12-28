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

#ifndef __MC_SERVER_OUTPUT__
#define __MC_SERVER_OUTPUT__

// What the server engine writes as its answer: the text that a script puts, in the
// outputTextEncoding and with the outputLineEndings (MCS_set_outputtextencoding and
// MCS_set_outputlineendings in osspec.h), and the headers and cookies that go before it.
//
// The headers and cookies are kept here until the first text is written: srvcgi.cpp sends them
// then. A script can put one at any time, but after that it is too late and changes nothing.

void MCServerPutOutput(MCStringRef p_text);
void MCServerPutBinaryOutput(MCDataRef p_data);
void MCServerPutContent(MCStringRef p_text);
void MCServerPutMarkup(MCStringRef p_text);

// A header takes the place of the last one with its name, unless it is a new one. Text without
// a colon is no header and is left out.
void MCServerPutHeader(MCStringRef p_header, bool p_new);

uint32_t MCServerGetHeaderCount(void);
const char *MCServerGetHeader(uint32_t p_index);

// OXT-Beyond: the values of the sessionCookieSameSite (the SameSite attribute
// of the session cookie); None leaves the attribute out, as before.
enum MCServerCookieSameSite
{
	kMCServerCookieSameSiteNone,
	kMCServerCookieSameSiteLax,
	kMCServerCookieSameSiteStrict,
	kMCServerCookieSameSiteCrossSite,
};

struct MCServerCookie
{
	char *name;
	char *value;
	char *path;
	char *domain;
	uint32_t expires;
	bool secure;
	bool http_only;
	// OXT-Beyond: a MCServerCookieSameSite (zero: no SameSite attribute)
	intenum_t same_site;
};

bool MCServerSetCookie(MCStringRef p_name, MCStringRef p_value, uint32_t p_expires, MCStringRef p_path, MCStringRef p_domain, bool p_secure, bool p_http_only);

// The session's cookie, with what the script set for it (srvsession.h).
bool MCServerSetSessionCookie(MCStringRef p_name, MCStringRef p_value, uint32_t p_expires);

uint32_t MCServerGetCookieCount(void);
const MCServerCookie &MCServerGetCookie(uint32_t p_index);

#endif
