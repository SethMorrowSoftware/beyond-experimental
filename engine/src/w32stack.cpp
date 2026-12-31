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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"


#include "dispatch.h"
#include "stack.h"
#include "stack-surface.h"
#include "card.h"
#include "group.h"
#include "player.h"
#include "image.h"
#include "field.h"
#include "stacklst.h"
#include "cardlst.h"
#include "sellst.h"
#include "oxterror.h"
#include "param.h"
#include "handler.h"
#include "util.h"
#include "oxttheme.h"
#include "license.h"
#include "mode.h"
#include "globals.h"
#include "lockmessages.h"
#include "startup.h"
#include "context.h"
#include "region.h"
#include "redraw.h"
#include "tilecache.h"

#include "graphicscontext.h"

#include "w32dc.h"
#include "w32text.h"
#include "w32dnd.h"

#include "resolution.h"

#include "graphics_util.h"
#include "interface-settings.h"

////////////////////////////////////////////////////////////////////////////////

extern void OXTWin32RegionDestroy(HRGN p_region);

extern bool OXTWin32OXTGRegionToHRGN(OXTGRegionRef p_region, HRGN &r_region);
extern bool OXTWin32HRGNToOXTGRegion(HRGN p_region, OXTGRegionRef &r_region);

////////////////////////////////////////////////////////////////////////////////

static bool OXTWin32GetBitmapSize(HBITMAP p_bitmap, uint32_t &r_width, uint32_t &r_height)
{
	if (p_bitmap == NULL)
		return false;

	BITMAP t_bitmap_struct;
	GetObjectA(p_bitmap, sizeof(BITMAP), &t_bitmap_struct);

	r_width = t_bitmap_struct.bmWidth;
	r_height = OXTAbs(t_bitmap_struct.bmHeight);

	return true;
}

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTStack::findstackd(Window w)
{
    // IM-2014-07-09: [[ Bug 12225 ]] Use window ID to find stack
    return findstackwindowid(OXTscreen->dtouint((Drawable)w));
}

void OXTStack::applyscroll(void)
{
}

void OXTStack::clearscroll(void)
{
}

void OXTStack::start_externals()
{
	loadexternals();

	if (OXTStartupHasUI() && window != DNULL)
	{
		droptarget = new (nothrow) CDropTarget;
		droptarget->setstack(this);
		CoLockObjectExternal(droptarget, TRUE, TRUE);
		RegisterDragDrop((HWND)window->handle.window, droptarget);
	}
}

void OXTStack::stop_externals()
{
	{
		OXTMessagesLocked t_locked;

		OXTPlayer::StopPlayers(this);

		if (OXTStartupHasUI() && window != DNULL)
		{
			RevokeDragDrop((HWND)window->handle.window);
			CoLockObjectExternal(droptarget, FALSE, TRUE);
			droptarget->setstack(NULL);
			// (It is still at work when it is a handler for something that is dragged
			// across the stack which closes it.)
			droptarget->Release();
			droptarget = nil;
		}

		destroywindowshape();
		release_window_buffer();
	}

	unloadexternals();
}

////////////////////////////////////////////////////////////////////////////////

// The part of a window that is painted in answer to WM_PAINT
class OXTWindowsStackSurface: public OXTRasterStackSurface
{
public:
	OXTWindowsStackSurface(const OXTWindowShape *p_shape, OXTGRegionRef p_region, HDC p_dc, bool p_is_opaque)
		: OXTRasterStackSurface(p_region), m_shape(p_shape), m_region(p_region), m_dc(p_dc), m_is_opaque(p_is_opaque)
	{
	}

	bool Lock(void) override
	{
		OXTGIntegerRectangle t_area = OXTGRegionGetBounds(m_region);
		if (m_bitmap != nil || OXTGIntegerRectangleIsEmpty(t_area))
			return false;

		void *t_bits = nil;
		if (!OXTGRegionCreate(m_drawn))
			return false;
		if (!create_temporary_dib(m_dc, t_area . size . width, t_area . size . height, m_bitmap, t_bits))
		{
			m_bitmap = nil;
			OXTGRegionDestroy(m_drawn);
			return false;
		}

		SetPixels(t_bits, t_area . size . width * sizeof(uint32_t), t_area, m_is_opaque ? kOXTGRasterFormat_xRGB : kOXTGRasterFormat_ARGB);
		return true;
	}

