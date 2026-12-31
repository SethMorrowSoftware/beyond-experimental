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

#ifndef __OXT_REGION__
#define __OXT_REGION__

#ifndef __OXT_GRAPHICS__
#include "graphics.h"
#endif


bool OXTRegionCreate(OXTRegionRef& r_region);
void OXTRegionDestroy(OXTRegionRef region);

bool OXTRegionIsEmpty(OXTRegionRef region);
bool OXTRegionIsRect(OXTRegionRef region);
bool OXTRegionIsComplex(OXTRegionRef region);

OXTRectangle OXTRegionGetBoundingBox(OXTRegionRef region);

bool OXTRegionSetEmpty(OXTRegionRef region);
bool OXTRegionSetRect(OXTRegionRef region, const OXTRectangle& rect);

bool OXTRegionIncludeRect(OXTRegionRef region, const OXTRectangle& rect);

bool OXTRegionAddRegion(OXTRegionRef p_region, OXTRegionRef p_other);

bool OXTRegionOffset(OXTRegionRef region, int32_t dx, int32_t dy);

bool OXTRegionTransform(OXTRegionRef p_region, const OXTGAffineTransform &p_transform, OXTRegionRef &r_transformed_region);

typedef bool (*OXTRegionForEachRectCallback)(void *context, const OXTRectangle& rect);
bool OXTRegionForEachRect(OXTRegionRef region, OXTRegionForEachRectCallback callback, void *context);

#ifdef _MAC_DESKTOP
bool OXTRegionConvertToCGRects(OXTRegionRef region, void*& r_cgrects, uint32_t& r_cgrect_count);
#endif

#endif
