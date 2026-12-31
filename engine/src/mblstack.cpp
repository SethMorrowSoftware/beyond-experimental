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
#include "tilecache.h"

#include "mbldc.h"
#include "region.h"

#include "globals.h"

#include "resolution.h"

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
	// IM-2014-07-21: [[ Bug 12860 ]] Initialize window backing scale to the pixel scale
	view_setbackingscale(OXTResGetPixelScale());
	
	start_externals();

	// For now, we just use the OXTStack* as the window handle...
	window = (Window)this;

	// And by default don't draw anything
	setextendedstate(true, ECS_DONTDRAW);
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

// IM-2013-09-30: [[ FullscreenMode ]] Mobile version of setgeom now calls view methods
void OXTStack::setgeom(void)
{
	if (!opened)
		return;
	
	// IM-2013-10-03: [[ FullscreenMode ]] Use view methods to get / set the stack viewport
	// IM-2013-10-14: [[ FullscreenMode ]] Compare the new rect with the stack's existing rect
	OXTRectangle t_old_rect;
	t_old_rect = rect;
	
	rect = view_setstackviewport(rect);
	
	state &= ~CS_NEED_RESIZE;
	
	// IM-2013-10-03: [[ FullscreenMode ]] Return values from view methods are
	// in stack coords so don't need to transform
	if (t_old_rect.x != rect.x || t_old_rect.y != rect.y || t_old_rect.width != rect.width || t_old_rect.height != rect.height)
		resize(t_old_rect.width, t_old_rect.height);
	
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

void OXTStack::redrawicon(void)
{
}

void OXTStack::enablewindow(bool enable)
{
}

void OXTStack::applyscroll(void)
{
}

void OXTStack::clearscroll(void)
{
}

// MERG-2015-10-12: [[ DocumentFilename ]] Stub for documentFilename.
void OXTStack::updatedocumentfilename(void)
{
}

////////////////////////////////////////////////////////////////////////////////

bool OXTStack::view_platform_dirtyviewonresize() const
{
	return false;
}

OXTRectangle OXTStack::view_platform_getwindowrect(OXTGAffineTransform&) const
{
	return view_getrect();
}

void OXTStack::view_platform_setgeom(const OXTRectangle &p_rect)
{
}

// IM-2014-01-30: [[ HiDPI ]] Platform wrapper converts logical to screen coords
void OXTStack::view_platform_updatewindow(OXTRegionRef p_dirty_region)
{
	OXTRegionRef t_scaled_region;
	t_scaled_region = nil;
	
	OXTRegionRef t_screen_region;
	t_screen_region = nil;
	
	OXTGFloat t_scale;
	t_scale = OXTScreenDC::logicaltoscreenscale();
	
	if (t_scale != 1.0)
	{
		/* UNCHECKED */ OXTRegionTransform(p_dirty_region, OXTGAffineTransformMakeScale(t_scale, t_scale), t_scaled_region);
		t_screen_region = t_scaled_region;
	}
	else
		t_screen_region = p_dirty_region;
	
	view_device_updatewindow(t_screen_region);
	
	if (t_scaled_region != nil)
		OXTRegionDestroy(t_scaled_region);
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
