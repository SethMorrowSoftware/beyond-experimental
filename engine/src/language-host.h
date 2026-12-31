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

#ifndef __OXT_LANGUAGE_HOST__
#define __OXT_LANGUAGE_HOST__

// The rest of the engine, for the script language. What the language asks of it is in a few
// headers that are the language's own, and what answers is given to it here: so the
// language needs none of the engine's other files
// (docs/development/script-pipeline.md, "What its files may include").
//
// X_clear_globals calls this first. A test that lets scripts run without the rest of the
// engine's start calls it too.
void OXTEngineConnectLanguage(void);

// What of it has a file of its own: debug.cpp, newobj.cpp, scriptcalls.cpp and
// exec-pasteboard.cpp
class OXTClipboardKeysHost;
class OXTScriptDebuggerHost;
class OXTSyntaxFactory;
struct OXTScriptCallHost;
OXTScriptDebuggerHost *OXTEngineGetDebugger(void);
OXTSyntaxFactory *OXTEngineGetSyntax(void);
const OXTScriptCallHost *OXTEngineGetScriptCalls(void);
OXTClipboardKeysHost *OXTEngineGetClipboardKeys(void);

#endif
