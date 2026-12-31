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

static OXTClipboardKeysHost *s_clipboard_host = nil;

void OXTClipboardKeysSetHost(OXTClipboardKeysHost *p_host)
{
	s_clipboard_host = p_host;
}

////////////////////////////////////////////////////////////////////////////////

void OXTPasteboardEvalIsAmongTheKeysOfTheClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheKeys(ctxt, false, p_key, r_result);
}

void OXTPasteboardEvalIsNotAmongTheKeysOfTheClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	OXTPasteboardEvalIsAmongTheKeysOfTheClipboardData(ctxt, p_key, r_result);
	r_result = !r_result;
}

void OXTPasteboardEvalIsAmongTheKeysOfTheDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheKeys(ctxt, true, p_key, r_result);
}

void OXTPasteboardEvalIsNotAmongTheKeysOfTheDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	OXTPasteboardEvalIsAmongTheKeysOfTheDragData(ctxt, p_key, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////

void OXTPasteboardEvalIsAmongTheKeysOfTheRawClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheRawKeys(ctxt, false, p_key, r_result);
}

void OXTPasteboardEvalIsNotAmongTheKeysOfTheRawClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	OXTPasteboardEvalIsAmongTheKeysOfTheRawClipboardData(ctxt, p_key, r_result);
	r_result = !r_result;
}

void OXTPasteboardEvalIsAmongTheKeysOfTheRawDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheRawKeys(ctxt, true, p_key, r_result);
}

void OXTPasteboardEvalIsNotAmongTheKeysOfTheRawDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	OXTPasteboardEvalIsAmongTheKeysOfTheRawDragData(ctxt, p_key, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////

void OXTPasteboardEvalIsAmongTheKeysOfTheFullClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheFullKeys(ctxt, false, p_key, r_result);
}

void OXTPasteboardEvalIsNotAmongTheKeysOfTheFullClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	OXTPasteboardEvalIsAmongTheKeysOfTheFullClipboardData(ctxt, p_key, r_result);
	r_result = !r_result;
}

void OXTPasteboardEvalIsAmongTheKeysOfTheFullDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	r_result = false;
	if (s_clipboard_host != nil)
		s_clipboard_host -> IsAmongTheFullKeys(ctxt, true, p_key, r_result);
}

void OXTPasteboardEvalIsNotAmongTheKeysOfTheFullDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result)
{
	OXTPasteboardEvalIsAmongTheKeysOfTheFullDragData(ctxt, p_key, r_result);
	r_result = !r_result;
}

////////////////////////////////////////////////////////////////////////////////
