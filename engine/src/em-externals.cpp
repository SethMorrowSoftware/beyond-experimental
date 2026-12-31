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

/* The externals of the web engine.
 *
 * A desktop standalone loads an external from a library of its own. A
 * browser loads no libraries, so the web engine links into itself the
 * externals that can run in a browser: revXML, revZip, revDB with its
 * SQLite driver (no other driver: a browser has no sockets) and revSpeech,
 * which speaks with the browser's speech synthesis. Each is built
 * for it with its names renamed (libexternal/src/external-static.h,
 * revdb/src/dbdriver-static.h), and registered here as a library with the
 * symbols that the engine and revDB look up in it. Loading an external by
 * name then works as on the desktop: a standalone loads the externals its
 * capsule names ("./revxml", which the web builder writes for the XML
 * inclusion), and revDB loads "<folder>/dbsqlite" on its first SQLite
 * connection. Each finds the registered library of its name
 * (libfoundation/src/system-library-emscripten.hpp). */

#include <foundation.h>
#include <foundation-system.h>

#include "em-externals.h"
#include "async.h"

/* The symbols, as each one is renamed for its library. The types are those
 * of the definitions in WebAssembly's terms (every pointer is a 32-bit
 * integer), which is what the linker checks: the address of a function
 * declared with other types would be a stub that traps. */
extern "C"
{
	/* libexternal/src/external.c */
#define EM_EXTERNAL_DECLARE(m_prefix) \
	void m_prefix##_getXtable(void *p_operations, void *p_delete, \
	                          const char **r_name, void **r_table, \
	                          void **r_external_delete); \
	void m_prefix##_configureSecurity(void *p_handlers); \
	void m_prefix##_setExternalInterfaceVersion(unsigned int p_version);

	EM_EXTERNAL_DECLARE(revxml)
	EM_EXTERNAL_DECLARE(revzip)
	EM_EXTERNAL_DECLARE(revdb)
	EM_EXTERNAL_DECLARE(revspeech)

	/* revdb/src/dbdriver.h */
	void *dbsqlite_newdbconnectionref(void);
	void dbsqlite_releasedbconnectionref(void *p_connection);
	void dbsqlite_setidcounterref(unsigned int *p_counter);
	void dbsqlite_setcallbacksref(void *p_callbacks);
}

