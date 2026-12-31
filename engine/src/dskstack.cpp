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

// The window of a stack: what is the same about it on Windows, macOS and Linux

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "stack.h"
#include "graphics_util.h"
#include "redraw.h"
#include "globals.h"
#include "uidc.h"

#include "dskstack.h"

////////////////////////////////////////////////////////////////////////////////

OXTWindowTraits OXTStack::getwindowtraits()
{
	OXTWindowTraits t_traits;
	t_traits.mode = mode;
	t_traits.is_resizable = getflag(F_RESIZABLE);
	t_traits.has_decorations = getflag(F_DECORATIONS);
	t_traits.decorations = decorations;
	t_traits.has_shape = m_window_shape != nil;
	t_traits.is_composited = !isopaque() || (m_window_shape != nil && !m_window_shape->is_sharp);
	t_traits.is_translucent = blendlevel < 100;
	t_traits.ignores_mouse = getextendedstate(ECS_IGNORE_MOUSE_EVENTS);
	t_traits.width = view_getrect().width;
	return t_traits;
}

////////////////////////////////////////////////////////////////////////////////

OXTRectangle OXTWindowGetRectWithFrame(const OXTRectangle& p_rect, const OXTRectangle& p_content, const OXTRectangle& p_frame)
{
	return OXTRectangleMake(p_rect.x - (p_content.x - p_frame.x),
						   p_rect.y - (p_content.y - p_frame.y),
						   p_rect.width + (p_frame.width - p_content.width),
						   p_rect.height + (p_frame.height - p_content.height));
}

// The effective rect of the stack: of its window with the frame. It is the one that the window
// will have, when that is not the one it has now
OXTRectangle OXTStack::view_platform_getwindowrect(OXTGAffineTransform& x_transform) const
{
	if (window == nil)
		return rect;

	OXTRectangle t_content, t_frame;
	view_platform_getframe(t_content, t_frame);

	OXTRectangle t_rect;
	t_rect = t_content;
	if (OXTRedrawIsScreenLocked())
	{
		// The window gets the stack's rect when the screen is unlocked. (Without the
		// stack's scale, that was wrong for one that has a scaleFactor or fills the screen)
		OXTRectangle t_adjusted_rect;
		view_calculate_viewports(rect, t_adjusted_rect, t_rect, x_transform);
	}
	else
		// (On Linux this is what the window will have, when the window manager has not
		// come yet to what it was asked for)
		/* UNCHECKED */ OXTscreen->platform_getwindowgeometry(window, t_rect);

	return OXTWindowGetRectWithFrame(t_rect, t_content, t_frame);
}

////////////////////////////////////////////////////////////////////////////////

#ifdef _MAC_DESKTOP
extern void OXTMacDisableScreenUpdates();
extern void OXTMacEnableScreenUpdates();
#endif

// A script gave the stack this place or size
void OXTStack::setgeom()
{
	if (!opened)
		return;

	// MW-2009-09-25: Ensure things are the right size when doing
	//   remote dialog/menu windows.
	if (window == nullptr)
	{
		state &= ~CS_NEED_RESIZE;
		// MW-2011-08-18: [[ Redraw ]] Update to use redraw.
		OXTRedrawLockScreen();
		resize(rect . width, rect . height);
		OXTRedrawUnlockScreen();
		return;
	}

	// MW-2011-09-12: [[ MacScroll ]] Make sure we apply the current scroll setting.
	// (Only the Mac has one)
	applyscroll();

	// IM-2013-10-03: [[ FullscreenMode ]] Use view methods to get / set the stack viewport
	OXTRectangle t_old_rect;
	t_old_rect = view_getstackviewport();

#ifdef _MAC_DESKTOP
	// MW-2014-02-26: [[ Cocoa ]] It seems that to stop unwanted redraw artifacts we need to
	//   set the frame of the NSWindow and update the content at the same time. To achieve this
	//   neatly we will need to restructure how we go about resizes. However, for now, hopefully
	//   just disabling screen updates and enabling them between setting the frame and resizing
	//   should be enough...
	OXTMacDisableScreenUpdates();
#endif

	rect = view_setstackviewport(rect);

	state &= ~CS_NEED_RESIZE;

	// IM-2013-10-03: [[ FullscreenMode ]] Return values from view methods are
	// in stack coords so don't need to transform
	if (t_old_rect.x != rect.x || t_old_rect.y != rect.y || t_old_rect.width != rect.width || t_old_rect.height != rect.height)
		resize(t_old_rect.width, t_old_rect.height);

#ifdef _MAC_DESKTOP
	OXTMacEnableScreenUpdates();
#endif
}
