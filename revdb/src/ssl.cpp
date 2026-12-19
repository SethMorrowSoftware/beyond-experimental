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

// OXT-Beyond: the macOS server's drivers reach OpenSSL through the same
// stubs as the desktop's (a dylib's symbols resolve when it is linked, so
// they cannot come from the server engine, as they do on Linux), and the
// stubs are empty until they are loaded. This said "loaded" on every
// server, so on macOS the MySQL driver's setup called an empty stub and
// the server crashed in its first revOpenDatabase (neville, openxtalk.org
// p=27719), and PostgreSQL's "prefer" did the same. The macOS server now
// loads the library as the desktop does (revsecurity, beside the engine),
// and without it connects without TLS and refuses only TLS, as the
// desktop does. Linux servers are unchanged.
#if !defined(_SERVER) || defined(_MAC_SERVER)
static bool s_ssl_loaded = false;

extern "C" int initialise_weak_link_crypto(void);
extern "C" int initialise_weak_link_ssl(void);
bool load_ssl_library()
{
	if (s_ssl_loaded)
		return true;
    
	s_ssl_loaded = initialise_weak_link_crypto() && initialise_weak_link_ssl();
    
	return s_ssl_loaded;
}
#else
bool load_ssl_library()
{
	return true;
}
#endif
