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
#include "card.h"
#include "group.h"
#include "image.h"
#include "field.h"
#include "stacklst.h"
#include "cardlst.h"
#include "sellst.h"
#include "handler.h"
#include "oxterror.h"
#include "param.h"
#include "util.h"
#include "player.h"
#include "visual.h"

#include "globals.h"
#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

void OXTResPlatformInitPixelScaling(void)
{
}

// IM-2014-01-31: [[ HiDPI ]] Pixel scaling not supported on server
bool OXTResPlatformSupportsPixelScaling(void)
{
	return false;
}

// IM-2014-01-31: [[ HiDPI ]] Pixel scaling not supported on server
bool OXTResPlatformCanChangePixelScaling(void)
{
	return false;
}

// IM-2014-01-31: [[ HiDPI ]] Pixel scaling not supported on server
bool OXTResPlatformCanSetPixelScale(void)
{
	return false;
}

// IM-2014-01-31: [[ HiDPI ]] Pixel scaling not supported on server
OXTGFloat OXTResPlatformGetDefaultPixelScale(void)
{
	return 1.0;
}

// IM-2014-03-14: [[ HiDPI ]] Pixel scaling not supported on server
OXTGFloat OXTResPlatformGetUIDeviceScale(void)
{
	return 1.0;
}

// IM-2014-01-31: [[ HiDPI ]] Pixel scaling not supported on server
void OXTResPlatformHandleScaleChange(void)
{
}

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTStack::findstackd(Window w)
{
	if (w == window)
		return this;
	if (substacks != NULL)
	{
		OXTStack *tptr = substacks;
		do
		{
			if (w == tptr->window)
				return tptr;
			tptr = (OXTStack *)tptr->next();
		}
		while (tptr != substacks);
	}
	return NULL;
}


void OXTStack::realize(void)
{
	start_externals();
}

void OXTStack::setsizehints(void)
{
}

void OXTStack::sethints(void)
{
}

void OXTStack::destroywindowshape(void)
{
}

bool OXTStack::view_platform_dirtyviewonresize() const
{
	return false;
}

void OXTStack::view_platform_setgeom(const OXTRectangle &p_rect)
{
}

void OXTStack::setgeom(void)
{
	state &= ~CS_NEED_RESIZE;
}

void OXTStack::start_externals()
{
	loadexternals();
}

void OXTStack::stop_externals()
{
	unloadexternals();
}

void OXTStack::platform_openwindow(Boolean override)
{
	OXTscreen -> openwindow(window, override);
}

void OXTStack::setopacity(unsigned char p_level)
{
}

void OXTStack::updatemodifiedmark(void)
{
}

// MERG-2014-06-02: [[ IgnoreMouseEvents ]] Stub for ignoreMouseEvents.
void OXTStack::updateignoremouseevents(void)
{
}

void OXTStack::view_platform_updatewindow(OXTRegionRef region)
{
}

void OXTStack::clearscroll(void)
{
}

void OXTStack::applyscroll(void)
{
}

void OXTStack::effectrect(const OXTRectangle& p_rect, Boolean& r_abort)
{
	// There are no visual effects in server mode
	OXTEffectsForget();
}

// MM-2013-03-06: [[ RefactorGraphics ]] Added to allow server engines to compile.
OXTRectangle OXTStack::view_platform_getwindowrect(OXTGAffineTransform&) const
{
	return rect;	
}

void OXTStack::redrawicon(void)
{
}

void OXTStack::enablewindow(bool enable)
{
}

// MERG-2015-10-12: [[ DocumentFilename ]] Stub for documentFilename.
void OXTStack::updatedocumentfilename(void)
{
}

////////////////////////////////////////////////////////////////////////////////

bool OXTStack::configure_window_buffer()
{
	return true;
}

void OXTStack::release_window_buffer()
{
}

////////////////////////////////////////////////////////////////////////////////
