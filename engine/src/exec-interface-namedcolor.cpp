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
   Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
   CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "exec-interface.h"
#include "uidc.h"

////////////////////////////////////////////////////////////////////////////////

// A color as scripts give and get it: with the name that a script has set it by, if there is one.

void OXTInterfaceNamedColorParse(OXTExecContext& ctxt, OXTStringRef p_input, OXTInterfaceNamedColor& r_output)
{
	if (OXTStringIsEmpty(p_input))
	{
		r_output . name = OXTValueRetain(kOXTEmptyString);
		return;
	}

	OXTColor t_color;
	OXTStringRef t_color_name;
	t_color_name = nil;
	if (!OXTscreen -> parsecolor(p_input, t_color, &t_color_name))
	{
		 ctxt . LegacyThrow(EE_PROPERTY_BADCOLOR);
		 return;
	}
	
	r_output . color = t_color;
	r_output . name = t_color_name;
}

void OXTInterfaceNamedColorFormat(OXTExecContext& ctxt, const OXTInterfaceNamedColor& p_input, OXTStringRef& r_output)
{
	if (p_input . name != nil)
	{
		r_output = (OXTStringRef)OXTValueRetain(p_input . name);
		return;
	}
	
	if (ctxt . FormatLegacyColor(p_input . color, r_output))
		return;
		
	ctxt . Throw();
}

void OXTInterfaceNamedColorInit(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_output)
{
	OXTMemoryClear(&r_output, sizeof(OXTInterfaceNamedColor));
}

void OXTInterfaceNamedColorFree(OXTExecContext& ctxt, OXTInterfaceNamedColor& p_input)
{
    if (p_input . name != nil)
        OXTValueRelease(p_input . name);
}

void OXTInterfaceNamedColorCopy(OXTExecContext& ctxt, const OXTInterfaceNamedColor& p_source, OXTInterfaceNamedColor& r_target)
{
	r_target . color = p_source . color;
	if (p_source . name != nil)
		r_target . name = (OXTStringRef)OXTValueRetain(p_source . name);
    else
        r_target . name = nil;
}

bool OXTInterfaceNamedColorIsEqualTo(const OXTInterfaceNamedColor& p_left, const OXTInterfaceNamedColor& p_right)
{
	if (p_left . name != nil && p_right . name != nil)
		return OXTStringIsEqualTo(p_left . name, p_right . name, kOXTStringOptionCompareCaseless);

	if (p_left . name != nil || p_right . name != nil)
		return false;

	return p_left . color . red == p_right . color . red &&
			p_left . color . green == p_right . color . green &&
			p_left . color . blue == p_right . color . blue;
}

static OXTExecCustomTypeInfo _kOXTInterfaceNamedColorTypeInfo =
{
	"Interface.NamedColor",
	sizeof(OXTInterfaceNamedColor),
	(void *)OXTInterfaceNamedColorParse,
	(void *)OXTInterfaceNamedColorFormat,
	(void *)OXTInterfaceNamedColorFree
};

OXTExecCustomTypeInfo *kOXTInterfaceNamedColorTypeInfo = &_kOXTInterfaceNamedColorTypeInfo;

////////////////////////////////////////////////////////////////////////////////

void get_interface_color(const OXTColor& p_color, OXTStringRef p_color_name, OXTInterfaceNamedColor& r_color)
{
	r_color . name = p_color_name != nil ? (OXTStringRef)OXTValueRetain(p_color_name) : nil;
	r_color . color = p_color;
}

void set_interface_color(OXTColor& x_color, OXTStringRef& x_color_name, const OXTInterfaceNamedColor& p_color)
{
	if (x_color_name != nil)
		OXTValueRelease(x_color_name);
	x_color_name = p_color . name != nil ? (OXTStringRef)OXTValueRetain(p_color . name) : nil;
	x_color = p_color . color;
}

////////////////////////////////////////////////////////////////////////////////