/* What the engine looks up in an external (externalv0.cpp) */
#define EM_EXTERNAL_EXPORTS(m_prefix) \
	{ \
		{ "getXtable", reinterpret_cast<void *>(m_prefix##_getXtable) }, \
		{ "configureSecurity", reinterpret_cast<void *>(m_prefix##_configureSecurity) }, \
		{ "setExternalInterfaceVersion", reinterpret_cast<void *>(m_prefix##_setExternalInterfaceVersion) }, \
		{ nullptr, nullptr }, \
	}

static const OXTSLibraryStaticExport kOXTEmscriptenRevXMLExports[] =
		EM_EXTERNAL_EXPORTS(revxml);
static const OXTSLibraryStaticExport kOXTEmscriptenRevZipExports[] =
		EM_EXTERNAL_EXPORTS(revzip);
static const OXTSLibraryStaticExport kOXTEmscriptenRevDBExports[] =
		EM_EXTERNAL_EXPORTS(revdb);
static const OXTSLibraryStaticExport kOXTEmscriptenRevSpeechExports[] =
		EM_EXTERNAL_EXPORTS(revspeech);

/* What revDB looks up in a driver (LoadDatabaseDriverFromName) */
static const OXTSLibraryStaticExport kOXTEmscriptenDBSQLiteExports[] =
{
	{ "newdbconnectionref", reinterpret_cast<void *>(dbsqlite_newdbconnectionref) },
	{ "releasedbconnectionref", reinterpret_cast<void *>(dbsqlite_releasedbconnectionref) },
	{ "setidcounterref", reinterpret_cast<void *>(dbsqlite_setidcounterref) },
	{ "setcallbacksref", reinterpret_cast<void *>(dbsqlite_setcallbacksref) },
	{ nullptr, nullptr },
};

/* The engine's own functions that extensions bind to with "<builtin>",
 * which a desktop engine finds by name in its executable: the xTalk suite's
 * libraries make and read Data with them, the tree view widget decodes
 * text with OXTStringDecode, the Background Jobs library starts its jobs
 * with the OXTAsyncJobs functions, and an extension with native code has the
 * OXTAsyncNative functions (async.cpp). The tests of callbacks have
 * OXTProperListApply call a handler. Each address is taken as the
 * function's own type, so that it is the function the definition is (an
 * overload or a template of the same name is not). */
static const OXTSLibraryStaticExport kOXTEmscriptenEngineExports[] =
{
	{ "MCMemoryAllocate", reinterpret_cast<void *>(static_cast<bool (*)(size_t, void *&)>(OXTMemoryAllocate)) },
	{ "MCMemoryDeallocate", reinterpret_cast<void *>(static_cast<void (*)(void *)>(OXTMemoryDeallocate)) },
	{ "MCDataGetBytePtr", reinterpret_cast<void *>(OXTDataGetBytePtr) },
	{ "MCDataGetLength", reinterpret_cast<void *>(OXTDataGetLength) },
	{ "MCDataCreateWithBytes", reinterpret_cast<void *>(OXTDataCreateWithBytes) },
	{ "MCStringCreateWithBytes", reinterpret_cast<void *>(OXTStringCreateWithBytes) },
	{ "MCStringDecode", reinterpret_cast<void *>(OXTStringDecode) },
	{ "MCStringEncode", reinterpret_cast<void *>(OXTStringEncode) },
	{ "MCHandlerGetFunctionPtr", reinterpret_cast<void *>(OXTHandlerGetFunctionPtr) },
	{ "MCProperListApply", reinterpret_cast<void *>(OXTProperListApply) },
	{ "MCAsyncJobsReadFile", reinterpret_cast<void *>(OXTAsyncJobsReadFile) },
	{ "MCAsyncJobsWriteFile", reinterpret_cast<void *>(OXTAsyncJobsWriteFile) },
	{ "MCAsyncJobsCopyFile", reinterpret_cast<void *>(OXTAsyncJobsCopyFile) },
	{ "MCAsyncJobsListFolder", reinterpret_cast<void *>(OXTAsyncJobsListFolder) },
	{ "MCAsyncJobsShell", reinterpret_cast<void *>(OXTAsyncJobsShell) },
	{ "MCAsyncJobsProcessOpen", reinterpret_cast<void *>(OXTAsyncJobsProcessOpen) },
	{ "MCAsyncJobsProcessWrite", reinterpret_cast<void *>(OXTAsyncJobsProcessWrite) },
	{ "MCAsyncJobsProcessCloseInput", reinterpret_cast<void *>(OXTAsyncJobsProcessCloseInput) },
	{ "MCAsyncJobsCancel", reinterpret_cast<void *>(OXTAsyncJobsCancel) },
	{ "MCAsyncJobsStatus", reinterpret_cast<void *>(OXTAsyncJobsStatus) },
	{ "MCAsyncJobsProgress", reinterpret_cast<void *>(OXTAsyncJobsProgress) },
	{ "MCAsyncJobsList", reinterpret_cast<void *>(OXTAsyncJobsList) },
	{ "MCAsyncJobsEndWithParent", reinterpret_cast<void *>(OXTAsyncJobsEndWithParent) },
	{ "MCAsyncNativeCall", reinterpret_cast<void *>(OXTAsyncNativeCall) },
	{ "MCAsyncNativeWakeCreate", reinterpret_cast<void *>(OXTAsyncNativeWakeCreate) },
	{ "MCAsyncNativeWakeDelete", reinterpret_cast<void *>(OXTAsyncNativeWakeDelete) },
	{ "MCAsyncNativeWakeSignal", reinterpret_cast<void *>(OXTAsyncNativeWakeSignal) },
	{ "MCAsyncNativeWakeFunction", reinterpret_cast<void *>(OXTAsyncNativeWakeFunction) },
	{ "MCAsyncNativeWakeContext", reinterpret_cast<void *>(OXTAsyncNativeWakeContext) },
	{ nullptr, nullptr },
};

static OXTSLibraryStaticInfo s_mc_emscripten_engine = { nullptr, "<engine>", kOXTEmscriptenEngineExports };

/* The names are those of the libraries' files, without the extension */
static OXTSLibraryStaticInfo s_mc_emscripten_externals[] =
{
	{ nullptr, "revxml", kOXTEmscriptenRevXMLExports },
	{ nullptr, "revzip", kOXTEmscriptenRevZipExports },
	{ nullptr, "revdb", kOXTEmscriptenRevDBExports },
	{ nullptr, "dbsqlite", kOXTEmscriptenDBSQLiteExports },
	{ nullptr, "revspeech", kOXTEmscriptenRevSpeechExports },
};

void
OXTEmscriptenRegisterExternals(void)
{
	for (OXTSLibraryStaticInfo &t_info : s_mc_emscripten_externals)
	{
		OXTSLibraryRegisterStatic(t_info);
	}
	OXTSLibraryRegisterStaticMain(s_mc_emscripten_engine);
}
