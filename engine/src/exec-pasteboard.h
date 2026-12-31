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

#ifndef __OXT_EXEC_PASTEBOARD__
#define __OXT_EXEC_PASTEBOARD__

// Copy, paste, and drag and drop.

#include "exec-context.h"
#include "clipboard-keys.h"

////////////////////////////////////////////////////////////////////////////////

extern OXTExecEnumTypeInfo *kOXTPasteboardDragActionTypeInfo;
extern OXTExecSetTypeInfo *kOXTPasteboardAllowableDragActionsTypeInfo;

void OXTPasteboardEvalClipboard(OXTExecContext& ctxt, OXTNameRef& r_string);
void OXTPasteboardEvalClipboardKeys(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTPasteboardEvalDropChunk(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTPasteboardEvalDragDestination(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTPasteboardEvalDragSource(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTPasteboardEvalDragDropKeys(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTPasteboardEvalRawClipboardKeys(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTPasteboardEvalRawDragKeys(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTPasteboardEvalFullClipboardKeys(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTPasteboardEvalFullDragKeys(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTPasteboardEvalDragSourceAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTPasteboardEvalDragDestinationAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTPasteboardEvalDropChunkAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);

void OXTPasteboardExecPaste(OXTExecContext& ctxt);

void OXTPasteboardExecCopy(OXTExecContext& ctxt);
void OXTPasteboardExecCopyTextToClipboard(OXTExecContext& ctxt, OXTObjectChunkPtr p_target);
void OXTPasteboardExecCopyObjectsToClipboard(OXTExecContext& ctxt, OXTObjectPtr *p_targets, uindex_t p_target_count);
void OXTPasteboardExecCut(OXTExecContext& ctxt);
void OXTPasteboardExecCutTextToClipboard(OXTExecContext& ctxt, OXTObjectChunkPtr p_target);
void OXTPasteboardExecCutObjectsToClipboard(OXTExecContext& ctxt, OXTObjectPtr *p_targets, uindex_t p_target_count);

void OXTPasteboardInitialize(void);
// Ends all the locks that scripts have made
void OXTPasteboardUnlockClipboardFully(void);
void OXTPasteboardExecLockClipboard(OXTExecContext& ctxt);
void OXTPasteboardExecUnlockClipboard(OXTExecContext& ctxt);

void OXTPasteboardGetAcceptDrop(OXTExecContext& ctxt, bool& r_value);
void OXTPasteboardSetAcceptDrop(OXTExecContext& ctxt, bool p_value);
void OXTPasteboardGetDragAction(OXTExecContext& ctxt, intenum_t& r_value);
void OXTPasteboardSetDragAction(OXTExecContext& ctxt, intenum_t p_value);
void OXTPasteboardGetDragImage(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTPasteboardSetDragImage(OXTExecContext& ctxt, uinteger_t p_value);
void OXTPasteboardGetDragImageOffset(OXTExecContext& ctxt, OXTPoint*& r_value);
void OXTPasteboardSetDragImageOffset(OXTExecContext& ctxt, OXTPoint *p_value);
void OXTPasteboardGetAllowableDragActions(OXTExecContext& ctxt, intset_t& r_value);
void OXTPasteboardSetAllowableDragActions(OXTExecContext& ctxt, intset_t p_value);

void OXTPasteboardGetClipboardData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef& r_data);
void OXTPasteboardSetClipboardData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef p_data);
void OXTPasteboardGetRawClipboardData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef& r_data);
void OXTPasteboardSetRawClipboardData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef p_data);
void OXTPasteboardGetRawDragData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef& r_data);
void OXTPasteboardSetRawDragData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef p_data);
void OXTPasteboardGetFullClipboardData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef& r_data);
void OXTPasteboardSetFullClipboardData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef p_data);
void OXTPasteboardGetFullDragData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef& r_data);
void OXTPasteboardSetFullDragData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef p_data);
void OXTPasteboardGetDragData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef& r_data);
void OXTPasteboardSetDragData(OXTExecContext& ctxt, OXTNameRef p_index, OXTValueRef p_data);
void OXTPasteboardGetClipboardTextData(OXTExecContext& ctxt, OXTValueRef& r_data);
void OXTPasteboardSetClipboardTextData(OXTExecContext& ctxt, OXTValueRef p_data);
void OXTPasteboardGetRawClipboardTextData(OXTExecContext& ctxt, OXTValueRef& r_data);
void OXTPasteboardSetRawClipboardTextData(OXTExecContext& ctxt, OXTValueRef p_data);
void OXTPasteboardGetRawDragTextData(OXTExecContext& ctxt, OXTValueRef& r_data);
void OXTPasteboardSetRawDragTextData(OXTExecContext& ctxt, OXTValueRef p_data);
void OXTPasteboardGetFullClipboardTextData(OXTExecContext& ctxt, OXTValueRef& r_data);
void OXTPasteboardSetFullClipboardTextData(OXTExecContext& ctxt, OXTValueRef p_data);
void OXTPasteboardGetFullDragTextData(OXTExecContext& ctxt, OXTValueRef& r_data);
void OXTPasteboardSetFullDragTextData(OXTExecContext& ctxt, OXTValueRef p_data);
void OXTPasteboardGetDragTextData(OXTExecContext& ctxt, OXTValueRef& r_data);
void OXTPasteboardSetDragTextData(OXTExecContext& ctxt, OXTValueRef p_data);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_PASTEBOARD__
