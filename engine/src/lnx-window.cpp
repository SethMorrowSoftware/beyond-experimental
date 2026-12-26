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

// The window of a stack on Linux: how it is made, what the window manager is asked for
// it, and where it is

#include "lnxprefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"
#include "stack.h"
#include "stacklst.h"
#include "util.h"
#include "mode.h"
#include "globals.h"
#include "inputstate.h"
#include "redraw.h"
#include "license.h"
#include "osspec.h"
#include "revbuild.h"

#include "lnxdc.h"
#include "lnx-window.h"

#include "resolution.h"

////////////////////////////////////////////////////////////////////////////////

// How long, in seconds, a window manager is given to do what it was asked for,
// or to put a window that was shown into its frame
#define WINDOW_ANSWER_LIMIT 2.0

// A window manager that has reasons of its own for the size (one that tiles its
// windows) is not asked for ever
#define WINDOW_ASK_AGAIN_LIMIT 3

void MCLinuxWindowRequests::ask(const MCRectangle& p_wanted, const MCRectangle& p_has, bool p_place, real8 p_now, bool& r_move, bool& r_resize)
{
	// The window can seem to have this place or size only because the window
	// manager has not come yet to what it was asked for last, which was another one
	MCRectangle t_last;
	t_last = p_now < m_asked_until ? m_asked : p_has;

	r_move = p_place &&
		(m_ask_always ||
		 p_has.x != p_wanted.x || p_has.y != p_wanted.y ||
		 t_last.x != p_wanted.x || t_last.y != p_wanted.y);
	r_resize = m_ask_always ||
		p_has.width != p_wanted.width || p_has.height != p_wanted.height ||
		t_last.width != p_wanted.width || t_last.height != p_wanted.height;
	m_ask_always = false;

	if (r_move || r_resize)
	{
		m_asked = p_wanted;
		if (!r_move)
		{
			m_asked.x = t_last.x;
			m_asked.y = t_last.y;
		}
		m_asked_until = p_now + WINDOW_ANSWER_LIMIT;
		m_is_waiting = true;
	}
	if (r_resize && m_old_count < kOldSizes && p_now < m_opening_until)
	{
		m_old_widths[m_old_count] = t_last.width;
		m_old_heights[m_old_count] = t_last.height;
		m_old_count++;
	}
}

bool MCLinuxWindowRequests::returns_to_screen()
{
	m_ask_always = m_was_shown;
	return m_was_shown;
}

void MCLinuxWindowRequests::opens(real8 p_now)
{
	m_was_shown = true;
	m_opening_until = p_now + WINDOW_ANSWER_LIMIT;
	m_old_count = 0;
	m_asked_again = 0;
}

bool MCLinuxWindowRequests::configured(int p_width, int p_height, real8 p_now)
{
	m_is_waiting = false;

	if (p_width == m_asked.width && p_height == m_asked.height)
		return false;

	bool t_is_old;
	t_is_old = false;
	for (uindex_t i = 0; i < m_old_count && !t_is_old; i++)
		t_is_old = p_width == m_old_widths[i] && p_height == m_old_heights[i];

	// A size that it was never asked for is a person's, who has maximized it for
	// example, or the window manager's own. The window is open then, and an old
	// size that comes after that is one it has been restored to
	if (!t_is_old || m_asked_again == WINDOW_ASK_AGAIN_LIMIT || p_now > m_opening_until)
	{
		m_old_count = 0;
		m_opening_until = 0;
		return false;
	}

	m_asked_again++;
	m_is_waiting = true;
	return true;
}

// They are kept with the window
static MCLinuxWindowRequests& window_requests(GdkWindow *p_window)
{
	static const char s_key[] = "oxt-window-requests";
	MCLinuxWindowRequests *t_requests;
	t_requests = static_cast<MCLinuxWindowRequests *>(g_object_get_data(G_OBJECT(p_window), s_key));
	if (t_requests == nullptr)
	{
		t_requests = new MCLinuxWindowRequests;
		g_object_set_data_full(G_OBJECT(p_window), s_key, t_requests,
							   [](gpointer p_requests) { delete static_cast<MCLinuxWindowRequests *>(p_requests); });
	}
	return *t_requests;
}

