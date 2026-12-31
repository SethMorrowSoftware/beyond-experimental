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

#include "region.h"

#include "graphics.h"
#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

bool OXTRegionCreate(OXTRegionRef &r_region)
{
	return OXTGRegionCreate((OXTGRegionRef&)r_region);
}

void OXTRegionDestroy(OXTRegionRef p_region)
{
	OXTGRegionDestroy((OXTGRegionRef)p_region);
}

//////////

OXTRectangle OXTRegionGetBoundingBox(OXTRegionRef p_region)
{
	return OXTRectangleFromOXTGIntegerRectangle(OXTGRegionGetBounds((OXTGRegionRef)p_region));
}

//////////

bool OXTRegionIsEmpty(OXTRegionRef p_region)
{
	return OXTGRegionIsEmpty((OXTGRegionRef)p_region);
}

//////////

bool OXTRegionSetEmpty(OXTRegionRef p_region)
{
	return OXTGRegionSetEmpty((OXTGRegionRef)p_region);
}

bool OXTRegionSetRect(OXTRegionRef p_region, const OXTRectangle &p_rect)
{
	return OXTGRegionSetRect((OXTGRegionRef)p_region, OXTRectangleToOXTGIntegerRectangle(p_rect));
}

//////////

bool OXTRegionIncludeRect(OXTRegionRef p_region, const OXTRectangle &p_rect)
{
	return OXTGRegionAddRect((OXTGRegionRef)p_region, OXTRectangleToOXTGIntegerRectangle(p_rect));
}

bool OXTRegionAddRegion(OXTRegionRef p_region, OXTRegionRef p_other)
{
	return OXTGRegionAddRegion((OXTGRegionRef)p_region, (OXTGRegionRef)p_other);
}

////////////////////////////////////////////////////////////////////////////////

struct OXTRegionTransformContext
{
	OXTRegionRef region;
	OXTGAffineTransform transform;
};

bool OXTRegionTransformCallback(void *p_context, const OXTRectangle &p_rect)
{
	OXTRegionTransformContext *t_context;
	t_context = static_cast<OXTRegionTransformContext*>(p_context);
	
	OXTRectangle t_transformed_rect;
	t_transformed_rect = OXTRectangleGetTransformedBounds(p_rect, t_context->transform);
	
	return OXTRegionIncludeRect(t_context->region, t_transformed_rect);
}

bool OXTRegionTransform(OXTRegionRef p_region, const OXTGAffineTransform &p_transform, OXTRegionRef &r_transformed_region)
{
	return OXTGRegionCopyWithTransform((OXTGRegionRef)p_region, p_transform, (OXTGRegionRef&)r_transformed_region);
/*	bool t_success;
	t_success = true;
	
	OXTRegionRef t_new_region;
	t_new_region = nil;
	
	t_success = OXTRegionCreate(t_new_region);
	
	if (t_success)
	{
		OXTRegionTransformContext t_context;
		t_context.region = t_new_region;
		t_context.transform = p_transform;
		
		t_success = OXTRegionForEachRect(p_region, OXTRegionTransformCallback, &t_context);
	}
	
	if (t_success)
		r_transformed_region = t_new_region;
	else
		OXTRegionDestroy(t_new_region);
	
	return t_success;*/
}

//////////

struct OXTRegionForEachRectContext
{
	OXTRegionForEachRectCallback callback;
	void *context;
};

bool OXTRegionForEachRectIterator(void *p_context, const OXTGIntegerRectangle &p_rect)
{
	OXTRegionForEachRectContext *t_context = static_cast<OXTRegionForEachRectContext*>(p_context);
	
	return t_context->callback(t_context->context, OXTRectangleFromOXTGIntegerRectangle(p_rect));
}

bool OXTRegionForEachRect(OXTRegionRef p_region, OXTRegionForEachRectCallback p_callback, void *p_context)
{
	OXTRegionForEachRectContext t_context;
	t_context.callback = p_callback;
	t_context.context = p_context;
	
	return OXTGRegionIterate((OXTGRegionRef)p_region, OXTRegionForEachRectIterator, &t_context);
}

////////////////////////////////////////////////////////////////////////////////
// Legacy functions

bool OXTRegionUnion(OXTRegionRef p_dest, OXTRegionRef p_a, OXTRegionRef p_b)
{
	bool t_success;
	t_success = true;
	
	OXTGRegionRef t_region;
	t_region = nil;
	
	if (t_success)
		t_success = OXTGRegionCopy((OXTGRegionRef)p_a, t_region);
	
	if (t_success)
		t_success = OXTGRegionAddRegion(t_region, (OXTGRegionRef)p_b);
	
	if (t_success)
		t_success = OXTGRegionSetRegion((OXTGRegionRef)p_dest, t_region);
	
	OXTGRegionDestroy(t_region);
	
	return t_success;
}

////////////////////////////////////////////////////////////////////////////////
