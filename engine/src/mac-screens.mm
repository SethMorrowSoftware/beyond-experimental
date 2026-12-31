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

// What macOS says of the computer's screens, and how a place on them is said to macOS: it
// counts from the bottom of the main one up

#include <Cocoa/Cocoa.h>
#include <Carbon/Carbon.h>

#include "typedefs.h"
#include "platform.h"
#include "platform-internal.h"

#include "mac-internal.h"

#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

static bool s_have_desktop_height = false;
static CGFloat s_desktop_height = 0.0f;

////////////////////////////////////////////////////////////////////////////////

void OXTPlatformGetScreenCount(uindex_t& r_count)
{
	r_count = [[NSScreen screens] count];
}

void OXTPlatformGetScreenViewport(uindex_t p_index, OXTRectangle& r_viewport)
{
	NSRect t_viewport;
	t_viewport = [[[NSScreen screens] objectAtIndex: p_index] frame];
	OXTMacPlatformMapScreenNSRectToOXTRectangle(t_viewport, r_viewport);
}

void OXTPlatformGetScreenWorkarea(uindex_t p_index, OXTRectangle& r_workarea)
{
	OXTMacPlatformMapScreenNSRectToOXTRectangle([[[NSScreen screens] objectAtIndex: p_index] visibleFrame], r_workarea);
}

void OXTPlatformGetScreenPixelScale(uindex_t p_index, OXTGFloat& r_scale)
{
	NSScreen *t_screen;
	t_screen = [[NSScreen screens] objectAtIndex: p_index];
	if ([t_screen respondsToSelector: @selector(backingScaleFactor)])
		r_scale = static_cast<OXTGFloat>([t_screen backingScaleFactor]);
	else
		r_scale = 1.0f;
}

////////////////////////////////////////////////////////////////////////////////

static CGFloat get_desktop_height()
{
	if (!s_have_desktop_height)
	{
		s_desktop_height = 0.0f;
		
		for (NSScreen * t_screen in [NSScreen screens])
		{
			NSRect t_rect = [t_screen frame];
			if (t_rect.origin.y + t_rect.size.height > s_desktop_height)
				s_desktop_height = t_rect.origin.y + t_rect.size.height;
		}
		
		s_have_desktop_height = true;
	}
	
	return s_desktop_height;
}

void OXTMacPlatformHandleScreensChanged(void)
{
	// Make sure we refetch the primary screen height.
	s_have_desktop_height = false;
}

void OXTMacPlatformMapScreenOXTPointToNSPoint(OXTPoint p, NSPoint& r_point)
{
	r_point = NSMakePoint(p . x, get_desktop_height() - p . y);
}

void OXTMacPlatformMapScreenNSPointToOXTPoint(NSPoint p, OXTPoint& r_point)
{
	r_point . x = int16_t(p . x);
	r_point . y = int16_t(get_desktop_height() - p . y);
}

void OXTMacPlatformMapScreenOXTRectangleToNSRect(OXTRectangle r, NSRect& r_rect)
{
	r_rect = NSMakeRect(CGFloat(r . x), get_desktop_height() - CGFloat(r . y + r . height), CGFloat(r . width), CGFloat(r . height));
}

void OXTMacPlatformMapScreenNSRectToOXTRectangle(NSRect r, OXTRectangle& r_rect)
{
	r_rect = OXTRectangleMake(int16_t(r . origin . x), int16_t(get_desktop_height() - (r . origin . y + r . size . height)), int16_t(r . size . width), int16_t(r . size . height));
}
