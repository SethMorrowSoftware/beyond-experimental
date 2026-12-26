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

// The computer's screens on Windows, and the scale that Windows draws at

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "globals.h"
#include "dispatch.h"
#include "stack.h"
#include "card.h"
#include "util.h"

#include "w32dc.h"
#include "w32compat.h"
#include "mode.h"
#include "graphics_util.h"
#include "resolution.h"

extern "C"
{
#define COMPILE_MULTIMON_STUBS  1
#include <multimon.h>
};

////////////////////////////////////////////////////////////////////////////////

#define NORMAL_DENSITY (96.0)

// IM-2014-01-28: [[ HiDPI ]] Return the DPI scale factor of the main screen.
//   This gives us the pixelscale for system-DPI-aware applications.
MCGFloat MCWin32GetLogicalToScreenScale(void)
{
	// TODO - determine the correct value on Win8.1 - this may depend on the display in question

	// IM-2014-08-08: [[ Bug 12372 ]] If pixel scaling is disabled, then
	// we don't need to scale from logical -> screen.
	if (!MCResGetUsePixelScaling())
		return 1.0;

	uint32_t t_x, t_y;
	t_x = ((MCScreenDC *)MCscreen)->getscreenxdpi();
	t_y = ((MCScreenDC *)MCscreen)->getscreenydpi();

	return (MCGFloat) MCMax(t_x, t_y) / NORMAL_DENSITY;
}

////////////////////////////////////////////////////////////////////////////////

// IM-2014-01-28: [[ HiDPI ]] Return the DPI scale factor of the given monitor.
//   For system-DPI-aware applications this will be the global system DPI value.
//   For Per-Monitor-DPI-aware applications, this will be the effective DPI scale of the given monitor
bool MCWin32GetMonitorPixelScale(HMONITOR p_monitor, MCGFloat &r_pixel_scale)
{
	UINT t_xdpi, t_ydpi;
	HRESULT t_result;
	
	// try to get per-monitor DPI setting
	if (!MCWin32GetDpiForMonitor(t_result, p_monitor, kMCWin32MDTDefault, &t_xdpi, &t_ydpi) ||
		t_result != S_OK)
	{
		t_xdpi = ((MCScreenDC *)MCscreen)->getscreenxdpi();
		t_ydpi = ((MCScreenDC *)MCscreen)->getscreenydpi();
	}

	r_pixel_scale = (MCGFloat)MCMax(t_xdpi, t_ydpi) / NORMAL_DENSITY;

	return true;
}

///////////////////////////////////////////////////////////////////////////////

// IM-2014-08-08: [[ Bug 12372 ]] Set up dpi-awareness if pixel scaling is enabled
void MCResPlatformInitPixelScaling()
{
	if (MCModeCanEnablePixelScaling() && MCModeGetPixelScalingEnabled())
	{
		BOOL t_result;
		/* UNCHECKED */ MCWin32SetProcessDPIAware(t_result);
	}
}

// IM-2014-01-27: [[ HiDPI ]] Return whether the application is DPI-aware
bool MCResPlatformSupportsPixelScaling(void)
{
	BOOL t_aware;
	if (!MCWin32IsProcessDPIAware(t_aware) || !t_aware)
		return false;

	// IM-2014-08-08: [[ Bug 12372 ]] Support for pixel scaling depends on
	// whether or not it is enabled for the current environment.
	return MCModeGetPixelScalingEnabled();
}

// IM-2014-01-27: [[ HiDPI ]] On Windows, DPI-awareness can only be set at app startup or in the app manifest
bool MCResPlatformCanChangePixelScaling(void)
{
	return false;
}

// IM-2014-01-30: [[ HiDPI ]] Pixel scale cannot be set on Windows
bool MCResPlatformCanSetPixelScale(void)
{
	return false;
}

// IM-2014-01-30: [[ HiDPI ]] Pixel scale is 1.0 on Windows
MCGFloat MCResPlatformGetDefaultPixelScale(void)
{
	return 1.0;
}

// IM-2014-03-14: [[ HiDPI ]] UI scale is 1.0 on Windows
MCGFloat MCResPlatformGetUIDeviceScale(void)
{
	return 1.0;
}

// IM-2014-01-30: [[ HiDPI ]] No-op as this cannot be modified at runtime on Windows
void MCResPlatformHandleScaleChange(void)
{
}

