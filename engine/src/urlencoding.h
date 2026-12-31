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

#ifndef __OXT_URL_ENCODING__
#define __OXT_URL_ENCODING__

// Text as a part of a URL, and the text that such a part is of. The characters that a URL has no
// room for are the bytes of UTF-8, or of native text, there: "%C3%A9" or "%E9". A space is "+",
// and the end of a line is "%0D%0A".

bool OXTFiltersUrlEncode(OXTStringRef p_source, bool p_use_utf8, OXTStringRef& r_result);
bool OXTFiltersUrlDecode(OXTStringRef p_source, bool p_use_utf8, OXTStringRef& r_result);

#endif