bool MCLinuxWindowConfigured(GdkWindow *p_window, gint p_width, gint p_height)
{
	MCLinuxWindowRequests& t_requests = window_requests(p_window);
	if (!t_requests.configured(p_width, p_height, MCS_time()))
		return false;
	gdk_window_resize(p_window, t_requests.get_asked().width, t_requests.get_asked().height);
	return true;
}

bool MCLinuxWindowGetAskedRect(GdkWindow *p_window, MCRectangle& r_rect)
{
	if (p_window == nullptr)
		return false;
	const MCLinuxWindowRequests& t_requests = window_requests(p_window);
	if (!t_requests.is_waiting())
		return false;
	r_rect = t_requests.get_asked();
	return true;
}

////////////////////////////////////////////////////////////////////////////////

void MCStack::realize()
{
	if (MCnoui)
	{
		start_externals();
		return;
	}

	if (MCModeMakeLocalWindows())
	{
		MCScreenDC *screen = (MCScreenDC *)MCscreen;

		// IM-2013-10-08: [[ FullscreenMode ]] Don't change stack rect if fullscreen
		/* CODE DELETED */

		// OXT-Beyond: [[ HiDPI ]] The window's rect in logical coords, for
		// view_platform_setgeom, and in screen coords, for the new window.
		MCRectangle t_logical_rect;
		t_logical_rect = view_getrect();

		if (t_logical_rect.width == 0)
			t_logical_rect.width = MCminsize << 4;
		if (t_logical_rect.height == 0)
			t_logical_rect.height = MCminsize << 3;

		MCRectangle t_rect;
		// IM-2014-01-29: [[ HiDPI ]] Convert logical to screen coords
		t_rect = MCscreen->logicaltoscreenrect(t_logical_rect);
		
        GdkWindowAttr gdkwa;
        guint gdk_valid_wa;
        gdk_valid_wa = GDK_WA_X|GDK_WA_Y|GDK_WA_VISUAL;
        gdkwa.x = t_rect.x;
        gdkwa.y = t_rect.y;
        gdkwa.width = t_rect.width;
        gdkwa.height = t_rect.height;
        gdkwa.wclass = GDK_INPUT_OUTPUT;
        gdkwa.window_type = GDK_WINDOW_TOPLEVEL;
        gdkwa.visual = screen->getvisual();
#ifndef _LINUX_GTK3
        gdkwa.colormap = screen->getcmap();
#endif
        gdkwa.event_mask = GDK_ALL_EVENTS_MASK & ~GDK_POINTER_MOTION_HINT_MASK;
        
        window = gdk_window_new(screen->getroot(), &gdkwa, gdk_valid_wa);
        window_requests(window).made(t_rect);
        // OXT-Beyond: a new window is opaque, and applyupdates gives it the
        // stack's blendLevel when that differs (MCStack::SetBlendLevel)
        old_blendlevel = 100;
        
        // OXT-Beyond: [[ HiDPI ]] Draw the window at the desktop's scale (as
        // on Windows, w32-window.cpp), before its shape is made at that scale.
        view_setbackingscale(MCLinuxGetLogicalToScreenScale());
        
        // FG-2014-07-30: [[ Bugfix 12905 ]]
        // This is necessary otherwise the window manager might ignore the
        // position that we have specified for the new window
        view_platform_setgeom(t_logical_rect);
        
		// This is necessary to be able to receive drag-and-drop events
        gdk_window_register_dnd(window);
        
		if (screen -> get_backdrop() != DNULL)
            gdk_window_set_transient_for(window, screen->get_backdrop());
        
		loadwindowshape();
#ifndef _LINUX_GTK3
		// (No shape is sharp: MCImage::makewindowshape makes none that is)
		if (m_window_shape != nil && m_window_shape -> is_sharp)
            gdk_window_shape_combine_mask(window, (GdkPixmap*)m_window_shape->handle, 0, 0);
#endif
        
        // At least one window has been created so startup is complete
        gdk_notify_startup_complete();
        
        // DEBUGGING
        //gdk_window_set_debug_updates(TRUE);
        //gdk_window_invalidate_rect(window, NULL, TRUE);
        //gdk_window_process_all_updates();

		gdk_display_sync(MCdpy);
	}

	start_externals();
}

