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

#ifndef __OXT_FONT_LIST__
#define __OXT_FONT_LIST__

class OXTSystemFonts;

// The fonts that were asked for so far. Each is made once
class OXTFontlist
{
public:
	// p_system goes with the list. nil if the system has no fonts
	explicit OXTFontlist(OXTSystemFonts *p_system);
	~OXTFontlist(void);
	OXTFontlist(const OXTFontlist&) = delete;
	OXTFontlist& operator = (const OXTFontlist&) = delete;

	// nil only if the system has no fonts
	OXTFontStruct *getfont(OXTNameRef p_name, uint2 p_size, uint2 p_style, Boolean p_printer);
	// The font behind a handle that the system gave, named p_name, or as the font is for nil.
	// nil where no such handles come (OXTSystemFonts::adopt)
	OXTFontStruct *getfontbyhandle(OXTSysFontHandle p_handle, OXTNameRef p_name);

	// What a font was asked for with. False for one that is not in the list. The name is the
	// list's own
	bool getfontstructinfo(OXTNameRef& r_name, uint2& r_size, uint2& r_style, Boolean& r_printer, const OXTFontStruct *p_font) const;

	bool getfontnames(OXTStringRef p_type, OXTListRef& r_names);
	bool getfontsizes(OXTStringRef p_name, OXTListRef& r_sizes);
	bool getfontstyles(OXTStringRef p_name, uint2 p_size, OXTListRef& r_styles);
	bool getfontfaces(OXTStringRef p_name, OXTListRef& r_faces);

	OXTSystemFonts *getsystem(void) const { return m_system; }

private:
	struct Entry;

	Entry *add(void);

	OXTSystemFonts *m_system;
	Entry *m_first;
	Entry *m_last;
};

#endif
