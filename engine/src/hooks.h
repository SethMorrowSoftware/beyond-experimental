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

#ifndef __MC_HOOKS__
#define __MC_HOOKS__

#include "parsedef.h"

class MCParameter;

// What a part of the engine has that the rest does not know of: handlers with a name that
// scripts can call (those of the mobile systems, and of the libraries that come with the
// engine), and native controls. Such a part says so when the engine starts (system-start.cpp).

// (X_clear_globals calls this: there are none)
void MCHooksInitialize(void);

////////////////////////////////////////////////////////////////////////////////
//
//  HOOK REGISTRATION
//

struct MCHookGlobalHandlersDescriptor
{
    bool (*can_handle)(MCNameRef message_name);
    bool (*handle)(MCNameRef message, MCParameter *parameters, Exec_stat& r_result);
};

struct MCHookNativeControlsDescriptor
{
    bool (*lookup_type)(MCStringRef name, intenum_t& r_type);
    bool (*lookup_property)(MCStringRef name, intenum_t& r_type);
    bool (*lookup_action)(MCStringRef name, intenum_t& r_type);
    bool (*create)(intenum_t type, void*& r_control);
    bool (*action)(intenum_t action, void *control, MCValueRef *arguments, uindex_t argument_count);
};

enum MCHookType
{
    kMCHookGlobalHandlers,
    kMCHookNativeControls,
};

struct MCHook;

typedef bool (*MCHookForEachCallback)(void *context, void *descriptor);

bool MCHookRegister(MCHookType type, void *descriptor);
void MCHookUnregister(MCHookType type, void *descriptor);
bool MCHookForEach(MCHookType type, MCHookForEachCallback callback, void *context);

////////////////////////////////////////////////////////////////////////////////
//
//  GLOBAL HANDLERS
//

// (Whether there is one is asked in scriptcalls.h)
bool MCRunGlobalHandler(MCNameRef message, MCParameter *parameters, Exec_stat& r_result);

////////////////////////////////////////////////////////////////////////////////
//
//  NATIVE CONTROLS
//

bool MCLookupNativeControlType(MCStringRef p_type_name, intenum_t& r_type);
bool MCLookupNativeControlProperty(MCStringRef p_name, intenum_t& r_prop);
bool MCLookupNativeControlAction(MCStringRef p_name, intenum_t& r_action);
bool MCCreateNativeControl(intenum_t type, void*& r_control);
bool MCPerformNativeControlAction(intenum_t action, void *control, MCValueRef *arguments, uindex_t argument_count);

////////////////////////////////////////////////////////////////////////////////

#endif
