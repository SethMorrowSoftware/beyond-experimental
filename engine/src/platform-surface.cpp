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

#include "platform.h"
#include "platform-internal.h"

////////////////////////////////////////////////////////////////////////////////
//
//  Platform Surface Class Implementation
//

OXTPlatformSurface::OXTPlatformSurface(void)
{
}

OXTPlatformSurface::~OXTPlatformSurface(void)
{
}

////////////////////////////////////////////////////////////////////////////////
//
//  Platform Surface Procedural Wrappers
//

// MM-2014-07-31: [[ ThreadedRendering ]] Updated to use new platform surface API.
bool OXTPlatformSurfaceLockGraphics(OXTPlatformSurfaceRef p_surface, OXTGIntegerRectangle p_region, OXTGContextRef& r_context, OXTGRaster& r_raster)
{
	return p_surface -> LockGraphics(p_region, r_context, r_raster);
}

// MM-2014-07-31: [[ ThreadedRendering ]] Updated to use new platform surface API.
void OXTPlatformSurfaceUnlockGraphics(OXTPlatformSurfaceRef p_surface, OXTGIntegerRectangle p_region, OXTGContextRef p_context, OXTGRaster& p_raster)
{
	p_surface -> UnlockGraphics(p_region, p_context, p_raster);
}

// MM-2014-07-31: [[ ThreadedRendering ]] Updated to use new platform surface API.
bool OXTPlatformSurfaceLockPixels(OXTPlatformSurfaceRef p_surface, OXTGIntegerRectangle p_region, OXTGRaster& r_raster, OXTGIntegerRectangle &r_locked_area)
{
	return p_surface -> LockPixels(p_region, r_raster, r_locked_area);
}

// MM-2014-07-31: [[ ThreadedRendering ]] Updated to use new platform surface API.
void OXTPlatformSurfaceUnlockPixels(OXTPlatformSurfaceRef p_surface, OXTGIntegerRectangle p_region, OXTGRaster& p_raster)
{
	p_surface -> UnlockPixels(p_region, p_raster);
}

bool OXTPlatformSurfaceLockSystemContext(OXTPlatformSurfaceRef p_surface, void*& r_context)
{
    // MW-2014-04-18: [[ Bug 12230 ]] Make sure we return the result.
	return p_surface -> LockSystemContext(r_context);
}

void OXTPlatformSurfaceUnlockSystemContext(OXTPlatformSurfaceRef p_surface)
{
	p_surface -> UnlockSystemContext();
}

bool OXTPlatformSurfaceComposite(OXTPlatformSurfaceRef p_surface, OXTGRectangle p_dst_rect, OXTGImageRef p_src_image, OXTGRectangle p_src_rect, OXTGFloat p_opacity, OXTGBlendMode p_blend_mode)
{
	return p_surface -> Composite(p_dst_rect, p_src_image, p_src_rect, p_opacity, p_blend_mode);
}

OXTGFloat OXTPlatformSurfaceGetBackingScaleFactor(OXTPlatformSurfaceRef p_surface)
{
	return p_surface -> GetBackingScaleFactor();
}

////////////////////////////////////////////////////////////////////////////////
