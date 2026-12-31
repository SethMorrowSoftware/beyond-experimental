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


#ifndef SYSTEMFONTS_H
#define SYSTEMFONTS_H

// What a system does of its own with fonts: it makes them, and says which it has. Each has a
// class for it, in w32flst.cpp, osxflst.cpp, lnxflst.cpp, mblflst.cpp (Android) and
// em-fontlist.cpp. Which fonts there are so far is the same for all of them (flst.h).
class OXTSystemFonts
{
public:
	// The one of this system. nil if it has no fonts, as a Linux without Pango
	static OXTSystemFonts *open(void);
	virtual ~OXTSystemFonts(void) {}

	// A font with this name, or the one that the system takes for it. p_printer is only ever
	// true if hasprinterfonts is
	virtual void make(OXTNameRef p_name, uint2 p_size, uint2 p_style, bool p_printer, OXTFontStruct& r_font) = 0;
	virtual void unmake(OXTFontStruct& p_font) = 0;

	// Whether a font whose text is laid out as on paper is another font than the one for the
	// screen
	virtual bool hasprinterfonts(void) const { return false; }

	// What a font of the size 0 is, which only a widget can ask for: any that there is with
	// its name, any with its name and style, or one more font
	enum NoSize
	{
		kNoSizeIsAnyOfTheName,
		kNoSizeIsAnyOfTheStyle,
		kNoSizeIsASize,
	};
	virtual NoSize nosize(void) const { return kNoSizeIsAnyOfTheName; }

	// The font behind a handle that the system gave, as the Mac does for what it draws
	// itself. It stays the system's: it is not unmade. p_name is nil for the font's own name.
	// False where no such handles come
	virtual bool adopt(OXTSysFontHandle p_handle, OXTNameRef p_name, OXTNewAutoNameRef& r_name, uint2& r_size, uint2& r_style, OXTFontStruct& r_font) { return false; }

	// The fontNames, the fontSizes and the fontStyles. The faces are the names that a font has
	// for its regular, its bold and so on: fontStyles(name, size, "faces")
	virtual bool listnames(OXTStringRef p_type, OXTListRef& r_names) = 0;
	virtual bool listsizes(OXTStringRef p_name, OXTListRef& r_sizes) = 0;
	virtual bool liststyles(OXTStringRef p_name, uint2 p_size, OXTListRef& r_styles) = 0;
	virtual bool listfaces(OXTStringRef p_name, OXTListRef& r_faces) = 0;
};

// The name without what follows a comma. Stacks of old have an encoding there: "Arial,Unicode"
bool OXTFontNameWithoutEncoding(OXTNameRef p_name, OXTStringRef& r_name);

// The size 0 alone, which says that a font can have any
bool OXTFontListAnySize(OXTListRef& r_sizes);

#endif