void MCStack::setmodalhints()
{
	if (mode == WM_MODAL || mode == WM_SHEET)
	{
		Window t_window = nullptr;
		if (mode == WM_SHEET)
		{
			t_window = getparentwindow();
		}
		
		if (nullptr == t_window && MCtopstackptr.IsValid()) 
		{
			t_window = MCtopstackptr->getwindow();
		}
		gdk_window_set_transient_for(window, t_window);
		gdk_window_set_modal_hint(window, TRUE);
	}
}

// IM-2013-10-08: [[ FullscreenMode ]] Separate out window sizing hints
void MCStack::setsizehints(void)
{
	if (!opened || MCnoui || window == DNULL)
		return;

	if (opened)
	{
		// IM-2013-08-12: [[ ResIndependence ]] Use device coordinates when setting WM hints
		GdkGeometry t_geo;
        gint t_flags = 0;
		if (flags & F_RESIZABLE)
		{
			// IM-2013-10-18: [[ FullscreenMode ]] Assume min/max sizes in view coords
			// for resizable stacks - transform to device coords
			MCRectangle t_minrect, t_maxrect;
			t_minrect = MCRectangleMake(0, 0, minwidth, minheight);
			t_maxrect = MCRectangleMake(0, 0, maxwidth, maxheight);
			
			// IM-2014-01-29: [[ HiDPI ]] Convert logical to screen coords
			t_minrect = MCscreen->logicaltoscreenrect(t_minrect);
			t_maxrect = MCscreen->logicaltoscreenrect(t_maxrect);
			
            t_geo.min_width = t_minrect.width;
            t_geo.max_width = t_maxrect.width;
            t_geo.min_height = t_minrect.height;
            t_geo.max_height = t_maxrect.height;
            t_flags |= GDK_HINT_MIN_SIZE|GDK_HINT_MAX_SIZE;
		}
		else
		{
			// IM-2014-01-29: [[ HiDPI ]] Convert logical to screen coords
			MCRectangle t_device_rect;
			t_device_rect = MCscreen->logicaltoscreenrect(view_getrect());
			
			t_geo.min_width = t_geo.max_width = t_device_rect.width;
            t_geo.min_height = t_geo.max_height = t_device_rect.height;
            t_flags |= GDK_HINT_MIN_SIZE|GDK_HINT_MAX_SIZE;
		}
		
        t_geo.win_gravity = GDK_GRAVITY_STATIC;
        t_flags |= GDK_HINT_WIN_GRAVITY;
        
        gdk_window_set_geometry_hints(window, &t_geo, GdkWindowHints(t_flags));
	}
}

