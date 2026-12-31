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

// What a stack is painted on, and by whom (stack-surface.h)
#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "stack-surface.h"

#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

OXTRasterStackSurface::OXTRasterStackSurface(OXTGRegionRef p_region)
	: m_region(p_region), m_raster(), m_area(OXTGIntegerRectangleMake(0, 0, 0, 0))
{
}

void OXTRasterStackSurface::SetPixels(void *p_pixels, uint32_t p_stride, const OXTGIntegerRectangle& p_area, OXTGRasterFormat p_format)
{
	m_raster . width = p_area . size . width;
	m_raster . height = p_area . size . height;
	m_raster . stride = p_stride;
	m_raster . format = p_format;
	m_raster . pixels = p_pixels;
	m_area = p_area;
}

void OXTRasterStackSurface::TakePixels(void)
{
	m_raster . pixels = nil;
}

bool OXTRasterStackSurface::LockPixels(OXTGIntegerRectangle p_area, OXTGRaster& r_raster, OXTGIntegerRectangle& r_locked_area)
{
	if (!HasPixels())
		return false;

	OXTGIntegerRectangle t_area = OXTGIntegerRectangleIntersection(p_area, m_area);
	if (OXTGIntegerRectangleIsEmpty(t_area))
		return false;

	WillBeDrawnOn(t_area);

	r_raster = m_raster;
	r_raster . width = t_area . size . width;
	r_raster . height = t_area . size . height;
	r_raster . pixels = (uint8_t *)m_raster . pixels + (t_area . origin . y - m_area . origin . y) * m_raster . stride +
		(t_area . origin . x - m_area . origin . x) * sizeof(uint32_t);

	r_locked_area = t_area;
	return true;
}

void OXTRasterStackSurface::UnlockPixels(OXTGIntegerRectangle p_area, OXTGRaster& p_raster)
{
}

bool OXTRasterStackSurface::LockGraphics(OXTGIntegerRectangle p_area, OXTGContextRef& r_context, OXTGRaster& r_raster)
{
	OXTGRaster t_raster;
	OXTGIntegerRectangle t_area;
	if (!LockPixels(p_area, t_raster, t_area))
		return false;

	OXTGContextRef t_context;
	if (!OXTGContextCreateWithRaster(t_raster, t_context))
	{
		UnlockPixels(t_area, t_raster);
		return false;
	}

	// (it is drawn on with the window's coordinates)
	OXTGContextTranslateCTM(t_context, -t_area . origin . x, -t_area . origin . y);
	if (m_region != nil)
		OXTGContextClipToRegion(t_context, m_region);
	OXTGContextClipToRect(t_context, OXTGIntegerRectangleToOXTGRectangle(t_area));

	r_context = t_context;
	r_raster = t_raster;
	return true;
}

void OXTRasterStackSurface::UnlockGraphics(OXTGIntegerRectangle p_area, OXTGContextRef p_context, OXTGRaster& p_raster)
{
	if (p_context == nil)
		return;

	OXTGContextRelease(p_context);
	UnlockPixels(p_area, p_raster);
}

bool OXTRasterStackSurface::LockTarget(OXTStackSurfaceTargetType p_type, void*& r_context)
{
	return false;
}

void OXTRasterStackSurface::UnlockTarget(void)
{
}

bool OXTRasterStackSurface::Composite(OXTGRectangle p_to, OXTGImageRef p_image, OXTGRectangle p_from, OXTGFloat p_opacity, OXTGBlendMode p_blend)
{
	OXTGIntegerRectangle t_area = OXTGRectangleGetBounds(p_to);
	OXTGContextRef t_context = nil;
	OXTGRaster t_raster;
	if (!LockGraphics(t_area, t_context, t_raster))
		return false;

	OXTGContextSetBlendMode(t_context, p_blend);
	OXTGContextSetOpacity(t_context, p_opacity);
	OXTGContextDrawRectOfImage(t_context, p_image, p_from, p_to, kOXTGImageFilterNone);

	UnlockGraphics(t_area, t_context, t_raster);
	return true;
}

void OXTRasterStackSurface::MaskPixels(const OXTWindowShape *p_shape)
{
	if (!HasPixels() || p_shape == nil || p_shape -> data == nil || p_shape -> is_sharp)
		return;

	OXTGRaster t_mask;
	t_mask . width = p_shape -> width;
	t_mask . height = p_shape -> height;
	t_mask . stride = p_shape -> stride;
	t_mask . format = kOXTGRasterFormat_A;
	t_mask . pixels = p_shape -> data;

	// (the shape begins at the window's corner, and the pixels where they are in it)
	m_raster . format = kOXTGRasterFormat_xRGB;
	OXTGRasterApplyAlpha(m_raster, t_mask, OXTGIntegerPointMake(-m_area . origin . x, -m_area . origin . y));
}

////////////////////////////////////////////////////////////////////////////////

// Who paints a stack, while it isn't the stack itself
static struct
{
	OXTStack *stack;
	OXTStackUpdateCallback callback;
	void *context;
} s_painter;

OXTStackPaintedBy::OXTStackPaintedBy(OXTStack *p_stack, OXTStackUpdateCallback p_callback, void *p_context)
{
	s_painter . stack = p_stack;
	s_painter . callback = p_callback;
	s_painter . context = p_context;
}

OXTStackPaintedBy::~OXTStackPaintedBy(void)
{
	s_painter = {};
}

void OXTStack::view_surface_paint(OXTStackSurface *p_surface, OXTGRegionRef p_region)
{
	if (s_painter . stack == this)
		s_painter . callback(p_surface, (OXTRegionRef)p_region, s_painter . context);
	else
		view_surface_redrawwindow(p_surface, p_region);
}
