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
   Seth Morrow (2026), Tom Perry (2026) and docmeth02 (2026); its Git
   history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"
#include "flst.h"
#include "font.h"
#include "systemfonts.h"

////////////////////////////////////////////////////////////////////////////////

// The list of the system's fonts that the dispatcher has: it is made when the first font is asked
// for, and anew after a font file has been loaded.

OXTFontlist *OXTDispatch::getfontlist()
{
	if (fonts == nil)
		fonts = new (nothrow) OXTFontlist(OXTSystemFonts::open());
	return fonts;
}

OXTFontStruct *OXTDispatch::loadfont(OXTNameRef fname, uint2 size, uint2 style, Boolean printer)
{
	return getfontlist() -> getfont(fname, size, style, printer);
}

OXTFontStruct *OXTDispatch::loadfontwithhandle(OXTSysFontHandle p_handle, OXTNameRef p_name)
{
	return getfontlist() -> getfontbyhandle(p_handle, p_name);
}

void OXTDispatch::flushfonts(void)
{
	delete fonts;
	fonts = nil;

	// OXT-Beyond: the text measure cache (libgraphics/src/context.cpp) keeps
	// each width under the font's handle (a PangoFontDescription's address
	// on Linux, an HFONT on Windows, a CTFontRef on macOS). Deleting the font
	// list frees them all, and OXTFontRemap then makes new ones, often at
	// freed addresses of other fonts: a font found widths measured in
	// another, and bold text measured as plain had its words drawn against
	// each other. `start using font file` and `stop using font file` come
	// here, and the IDE loads a font file as Home and Learn open. Emptying
	// the cache costs only measuring again. tools/ci/fontfile_check.py
	OXTGraphicsCompact();
}

////////////////////////////////////////////////////////////////////////////////
