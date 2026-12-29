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

void MCInterfaceNamedColorParse(MCExecContext& ctxt, MCStringRef p_input, MCInterfaceNamedColor& r_output)
{
	if (MCStringIsEmpty(p_input))
	{
		r_output . name = MCValueRetain(kMCEmptyString);
		return;
	}

	MCColor t_color;
	MCStringRef t_color_name;
	t_color_name = nil;
	if (!MCscreen -> parsecolor(p_input, t_color, &t_color_name))
	{
		 ctxt . LegacyThrow(EE_PROPERTY_BADCOLOR);
		 return;
	}
	
	r_output . color = t_color;
	r_output . name = t_color_name;
}

void MCInterfaceNamedColorFormat(MCExecContext& ctxt, const MCInterfaceNamedColor& p_input, MCStringRef& r_output)
{
	if (p_input . name != nil)
	{
		r_output = (MCStringRef)MCValueRetain(p_input . name);
		return;
	}
	
	if (ctxt . FormatLegacyColor(p_input . color, r_output))
		return;
		
	ctxt . Throw();
}

void MCInterfaceNamedColorInit(MCExecContext& ctxt, MCInterfaceNamedColor& r_output)
{
	MCMemoryClear(&r_output, sizeof(MCInterfaceNamedColor));
}

void MCInterfaceNamedColorFree(MCExecContext& ctxt, MCInterfaceNamedColor& p_input)
{
    if (p_input . name != nil)
        MCValueRelease(p_input . name);
}

void MCInterfaceNamedColorCopy(MCExecContext& ctxt, const MCInterfaceNamedColor& p_source, MCInterfaceNamedColor& r_target)
{
	r_target . color = p_source . color;
	if (p_source . name != nil)
		r_target . name = (MCStringRef)MCValueRetain(p_source . name);
    else
        r_target . name = nil;
}

bool MCInterfaceNamedColorIsEqualTo(const MCInterfaceNamedColor& p_left, const MCInterfaceNamedColor& p_right)
{
	if (p_left . name != nil && p_right . name != nil)
		return MCStringIsEqualTo(p_left . name, p_right . name, kMCStringOptionCompareCaseless);

	if (p_left . name != nil || p_right . name != nil)
		return false;

	return p_left . color . red == p_right . color . red &&
			p_left . color . green == p_right . color . green &&
			p_left . color . blue == p_right . color . blue;
}

static MCExecCustomTypeInfo _kMCInterfaceNamedColorTypeInfo =
{
	"Interface.NamedColor",
	sizeof(MCInterfaceNamedColor),
	(void *)MCInterfaceNamedColorParse,
	(void *)MCInterfaceNamedColorFormat,
	(void *)MCInterfaceNamedColorFree
};

MCExecCustomTypeInfo *kMCInterfaceNamedColorTypeInfo = &_kMCInterfaceNamedColorTypeInfo;

////////////////////////////////////////////////////////////////////////////////

void get_interface_color(const MCColor& p_color, MCStringRef p_color_name, MCInterfaceNamedColor& r_color)
{
	r_color . name = p_color_name != nil ? (MCStringRef)MCValueRetain(p_color_name) : nil;
	r_color . color = p_color;
}

void set_interface_color(MCColor& x_color, MCStringRef& x_color_name, const MCInterfaceNamedColor& p_color)
{
	if (x_color_name != nil)
		MCValueRelease(x_color_name);
	x_color_name = p_color . name != nil ? (MCStringRef)MCValueRetain(p_color . name) : nil;
	x_color = p_color . color;
}

////////////////////////////////////////////////////////////////////////////////
