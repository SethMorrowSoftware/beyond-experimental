/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#ifndef __OXT_STACK_SURFACE__
#define __OXT_STACK_SURFACE__

#include "stack.h"

// What a stack is painted on where the program has the pixels of its window in memory: on
// Windows, on Linux and in a web page. (macOS has surfaces of its own, mac-surface.mm.)
//
// The platform's class sets the pixels when the surface is locked, and shows them in the
// window when it is unlocked. All that is drawn between these is written once, here.
class OXTRasterStackSurface: public OXTStackSurface
{
public:
	bool LockGraphics(OXTGIntegerRectangle p_area, OXTGContextRef& r_context, OXTGRaster& r_raster) override;
	void UnlockGraphics(OXTGIntegerRectangle p_area, OXTGContextRef p_context, OXTGRaster& p_raster) override;

	bool LockPixels(OXTGIntegerRectangle p_area, OXTGRaster& r_raster, OXTGIntegerRectangle& r_locked_area) override;
	void UnlockPixels(OXTGIntegerRectangle p_area, OXTGRaster& p_raster) override;

	// (there is nothing but the pixels)
	bool LockTarget(OXTStackSurfaceTargetType p_type, void*& r_context) override;
	void UnlockTarget(void) override;

	bool Composite(OXTGRectangle p_to, OXTGImageRef p_image, OXTGRectangle p_from, OXTGFloat p_opacity, OXTGBlendMode p_blend) override;

protected:
	// Nothing is drawn outside p_region. Without one all of the pixels can be drawn on
	explicit OXTRasterStackSurface(OXTGRegionRef p_region = nil);

	// These pixels are what the window shows in p_area. They are drawn on as p_format says.
	// Before they are set, and once they are taken away, nothing can be drawn
	void SetPixels(void *p_pixels, uint32_t p_stride, const OXTGIntegerRectangle& p_area, OXTGRasterFormat p_format);
	void TakePixels(void);
	bool HasPixels(void) const { return m_raster . pixels != nil; }
	const OXTGIntegerRectangle& GetArea(void) const { return m_area; }

	// Something may be drawn here now
	virtual void WillBeDrawnOn(const OXTGIntegerRectangle& p_area) {}

	// Makes the pixels as clear as the windowShape is, where that has more than an edge
	void MaskPixels(const OXTWindowShape *p_shape);

private:
	OXTGRegionRef m_region;
	OXTGRaster m_raster;
	OXTGIntegerRectangle m_area;
};

// As long as one of these lives, the stack is painted by this and not with what its card
// shows: for each picture of a visual effect. OXTStack::view_surface_paint does it
class OXTStackPaintedBy
{
public:
	OXTStackPaintedBy(OXTStack *p_stack, OXTStackUpdateCallback p_callback, void *p_context);
	~OXTStackPaintedBy(void);

	OXTStackPaintedBy(const OXTStackPaintedBy&) = delete;
	OXTStackPaintedBy& operator=(const OXTStackPaintedBy&) = delete;
};

#endif
