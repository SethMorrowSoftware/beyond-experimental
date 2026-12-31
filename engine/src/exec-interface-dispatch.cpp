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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"
#include "exec.h"
#include "font.h"
#include "globals.h"
#include "uidc.h"
#include "util.h"

#include "exec-interface.h"

// What an object has of these properties when neither it nor any of its owners sets them: the
// dispatcher is the last owner of all

////////////////////////////////////////////////////////////////////////////////

OXTPropertyInfo OXTDispatch::kProperties[] =
{
	DEFINE_RO_OBJ_PROPERTY(P_TEXT_FONT, String, OXTDispatch, DefaultTextFont)
    DEFINE_RO_OBJ_PROPERTY(P_TEXT_SIZE, UInt32, OXTDispatch, DefaultTextSize)
	DEFINE_RO_OBJ_ENUM_PROPERTY(P_TEXT_ALIGN, InterfaceTextAlign, OXTDispatch, DefaultTextAlign)
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_TEXT_STYLE, InterfaceTextStyle, OXTDispatch, DefaultTextStyle)
	DEFINE_RO_OBJ_PROPERTY(P_TEXT_HEIGHT, UInt32, OXTDispatch, DefaultTextHeight)
    
    DEFINE_RO_OBJ_PROPERTY(P_FORE_PIXEL, UInt32, OXTDispatch, DefaultForePixel)
    DEFINE_RO_OBJ_PROPERTY(P_HILITE_PIXEL, UInt32, OXTDispatch, DefaultForePixel)
    DEFINE_RO_OBJ_PROPERTY(P_BORDER_PIXEL, UInt32, OXTDispatch, DefaultForePixel)
    DEFINE_RO_OBJ_PROPERTY(P_BOTTOM_PIXEL, UInt32, OXTDispatch, DefaultForePixel)
    DEFINE_RO_OBJ_PROPERTY(P_SHADOW_PIXEL, UInt32, OXTDispatch, DefaultForePixel)
    DEFINE_RO_OBJ_PROPERTY(P_FOCUS_PIXEL, UInt32, OXTDispatch, DefaultForePixel)
    
    DEFINE_RO_OBJ_PROPERTY(P_BACK_PIXEL, UInt32, OXTDispatch, DefaultBackPixel)
    
    DEFINE_RO_OBJ_PROPERTY(P_TOP_PIXEL, UInt32, OXTDispatch, DefaultTopPixel)
    
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_FORE_COLOR, InterfaceNamedColor, OXTDispatch, DefaultForeColor)
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_BORDER_COLOR, InterfaceNamedColor, OXTDispatch, DefaultForeColor)
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_TOP_COLOR, InterfaceNamedColor, OXTDispatch, DefaultForeColor)
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_BOTTOM_COLOR, InterfaceNamedColor, OXTDispatch, DefaultForeColor)
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_SHADOW_COLOR, InterfaceNamedColor, OXTDispatch, DefaultForeColor)
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_FOCUS_COLOR, InterfaceNamedColor, OXTDispatch, DefaultForeColor)
    
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_BACK_COLOR, InterfaceNamedColor, OXTDispatch, DefaultBackColor)
    DEFINE_RO_OBJ_CUSTOM_PROPERTY(P_HILITE_COLOR, InterfaceNamedColor, OXTDispatch, DefaultBackColor)

    DEFINE_RO_OBJ_PROPERTY(P_FORE_PATTERN, OptionalUInt32, OXTDispatch, DefaultPattern)
    DEFINE_RO_OBJ_PROPERTY(P_BACK_PATTERN, OptionalUInt32, OXTDispatch, DefaultPattern)
    DEFINE_RO_OBJ_PROPERTY(P_HILITE_PATTERN, OptionalUInt32, OXTDispatch, DefaultPattern)
    DEFINE_RO_OBJ_PROPERTY(P_BORDER_PATTERN, OptionalUInt32, OXTDispatch, DefaultPattern)
    DEFINE_RO_OBJ_PROPERTY(P_TOP_PATTERN, OptionalUInt32, OXTDispatch, DefaultPattern)
    DEFINE_RO_OBJ_PROPERTY(P_BOTTOM_PATTERN, OptionalUInt32, OXTDispatch, DefaultPattern)
    DEFINE_RO_OBJ_PROPERTY(P_SHADOW_PATTERN, OptionalUInt32, OXTDispatch, DefaultPattern)
    DEFINE_RO_OBJ_PROPERTY(P_FOCUS_PATTERN, OptionalUInt32, OXTDispatch, DefaultPattern)
};