// What the window manager is told that a stack's window is, and what it is asked to put
// around it
MCLinuxWindowStyle MCLinuxGetWindowStyle(const MCWindowTraits& p_traits)
{
	MCLinuxWindowStyle t_style;

	// Choose the appropriate type hint for the window
	switch (p_traits.mode)
	{
	case WM_PALETTE:
		t_style.type = GDK_WINDOW_TYPE_HINT_UTILITY;
		break;
	case WM_MODAL:
	case WM_SHEET:
	case WM_DRAWER:
		t_style.type = GDK_WINDOW_TYPE_HINT_DIALOG;
		break;
	case WM_PULLDOWN:
		t_style.type = GDK_WINDOW_TYPE_HINT_DROPDOWN_MENU;
		break;
	case WM_POPUP:
	case WM_OPTION:
	case WM_CASCADE:
		t_style.type = GDK_WINDOW_TYPE_HINT_POPUP_MENU;
		break;
	case WM_COMBO:
		t_style.type = GDK_WINDOW_TYPE_HINT_COMBO;
		break;
	case WM_TOOLTIP:
		t_style.type = GDK_WINDOW_TYPE_HINT_TOOLTIP;
		break;
	default:
		t_style.type = GDK_WINDOW_TYPE_HINT_NORMAL;
		break;
	}

	t_style.is_unmanaged = p_traits.mode >= WM_PULLDOWN && p_traits.mode <= WM_LICENSE;

	// What decorations and modifications should the window have?
	if (p_traits.has_decorations)
	{
		t_style.decorations = 0;
		t_style.functions = 0;

		if ((p_traits.decorations & (WD_TITLE | WD_MENU | WD_MINIMIZE | WD_MAXIMIZE | WD_CLOSE)) != 0 && p_traits.is_resizable)
		{
			t_style.decorations |= GDK_DECOR_RESIZEH;
			t_style.functions |= GDK_FUNC_RESIZE;
		}
		if (p_traits.decorations & WD_TITLE)
			t_style.decorations |= GDK_DECOR_TITLE | GDK_DECOR_BORDER;
		if (p_traits.decorations & WD_MENU)
			t_style.decorations |= GDK_DECOR_MENU;
		if (p_traits.decorations & WD_MINIMIZE)
		{
			t_style.decorations |= GDK_DECOR_MINIMIZE;
			t_style.functions |= GDK_FUNC_MINIMIZE;
		}
		if (p_traits.decorations & WD_MAXIMIZE)
		{
			t_style.decorations |= GDK_DECOR_MAXIMIZE;
			t_style.functions |= GDK_FUNC_MAXIMIZE;
		}
		//TS-2007-08-20 Added handler for WD_CLOSE
		if (p_traits.decorations & WD_CLOSE)
			t_style.functions |= GDK_FUNC_CLOSE;
		if (p_traits.decorations != 0)
			t_style.functions |= GDK_FUNC_MOVE;

		if (p_traits.decorations & WD_SHAPE)
			t_style.decorations = 0;

		return t_style;
	}

	if (p_traits.is_resizable)
	{
		t_style.decorations = GDK_DECOR_RESIZEH | GDK_DECOR_MAXIMIZE | GDK_DECOR_TITLE;
		t_style.functions = GDK_FUNC_RESIZE | GDK_FUNC_MOVE | GDK_FUNC_MAXIMIZE | GDK_FUNC_CLOSE;
	}
	else
	{
		t_style.decorations = GDK_DECOR_TITLE | GDK_DECOR_BORDER;
		t_style.functions = GDK_FUNC_MOVE | GDK_FUNC_MINIMIZE | GDK_FUNC_CLOSE;
	}

	switch (p_traits.mode)
	{
	case WM_PALETTE:
		// A palette asks for its border too. A resizable one asked for
		// its title but not its border, and labwc (the Raspberry Pi OS
		// desktop) frames a utility window only when it asks for its
		// border: the Property Inspector had no title bar there and
		// could not be moved or closed (LittleNemo, forum p27847, on
		// OXTB7, whose engine has the same code). A palette that cannot
		// be resized already asked for it; other windows are as they
		// were (tools/ci/palette_border_check.py)
		t_style.decorations |= GDK_DECOR_MENU | GDK_DECOR_BORDER;
		break;
	case WM_TOP_LEVEL:
	case WM_TOP_LEVEL_LOCKED:
	case WM_MODELESS:
	case WM_DRAWER:
		t_style.decorations |= GDK_DECOR_MENU;
		if (p_traits.width > DECORATION_MINIMIZE_WIDTH)
		{
			t_style.decorations |= GDK_DECOR_MINIMIZE;
			t_style.functions |= GDK_FUNC_MINIMIZE;
		}
		break;
	case WM_LICENSE:
		t_style.functions = 0;
		break;
	default:
		break;
	}

	return t_style;
}