	void Unlock(void) override
	{
		if (m_bitmap == nil)
			return;

		MaskPixels(m_shape);

		// (only what was drawn: the rest of the bitmap has nothing in it)
		HRGN t_drawn = NULL;
		/* UNCHECKED */ OXTWin32OXTGRegionToHRGN(m_drawn, t_drawn);
		HRGN t_old_clip = CreateRectRgn(0, 0, 0, 0);
		GetClipRgn(m_dc, t_old_clip);
		SelectClipRgn(m_dc, t_drawn);

		HDC t_src_dc = ((OXTScreenDC *)OXTscreen) -> getsrchdc();
		HGDIOBJ t_old_object = SelectObject(t_src_dc, m_bitmap);
		const OXTGIntegerRectangle& t_area = GetArea();
		BitBlt(m_dc, t_area . origin . x, t_area . origin . y, t_area . size . width, t_area . size . height, t_src_dc, 0, 0, SRCCOPY);
		SelectObject(t_src_dc, t_old_object);

		SelectClipRgn(m_dc, t_old_clip);
		DeleteObject(t_old_clip);
		DeleteObject(t_drawn);

		TakePixels();
		OXTGRegionDestroy(m_drawn);
		DeleteObject(m_bitmap);
		m_bitmap = nil;
	}

protected:
	void WillBeDrawnOn(const OXTGIntegerRectangle& p_area) override
	{
		/* UNCHECKED */ OXTGRegionAddRect(m_drawn, p_area);
	}

private:
	const OXTWindowShape *m_shape;
	OXTGRegionRef m_region;
	OXTGRegionRef m_drawn = nil;
	HDC m_dc;
	HBITMAP m_bitmap = nil;
	bool m_is_opaque;
};

// The part of the picture of a window that is see-through (OXTStack::composite shows it)
class OXTWindowsLayeredStackSurface: public OXTRasterStackSurface
{
public:
	OXTWindowsLayeredStackSurface(const BITMAP& p_bitmap, const OXTGIntegerRectangle& p_area, const OXTWindowShape *p_shape, bool p_is_opaque)
		: m_shape(p_shape)
	{
		SetPixels((uint8_t *)p_bitmap . bmBits + p_area . origin . y * p_bitmap . bmWidthBytes + p_area . origin . x * sizeof(uint32_t),
			p_bitmap . bmWidthBytes, p_area, p_is_opaque ? kOXTGRasterFormat_xRGB : kOXTGRasterFormat_ARGB);
	}

	bool Lock(void) override
	{
		return HasPixels();
	}

	void Unlock(void) override
	{
		MaskPixels(m_shape);
		TakePixels();
	}

private:
	const OXTWindowShape *m_shape;
};

////////////////////////////////////////////////////////////////////////////////

void OXTStack::view_platform_updatewindow(OXTRegionRef p_region)
{
	// IM-2014-01-28: [[ HiDPI ]] Create surface at the view's backing scale
	OXTGFloat t_surface_scale;
	t_surface_scale = view_getbackingscale();

	OXTGAffineTransform t_surface_transform;
	t_surface_transform = OXTGAffineTransformMakeScale(t_surface_scale, t_surface_scale);

	OXTGRegionRef t_surface_region, t_scaled_region;
	t_surface_region = t_scaled_region = nil;

	if (OXTGAffineTransformIsIdentity(t_surface_transform))
		t_surface_region = (OXTGRegionRef)p_region;
	else
	{
		/* UNCHECKED */ OXTGRegionCopyWithTransform((OXTGRegionRef)p_region, t_surface_transform, t_scaled_region);
		t_surface_region = t_scaled_region;
	}

	if (isopaque() && (m_window_shape == nil || m_window_shape -> is_sharp))
	{
		HRGN t_hrgn;
		/* UNCHECKED */ OXTWin32OXTGRegionToHRGN(t_surface_region, t_hrgn);

		// TODO - Windows 8.1 per-monitor DPI-awareness may require the update region be in logical coords
		InvalidateRgn((HWND)window -> handle . window, t_hrgn, FALSE);
		UpdateWindow((HWND)window -> handle . window);

		OXTWin32RegionDestroy(t_hrgn);
	}
	else
	{
		OXTGIntegerRectangle t_region_bounds = OXTGRegionGetBounds(t_surface_region);

		/* UNCHECKED */ configure_window_buffer();

		HBITMAP t_bitmap;
		t_bitmap = (HBITMAP)m_window_buffer;

		BITMAP t_bitmap_struct;
		GetObjectA(t_bitmap, sizeof(BITMAP), &t_bitmap_struct);

		t_region_bounds = OXTGIntegerRectangleIntersection(t_region_bounds, OXTGIntegerRectangleMake(0, 0, t_bitmap_struct.bmWidth, t_bitmap_struct.bmHeight));

		OXTWindowsLayeredStackSurface t_surface(t_bitmap_struct, t_region_bounds, m_window_shape, isopaque());
		if (t_surface.Lock())
		{
			view_surface_paint(&t_surface, t_surface_region);
			t_surface.Unlock();

			composite();
		}
	}

	// IM-2014-03-27: [[ Bug 12010 ]] Free the created surface region once the update is done.
	OXTGRegionDestroy(t_scaled_region);
}

