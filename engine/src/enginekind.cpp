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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "executionerrors.h"
#include "internal.h"
#include "mcstring.h"
#include "mode.h"
#include "osspec.h"
#include "parseerrors.h"
#include "securemode.h"
#include "startup.h"

////////////////////////////////////////////////////////////////////////////////

// What the kinds of the engine answer differently, where an answer is all that differs (mode.h says
// what each question means). Each kind has its own copy of this file, made with its own macro
// (kernel-mode-template.gypi). What a kind does differently is in its mode_*.cpp.

#if defined(MODE_DEVELOPMENT)

// For development mode, the environment depends on the license edition
MCNameRef MCModeGetEnvironment(void)
{
	if (!MCStartupHasUI())
        return MCN_development_cmdline;
    else
        return MCN_development;
}

uint32_t MCModeGetEnvironmentType(void)
{
	return kMCModeEnvironmentTypeEditor;
}

// In development mode, we are always licensed.
bool MCModeGetLicensed(void)
{
	return true;
}

// In development mode, we don't want the executable added as an argument.
bool MCModeIsExecutableFirstArgument(void)
{
	return false;
}

// In development mode, we don't have command line arguments / name
bool MCModeHasCommandLineArguments(void)
{
    return false;
}

// In development mode, we process environment variables
bool
MCModeHasEnvironmentVariables()
{
	return true;
}

// In development mode, we always automatically open stacks.
bool MCModeShouldLoadStacksOnStartup(void)
{
	return true;
}

// In development mode, we can set any object's script.
bool MCModeCanSetObjectScript(uint4 obj_id)
{
	return true;
}

bool MCModeCanLoadHome(void)
{
	return true;
}

// The IDE engine has its home stack sit in the message path for all stacks so
// we return true here.
bool MCModeHasHomeStack(void)
{
	return true;
}

bool MCModeCollectEntropy(void)
{
	return true;
}

// SN-2015-01-16: [[ Bug 14295 ]] Development-mode is not standalone
void MCModeGetResourcesFolder(MCStringRef &r_resources_folder)
{
    MCS_getresourcesfolder(false, r_resources_folder);
}

#elif defined(MODE_INSTALLER)

// In installer mode, the environment depends on the command line args
MCNameRef MCModeGetEnvironment(void)
{
    if (!MCStartupHasUI())
        return MCN_installer_cmdline;
    
	return MCN_installer;
}

uint32_t MCModeGetEnvironmentType(void)
{
	return kMCModeEnvironmentTypeInstaller;
}

// In standalone mode, we are never licensed.
bool MCModeGetLicensed(void)
{
	return false;
}

// In standalone mode, the executable is $0 if there is an embedded stack.
bool MCModeIsExecutableFirstArgument(void)
{
	return true;
}

// In installer mode, we have command line name / arguments
bool MCModeHasCommandLineArguments(void)
{
    return true;
}

// In installer mode, we have environment variables
bool
MCModeHasEnvironmentVariables()
{
	return true;
}

// In standalone mode, we only automatically open stacks if there isn't an
// embedded stack.
bool MCModeShouldLoadStacksOnStartup(void)
{
	return false;
}

// In standalone mode, we can only set an object's script if has non-zero id.
bool MCModeCanSetObjectScript(uint4 obj_id)
{
	return obj_id != 0;
}

bool MCModeCanLoadHome(void)
{
	return false;
}

// We return false here as at present, in installers, the first stack does not
// sit in the message path of all stacks.
bool MCModeHasHomeStack(void)
{
	return false;
}

bool MCModeCollectEntropy(void)
{
	return false;
}

// SN-2015-01-16: [[ Bug 14295 ]] Installer-mode is standalone
void MCModeGetResourcesFolder(MCStringRef &r_resources_folder)
{
    MCS_getresourcesfolder(true, r_resources_folder);
}

// There are no texts for the errors of scripts in an installer, only their numbers
const char *MCparsingerrors = "";
const char *MCexecutionerrors = "";

#elif defined(MODE_SERVER)

// In standalone mode, the environment depends on various command-line/runtime
// globals.
MCNameRef MCModeGetEnvironment(void)
{
	return MCN_server;
}

