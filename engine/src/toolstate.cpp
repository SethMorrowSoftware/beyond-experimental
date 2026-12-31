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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "object.h"
#include "stack.h"
#include "toolstate.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTToolState
{
	Tool current = T_BROWSE;
	Tool remembered = T_BROWSE;

	// The tool that gave way to the select tool, or T_UNDEFINED
	Tool before_select = T_UNDEFINED;
};

static OXTToolState s_tools;

void OXTToolsInitialize(void)
{
	s_tools = OXTToolState();
}

////////////////////////////////////////////////////////////////////////////////

Tool OXTToolsGetCurrent(void)
{
	return s_tools . current;
}

void OXTToolsSetCurrent(Tool p_tool)
{
	s_tools . current = p_tool;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTObject::isselectable(bool p_only_object) const
{
	if (p_only_object)
		return getextraflag(EF_CANT_SELECT) == False;

	const OXTObject *t_object;
	t_object = this;
	do
	{
		if (t_object -> getextraflag(EF_CANT_SELECT))
			return false;
		t_object = t_object -> getparent();
	}
	while(t_object != NULL && t_object -> gettype() >= CT_BACKGROUND);

	return true;
}

Tool OXTStack::gettool(OXTObject *optr) const
{
	if (OXTToolsGetCurrent() == T_HELP)
		return T_HELP;

	// MW-2008-01-30: [[ Bug 5749 ]] Recurse up the object tree to see if any
	//   parent of the object (up to card level) has CANT_SELECT set, if so
	//   force browse mode.
    // AL-2014-01-14: [[ Bug 11419 ]] Allow graphic drawing to begin in non-selectable regions.
    // AL-2014-01-23: [[ Bug 11702 ]] Change in cantSelect behavior makes it possible to create graphics on IDE stacks.
	if (mode == WM_TOP_LEVEL && (OXTToolsGetCurrent() != T_POINTER || optr -> isselectable()))
		return OXTToolsGetCurrent();

	return T_BROWSE;
}

////////////////////////////////////////////////////////////////////////////////

void OXTToolsRemember(void)
{
	s_tools . remembered = s_tools . current;
}

void OXTToolsGoBack(void)
{
	s_tools . current = s_tools . remembered;
}

////////////////////////////////////////////////////////////////////////////////

void OXTToolsBorrowSelect(void)
{
	if (s_tools . current == T_SELECT)
		return;

	s_tools . before_select = s_tools . current;
	s_tools . current = T_SELECT;
}

bool OXTToolsReturnSelect(void)
{
	if (s_tools . before_select == T_UNDEFINED)
		return false;

	s_tools . current = s_tools . before_select;
	return true;
}

void OXTToolsKeepSelect(void)
{
	s_tools . before_select = T_UNDEFINED;
}

////////////////////////////////////////////////////////////////////////////////