void OXTStack::view_platform_updatewindowwithcallback(OXTRegionRef p_region, OXTStackUpdateCallback p_callback, void *p_context)
{
	OXTStackPaintedBy t_painter(this, p_callback, p_context);
	view_platform_updatewindow(p_region);
}

void OXTStack::onpaint(void)
{
	HRGN t_hrgn;
	t_hrgn = CreateRectRgn(0, 0, 0, 0);
	GetUpdateRgn((HWND)window -> handle . window, t_hrgn, FALSE);

	OXTGRegionRef t_update_region;
	t_update_region = nil;

	/* UNCHECKED */ OXTWin32HRGNToOXTGRegion(t_hrgn, t_update_region);
	DeleteObject(t_hrgn);

	PAINTSTRUCT t_paint;
	BeginPaint((HWND)window -> handle . window, &t_paint);

	OXTWindowsStackSurface t_surface(getwindowshape(), t_update_region, t_paint . hdc, isopaque());
	if (t_surface.Lock())
	{
		view_surface_paint(&t_surface, t_update_region);
		t_surface.Unlock();
	}

	EndPaint((HWND)window -> handle . window, &t_paint);

	OXTGRegionDestroy(t_update_region);
}

void OXTStack::composite(void)
{
	if (m_window_buffer == nil)
		return;

	POINT t_offset;
	POINT t_location;
	SIZE t_size;

	HDC t_dst_dc;
	t_dst_dc = ((OXTScreenDC *)OXTscreen) -> getdsthdc();

	HGDIOBJ t_old_dst;
	HBITMAP t_bitmap;
	t_bitmap = (HBITMAP)m_window_buffer;
	t_old_dst = SelectObject(t_dst_dc, t_bitmap);

	OXTRectangle t_device_stack_rect;
	// IM-2014-01-28: [[ HiDPI ]] Convert logical to screen coords
	t_device_stack_rect = OXTscreen->logicaltoscreenrect(rect);

	uint32_t t_width, t_height;
	/* UNCHECKED */ OXTWin32GetBitmapSize(t_bitmap, t_width, t_height);

	OXTRectangle t_device_shape_rect;
	t_device_shape_rect = OXTRectangleMake(0, 0, t_width, t_height);

	t_offset . x = 0;
	t_offset . y = 0;
	t_location . x = t_device_stack_rect . x;
	t_location . y = t_device_stack_rect . y;
	t_size . cx = t_width;;
	t_size . cy = t_height;

	BLENDFUNCTION t_blend;
	t_blend . BlendOp = AC_SRC_OVER;
	t_blend . BlendFlags = 0;
	t_blend . SourceConstantAlpha = blendlevel * 255 / 100;
	t_blend . AlphaFormat = AC_SRC_ALPHA;

	UpdateLayeredWindow((HWND)window -> handle . window, t_dst_dc, &t_location, &t_size, t_dst_dc, &t_offset, 0, &t_blend, ULW_ALPHA);

	SelectObject(t_dst_dc, t_old_dst);
}

////////////////////////////////////////////////////////////////////////////////

bool OXTStack::configure_window_buffer()
{
	bool t_need_buffer;
	t_need_buffer = false;

	uint32_t t_width, t_height;

	if (!isopaque())
	{
		t_need_buffer = true;
		t_width = rect.width;
		t_height = rect.height;
	}
	else if (m_window_shape != nil && !m_window_shape->is_sharp)
	{
		t_need_buffer = true;
		t_width = m_window_shape->width;
		t_height = m_window_shape->height;
	}
	else
		t_need_buffer = false;

	if (!t_need_buffer)
	{
		release_window_buffer();
		return true;
	}

	if (m_window_buffer != nil)
	{
		uint32_t t_buffer_width, t_buffer_height;
		if (OXTWin32GetBitmapSize((HBITMAP)m_window_buffer, t_buffer_width, t_buffer_height) &&
			t_buffer_width == t_width && t_buffer_height == t_height)
			return true;

		release_window_buffer();
	}

	HBITMAP t_bitmap;
	t_bitmap = nil;
	void *t_bits = nil;

	if (!create_temporary_dib(((OXTScreenDC*)OXTscreen)->getdsthdc(), t_width, t_height, t_bitmap, t_bits))
		return false;

	m_window_buffer = (OXTSysBitmapHandle)t_bitmap;
	return true;
}

void OXTStack::release_window_buffer()
{
	if (m_window_buffer == NULL)
		return;

	DeleteObject((HBITMAP)m_window_buffer);
	m_window_buffer = nil;
}

////////////////////////////////////////////////////////////////////////////////