// The name of the program that a window belongs to, by which a desktop knows its icon and
// puts its windows together
static void set_window_class(GdkWindow *p_window)
{
    // GDK does not provide an easy way to change the WM class properties after
    // window creation time. As a result, we have to do it manually.
    x11::XClassHint chints;

	// Use the name of the home stack as the application name for standalones
	// and the LiveCode name and version for the IDE
    MCAutoStringRef t_app_name;
    MCAutoStringRefAsCString t_app_name_cstr;
	int t_env = MCModeGetEnvironmentType();
	if (t_env == kMCModeEnvironmentTypeEditor
		|| t_env == kMCModeEnvironmentTypeInstaller
		|| t_env == kMCModeEnvironmentTypeServer)
	{
        
        MCAutoStringRef t_edition_name;
        if (MCStringCreateMutable(0, &t_app_name) &&
            MCEditionStringFromLicenseClass(MClicenseparameters.license_class, &t_edition_name))
		{
			bool t_success = true;
			if (t_env == kMCModeEnvironmentTypeEditor)
				t_success = MCStringAppendFormat(*t_app_name, "%s%@_%s", MCapplicationstring, *t_edition_name, MC_BUILD_ENGINE_SHORT_VERSION);
			else
				t_success = MCStringAppendFormat(*t_app_name, "%s%@_%@_%s", MCapplicationstring, *t_edition_name, MCModeGetEnvironment(), MC_BUILD_ENGINE_SHORT_VERSION);
				
			if (t_success)
			{
				t_success = MCStringFindAndReplaceChar(*t_app_name, '.', '_', kMCStringOptionCompareExact) 
					&& MCStringFindAndReplaceChar(*t_app_name, '-', '_', kMCStringOptionCompareExact);
			}

			// OXT-Beyond: a launcher's suffix for the IDE's class
			// (MCLinuxAppendWindowClassSuffix in lnxmisc.cpp)
			if (t_success && t_env == kMCModeEnvironmentTypeEditor)
			{
				extern bool MCLinuxAppendWindowClassSuffix(MCStringRef x_class);
				t_success = MCLinuxAppendWindowClassSuffix(*t_app_name);
			}
			
			if (!t_success)
				t_app_name.Reset();
		}
	}
	else
	{
		t_app_name = MCNameGetString(MCdispatcher->gethome()->getname());
	}

    if (t_app_name_cstr.Lock(*t_app_name))
	{
		chints.res_name = (char*)*t_app_name_cstr;
		chints.res_class = (char*)*t_app_name_cstr;
    	x11::XSetClassHint(x11::gdk_x11_display_get_xdisplay(MCdpy), x11::gdk_x11_drawable_get_xid(p_window), &chints);
	}
}

void MCStack::sethints()
{
	if (!opened || MCnoui || window == DNULL)
		return;
		
	MCLinuxWindowStyle t_style;
	t_style = MCLinuxGetWindowStyle(getwindowtraits());

	gdk_window_set_type_hint(window, t_style.type);
	gdk_window_set_override_redirect(window, t_style.is_unmanaged);

    // TODO: initial input focus
	//whints.input = MCpointerfocus;
	// (The initial state, for startUpIconic, is set in platform_openwindow.)

    gdk_window_set_group(window, ((MCScreenDC*)MCscreen)->GetNullWindow());
    
	set_window_class(window);

    // TODO: is this just another way of ensuring on-top-ness?
	//if (mode >= WM_PALETTE)
	//{
	//	uint4 data = 5;
	//	XChangeProperty(MCdpy, window, MClayeratom, XA_CARDINAL, 32,
	//	                PropModeReplace, (unsigned char *)&data, 1);
	//}
	
	// (According to the GDK documentation, most WMs ignore the Motif hints anyway)
	gdk_window_set_decorations(window, GdkWMDecoration(t_style.decorations));
	gdk_window_set_functions(window, GdkWMFunction(t_style.functions));

	//TS 2007-11-08 : Adding in additional hint _NET_WM_STATE == _NET_WM_STATE_ABOVE if we have set WD_UTILITY (i.e. systemwindow == true)
	if (decorations & WD_UTILITY)
	{
		gdk_window_set_keep_above(window, TRUE);
	}
	
	MCstacks->restack(this);

	// OXT-Beyond: a palette that opens belongs to the stack in front, where
	// the window manager needs telling (labwc; see MCLinuxSetPaletteOwner)
	if (mode == WM_PALETTE && MCtopstackptr.IsValid())
	{
		extern void MCLinuxSetPaletteOwner(MCStack *p_palette, MCStack *p_owner);
		MCLinuxSetPaletteOwner(this, MCtopstackptr);
	}
}

void MCStack::destroywindowshape()
{
	if (m_window_shape == nil)
		return;

	// Delete the data ptr (might be null).
	delete[] m_window_shape -> data;

	// If the mask is sharp, then 'handle' is a Pixmap used to set the window
	// shape. Otherwise it is nil.
	if (m_window_shape -> is_sharp)
	{
		GdkPixmap *t_pixmap;
		t_pixmap = (GdkPixmap*)m_window_shape -> handle;
		if (t_pixmap != nil)
			((MCScreenDC*)MCscreen) -> freepixmap(t_pixmap);
	}

	delete m_window_shape;
	m_window_shape = nil;
}

bool MCStack::view_platform_dirtyviewonresize() const
{
	return false;
}

