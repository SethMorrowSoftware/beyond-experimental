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

// The computer's screens on macOS

#include "platform.h"

#include "globdefs.h"
#include "filedefs.h"
#include "osspec.h"
#include "typedefs.h"
#include "parsedef.h"
#include "objdefs.h"

#include "globals.h"
#include "currentstacks.h"
#include "stack.h"
#include "card.h"
#include "resolution.h"
#include "stacklst.h"

#include "desktop-dc.h"

////////////////////////////////////////////////////////////////////////////////

bool OXTScreenDC::platform_displayinfocacheable(void)
{
	return true;
}

// IM-2013-08-01: [[ ResIndependence ]] refactored methods that return device coordinates
uint16_t OXTScreenDC::platform_getwidth(void)
{
	OXTRectangle t_viewport;
	OXTPlatformGetScreenViewport(0, t_viewport);
	return t_viewport . width;
}

uint16_t OXTScreenDC::platform_getheight(void)
{
	OXTRectangle t_viewport;
	OXTPlatformGetScreenViewport(0, t_viewport);
	return t_viewport . height;
}

bool OXTScreenDC::platform_getdisplays(bool p_effective, OXTDisplayList& x_displays)
{
	uindex_t t_count;
	t_count = 0;
	OXTPlatformGetScreenCount(t_count);

	for (uindex_t i = 0; i < t_count; i++)
	{
		OXTRectangle t_viewport, t_workarea;
		OXTPlatformGetScreenViewport(i, t_viewport);
		OXTPlatformGetScreenWorkarea(i, t_workarea);
		OXTGFloat t_scale;
		OXTPlatformGetScreenPixelScale(i, t_scale);
		x_displays . add(t_viewport, t_workarea, t_scale);
	}

	return true;
}

////////////////////////////////////////////////////////////////////////////////

void OXTPlatformHandleScreenParametersChanged(void)
{
	// It is possible for this notification to be sent *before* OXTscreen has
	// been initialized. In this case, we do nothing (the screen info is fetched
	// on first use so there's no need to do anything before OXTscreen is
	// initialized).
	if (OXTscreen == nil)
		return;
	
	// IM-2014-01-28: [[ HiDPI ]] Use updatedisplayinfo() method to update & compare display details
	bool t_changed;
	t_changed = false;
	OXTscreen->updatedisplayinfo(t_changed);
	
	OXTscreen -> placebackdrop();
	
	// Post a desktop changed message.
	OXTscreen -> delaymessage(OXTDefaultStackGet() -> getcurcard(), OXTM_desktop_changed);
}

////////////////////////////////////////////////////////////////////////////////

void OXTResPlatformInitPixelScaling(void)
{
}

bool OXTResPlatformSupportsPixelScaling(void)
{
	return true;
}

bool OXTResPlatformCanChangePixelScaling(void)
{
	return true;
}

bool OXTResPlatformCanSetPixelScale(void)
{
	return false;
}

OXTGFloat OXTResPlatformGetDefaultPixelScale(void)
{
	return 1.0f;
}

// IM-2014-03-14: [[ HiDPI ]] UI scale is 1.0 on OSX
OXTGFloat OXTResPlatformGetUIDeviceScale(void)
{
	return 1.0;
}

// IM-2014-01-30: [[ HiDPI ]] Reopen windows when usePixelScale is changed
void OXTResPlatformHandleScaleChange(void)
{
	// Global use-pixel-scaling value has been updated, so now we just need to reopen any open stack windows
	OXTOpenStacksReopenWindows();
}
