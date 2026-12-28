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

#ifndef __MC_STARTUP__
#define __MC_STARTUP__

#include "typedefs.h"

// What the engine was started with: where it is, how it runs, and what it was asked to
// open. X_init says so before anything needs it (each platform has its own: dskmain.cpp,
// srvmain.cpp, mblmain.cpp and em-dc-mainloop.cpp), and the rest of the engine reads it.
// The thread that scripts run on is the only one that changes any of this. (The handler
// of a signal asks for the path of the engine, and whether there are windows.)

////////////////////////////////////////////////////////////////////////////////

// Nothing is known yet, also when an engine starts in a process that had one before
void MCStartupInitialize(void);
void MCStartupFinalize(void);

// The file that the engine is in: the program or, on a phone and in a web page, what the
// system calls the app. It is nil until X_init has found it, and again after X_close
// (a crash can come later still, and asks for it)
MCStringRef MCStartupGetEnginePath(void);
void MCStartupSetEnginePath(MCStringRef p_path);

// The folder with the code that comes with the engine: where a library is whose name
// begins with "./"
MCStringRef MCStartupGetCodePath(void);
void MCStartupSetCodePath(MCStringRef p_path);

// Whether there are windows. There are none with the option -ui, in a worker of a web
// page, and when a script is run that no stack was there for
bool MCStartupHasUI(void);
void MCStartupSetHasUI(bool p_has_ui);

// Whether a file that is read may be mapped into memory. Not with the option -mmap
bool MCStartupMapsFiles(void);
void MCStartupSetMapsFiles(bool p_maps_files);

// What was asked of the screen (X_get_screen_options, globals.h): nothing, until X_init, which is
// what calls this, puts it there
struct X_screen_options;
X_screen_options& MCStartupResetScreenOptions(void);

// Whether X_close has started (X_is_closing, globals.h)
void MCStartupSetClosing(bool p_closing);

////////////////////////////////////////////////////////////////////////////////

// The stacks to open: what the command line has besides options, for which an engine that
// plays one stack counts itself (MCModeIsExecutableFirstArgument), and the documents that
// a Mac wants opened before the engine is ready
void MCStartupAddStack(MCStringRef p_path);
uindex_t MCStartupCountStacks(void);
// (What this gives is there until the stack is taken off the list)
MCStringRef MCStartupGetStack(uindex_t p_index);
// Takes the first one off
void MCStartupRemoveStack(void);
// Whether there ever was one
bool MCStartupHadStacks(void);

////////////////////////////////////////////////////////////////////////////////

#endif