// IM-2014-01-29: [[ HiDPI ]] Placeholder method for Linux HiDPI support
// OXT-Beyond: [[ HiDPI ]] Where the desktop scales, the frame in logical
// coords, worked out as on Windows (w32-window.cpp).
MCRectangle MCStack::view_platform_getwindowrect(void) const
{
	if (MCLinuxGetLogicalToScreenScale() == 1.0)
		return view_device_getwindowrect();

	GdkRectangle t_frame;
	gdk_window_get_frame_extents(window, &t_frame);
	MCRectangle t_frame_rect;
	t_frame_rect = MCscreen->screentologicalrect(MCRectangleMake(t_frame . x, t_frame . y, t_frame . width, t_frame . height));

	if (MClockscreen != 0)
	{
		MCRectangle t_content_rect;
		((MCScreenDC *)MCscreen)->device_getwindowgeometry(window, t_content_rect);
		return MCWindowGetRectWithFrame(rect, MCscreen->screentologicalrect(t_content_rect), t_frame_rect);
	}

	return t_frame_rect;
}

MCRectangle MCStack::view_device_getwindowrect(void) const
{
    GdkRectangle t_frame;
    gdk_window_get_frame_extents(window, &t_frame);
    MCRectangle t_frame_rect;
    t_frame_rect = MCRectangleMake(t_frame . x, t_frame . y, t_frame . width, t_frame . height);
    
    if (MClockscreen != 0)
    {
        MCRectangle t_content_rect;
        ((MCScreenDC *)MCscreen)->device_getwindowgeometry(window, t_content_rect);
        return MCWindowGetRectWithFrame(rect, t_content_rect, t_frame_rect);
    }
    
    return t_frame_rect;
}

// IM-2014-01-29: [[ HiDPI ]] Placeholder method for Linux HiDPI support
// OXT-Beyond: [[ HiDPI ]] Where the desktop scales, set the geometry (and the
// size limits) in screen coords and give back the old rect in logical ones.
MCRectangle MCStack::view_platform_setgeom(const MCRectangle &p_rect)
{
	MCGFloat t_scale;
	t_scale = MCLinuxGetLogicalToScreenScale();
	if (t_scale == 1.0)
		return view_device_setgeom(p_rect, minwidth, minheight, maxwidth, maxheight);

	MCRectangle t_minrect, t_maxrect;
	t_minrect = MCscreen->logicaltoscreenrect(MCRectangleMake(0, 0, minwidth, minheight));
	t_maxrect = MCscreen->logicaltoscreenrect(MCRectangleMake(0, 0, maxwidth, maxheight));

	MCRectangle t_old_rect;
	t_old_rect = view_device_setgeom(MCscreen->logicaltoscreenrect(p_rect),
									 t_minrect.width, t_minrect.height,
									 t_maxrect.width, t_maxrect.height);
	return MCscreen->screentologicalrect(t_old_rect);
}

// IM-2013-08-12: [[ ResIndependence ]] factor out device-specific window-sizing code
// set window rect to p_rect, returns old window rect
// IM-2014-01-29: [[ HiDPI ]] Parameterize min/max width/height
MCRectangle MCStack::view_device_setgeom(const MCRectangle &p_rect,
	uint32_t p_minwidth, uint32_t p_minheight,
	uint32_t p_maxwidth, uint32_t p_maxheight)
{
	// Get the position of the window in root coordinates
    gint t_root_x, t_root_y;
    gdk_window_get_origin(window, &t_root_x, &t_root_y);
    
    // Get the dimensions of the window
    gint t_width, t_height;
    t_width = gdk_window_get_width(window);
    t_height = gdk_window_get_height(window);
    
    MCRectangle t_old_rect;
    t_old_rect = MCU_make_rect(t_root_x, t_root_y, t_width, t_height);
    
    // Where it is, is for the window manager to say, if the stack is told to leave that to it
    // and has not been moved since
    bool t_place;
    t_place = !getflag(F_WM_PLACE) || getstate(CS_BEEN_MOVED);
    if (t_place)
    {
        GdkGeometry t_geom;
        t_geom.win_gravity = GDK_GRAVITY_STATIC;
        
        gint t_hints = GDK_HINT_MIN_SIZE|GDK_HINT_MAX_SIZE|GDK_HINT_WIN_GRAVITY;
        
        if (flags & F_RESIZABLE)
        {
            t_geom.min_width = p_minwidth;
            t_geom.max_width = p_maxwidth;
            t_geom.min_height = p_minheight;
            t_geom.max_height = p_maxheight;
        }
        else
        {
            t_geom.min_width = t_geom.max_width = p_rect.width;
            t_geom.min_height = t_geom.max_height = p_rect.height;
        }
        
        // By setting these "user" flags, we tell the window manager that we
        // know best and it should not attempt to remove or resize the window
        // according to its preferences.
        t_hints |= GDK_HINT_USER_POS | GDK_HINT_USER_SIZE;
        
        gdk_window_set_geometry_hints(window, &t_geom, GdkWindowHints(t_hints));
    }
    
    bool t_move, t_resize;
    window_requests(window).ask(p_rect, t_old_rect, t_place, MCS_time(), t_move, t_resize);

    if (t_move && t_resize)
        gdk_window_move_resize(window, p_rect.x, p_rect.y, p_rect.width, p_rect.height);
    else if (t_move)
        gdk_window_move(window, p_rect.x, p_rect.y);
    else if (t_resize)
        gdk_window_resize(window, p_rect.width, p_rect.height);

    // Set the fullscreen-ness of the window appropriately
    // Use the window manager to set to full screen.
    if (getextendedstate(ECS_FULLSCREEN))
        gdk_window_fullscreen(window);
    else
        gdk_window_unfullscreen(window);
    
	return t_old_rect;
}

