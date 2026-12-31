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

#ifndef __OXT_TOOL_STATE__
#define __OXT_TOOL_STATE__

// The tool that is chosen (toolstate.cpp): what the mouse does in a stack that can be edited.
// Which tool that is for an object, the stack that it is in says (OXTStack::gettool).
//
// Scripts choose it. That ends what is being drawn and what is selected, and the stacks, the
// players and the script are told of it. Two things put another one in its place for a while,
// and no one is told: the help tool is over with one click, and a picture that is pasted in
// an image, or an image as a whole, is selected with the select tool.
//
// All of it is on the thread that scripts run on.

////////////////////////////////////////////////////////////////////////////////

void OXTToolsInitialize(void);

////////////////////////////////////////////////////////////////////////////////

Tool OXTToolsGetCurrent(void);

// Another one is, and that is all: nothing ends, and no one is told
void OXTToolsSetCurrent(Tool p_tool);

// What "choose" does (choosetool.cpp): the tool, or for T_UNDEFINED the one whose name begins with the three
// letters that p_name begins with. It is an error if there is none.
void OXTToolsChoose(OXTExecContext& ctxt, OXTStringRef p_name, Tool p_tool);

////////////////////////////////////////////////////////////////////////////////

// The tool that the help tool, and flipping an image, goes back to: the one that was the
// current one when a tool was chosen last, whatever came of that (it can have been the same
// one again, or none that there is), or when an image was flipped.
void OXTToolsRemember(void);
void OXTToolsGoBack(void);

////////////////////////////////////////////////////////////////////////////////

// The select tool becomes the current one, if it isn't, for something that is selected in an
// image without it
void OXTToolsBorrowSelect(void);

// The mouse goes down beside what is selected: the tool is again the one that it was before
// the select tool was borrowed. False if it wasn't.
bool OXTToolsReturnSelect(void);

// Nothing is selected any more: the current tool stays, as if it had been chosen
void OXTToolsKeepSelect(void);

////////////////////////////////////////////////////////////////////////////////

#endif
