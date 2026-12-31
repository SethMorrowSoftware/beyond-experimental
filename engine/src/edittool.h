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

#ifndef EDITTOOL_H
#define EDITTOOL_H

#include "typedefs.h"

enum OXTEditMode
{
	kOXTEditModeNone,
	kOXTEditModeFillGradient,
	kOXTEditModeStrokeGradient,
	kOXTEditModePolygon,
};

class OXTGraphic;

class OXTEditTool
{
public:
	virtual ~OXTEditTool(void) {};
	virtual bool mdown(int2 x, int2 y, uint2 which) = 0;
	virtual bool mfocus(int2 x, int2 y) = 0;
	virtual bool mup(int2 x, int2 y, uint2 which) = 0;
	virtual void drawhandles(OXTDC *dc) = 0;
	virtual uint4 handle_under_point(int2 x, int2 y) = 0;
	virtual OXTRectangle drawrect() = 0;
	virtual OXTEditMode type() = 0;
};

class OXTGradientEditTool : public OXTEditTool
{
public:
	bool mdown(int2 x, int2 y, uint2 which);
	bool mfocus(int2 x, int2 y);
	bool mup(int2 x, int2 y, uint2 which);
	void drawhandles(OXTDC *dc);
	uint4 handle_under_point(int2 x, int2 y);
	OXTRectangle drawrect();
	OXTEditMode type();

	OXTGradientEditTool(OXTGraphic *p_graphic, OXTEditMode p_mode);
private:
	OXTEditMode mode;
	OXTGraphic *graphic;
	uint4 m_gradient_edit_point;
	int4 xoffset, yoffset;

	// OXT-Beyond: where the gradient's "to" and "via" were when the mouse went
	// down on "to", or when the shift key was last held
	OXTPoint m_old_primary, m_old_secondary;

	// OXT-Beyond: asked of the graphic each time, as a script can give it
	// another gradient, or none, while its handles are shown and dragged
	OXTGradientFill *getgradient();

	void gradient_rects(const OXTGradientFill *gradient, OXTRectangle *rects);
};

class OXTPolygonEditTool : public OXTEditTool
{
public:
	bool mdown(int2 x, int2 y, uint2 which);
	bool mfocus(int2 x, int2 y);
	bool mup(int2 x, int2 y, uint2 which);
	void drawhandles(OXTDC *dc);
	uint4 handle_under_point(int2 x, int2 y);
	OXTRectangle drawrect();
	OXTEditMode type();

	OXTPolygonEditTool(OXTGraphic *p_graphic);
private:
	OXTGraphic *graphic;
	uint4 m_polygon_edit_point;
	uint4 m_path_start_point;
	int4 xoffset, yoffset;

	void point_rects(OXTRectangle *rects);
};

#endif