void MCStack::platform_openwindow(Boolean override)
{
	if (MCModeMakeLocalWindows())
	{
		// MW-2010-11-29: Make sure we reset the geometry on the window before
		//   it gets mapped - otherwise we will get upward drift due to StaticGravity
		//   being used.
		setgeom();
		// startUpIconic: open the window minimised. For a window that isn't
		// mapped yet, GDK makes this its initial state when it is shown.
		if (getflag(F_START_UP_ICONIC) && !gdk_window_is_visible(window))
			MCscreen -> iconifywindow(window);
		// OXT-Beyond: a window that was on the screen before is asked for its
		// rect again, also when nothing has changed: the window manager moves it
		// as it takes it out of its frame (MCLinuxWindowRequests)
		if (!gdk_window_is_visible(window))
		{
			MCLinuxWindowRequests& t_requests = window_requests(window);
			if (t_requests.returns_to_screen())
				view_platform_setgeom(m_view_rect);
			t_requests.opens(MCS_time());
		}
		MCscreen -> openwindow(window, override);
		setmodalhints();
	}
}

void MCStack::setopacity(unsigned char p_level)
{
	// If the stack is not ours to open, then we do nothing ('runtime' mode/remoteable
	// window).
	if (!MCModeMakeLocalWindows())
		return;

	gdouble t_opacity;
	t_opacity = gdouble(p_level) / 255.0;

    if (p_level == 255)
        gdk_window_set_opacity(window, 1.0);
    else
        gdk_window_set_opacity(window, t_opacity);
}

void MCStack::enablewindow(bool p_enable)
{
	gint t_event_mask;
    
    if (p_enable)
    {
        t_event_mask = GDK_ALL_EVENTS_MASK & ~GDK_POINTER_MOTION_HINT_MASK;
    }
    else
    {
        t_event_mask = GDK_EXPOSURE_MASK | GDK_STRUCTURE_MASK | GDK_PROPERTY_CHANGE_MASK;
    }
    
	gdk_window_set_events(window, GdkEventMask(t_event_mask));
}

// MERG-2014-06-02: [[ IgnoreMouseEvents ]] Stub for ignoreMouseEvents.
void MCStack::updateignoremouseevents(void)
{
}

void MCStack::updatemodifiedmark(void)
{
}

// MERG-2015-10-12: [[ DocumentFilename ]] Stub for documentFilename.
void MCStack::updatedocumentfilename(void)
{
}

void MCStack::redrawicon(void)
{
}

////////////////////////////////////////////////////////////////////////////////

void MCScreenDC::openwindow(Window window, Boolean override)
{
	MCStack *target = MCdispatcher->findstackd(window);
    gdk_window_show(window);
	MCstacks -> enableformodal(window, False);
}

void MCScreenDC::closewindow(Window window)
{
	MCStack *target = MCdispatcher->findstackd(window);
	MCstacks -> enableformodal(window, True);
    gdk_window_hide(window);
}

