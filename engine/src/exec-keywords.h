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

#ifndef __OXT_EXEC_KEYWORDS__
#define __OXT_EXEC_KEYWORDS__

// if, repeat, switch and try, and how a handler is called.

#include "exec-context.h"
#include "scriptcalls.h"

struct OXTSwitchCase;

////////////////////////////////////////////////////////////////////////////////

void OXTKeywordsExecSwitch(OXTExecContext& ctxt, OXTExpression *condition, const OXTSwitchCase *cases, uindex_t case_count, index_t default_case, OXTStatement *statements, uint2 line, uint2 pos);
void OXTKeywordsExecIf(OXTExecContext& ctxt, OXTExpression *condition, OXTStatement *thenstatements, OXTStatement *elsestatements, uint2 line, uint2 pos);
void OXTKeywordsExecRepeatCount(OXTExecContext& ctxt, OXTStatement *statements, OXTExpression *endcond, uint2 line, uint2 pos);
void OXTKeywordsExecRepeatFor(OXTExecContext& ctxt, OXTStatement *statements, OXTExpression *endcond, OXTVarref *loopvar, File_unit each, uint2 line, uint2 pos);
// OXT-Beyond: p_fast_counter, the compile step's choice (OXTRepeat::parse;
// variable.h, OXTfastpaths): loopvar is a whole local of the handler.
void OXTKeywordsExecRepeatWith(OXTExecContext& ctxt, OXTStatement *statements, OXTExpression *step, OXTExpression *startcond, OXTExpression *endcond, OXTVarref *loopvar, real8 stepval, uint2 line, uint2 pos, bool p_fast_counter);
void OXTKeywordsExecRepeatForever(OXTExecContext& ctxt, OXTStatement *statements, uint2 line, uint2 pos);
void OXTKeywordsExecRepeatUntil(OXTExecContext& ctxt, OXTStatement *statements, OXTExpression *endcond, uint2 line, uint2 pos);
void OXTKeywordsExecRepeatWhile(OXTExecContext& ctxt, OXTStatement *statements, OXTExpression *endcond, uint2 line, uint2 pos);
void OXTKeywordsExecTry(OXTExecContext& ctxt, OXTStatement *trystatements, OXTStatement *catchstatements, OXTStatement *finallystatements, OXTVarref *errorvar, uint2 line, uint2 pos);
void OXTKeywordsExecExit(OXTExecContext& ctxt, Exec_stat stat);
void OXTKeywordsExecBreak(OXTExecContext& ctxt);
void OXTKeywordsExecNext(OXTExecContext& ctxt);
void OXTKeywordsExecPass(OXTExecContext& ctxt);
void OXTKeywordsExecPassAll(OXTExecContext& ctxt);
void OXTKeywordsExecThrow(OXTExecContext& ctxt, OXTStringRef string);
bool OXTKeywordsExecSetupCommandOrFunction(OXTExecContext& ctxt, OXTParameter *params, OXTContainer *containers, uint2 line, uint2 pos, bool is_function);
void OXTKeywordsExecTeardownCommandOrFunction(OXTParameter *params);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_KEYWORDS__