uint32_t MCModeGetEnvironmentType(void)
{
	return kMCModeEnvironmentTypeServer;
}

// In standalone mode, we are never licensed.
bool MCModeGetLicensed(void)
{
	return false;
}

// In standalone mode, the executable is $0 if there is an embedded stack.
bool MCModeIsExecutableFirstArgument(void)
{
	return true;
}

// In server mode, we have command line name / arguments
bool MCModeHasCommandLineArguments(void)
{
    return true;
}

// In server mode, we have environment variables
bool
MCModeHasEnvironmentVariables()
{
	return true;
}

// In standalone mode, we only automatically open stacks if there isn't an
// embedded stack.
bool MCModeShouldLoadStacksOnStartup(void)
{
	return false;
}

// In standalone mode, we can only set an object's script if has non-zero id.
bool MCModeCanSetObjectScript(uint4 obj_id)
{
	return obj_id != 0;
}

bool MCModeCanLoadHome(void)
{
	return false;
}

// The server engine has its home stack sit in the message path for all stacks so
// we return true here.
bool MCModeHasHomeStack(void)
{
	return true;
}

bool MCModeCollectEntropy(void)
{
	return true;
}

// SN-2015-01-16: [[ Bug 14295 ]] Not implemented for server
void MCModeGetResourcesFolder(MCStringRef &r_resources_folder)
{
    // Not implemented on server
    r_resources_folder = MCValueRetain(kMCEmptyString);
}

// The internal verb table used by the '_internal' command: none but those that every kind has
// (internal.cpp)
MCInternalVerbInfo MCinternalverbs[] =
{
	{ nil, nil, nil }
};

#elif defined(MODE_STANDALONE)

// In standalone mode, the environment depends on various command-line/runtime
// globals.
MCNameRef MCModeGetEnvironment(void)
{
#ifdef _MOBILE
	return MCN_mobile;
#else
	// MW-2011-09-19: [[ Bug 9734 ]] If in '-ui' mode, return 'command line'.
	if (!MCStartupHasUI())
		return MCN_command_line;

	if (MCSecureModeIsHelper())
		return MCN_helper_application;

	return MCN_standalone_application;
#endif
}

uint32_t MCModeGetEnvironmentType(void)
{
	if (MCSecureModeIsHelper())
		return kMCModeEnvironmentTypeHelper;
	return kMCModeEnvironmentTypeDesktop;
}

// In standalone mode, we are never licensed.
bool MCModeGetLicensed(void)
{
	return false;
}

// In standalone mode, the executable is $0 if there is an embedded stack.
bool MCModeIsExecutableFirstArgument(void)
{
	return true;
}

// Desktop standalone have command line arguments - not mobile platforms
bool MCModeHasCommandLineArguments(void)
{
#ifdef _MOBILE
    return false;
#else
    return true;
#endif
}

// Standalones have environment variables
bool
MCModeHasEnvironmentVariables()
{
	return true;
}

// In standalone mode, we only automatically open stacks if there isn't an
// embedded stack.
bool MCModeShouldLoadStacksOnStartup(void)
{
	return false;
}

// In standalone mode, we can only set an object's script if has non-zero id.
bool MCModeCanSetObjectScript(uint4 obj_id)
{
	return obj_id != 0;
}

bool MCModeCanLoadHome(void)
{
	return false;
}

// We return false here as at present, in standalones, the first stack does not
// sit in the message path of all stacks.
bool MCModeHasHomeStack(void)
{
	return false;
}

bool MCModeCollectEntropy(void)
{
	return true;
}

// SN-2015-01-16: [[ Bug 14295 ]] Get the standalone, redirected resources folder.
void MCModeGetResourcesFolder(MCStringRef &r_resources_folder)
{
    MCS_getresourcesfolder(true, r_resources_folder);
}

// The internal verb table used by the '_internal' command: none but those that every kind has
// (internal.cpp)
MCInternalVerbInfo MCinternalverbs[] =
{
	{ nil, nil, nil }
};

// There are no texts for the errors of scripts in a standalone, only their numbers
const char *MCparsingerrors = "";
const char *MCexecutionerrors = "";

#else
#error "Which kind of the engine is this?"
#endif

////////////////////////////////////////////////////////////////////////////////
