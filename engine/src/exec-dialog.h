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

#ifndef __OXT_EXEC_DIALOG__
#define __OXT_EXEC_DIALOG__

// answer and ask, for files, folders, colours, printers and the like.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTDialogExecAnswerColor(OXTExecContext &ctxt, OXTColor *initial_color, OXTStringRef p_title, bool p_sheet);
void OXTDialogExecAnswerFile(OXTExecContext &ctxt, bool p_plural, OXTStringRef p_prompt, OXTStringRef p_initial, OXTStringRef p_title, bool p_sheet);
void OXTDialogExecAnswerFileWithFilter(OXTExecContext &ctxt, bool p_plural, OXTStringRef p_prompt, OXTStringRef p_initial, OXTStringRef p_filter, OXTStringRef p_title, bool p_sheet);
void OXTDialogExecAnswerFileWithTypes(OXTExecContext &ctxt, bool p_plural, OXTStringRef p_prompt, OXTStringRef p_initial, OXTStringRef *p_types, uindex_t p_type_count, OXTStringRef p_title, bool p_sheet);
void OXTDialogExecAnswerFolder(OXTExecContext &ctxt, bool p_plural, OXTStringRef p_prompt, OXTStringRef p_initial, OXTStringRef p_title, bool p_sheet);
void OXTDialogExecAnswerNotify(OXTExecContext &ctxt, int p_type, OXTStringRef p_prompt, OXTStringRef *p_buttons, uindex_t p_button_count, OXTStringRef p_title, bool p_sheet);
void OXTDialogExecCustomAnswerDialog(OXTExecContext &ctxt, OXTNameRef p_stack, OXTNameRef p_type, bool p_sheet, OXTStringRef *p_arg_list, uindex_t p_arg_count, OXTStringRef &r_result);

void OXTDialogExecAskQuestion(OXTExecContext& ctxt, int type, OXTStringRef prompt, OXTStringRef answer, bool hint_answer, OXTStringRef title, bool as_sheet);
void OXTDialogExecAskPassword(OXTExecContext& ctxt, bool clear, OXTStringRef prompt, OXTStringRef answer, bool hint_answer, OXTStringRef title, bool as_sheet);
void OXTDialogExecAskFile(OXTExecContext& ctxt, OXTStringRef prompt, OXTStringRef initial, OXTStringRef title, bool as_sheet);
void OXTDialogExecAskFileWithFilter(OXTExecContext& ctxt, OXTStringRef prompt, OXTStringRef initial, OXTStringRef filter, OXTStringRef title, bool as_sheet);
void OXTDialogExecAskFileWithTypes(OXTExecContext& ctxt, OXTStringRef prompt, OXTStringRef intial, OXTStringRef *types, uindex_t type_count, OXTStringRef title, bool as_sheet);
void OXTDialogExecCustomAskDialog(OXTExecContext& ctxt, OXTNameRef p_stack, OXTNameRef p_type, bool p_sheet, OXTStringRef *p_arglist, uindex_t p_arg_count, bool& r_cancelled, OXTStringRef& r_result);

void OXTDialogGetColorDialogColors(OXTExecContext& ctxt, uindex_t& r_count, OXTStringRef*& r_color_list);
void OXTDialogSetColorDialogColors(OXTExecContext& ctxt, uindex_t p_count, OXTStringRef* p_color_list);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_DIALOG__