void MCScreenDC::destroywindow(Window &window)
{
	gdk_window_destroy(window);
	window = DNULL;
}

void MCScreenDC::raisewindow(Window window)
{
	gdk_window_raise(window);
}

void MCScreenDC::iconifywindow(Window window)
{
	gdk_window_iconify(window);
}

void MCScreenDC::uniconifywindow(Window window)
{
	gdk_window_deiconify(window);
}

void MCScreenDC::setname(Window window, MCStringRef newname)
{
	MCAutoStringRefAsUTF8String t_newname_utf8;
	/* UNCHECKED */ t_newname_utf8 . Lock(newname);
	
	gdk_window_set_title(window, *t_newname_utf8);
}

void MCScreenDC::setinputfocus(Window window)
{
	gdk_window_focus(window, MCInputGetEventTime());
}

// OXT-Beyond: [[ HiDPI ]] The window's geometry in logical coords
bool MCScreenDC::platform_getwindowgeometry(Window w, MCRectangle &r_rect)
{
	// OXT-Beyond: the rect it will have, if the window manager has not come yet to
	// what it was asked for. A stack that a script closed, moved and opened at
	// once had its old rect back in its openStack handler
	if (!MCLinuxWindowGetAskedRect(w, r_rect) &&
		!device_getwindowgeometry(w, r_rect))
		return false;
	r_rect = screentologicalrect(r_rect);
	return true;
}

bool MCScreenDC::device_getwindowgeometry(Window w, MCRectangle &drect)
{
	Window root, child;
	gint x, y;
	gint width, height;
    
#ifdef _LINUX_GTK3
    gdk_window_get_geometry(w, NULL, NULL, &width, &height);
#else
    gdk_window_get_geometry(w, NULL, NULL, &width, &height, NULL);
#endif
    gdk_window_get_origin(w, &x, &y);
    
	MCU_set_rect(drect, x, y, width, height);
	return true;
}

uintptr_t MCScreenDC::dtouint(Drawable d)
{
	// Return the XID
    return d != DNULL ? x11::gdk_x11_drawable_get_xid(d) : 0;
}

Boolean MCScreenDC::uinttowindow(uintptr_t id, Window &w)
{
    // Look up the XID in GDK's window table
    w = x11::gdk_x11_window_lookup_for_display(dpy, id);
	return True;
}

// How much room the title bar of a window needs, for what brings one back to the screen
#define WM_TITLE_HEIGHT 16

// IM-2014-01-29: [[ HiDPI ]] Placeholder method for Linux HiDPI support
// OXT-Beyond: [[ HiDPI ]] Where the desktop scales, bound the rect in device
// coords and give it back in logical ones.
void MCScreenDC::platform_boundrect(MCRectangle &rect, Boolean title, Window_mode m, Boolean resizable)
{
	if (MCLinuxGetLogicalToScreenScale() == 1.0)
	{
		device_boundrect(rect, title, m);
		return;
	}

	MCRectangle t_rect;
	t_rect = logicaltoscreenrect(rect);
	device_boundrect(t_rect, title, m);

	// Only the position moves: keep the size as it was given.
	MCPoint t_origin;
	t_origin = screentologicalpoint(MCPointMake(t_rect.x, t_rect.y));
	rect.x = t_origin.x;
	rect.y = t_origin.y;
}

void MCScreenDC::device_boundrect(MCRectangle &rect, Boolean title, Window_mode m)
{
	MCRectangle srect;
	if (m >= WM_MODAL)
		MCU_set_rect(srect, 0, 0, device_getwidth(), device_getheight());
	else
	{
		// IM-2014-01-29: [[ HiDPI ]] Convert logical to screen coords
		srect = logicaltoscreenrect(MCwbr);
	}
	
	
	if (rect.x < srect.x)
		rect.x = srect.x;
	else
		if (rect.x + rect.width > srect.x + srect.width)
			rect.x = srect.x + srect.width - rect.width;
	int2 top = title ? WM_TITLE_HEIGHT : 0;
	srect.y += top;
	srect.height -= top;
	if (rect.y < srect.y)
		rect.y = srect.y;
	else
		if (rect.y + rect.height > srect.y + srect.height)
			rect.y = srect.y + srect.height - rect.height;
}
