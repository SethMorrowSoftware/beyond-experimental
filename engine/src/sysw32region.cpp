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

#include "util.h"
#include "globals.h"
#include "region.h"

#include "w32dc.h"

#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

extern bool create_temporary_mono_dib(HDC p_dc, uint4 p_width, uint4 p_height, HBITMAP& r_bitmap, void*& r_bits);

////////////////////////////////////////////////////////////////////////////////

bool OXTWin32RegionCreate(HRGN &r_region)
{
	HRGN t_rgn;
	t_rgn = CreateRectRgn(0, 0, 0, 0);
	if (t_rgn == nil)
		return false;

	r_region = t_rgn;
	return true;
}

void OXTWin32RegionDestroy(HRGN p_region)
{
	if (p_region == nil)
		return;

	DeleteObject(p_region);
}

bool OXTWin32RegionOffset(HRGN p_region, int32_t p_dx, int32_t p_dy)
{
	return OffsetRgn(p_region, p_dx, p_dy) != 0;
}

bool OXTWin32RegionIncludeRect(HRGN p_region, const OXTRectangle& p_rect)
{
	HRGN t_rect_rgn;
	t_rect_rgn = CreateRectRgn(p_rect . x, p_rect . y, p_rect . x + p_rect . width, p_rect . y + p_rect . height);
	if (t_rect_rgn == nil ||
		CombineRgn(p_region, p_region, t_rect_rgn, RGN_OR) == ERROR)
		return false;
	DeleteObject(t_rect_rgn);
	return true;
}

bool OXTWin32RegionForEachRect(HRGN p_region, OXTRegionForEachRectCallback p_callback, void *p_context)
{
	DWORD t_size;
	t_size = GetRegionData(p_region, 0, NULL);
	
	RGNDATA *t_buffer;
	if (!OXTMemoryAllocate(t_size, t_buffer))
		return false;

	GetRegionData(p_region, t_size, t_buffer);

	RGNDATAHEADER *t_header;
	t_header = &t_buffer -> rdh;
	
	bool t_success = true;

	RECT *t_rects;
	t_rects = (RECT *)(t_header + 1);
	for(uint32_t i = 0; t_success && i < t_header -> nCount; i++)
	{
		OXTRectangle t_rect;
		t_rect.x = (int2)t_rects[i] . left;
		t_rect.y = (int2)t_rects[i] . top;
		t_rect.width = (uint2)(t_rects[i] . right - t_rects[i] . left);
		t_rect.height = (uint2)(t_rects[i] . bottom - t_rects[i] . top);
		t_success = p_callback(p_context, t_rect);
	}

	OXTMemoryDeallocate(t_buffer);

	return t_success;
}

////////////////////////////////////////////////////////////////////////////////

static uint32_t s_rect_count;
static bool HRGNToOXTGRegionCallback(void *p_context, const OXTRectangle &p_rect)
{
	OXTGRegionRef t_region;
	t_region = static_cast<OXTGRegionRef>(p_context);

	s_rect_count++;

	return OXTGRegionAddRect(t_region, OXTRectangleToOXTGIntegerRectangle(p_rect));
}

bool OXTWin32HRGNToOXTGRegion(HRGN p_region, OXTGRegionRef &r_region)
{
	OXTGRegionRef t_region;
	t_region = nil;

	if (!OXTGRegionCreate(t_region))
		return false;

	s_rect_count = 0;
	if (OXTWin32RegionForEachRect(p_region, HRGNToOXTGRegionCallback, t_region))
	{
		r_region = t_region;
		return true;
	}


	OXTGRegionDestroy(t_region);
	return false;
}

static bool OXTGRegionToHRGNCallback(void *p_context, const OXTGIntegerRectangle &p_rect)
{
	HRGN t_region;
	t_region = static_cast<HRGN>(p_context);

	return OXTWin32RegionIncludeRect(t_region, OXTRectangleFromOXTGIntegerRectangle(p_rect));
}

bool OXTWin32OXTGRegionToHRGN(OXTGRegionRef p_region, HRGN &r_region)
{
	HRGN t_region;
	t_region = nil;

	if (!OXTWin32RegionCreate(t_region))
		return false;

	if (OXTGRegionIterate(p_region, OXTGRegionToHRGNCallback, t_region))
	{
		r_region = t_region;
		return true;
	}

	OXTWin32RegionDestroy(t_region);
	return false;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTRegionSetAsWindowShape(HRGN p_region, OXTSysWindowHandle p_window)
{
	SetWindowRgn((HWND)p_window, p_region, TRUE);
	return true;
}

////////////////////////////////////////////////////////////////////////////////
