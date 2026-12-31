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


#include "dispatch.h"
#include "stack.h"
#include "tooltip.h"
#include "card.h"
#include "field.h"
#include "button.h"
#include "image.h"
#include "aclip.h"
#include "vclip.h"
#include "stacklst.h"
#include "oxterror.h"
#include "hc.h"
#include "util.h"
#include "param.h"
#include "statemnt.h"
#include "funcs.h"
#include "magnify.h"
#include "sellst.h"
#include "undolst.h"
#include "styledtext.h"
#include "property.h"

#include "globals.h"
#include "scriptresult.h"
#include "currentstacks.h"
#include "license.h"
#include "mode.h"
#include "oxtbuild.h"
#include "deploy.h"
#include "capsule.h"
#include "player.h"
#include "internal.h"

#include "srvscript.h"

////////////////////////////////////////////////////////////////////////////////
//
//  Property tables specific to SERVER mode
//

OXTPropertyInfo OXTProperty::kModeProperties[] =
{
	{ P_UNDEFINED, false, kOXTPropertyTypeAny, nil, nil, nil, false, false, kOXTPropertyInfoChunkTypeNone}
};

OXTPropertyTable OXTProperty::kModePropertyTable =
{
	0,
	nil,
};

////////////////////////////////////////////////////////////////////////////////
//
//  Implementation of OXTDispatch::startup method for SERVER mode.
//

IO_stat OXTDispatch::startup(void)
{
	stacks = new (nothrow) OXTServerScript;
	stacks -> setname_cstring("Home");
	stacks -> setparent(this);

	OXTDefaultStackSetForGood(stacks);

	stacks -> open();

	return IO_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////
//
//  Implementation of mode hooks for SERVER mode.
//

// In standalone mode, the standalone stack built into the engine cannot
// be saved.
IO_stat OXTModeCheckSaveStack(OXTStack *sptr, const OXTStringRef filename)
{
	if (sptr == OXTdispatcher -> getstacks())
	{
		OXTScriptResultSet("can't save into standalone");
		return IO_ERROR;
	}

	return IO_NORMAL;
}

// In server mode, we say what went wrong.
void OXTModeGetStartupErrorMessage(OXTStringRef p_reason, OXTStringRef& r_caption, OXTStringRef& r_text)
{
	r_caption = OXTValueRetain(OXTSTR("Initialization Error"));
	r_text = OXTValueRetain(p_reason);
}

// The standalone mode causes a relaunch message.
bool OXTModeHandleRelaunch(OXTStringRef & r_id)
{
	return false;
}

OXTStatement *OXTModeNewCommand(int2 which)
{
	return NULL;
}

OXTExpression *OXTModeNewFunction(int2 which)
{
	return NULL;
}

bool OXTModeShouldQueueOpeningStacks(void)
{
	return false;
}

Window OXTModeGetParentWindow(void)
{
	return NULL;
}

void OXTModeQueueEvents(void)
{
}

void OXTModeActivateIme(OXTStack *p_stack, bool p_activate)
{
}

void OXTModeConfigureIme(OXTStack *p_stack, bool p_enabled, int32_t x, int32_t y)
{
}

// Pixel scaling is disabled on the server.
bool OXTModeCanEnablePixelScaling()
{
	return false;
}

// IM-2014-08-08: [[ Bug 12372 ]] Pixel scaling is disabled on the server.
bool OXTModeGetPixelScalingEnabled(void)
{
	return false;
}

void OXTModeFinalize(void)
{
    
}

////////////////////////////////////////////////////////////////////////////////
//
//  Implementation of remote dialog methods
//
