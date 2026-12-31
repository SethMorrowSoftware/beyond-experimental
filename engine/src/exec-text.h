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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_TEXT__
#define __OXT_EXEC_TEXT__

// Fonts.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTTextEvalFontNames(OXTExecContext& ctxt, OXTStringRef p_type, OXTStringRef& r_names);
void OXTTextEvalFontLanguage(OXTExecContext& ctxt, OXTStringRef p_font, OXTNameRef& r_lang);
void OXTTextEvalFontSizes(OXTExecContext& ctxt, OXTStringRef p_font, OXTStringRef& r_sizes);
void OXTTextEvalFontStyles(OXTExecContext& ctxt, OXTStringRef p_font, integer_t p_size, OXTStringRef& r_styles);
void OXTTextEvalFontFaces(OXTExecContext& ctxt, OXTStringRef p_font, OXTStringRef& r_faces);
void OXTTextEvalMeasureText(OXTExecContext& ctxt, OXTObject *p_obj, OXTStringRef p_text, OXTStringRef p_mode, bool p_unicode, OXTStringRef& r_result);
void OXTTextGetFontfilesInUse(OXTExecContext& ctxt, uindex_t& r_count, OXTStringRef*& r_list);
void OXTTextExecStartUsingFont(OXTExecContext& ctxt, OXTStringRef p_path, bool p_is_globally);
void OXTTextExecStopUsingFont(OXTExecContext& ctxt, OXTStringRef p_path);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_TEXT__
