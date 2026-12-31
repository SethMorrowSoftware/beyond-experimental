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

/* Background jobs, the engine's side (async.cpp): what the Background Jobs
 * library (extensions/libraries/async) binds to by name, and what the
 * engine itself calls. The work is in async-core.cpp. */

#ifndef __OXT_ASYNC__
#define __OXT_ASYNC__

#include <foundation.h>

/* Stop every job, as the engine quits: the processes still running are
 * killed and the threads are given a moment to end. Before the
 * notifications are finalized, because a job's thread posts one. Does
 * nothing if no job was ever started. */
void OXTAsyncFinalize(void);

/* At the engine's start: a Background Workers worker ends with the process
 * that started it (async.cpp) */
void OXTAsyncEndWithParentIfWorker(void);

/* What the jobs have ended with becomes pending messages, due at p_time.
 * OXTUIDC::handlepending calls this at the top of each pass of a wait, so
 * that a job's message is handled there as one sent "in 0 seconds" would
 * be. Main thread only. Costs one read of a flag when no job has ended. */
void OXTAsyncPostPending(double p_time);

/* The library's foreign handlers. Each one that starts a job returns its
 * number, or 0 with an error thrown. Declared here for the web engine,
 * which lists the functions that extensions bind to (em-externals.cpp). */
extern "C"
{

OXT_DLLEXPORT uint32_t OXTAsyncJobsReadFile(OXTStringRef p_path, OXTStringRef p_message);
OXT_DLLEXPORT uint32_t OXTAsyncJobsWriteFile(OXTStringRef p_path, OXTDataRef p_data, bool p_append, OXTStringRef p_message);
OXT_DLLEXPORT uint32_t OXTAsyncJobsCopyFile(OXTStringRef p_from, OXTStringRef p_to, OXTStringRef p_message);
OXT_DLLEXPORT uint32_t OXTAsyncJobsListFolder(OXTStringRef p_path, bool p_recursive, OXTStringRef p_message);
OXT_DLLEXPORT uint32_t OXTAsyncJobsShell(OXTStringRef p_command, OXTStringRef p_message);
OXT_DLLEXPORT uint32_t OXTAsyncJobsProcessOpen(OXTStringRef p_program, OXTValueRef p_arguments, OXTStringRef p_message);
OXT_DLLEXPORT bool OXTAsyncJobsProcessWrite(OXTValueRef p_job, OXTDataRef p_data);
OXT_DLLEXPORT bool OXTAsyncJobsProcessCloseInput(OXTValueRef p_job);
OXT_DLLEXPORT bool OXTAsyncJobsCancel(OXTValueRef p_job);
OXT_DLLEXPORT void OXTAsyncJobsStatus(OXTValueRef p_job, OXTStringRef& r_status);
OXT_DLLEXPORT void OXTAsyncJobsProgress(OXTValueRef p_job, OXTStringRef& r_progress);
OXT_DLLEXPORT void OXTAsyncJobsList(OXTStringRef& r_jobs);
OXT_DLLEXPORT bool OXTAsyncJobsEndWithParent(OXTValueRef p_parent);

/* For an extension with native code (see async.cpp, and "Native code that
 * takes time, or has threads of its own" in
 * ide/Documentation/guides/Extending OXT.md). Main thread only, bar
 * OXTAsyncNativeWakeSignal, which is for any thread at any time. */
OXT_DLLEXPORT uint32_t OXTAsyncNativeCall(void *p_function, void *p_context, OXTStringRef p_message);
OXT_DLLEXPORT uint32_t OXTAsyncNativeWakeCreate(OXTStringRef p_message);
OXT_DLLEXPORT bool OXTAsyncNativeWakeDelete(uint32_t p_wake);
OXT_DLLEXPORT void OXTAsyncNativeWakeSignal(void *p_wake_context);
OXT_DLLEXPORT void *OXTAsyncNativeWakeFunction(void);
OXT_DLLEXPORT void *OXTAsyncNativeWakeContext(uint32_t p_wake);

}

#endif
