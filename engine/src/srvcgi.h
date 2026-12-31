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

#ifndef __OXT_SERVER_CGI__
#define __OXT_SERVER_CGI__

// The server engine as a web server's CGI program.

// Reads the request that the web server started the engine for. r_script is the path of the
// page. False if the request names none.
bool cgi_initialize(OXTStringRef &r_script);

// Ends the answer, and what the request had of its own.
void cgi_finalize(void);

// The folder of the web server's site, empty if the request does not say. It is nil in an
// engine that was not started for a request.
OXTStringRef cgi_get_document_root(void);

#endif