OXTObjectPropertyTable OXTDispatch::kPropertyTable =
{
	&OXTObject::kPropertyTable,
	sizeof(kProperties) / sizeof(kProperties[0]),
	&kProperties[0],
	nil,
};

////////////////////////////////////////////////////////////////////////////////

bool OXTDispatch::GetColor(OXTExecContext& ctxt, Properties which, bool effective, OXTInterfaceNamedColor& r_color)
{
    // SN-2014-12-05: [[ Bug 14154 ]] Added forgotten properties
    if (which == P_FORE_COLOR
            || which ==  P_BORDER_COLOR
            || which == P_TOP_COLOR
            || which == P_BOTTOM_COLOR
            || which == P_SHADOW_COLOR
            || which == P_FOCUS_COLOR)
        GetDefaultForeColor(ctxt, r_color);
    else if (which == P_BACK_COLOR
             || which == P_HILITE_COLOR)
        GetDefaultBackColor(ctxt, r_color);
    else
        r_color . name = OXTValueRetain(kOXTEmptyString);
    
    return true;
}

void OXTDispatch::GetDefaultTextFont(OXTExecContext& ctxt, OXTStringRef& r_font)
{
	if (OXTStringCreateWithCString(DEFAULT_TEXT_FONT, r_font))
		return;

	ctxt . Throw();
}

void OXTDispatch::GetDefaultTextSize(OXTExecContext& ctxt, uinteger_t& r_size)
{
	r_size = DEFAULT_TEXT_SIZE;
}

void OXTDispatch::GetDefaultTextStyle(OXTExecContext& ctxt, OXTInterfaceTextStyle& r_style)
{
	r_style . style = FA_DEFAULT_STYLE;
}

void OXTDispatch::GetDefaultTextAlign(OXTExecContext& ctxt, intenum_t& r_align)
{
    r_align = F_ALIGN_LEFT;
}

void OXTDispatch::GetDefaultTextHeight(OXTExecContext& ctxt, uinteger_t& r_height)
{
    r_height = heightfromsize(DEFAULT_TEXT_SIZE);
}

void OXTDispatch::GetDefaultForePixel(OXTExecContext& ctxt, uinteger_t& r_pixel)
{
    r_pixel = OXTColorGetPixel(OXTscreen->black_pixel) & 0xFFFFFF;
}

void OXTDispatch::GetDefaultBackPixel(OXTExecContext& ctxt, uinteger_t& r_pixel)
{
    r_pixel = OXTColorGetPixel(OXTscreen->background_pixel) & 0xFFFFFF;
}

void OXTDispatch::GetDefaultTopPixel(OXTExecContext& ctxt, uinteger_t& r_pixel)
{
    r_pixel = OXTColorGetPixel(OXTscreen->white_pixel) & 0xFFFFFF;
}

void OXTDispatch::GetDefaultForeColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color)
{
    if (OXTStringCreateWithCString("black", r_color . name))
        return;
    
    ctxt . Throw();
}

void OXTDispatch::GetDefaultBackColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color)
{
    if (OXTStringCreateWithCString("white", r_color . name))
        return;
    
    ctxt . Throw();
}

void OXTDispatch::GetDefaultPattern(OXTExecContext& ctxt, uinteger_t*& r_pattern)
{
    r_pattern = nil;
}