///////////////////////////////////////////////////////////////////////////////

extern MCGFloat MCWin32GetLogicalToScreenScale(void);

MCPoint MCScreenDC::logicaltoscreenpoint(const MCPoint &p_point)
{
	MCGFloat t_scale;
	t_scale = MCWin32GetLogicalToScreenScale();
	return MCPointTransform(p_point, MCGAffineTransformMakeScale(t_scale, t_scale));
}

MCPoint MCScreenDC::screentologicalpoint(const MCPoint &p_point)
{
	MCGFloat t_scale;
	t_scale = 1 / MCWin32GetLogicalToScreenScale();
	return MCPointTransform(p_point, MCGAffineTransformMakeScale(t_scale, t_scale));
}

MCRectangle MCScreenDC::logicaltoscreenrect(const MCRectangle &p_rect)
{
	// IM-2014-04-21: [[ Bug 12236 ]] Switch to scaled floor function which
	// gives consistent width & height for different x, y values
	return MCRectangleGetScaledFloorRect(p_rect, MCWin32GetLogicalToScreenScale());
}

MCRectangle MCScreenDC::screentologicalrect(const MCRectangle &p_rect)
{
	// IM-2014-04-21: [[ Bug 12236 ]] Switch to scaled ceiling function which
	// gives consistent width & height for different x, y values
	return MCRectangleGetScaledCeilingRect(p_rect, 1 / MCWin32GetLogicalToScreenScale());
}

////////////////////////////////////////////////////////////////////////////////

static inline MCRectangle MCRectangleFromWin32RECT(const RECT &p_rect)
{
	return MCRectangleMake(p_rect.left, p_rect.top, p_rect.right - p_rect.left, p_rect.bottom - p_rect.top);
}

////////////////////////////////////////////////////////////////////////////////

typedef struct
{
	MCDisplay *displays;
	uint32_t display_count;
	uint32_t index;
} MCWin32GetDisplaysContext;

static BOOL CALLBACK CountMonitorsCallback(HMONITOR p_monitor, HDC p_monitor_dc, LPRECT p_rect, LPARAM p_data)
{
	*(uint32_t *)p_data += 1;
	return TRUE;
}

// IM-2014-01-28: [[ HiDPI ]] Set MCDisplay fields directly in monitor enumeration callback
static BOOL CALLBACK DescribeMonitorsCallback(HMONITOR p_monitor, HDC p_monitor_dc, LPRECT p_rect, LPARAM p_data)
{
	MCWin32GetDisplaysContext *t_context;
	t_context = (MCWin32GetDisplaysContext*)(p_data);

	MONITORINFO t_info;
	t_info.cbSize = sizeof(MONITORINFO);

	if (GetMonitorInfo(p_monitor, &t_info))
	{
		uint32_t t_index;
		if (t_info.dwFlags & MONITORINFOF_PRIMARY)
			t_index = 0;
		else
			t_index = t_context->index++;

		if (t_index <= t_context->display_count)
		{
			t_context->displays[t_index].index = t_index;

			// IM-2014-01-28: [[ HiDPI ]] Get the pixel scale for each display
			if (!MCWin32GetMonitorPixelScale(p_monitor, t_context->displays[t_index].pixel_scale))
				t_context->displays[t_index].pixel_scale = 1.0;

			MCRectangle t_viewport, t_workarea;
			t_viewport = MCRectangleFromWin32RECT(t_info.rcMonitor);
			t_workarea = MCRectangleFromWin32RECT(t_info.rcWork);

			// IM-2014-01-28: [[ HiDPI ]] Convert screen to logical coords
			t_context->displays[t_index].viewport = MCscreen->screentologicalrect(t_viewport);
			t_context->displays[t_index].workarea = MCscreen->screentologicalrect(t_workarea);
		}
	}

	return TRUE;
}

