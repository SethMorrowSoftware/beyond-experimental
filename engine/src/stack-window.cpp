/* Copyright (C) 2027 OXT-Beyond contributors.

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

// The window of a stack on a system that has none, and what is the same about it on every
// system that has (stack-window.h)

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "stack.h"
#include "stack-surface.h"
#include "globals.h"
#include "uidc.h"

#include "stack-window.h"

////////////////////////////////////////////////////////////////////////////////

OXTStackWindow::OXTStackWindow(OXTStack& p_stack)
	: m_stack(p_stack)
{
}

OXTStackWindow::~OXTStackWindow(void)
{
}

////////////////////////////////////////////////////////////////////////////////

void OXTStackWindow::Make(void)
{
}

void OXTStackWindow::Take(OXTStackWindow& x_other)
{
	m_handle = x_other.m_handle;
	x_other.m_handle = nil;
}

void OXTStackWindow::Destroy(void)
{
	if (m_handle == nil)
		return;

	OXTscreen->destroywindow(m_handle);
	m_handle = nil;
}

void OXTStackWindow::Attach(void)
{
}

void OXTStackWindow::Detach(void)
{
	DestroyShape();
}

////////////////////////////////////////////////////////////////////////////////

void OXTStackWindow::Open(bool p_override)
{
	OXTscreen->openwindow(m_handle, p_override);
}

void OXTStackWindow::UpdateStyle(void)
{
}

void OXTStackWindow::UpdateSizeLimits(void)
{
}

void OXTStackWindow::UpdateModifiedMark(void)
{
}

void OXTStackWindow::UpdateIgnoresMouse(void)
{
}

void OXTStackWindow::UpdateDocumentFilename(void)
{
}

void OXTStackWindow::SetEnabled(bool p_enabled)
{
}

////////////////////////////////////////////////////////////////////////////////

void OXTStackWindow::SetRect(const OXTRectangle& p_rect)
{
}

OXTRectangle OXTStackWindow::GetRectWithFrame(OXTGAffineTransform& x_transform) const
{
	return m_stack.getrect();
}

void OXTStackWindow::Draw(OXTRegionRef p_region)
{
}

void OXTStackWindow::DrawWith(OXTRegionRef p_region, OXTStackUpdateCallback p_callback, void *p_context)
{
	OXTStackPaintedBy t_painter(&m_stack, p_callback, p_context);
	Draw(p_region);
}

void OXTStackWindow::PrepareForEffect(const OXTRectangle& p_rect)
{
}

bool OXTStackWindow::IsEmptyWhenResized(void) const
{
	return false;
}

void OXTStackWindow::SetOpacity(uint8_t p_opacity)
{
}

////////////////////////////////////////////////////////////////////////////////

void OXTStackWindow::SetShape(OXTWindowShape *p_shape)
{
	DestroyShape();
	m_shape = p_shape;
	ShapeChanged();
}

void OXTStackWindow::DestroyShape(void)
{
	if (m_shape == nil)
		return;

	// (OXTImage::makewindowshape has the data from malloc and the shape from OXTMemoryNew)
	OXTMemoryDeallocate(m_shape->data);
	FreeShapeHandle(*m_shape);
	OXTMemoryDelete(m_shape);
	m_shape = nil;
}

void OXTStackWindow::ShapeChanged(void)
{
}

void OXTStackWindow::FreeShapeHandle(OXTWindowShape& x_shape)
{
}

////////////////////////////////////////////////////////////////////////////////
