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

#ifndef __OXT_COLOR_NAMES__
#define __OXT_COLOR_NAMES__

// The color that a text of a script stands for. It is the same on every screen, and when
// there is none:
//
// - a name, "light sea green". Its spaces do not count (the table of them is rgb.cpp)
// - "#" and three, six, nine or twelve hexadecimal digits, "#20B2AA"
// - red, green and blue, "32,178,170"
// - one number, "36": a place in the colors that a screen of 256 had, from 1

// The first two of these. False if it is neither, and then color is not to be used
Boolean OXTColorLookup(OXTStringRef s, OXTColor *color);

// Any of them. If cname is given, what it has is released, and it gets the text if that
// was one of the first two, or nil
Boolean OXTColorParse(OXTStringRef s, OXTColor& color, OXTStringRef *cname);

// All the names ("the colorNames"), a line for each
bool OXTColorListNames(OXTStringRef& r_string);

#endif