// IM-2014-01-28: [[ HiDPI ]] Refactored to handle display info caching in MCUIDC superclass
bool MCScreenDC::platform_getdisplays(bool p_effective, MCDisplay *&r_displays, uint32_t &r_count)
{
	bool t_success;
	t_success = true;

	MCDisplay *t_displays;
	t_displays = nil;

	uint32_t t_display_count;
	t_display_count = 0;

	t_success = EnumDisplayMonitors(NULL, NULL, CountMonitorsCallback, (LPARAM)&t_display_count);
	
	if (t_success)
		t_success = MCMemoryNewArray(t_display_count, t_displays);

	if (t_success)
	{
		// IM-2014-01-28: [[ HiDPI ]] Removed intermediary MONITORINFO array. Now using context info to fill MCDisplay array directly.
		MCWin32GetDisplaysContext t_context;
		t_context.displays = t_displays;
		t_context.display_count = t_display_count;
		t_context.index = 1;

		t_success = EnumDisplayMonitors(NULL, NULL, DescribeMonitorsCallback, (LPARAM)&t_context);
	}

	if (!t_success)
	{
		MCMemoryDeleteArray(t_displays);
		t_displays = nil;

		t_success = MCMemoryNew(t_displays);
		t_display_count = 1;

		if (t_success)
		{
			RECT r;
			SystemParametersInfoA(SPI_GETWORKAREA, 0, &r, 0);
			t_displays->index = 0;
			t_displays->pixel_scale = 1.0;
			t_displays->viewport = MCRectangleMake(0, 0, platform_getwidth(), platform_getheight());

			MCRectangle t_workarea;
			t_workarea = MCRectangleFromWin32RECT(r);

			// IM-2014-01-28: [[ HiDPI ]] Convert screen to logical coords
			t_displays->workarea = screentologicalrect(t_workarea);
		}
	}

	if (t_success)
	{
		if (taskbarhidden)
			for(uint32_t i = 0; i < t_display_count; i++)
				t_displays[i].workarea = t_displays[i].viewport;

		r_displays = t_displays;
		r_count = t_display_count;
	}
	else
		MCMemoryDeleteArray(t_displays);

	return t_success;
}

// IM-2014-01-29: [[ HiDPI ]] We receive notification of desktop changes on Windows, so can safely cache display info
bool MCScreenDC::platform_displayinfocacheable(void)
{
	return true;
}

////////////////////////////////////////////////////////////////////////////////

uint2 MCScreenDC::platform_getwidth()
{
	HDC winhdc = GetDC(NULL);

	uint32_t t_width;
	t_width = GetDeviceCaps(winhdc, HORZRES);

	ReleaseDC(NULL, winhdc);

	// IM-2014-01-28: [[ HiDPI ]] Convert screen width to logical size
	t_width = t_width / MCWin32GetLogicalToScreenScale();

	return t_width;
}

uint2 MCScreenDC::platform_getheight()
{
	HDC winhdc = GetDC(NULL);

	uint32_t t_height;
	t_height = (uint2)GetDeviceCaps(winhdc, VERTRES);

	ReleaseDC(NULL, winhdc);

	// IM-2014-01-28: [[ HiDPI ]] Convert screen height to logical size
	t_height = t_height / MCWin32GetLogicalToScreenScale();

	return t_height;
}

////////////////////////////////////////////////////////////////////////////////

void MCScreenDC::processdesktopchanged(bool p_notify, bool p_update_fonts)
{
	// IM-2014-01-28: [[ HiDPI ]] Use updatedisplayinfo() method to update & compare display details
	bool t_changed;
	t_changed = false;

	/* Update any system metrics which are used often and are cached. */
	updatemetrics();

	updatedisplayinfo(t_changed);

	if (t_changed && (backdrop_active || backdrop_hard))
	{
		uint4 t_display_count;
		const MCDisplay *t_displays;

		t_display_count = getdisplays(t_displays, false);

		// The workarea is in logical coordinates but SetWindowPos wants
		// physical screen pixels, so convert it as initialisebackdrop does;
		// otherwise the backdrop came out the wrong size and in the wrong
		// place at 125% or 150% scaling after a display change.
		MCRectangle t_screen_rect;
		t_screen_rect = logicaltoscreenrect(t_displays[0] . workarea);
		SetWindowPos(backdrop_window, NULL, t_screen_rect . x, t_screen_rect . y, t_screen_rect . width, t_screen_rect . height, 0);
	}

    // Force a recompute of fonts as they may have changed
	if (p_update_fonts)
	    MCdispatcher->recomputefonts(NULL, true);
    //MCRedrawDirtyScreen();
    
	if (p_notify && t_changed)
		MCscreen -> delaymessage(MCdefaultstackptr -> getcurcard(), MCM_desktop_changed);
}
