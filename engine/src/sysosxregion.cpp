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

#include "osxprefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "util.h"
#include "globals.h"
#include "region.h"
#include "uidc.h"

/*
bool OXTRegionCreate(OXTRegionRef& r_region)
{
	RgnHandle t_region;
	t_region = NewRgn();
	if (t_region == nil)
		return false;
	r_region = (OXTRegionRef)t_region;
	return true;
}

void OXTRegionDestroy(OXTRegionRef self)
{
	if (self == nil)
		return;
	DisposeRgn((RgnHandle)self);
}

bool OXTRegionIsEmpty(OXTRegionRef self)
{
	return EmptyRgn((RgnHandle)self);
}

bool OXTRegionIsRect(OXTRegionRef self)
{
	return IsRegionRectangular((RgnHandle)self);
}

bool OXTRegionIsComplex(OXTRegionRef self)
{
	return !OXTRegionIsEmpty(self) && !OXTRegionIsRect(self);
}

OXTRectangle OXTRegionGetBoundingBox(OXTRegionRef self)
{
	Rect t_rect;
	GetRegionBounds((RgnHandle)self, &t_rect);
	return OXTU_make_rect(t_rect . left, t_rect . top, t_rect . right - t_rect . left, t_rect . bottom - t_rect . top);
}

bool OXTRegionSetEmpty(OXTRegionRef self)
{
	SetEmptyRgn((RgnHandle)self);
	return true;
}

bool OXTRegionSetRect(OXTRegionRef self, const OXTRectangle& rect)
{
	SetRectRgn((RgnHandle)self, rect . x, rect . y, rect . x + rect . width, rect . y + rect . height);
	return true;
}

bool OXTRegionIncludeRect(OXTRegionRef self, const OXTRectangle& rect)
{
	Rect t_rect;
	SetRect(&t_rect, rect . x, rect . y, rect . x + rect . width, rect . y + rect . height);
	RgnHandle t_rect_rgn;
	t_rect_rgn = NewRgn();
	RectRgn(t_rect_rgn, &t_rect);
	UnionRgn((RgnHandle)self, t_rect_rgn, (RgnHandle)self);
	DisposeRgn(t_rect_rgn);
	return true;
}

bool OXTRegionOffset(OXTRegionRef self, int32_t p_dx, int32_t p_dy)
{
	OffsetRgn((RgnHandle)self, p_dx, p_dy);
	return true;
}
*/

struct __OXTRegion
{
	OXTRectangle rect;
};

bool OXTRegionCreate(OXTRegionRef& r_region)
{
	return OXTMemoryNew(r_region);
}

void OXTRegionDestroy(OXTRegionRef self)
{
	OXTMemoryDelete(self);
}

bool OXTRegionIsEmpty(OXTRegionRef self)
{
	return OXTU_empty_rect(self -> rect);
}

bool OXTRegionIsRect(OXTRegionRef region)
{
	return true;
}

bool OXTRegionIsComplex(OXTRegionRef region)
{
	return false;
}

bool OXTRegionTouchesRect(OXTRegionRef region, const OXTRectangle& rect)
{
	return false;
}

OXTRectangle OXTRegionGetBoundingBox(OXTRegionRef self)
{
	return self -> rect;
}

bool OXTRegionSetEmpty(OXTRegionRef self)
{
	OXTU_set_rect(self -> rect, 0, 0, 0, 0);
	return true;
}

bool OXTRegionSetRect(OXTRegionRef self, const OXTRectangle& p_rect)
{
	self -> rect = p_rect;
	return true;
}

bool OXTRegionIncludeRect(OXTRegionRef self, const OXTRectangle& p_rect)
{
	self -> rect = OXTU_union_rect(self -> rect, p_rect);
	return true;
}

bool OXTRegionExcludeRect(OXTRegionRef self, const OXTRectangle& p_rect)
{
	return true;
}

bool OXTRegionOffset(OXTRegionRef self, int32_t p_dx, int32_t p_dy)
{
	self -> rect = OXTU_offset_rect(self -> rect, p_dx, p_dy);
	return true;
}


bool OXTRegionUnion(OXTRegionRef self, OXTRegionRef x, OXTRegionRef y)
{
    self -> rect = OXTU_union_rect(x -> rect, y -> rect);
	return true;
}

static inline CGRect OXTRectangleToCGRect(const OXTRectangle &p_rect)
{
	return CGRectMake(p_rect.x, p_rect.y, p_rect.width, p_rect.height);
}

struct OXTRegionConvertToCGRectsState
{
	CGRect *rects;
	uint32_t count;
};

static bool OXTRegionConvertToCGRectsCallback(void *p_state, const OXTRectangle &p_rect)
{
	OXTRegionConvertToCGRectsState *state;
	state = (OXTRegionConvertToCGRectsState *)p_state;

	if (!OXTMemoryResizeArray(state -> count + 1, state -> rects, state -> count))
		return false;
	
	state -> rects[state -> count - 1] = OXTRectangleToCGRect(p_rect);
	
	return true;
}

bool OXTRegionConvertToCGRects(OXTRegionRef self, void*& r_cgrects, uint32_t& r_cgrect_count)
{
	OXTRegionConvertToCGRectsState t_state;
	t_state . rects = nil;
	t_state . count = 0;
	
	if (!OXTRegionForEachRect(self, OXTRegionConvertToCGRectsCallback, &t_state))
	{
		OXTMemoryDeleteArray(t_state . rects);
		return false;
	}
	
	r_cgrects = t_state . rects;
	r_cgrect_count = t_state . count;
	
	return true;
}

////////////////////////////////////////////////////////////////////////////////

// IM-2013-10-04: [[ FullscreenMode ]] Implement OSX version of OXTRegionForEachRect

struct OXTRegionForEachRectContext
{
	OXTRegionForEachRectCallback callback;
	void *context;
};

static inline OXTRectangle OXTMacRectToOXTRect(const Rect &p_rect)
{
	OXTRectangle t_rect;
	t_rect.x = p_rect.left;
	t_rect.y = p_rect.top;
	t_rect.width = p_rect.right - p_rect.left;
	t_rect.height = p_rect.bottom - p_rect.top;
	
	return t_rect;
}

/*
static OSStatus OXTRegionForEachRectQDCallback(UInt16 p_message, RgnHandle p_region, const Rect *p_rect, void *p_state)
{
	if (p_message != kQDRegionToRectsMsgParse)
		return noErr;
	
	OXTRegionForEachRectContext *t_context;
	t_context = static_cast<OXTRegionForEachRectContext*>(p_state);
	
	OXTRectangle t_rect;
	t_rect = OXTMacRectToOXTRect(*p_rect);
	
	if (t_context->callback(t_context->context, t_rect))
		return noErr;
	else
		return abortErr;
}

bool OXTRegionForEachRect(OXTRegionRef region, OXTRegionForEachRectCallback callback, void *context)
{
	OXTRegionForEachRectContext t_context;
	t_context.callback = callback;
	t_context.context = context;
	
	return noErr == QDRegionToRects((RgnHandle)region, kQDParseRegionFromTopLeft, OXTRegionForEachRectQDCallback, &t_context);
}
*/

typedef bool (*OXTRegionForEachRectCallback)(void *context, const OXTRectangle& rect);
bool OXTRegionForEachRect(OXTRegionRef region, OXTRegionForEachRectCallback callback, void *context)
{
	// IM-2013-09-30: [[ FullscreenMode ]] Implement for mobile
	
	// region is just a single rect
	return callback(context, region->rect);
}

////////////////////////////////////////////////////////////////////////////////

