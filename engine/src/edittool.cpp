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


#include "dispatch.h"
#include "image.h"
#include "stack.h"
#include "util.h"

#include "globals.h"
#include "interface-settings.h"
#include "inputstate.h"

#include "path.h"
#include "context.h"
#include "variable.h"
#include "meta.h"


#include "graphic.h"
#include "edittool.h"

static const uint4 kInvalidEditPoint = MAXUINT4;

MCGradientEditTool::MCGradientEditTool(MCGraphic *p_graphic,
                                       MCEditMode p_mode) :
    mode(p_mode),
    graphic(p_graphic),
    m_gradient_edit_point(kInvalidEditPoint),
    xoffset(0),
    yoffset(0),
    m_old_primary(),
    m_old_secondary()

{
    ;
}

MCGradientFill *MCGradientEditTool::getgradient()
{
	return graphic->geteditedgradient(mode);
}

// OXT-Beyond: a coordinate of a gradient, where a handle dragged far from the
// two others would put one of them
static int2 MCGradientEditToolGetCoord(int64_t p_value)
{
	return int2(p_value < -MAXINT2 ? -MAXINT2 : p_value > MAXINT2 ? MAXINT2 : p_value);
}

MCEditMode MCGradientEditTool::type()
{
	return mode;
}

uint4 MCGradientEditTool::handle_under_point(int2 x, int2 y)
{
	MCGradientFill *gradient = getgradient();
	if (gradient == NULL)
		return -1;

	MCRectangle rects[3];
	gradient_rects(gradient, rects);

	for (int i=2; i>=0; i--)
		if (MCU_point_in_rect(rects[i], x, y))
			return i;

	return -1;
}


bool MCGradientEditTool::mdown(int2 x, int2 y, uint2 which)
{
	MCGradientFill *gradient = getgradient();
	if (gradient == NULL)
	{
		return false;
	}
	
	// MM-2012-11-06: [[ Property Listener ]]
	graphic -> signallistenerswithmessage(kMCPropertyChangedMessageTypeGradientEditStarted);
	
	m_gradient_edit_point = handle_under_point(x, y);
	MCRectangle rects[3];
	gradient_rects(gradient, rects);

	switch(m_gradient_edit_point)
	{
	case 1:
		m_old_primary = gradient->primary;
		m_old_secondary = gradient->secondary;
		// (the rest is as for the two other handles)
	case 0:
	case 2:
		xoffset = x - (rects[m_gradient_edit_point].x + MCsizewidth / 2);
		yoffset = y - (rects[m_gradient_edit_point].y + MCsizewidth / 2);
		return true;
	default:
		return false;
	}

	return false;
}

bool MCGradientEditTool::mfocus(int2 x, int2 y)
{
	MCGradientFill *gradient = getgradient();
	if (gradient == NULL)
		m_gradient_edit_point = kInvalidEditPoint;
	if (m_gradient_edit_point == kInvalidEditPoint)
	{
		if (gradient != NULL)
		{
			MCRectangle t_rects[3];
			gradient_rects(gradient, t_rects);
			for (int i=0; i<3; i++)
			{
				if (MCU_point_in_rect(t_rects[i], x, y))
					return true;
			}
		}
		return false;
	}

    /* Dirty the current edit tool draw rect in the selection layer. */
    graphic->getcard()->dirtyselection(drawrect());

	switch (m_gradient_edit_point)
	{
	case 0:
		{
			int4 dx = x - xoffset - gradient->origin.x;
			int4 dy = y - yoffset - gradient->origin.y;
			gradient->origin.x += dx;
			gradient->origin.y += dy;
			if ((MCInputGetModifiers() & MS_SHIFT) == 0)
			{
				gradient->primary.x += dx;
				gradient->primary.y += dy;
				gradient->secondary.x += dx;
				gradient->secondary.y += dy;
			}
		}
	break;
	case 1:
		{
			// OXT-Beyond: with room for the products. (In a gradient longer than
			//   about 1,300 pixels, "via" jumped to another place)
			int64_t x0, y0, x1, y1;
			x0 = m_old_primary.x - gradient->origin.x;
			y0 = m_old_primary.y - gradient->origin.y;
			gradient->primary.x = x - xoffset;
			gradient->primary.y = y - yoffset;
			x1 = gradient->primary.x - gradient->origin.x;
			y1 = gradient->primary.y - gradient->origin.y;
			if ((MCInputGetModifiers() & MS_SHIFT) == 0)
			{
				int64_t x2, y2, d0sqr;
				int64_t a, b;
				d0sqr = x0*x0 + y0*y0;
				if (d0sqr > 0)
				{
					x2 = m_old_secondary.x - gradient->origin.x;
					y2 = m_old_secondary.y - gradient->origin.y;
					a = x1 * x0 + y1 * y0;
					b = y1 * x0 - x1 * y0;

					gradient->secondary.x = MCGradientEditToolGetCoord(gradient->origin.x + (x2 * a - y2 * b) / d0sqr);
					gradient->secondary.y = MCGradientEditToolGetCoord(gradient->origin.y + (y2 * a + x2 * b) / d0sqr);
				}
			}
			else
			{
				m_old_primary = gradient->primary;
				m_old_secondary = gradient->secondary;
			}
		}
	break;
	case 2:
		gradient->secondary.x = x - xoffset;
		gradient->secondary.y = y - yoffset;
	break;
	}

	gradient->old_origin.x = MININT2;
	gradient->old_origin.y = MININT2;

    /* Dirty the new edit tool draw rect in the selection layer. */
    graphic->getcard()->dirtyselection(drawrect());
    
    /* Mark the graphic's content as needing redrawn. */
    graphic->layer_redrawall();

	graphic->message_with_args(MCM_mouse_move, x, y);

	return True;
}

