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


#ifndef __OXT_LIBBROWSER_CEF_TEMP_LNX_H__
#define __OXT_LIBBROWSER_CEF_TEMP_LNX_H__

// OXT-Beyond: [[ CEF 156 ]] Where the path of the folder for temporary files
// is long, Chromium gets /tmp for its socket as it starts in the engine's
// process (CefInitialize), for the browser widget (libbrowser_cef.cpp) and
// revBrowser (revbrowser/src/cefbrowser.cpp).
//
// CEF 156 is a whole Chrome, which has a socket by which a second Chrome with
// the same profile finds the first. It is in a folder of its own among the
// temporary files (chrome/browser/process_singleton_posix.cc), and the path of
// a socket has 107 characters at the most. With a longer one Chromium ends the
// process: "FATAL ... Socket path too long". So where TMPDIR was longer than 62
// characters, the first browser ended the IDE or the standalone, from
// 0.2.8-dp.2 to 0.2.10. CEF 74 had no such socket.
//
// TMPDIR is changed for the length of CefInitialize alone, and only where it
// is too long. The profile is in the program's own folder for temporary files
// all the same: that is made before, and has a link to the socket. Scripts
// ($TMPDIR), shell and the programs the engine starts afterwards see TMPDIR
// unchanged. (What libbrowser_cef_desktop_lnx.h says of threads is so here.)

#include <stdlib.h>
#include <string.h>

#include <string>

class OXTCefLinuxShortTempFolder
{
public:
	OXTCefLinuxShortTempFolder(void)
		: m_changed(false)
	{
		// (with no TMPDIR Chromium takes /tmp itself)
		const char *t_folder = getenv("TMPDIR");
		if (t_folder == nullptr || strlen(t_folder) + strlen(SocketInFolder()) <= kMaxSocketPath)
			return;
		
		m_folder = t_folder;
		m_changed = setenv("TMPDIR", "/tmp", 1) == 0;
	}
	
	~OXTCefLinuxShortTempFolder(void)
	{
		if (m_changed)
			setenv("TMPDIR", m_folder.c_str(), 1);
	}
	
	// The path of a socket is in 108 bytes with its end (sys/un.h, sun_path)
	enum { kMaxSocketPath = 107 };
	// (mkdtemp puts six other characters in the place of the X)
	static const char *SocketInFolder(void)
	{
		return "/org.chromium.Chromium.XXXXXX/SingletonSocket";
	}
	
private:
	OXTCefLinuxShortTempFolder(const OXTCefLinuxShortTempFolder &) = delete;
	OXTCefLinuxShortTempFolder &operator=(const OXTCefLinuxShortTempFolder &) = delete;
	
	bool m_changed;
	std::string m_folder;
};

#endif
