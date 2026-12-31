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

#ifndef __OXT_EXEC_LEGACY__
#define __OXT_EXEC_LEGACY__

// What is kept so that old stacks work.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTLegacyInitialize(void);
void OXTLegacyFinalize(void);

void OXTLegacyEvalHasMemory(OXTExecContext& ctxt, uinteger_t p_bytes, bool& r_bool);
void OXTLegacyEvalHeapSpace(OXTExecContext& ctxt, integer_t& r_bytes);
void OXTLegacyEvalStackSpace(OXTExecContext& ctxt, integer_t& r_bytes);
void OXTLegacyEvalIsNumber(OXTExecContext& ctxt, OXTStringRef p_string, bool& r_bool);
void OXTLegacyEvalLicensed(OXTExecContext& ctxt, bool& r_licensed);
void OXTLegacyEvalMenus(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTLegacyEvalScreenType(OXTExecContext& ctxt, OXTNameRef& r_name);
void OXTLegacyEvalScreenVendor(OXTExecContext& ctxt, OXTNameRef& r_name);
void OXTLegacyEvalSelectedButtonOf(OXTExecContext& ctxt, bool p_background, integer_t p_family, OXTObjectPtr p_object, OXTStringRef& r_string);
void OXTLegacyEvalSelectedButton(OXTExecContext& ctxt, bool p_background, integer_t p_family, OXTStringRef& r_string);
void OXTLegacyEvalTextHeightSum(OXTExecContext& ctxt, OXTObjectPtr p_object, integer_t& r_sum);
void OXTLegacyEvalMenuObject(OXTExecContext& ctxt, OXTStringRef& r_object);

void OXTLegacyExecDoInBrowser(OXTExecContext& ctxt, OXTStringRef p_script);
void OXTLegacyExecCompactStack(OXTExecContext& ctxt, OXTStack *stack);

void OXTLegacyExecDoMenu(OXTExecContext& ctxt, OXTStringRef p_option);

void OXTLegacyExecLockColormap(OXTExecContext& ctxt);
void OXTLegacyExecUnlockColormap(OXTExecContext& ctxt);

void OXTLegacyExecImportEps(OXTExecContext& ctxt, OXTStringRef p_filename);
void OXTLegacyExecImportHypercardStack(OXTExecContext& ctxt, OXTStringRef p_filename);

void OXTLegacyGetRevRuntimeBehaviour(OXTExecContext& ctxt, uinteger_t &r_value);
void OXTLegacySetRevRuntimeBehaviour(OXTExecContext& ctxt, uint4 p_value);
void OXTLegacyGetHcImportStat(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTLegacySetHcImportStat(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTLegacyGetScriptTextFont(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTLegacySetScriptTextFont(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTLegacyGetScriptTextSize(OXTExecContext& ctxt, uinteger_t &r_value);
void OXTLegacySetScriptTextSize(OXTExecContext& ctxt, uinteger_t p_value);

void OXTLegacyGetStackFiles(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTLegacySetStackFiles(OXTExecContext& ctxt, OXTStringRef value);

void OXTLegacyGetMenuBar(OXTExecContext& ctxt, OXTStringRef& r_value);
// SN-2014-09-01: [[ Bug 13300 ]] Updated 'set the menubar' to have a (useless) setter at the global scope
void OXTLegacySetMenuBar(OXTExecContext& ctxt, OXTStringRef p_value);

void OXTLegacyGetEditMenus(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetEditMenus(OXTExecContext& ctxt, bool value);

void OXTLegacyGetTextAlign(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetTextAlign(OXTExecContext& ctxt, OXTValueRef value);
void OXTLegacyGetTextFont(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetTextFont(OXTExecContext& ctxt, OXTValueRef value);
void OXTLegacyGetTextHeight(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetTextHeight(OXTExecContext& ctxt, OXTValueRef value);
void OXTLegacyGetTextSize(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetTextSize(OXTExecContext& ctxt, OXTValueRef value);
void OXTLegacyGetTextStyle(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetTextStyle(OXTExecContext& ctxt, OXTValueRef value);

void OXTLegacyGetBufferMode(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTLegacySetBufferMode(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTLegacyGetMultiEffect(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetMultiEffect(OXTExecContext& ctxt, bool p_value);

void OXTLegacyGetPrintTextAlign(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetPrintTextAlign(OXTExecContext& ctxt, OXTValueRef value);
void OXTLegacyGetPrintTextFont(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetPrintTextFont(OXTExecContext& ctxt, OXTValueRef value);
void OXTLegacyGetPrintTextHeight(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetPrintTextHeight(OXTExecContext& ctxt, OXTValueRef value);
void OXTLegacyGetPrintTextSize(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetPrintTextSize(OXTExecContext& ctxt, OXTValueRef value);
void OXTLegacyGetPrintTextStyle(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetPrintTextStyle(OXTExecContext& ctxt, OXTValueRef value);

void OXTLegacyGetEditScripts(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetEditScripts(OXTExecContext& ctxt, OXTValueRef p_value);
void OXTLegacyGetColorWorld(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetColorWorld(OXTExecContext& ctxt, OXTValueRef p_value);
void OXTLegacyGetAllowKeyInField(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetAllowKeyInField(OXTExecContext& ctxt, OXTValueRef p_value);
void OXTLegacyGetAllowFieldRedraw(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetAllowFieldRedraw(OXTExecContext& ctxt, OXTValueRef p_value);
void OXTLegacyGetRemapColor(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTLegacySetRemapColor(OXTExecContext& ctxt, OXTValueRef p_value);

void OXTLegacyGetUserLevel(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTLegacySetUserLevel(OXTExecContext& ctxt, uinteger_t p_value);
void OXTLegacyGetUserModify(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetUserModify(OXTExecContext& ctxt, bool p_value);

void OXTLegacyGetLockColormap(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetLockColormap(OXTExecContext& ctxt, bool p_value);
void OXTLegacyGetPrivateColors(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetPrivateColors(OXTExecContext& ctxt, bool p_value);

void OXTLegacyGetLongWindowTitles(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetLongWindowTitles(OXTExecContext& ctxt, bool p_value);
void OXTLegacyGetBlindTyping(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetBlindTyping(OXTExecContext& ctxt, bool p_value);
void OXTLegacyGetPowerKeys(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetPowerKeys(OXTExecContext& ctxt, bool p_value);
void OXTLegacyGetColormap(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTLegacySetColormap(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTLegacyGetNoPixmaps(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetNoPixmaps(OXTExecContext& ctxt, bool p_value);
void OXTLegacyGetLowResolutionTimers(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetLowResolutionTimers(OXTExecContext& ctxt, bool p_value);

void OXTLegacyGetVcSharedMemory(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetVcSharedMemory(OXTExecContext& ctxt, bool p_value);
void OXTLegacyGetVcPlayer(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTLegacySetVcPlayer(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTLegacyGetSoundChannel(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTLegacySetSoundChannel(OXTExecContext& ctxt, uinteger_t p_value);
void OXTLegacyGetLzwKey(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTLegacySetLzwKey(OXTExecContext& ctxt, OXTStringRef p_value);

void OXTLegacyGetMultiple(OXTExecContext& ctxt, bool& r_value);
void OXTLegacySetMultiple(OXTExecContext& ctxt, bool p_value);
void OXTLegacyGetMultiSpace(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTLegacySetMultiSpace(OXTExecContext& ctxt, uinteger_t p_value);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_LEGACY__