bool MCGradientEditTool::mup(int2 x, int2 y, uint2 which)
{
	// MM-2012-11-06: [[ Property Listener ]]
	graphic -> signallistenerswithmessage(kMCPropertyChangedMessageTypeGradientEditEnded);
	
	if (m_gradient_edit_point != kInvalidEditPoint)
	{
		m_gradient_edit_point = kInvalidEditPoint;
		return true;
	}
	else
		return false;
}

void MCGradientEditTool::drawhandles(MCDC *dc)
{
	if (MCInputIsDragging())
		return;

	MCGradientFill *gradient = getgradient();
	if (gradient == NULL)
		return;

	dc -> setopacity(255);
	dc -> setfunction(GXcopy);

	MCRectangle rects[3];

	gradient_rects(gradient, rects);

	dc->setfillstyle(FillSolid, nil, 0, 0);
	dc->setlineatts(1, LineSolid, CapButt, JoinBevel);
	dc -> setquality(graphic->getflag(F_G_ANTI_ALIASED) ? QUALITY_SMOOTH : QUALITY_DEFAULT);
	dc->setforeground(dc->getblack());
	dc->drawline(rects[0].x + MCsizewidth /2, rects[0].y + MCsizewidth /2, rects[1].x + MCsizewidth /2, rects[1].y + MCsizewidth /2);
	dc->drawline(rects[0].x + MCsizewidth /2, rects[0].y + MCsizewidth /2, rects[2].x + MCsizewidth /2, rects[2].y + MCsizewidth /2);
	dc->setopacity(255);

	dc->setforeground(MCInterfaceSystemColorSettings() . selection_handle_color);
	for (int i=0; i<3; i++)
	{
		dc->fillarc(rects[i], 0, 360);
	}
	dc->setquality(QUALITY_DEFAULT);
}

void MCGradientEditTool::gradient_rects(const MCGradientFill *gradient, MCRectangle *rects)
{
	rects[0].width = rects[0].height = MCsizewidth;
	rects[0].x = gradient->origin.x - MCsizewidth / 2;
	rects[0].y = gradient->origin.y - MCsizewidth / 2;
	rects[1].width = rects[1].height = MCsizewidth;
	rects[1].x = gradient->primary.x - MCsizewidth / 2;
	rects[1].y = gradient->primary.y - MCsizewidth / 2;
	rects[2].width = rects[2].height = MCsizewidth;
	rects[2].x = gradient->secondary.x - MCsizewidth / 2;
	rects[2].y = gradient->secondary.y - MCsizewidth / 2;
}

MCRectangle MCGradientEditTool::drawrect()
{
    MCRectangle drect = {0,0,0,0};
	MCGradientFill *gradient = getgradient();
	if (gradient == NULL)
    {
        return drect;
	}

	MCRectangle rects[3];
	gradient_rects(gradient, rects);
	drect = MCU_union_rect(rects[0], rects[1]);
	return MCU_union_rect(drect, rects[2]);
}

MCPolygonEditTool::MCPolygonEditTool(MCGraphic *p_graphic) :
    graphic(p_graphic),
    m_polygon_edit_point(kInvalidEditPoint),
    m_path_start_point(0),
    xoffset(0),
    yoffset(0)
{
    ;
}

MCEditMode MCPolygonEditTool::type()
{
	return kMCEditModePolygon;
}

uint4 MCPolygonEditTool::handle_under_point(int2 x, int2 y)
{
	uint4 npts = graphic->getnumpoints();

    MCAutoArray<MCRectangle> t_rects;
    if (!t_rects . New(npts))
        return -1;
    
	point_rects(t_rects . Ptr());

	for (uint4 i=0; i<npts; i++)
		if (MCU_point_in_rect(t_rects[i], x, y))
			return i;

	return -1;
}

