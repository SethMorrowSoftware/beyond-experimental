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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#include <Cocoa/Cocoa.h>
#include <Carbon/Carbon.h>

#include "typedefs.h"
#include "platform.h"
#include "platform-internal.h"
#include "platform-host.h"

#include "mac-internal.h"

#include "libscript/script.h"

////////////////////////////////////////////////////////////////////////////////

// Where the engine begins on the Mac

static void display_reconfiguration_callback(CGDirectDisplayID display, CGDisplayChangeSummaryFlags flags, void *userInfo)
{
	OXTMacPlatformHandleScreensChanged();
}

////////////////////////////////////////////////////////////////////////////////

int platform_main(int argc, char *argv[], char *envp[])
{
	// (The system may tell something before the engine has started: a document to open)
	OXTEngineConnectPlatform();

	extern bool OXTS_mac_elevation_bootstrap_main(int argc, char* argv[]);
	if (argc == 2 && strcmp(argv[1], "-elevated-slave") == 0)
		if (!OXTS_mac_elevation_bootstrap_main(argc, argv))
			return -1;
	
	NSAutoreleasePool *t_pool;
	t_pool = [[NSAutoreleasePool alloc] init];
	
	OXTMacPlatformInitializeBreakWait();
	OXTMacPlatformAfterMessageDialog(OXTMacPlatformSyncMouseAfterModal);
    
	// Create the normal NSApplication object.
	NSApplication *t_application;
	t_application = [com_runrev_livecode_MCApplication sharedApplication];
	
	// Register for reconfigurations.
	CGDisplayRegisterReconfigurationCallback(display_reconfiguration_callback, nil);
    
	if (!OXTInitialize() ||
        !OXTSInitialize() ||
	    !OXTScriptInitialize())
		exit(-1);
    
	// On OSX, argv and envp are encoded as UTF8
	OXTStringRef *t_new_argv;
	/* UNCHECKED */ OXTMemoryNewArray(argc, t_new_argv);
	
	for (int i = 0; i < argc; i++)
	{
		/* UNCHECKED */ OXTStringCreateWithBytes((const byte_t *)argv[i], strlen(argv[i]), kOXTStringEncodingUTF8, false, t_new_argv[i]);
	}
	
	OXTStringRef *t_new_envp;
	/* UNCHECKED */ OXTMemoryNewArray(1, t_new_envp);
	
	int i = 0;
	uindex_t t_envp_count = 0;
	
	while (envp[i] != NULL)
	{
		t_envp_count++;
		uindex_t t_count = i;
		/* UNCHECKED */ OXTMemoryResizeArray(i + 1, t_new_envp, t_count);
		/* UNCHECKED */ OXTStringCreateWithBytes((const byte_t *)envp[i], strlen(envp[i]), kOXTStringEncodingUTF8, false, t_new_envp[i]);
		i++;
	}
	
	/* UNCHECKED */ OXTMemoryResizeArray(i + 1, t_new_envp, t_envp_count);
	t_new_envp[i] = nil;
	
	// Setup our delegate
	com_runrev_livecode_MCApplicationDelegate *t_delegate;
	t_delegate = [[com_runrev_livecode_MCApplicationDelegate alloc] initWithArgc: argc argv: t_new_argv envp: t_new_envp];
	
	// Assign our delegate
	[t_application setDelegate: t_delegate];
	
	// Run the application - this never returns!
	[t_application run];    
	
	for (i = 0; i < argc; i++)
		OXTValueRelease(t_new_argv[i]);
	for (i = 0; i < t_envp_count; i++)
		OXTValueRelease(t_new_envp[i]);    
	
	OXTMemoryDeleteArray(t_new_argv);
	OXTMemoryDeleteArray(t_new_envp);
	
	// Drain the autorelease pool.
	[t_pool release];
	
    OXTScriptFinalize();
	OXTFinalize();
	
	return 0;
}

////////////////////////////////////////////////////////////////////////////////

// MM-2014-07-31: [[ ThreadedRendering ]] Helper functions used to create an auto-release pool for each new thread.
void *OXTMacPlatfromCreateAutoReleasePool()
{
    NSAutoreleasePool *t_pool;
    t_pool = [[NSAutoreleasePool alloc] init];
    return (void *) t_pool;
}

void OXTMacPlatformReleaseAutoReleasePool(void *p_pool)
{
    NSAutoreleasePool *t_pool;
    t_pool = (NSAutoreleasePool *) p_pool;
    [t_pool release];
}
////////////////////////////////////////////////////////////////////////////////
