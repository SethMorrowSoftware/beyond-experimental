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

#include "clipboard-keys.h"

////////////////////////////////////////////////////////////////////////////////

static MCClipboardKeysHost *s_clipboard_host = nil;

void MCClipboardKeysSetHost(MCClipboardKeysHost *p_host)
{
	s_clipboard_host = p_host;
}

////////////////////////////////////////////////////////////////////////////////

void MCPasteboardEvalIsAmongTheKeysOfTheClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheKeys(ctxt, false, p_key, r_result);
}

void MCPasteboardEvalIsNotAmongTheKeysOfTheClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	MCPasteboardEvalIsAmongTheKeysOfTheClipboardData(ctxt, p_key, r_result);
	r_result = !r_result;
}

void MCPasteboardEvalIsAmongTheKeysOfTheDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheKeys(ctxt, true, p_key, r_result);
}

void MCPasteboardEvalIsNotAmongTheKeysOfTheDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	MCPasteboardEvalIsAmongTheKeysOfTheDragData(ctxt, p_key, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////

void MCPasteboardEvalIsAmongTheKeysOfTheRawClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheRawKeys(ctxt, false, p_key, r_result);
}

void MCPasteboardEvalIsNotAmongTheKeysOfTheRawClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	MCPasteboardEvalIsAmongTheKeysOfTheRawClipboardData(ctxt, p_key, r_result);
	r_result = !r_result;
}

void MCPasteboardEvalIsAmongTheKeysOfTheRawDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheRawKeys(ctxt, true, p_key, r_result);
}

void MCPasteboardEvalIsNotAmongTheKeysOfTheRawDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	MCPasteboardEvalIsAmongTheKeysOfTheRawDragData(ctxt, p_key, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////

void MCPasteboardEvalIsAmongTheKeysOfTheFullClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheFullKeys(ctxt, false, p_key, r_result);
}

void MCPasteboardEvalIsNotAmongTheKeysOfTheFullClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	MCPasteboardEvalIsAmongTheKeysOfTheFullClipboardData(ctxt, p_key, r_result);
	r_result = !r_result;
}

void MCPasteboardEvalIsAmongTheKeysOfTheFullDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheFullKeys(ctxt, true, p_key, r_result);
}

void MCPasteboardEvalIsNotAmongTheKeysOfTheFullDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result)
{
	MCPasteboardEvalIsAmongTheKeysOfTheFullDragData(ctxt, p_key, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////