bool MCPolygonEditTool::mdown(int2 x, int2 y, uint2 which)
{
	uint4 npts = graphic->getnumpoints();
	MCPoint *pts = graphic->getpoints();

    MCAutoArray<MCRectangle> t_rects;
    if (!t_rects . New(npts))
        return false;

	point_rects(t_rects . Ptr());

	m_path_start_point = kInvalidEditPoint;

	uint4 i = 0;

	// find point under x, y
	// if point is start of path, continue loop until end of path
	// check if last point in current path is same as first point

	for (; i < npts; i++)
	{
		if (MCU_point_in_rect(t_rects[i], x, y))
		{
			m_polygon_edit_point = i;
			xoffset = x - pts[i].x;
			yoffset = y - pts[i].y;
			if (i == 0 ||  t_rects[i - 1].x == MININT2)
			{
				for (; i < npts && pts[i].x != MININT2; i++);
				if (pts[i - 1].x == pts[m_polygon_edit_point].x && pts[i - 1].y == pts[m_polygon_edit_point].y)
				{
					m_path_start_point = m_polygon_edit_point;
					m_polygon_edit_point = i - 1;
				}
			}
			break;
		}
	}
	return (m_polygon_edit_point != kInvalidEditPoint);
}

bool MCPolygonEditTool::mfocus(int2 x, int2 y)
{
	if (m_polygon_edit_point == kInvalidEditPoint)
	{
		bool t_focus = false;
		int t_npts;
		t_npts = graphic->getnumpoints();

		if (t_npts > 0)
		{
            MCAutoArray<MCRectangle> t_rects;
            if (!t_rects . New(t_npts))
                return false;
            
			point_rects(t_rects . Ptr());
			for (int i=0; i<t_npts; i++)
			{
				if (MCU_point_in_rect(t_rects[i], x, y))
				{
					t_focus = true;
					break;
				}
			}
		}
		return t_focus;
	}

	bool closed = (m_path_start_point != kInvalidEditPoint);

	// OXT-Beyond: a script can give the graphic other points meanwhile. When
	//   there is none any more in the place of the one that is dragged, that is
	//   the end of it.
	uint4 npts = graphic->getnumpoints();
	MCPoint *pts = graphic->getpoints();
	if (m_polygon_edit_point >= npts || pts[m_polygon_edit_point].x == MININT2 ||
	    (closed && (m_path_start_point >= npts || pts[m_path_start_point].x == MININT2)))
	{
		m_polygon_edit_point = kInvalidEditPoint;
		return false;
	}

	graphic->setpoint(m_polygon_edit_point, x - xoffset, y - yoffset, !closed);
	if (closed)
		graphic->setpoint(m_path_start_point, x - xoffset, y - yoffset, true);

	return true;
}

bool MCPolygonEditTool::mup(int2 x, int2 y, uint2 which)
{
	if (m_polygon_edit_point != kInvalidEditPoint)
	{
		m_polygon_edit_point = kInvalidEditPoint;
		return true;
	}
	else
		return false;
}

void MCPolygonEditTool::drawhandles(MCDC *dc)
{
	uint4 npts = graphic->getnumpoints();

	if (npts > 0)
	{
        MCAutoArray<MCRectangle> t_rects;
        if (!t_rects . New(npts))
            return;
        
		point_rects(t_rects . Ptr());
        
		dc -> setopacity(255);
		dc -> setfunction(GXcopy);

		dc->setfillstyle(FillSolid, nil, 0, 0);
		dc->setlineatts(1, LineSolid, CapButt, JoinBevel);
		dc -> setquality(graphic->getflag(F_G_ANTI_ALIASED) ? QUALITY_SMOOTH : QUALITY_DEFAULT);
		
		dc->setforeground(MCInterfaceSystemColorSettings() . selection_handle_color);

		for (uint4 i=0; i<npts; i++)
		{
			if (t_rects[i].x != MININT2)
				dc->fillarc(t_rects[i], 0, 360);
		}
		dc->setquality(QUALITY_DEFAULT);
	}
}

void MCPolygonEditTool::point_rects(MCRectangle *rects)
{
	uint4 npts = graphic->getnumpoints();
	MCPoint *pts = graphic->getpoints();

	for (uint4 i=0; i<npts; i++)
	{
		if (pts[i].x == MININT2)
		{
			rects[i].x = MININT2;
			rects[i].width = rects[i].height = 0;
		}
		else
		{
			rects[i].width = rects[i].height = MCsizewidth;
			rects[i].x = pts[i].x - MCsizewidth / 2;
			rects[i].y = pts[i].y - MCsizewidth / 2;
		}
	}
}

MCRectangle MCPolygonEditTool::drawrect()
{
	uint4 npts = graphic->getnumpoints();

	MCRectangle drect = {0,0,0,0};

    MCAutoArray<MCRectangle> t_rects;
    if (!t_rects . New(npts))
        return drect;
    
    point_rects(t_rects . Ptr());
    
	for (uint4 i = 0; i < npts; i++)
	{
		drect = MCU_union_rect(drect, t_rects[i]);
	}
	return drect;
}
