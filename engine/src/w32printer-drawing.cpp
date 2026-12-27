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

// What a card draws, on a printer of Windows: lines, shapes, text and pictures, drawn
// with GDI.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "image.h"
#include "imagelist.h"
#include "util.h"
#include "region.h"
#include "graphics_util.h"
#include "font.h"

#include "w32dc.h"
#include "w32printer-drawing.h"

///////////////////////////////////////////////////////////////////////////////

extern bool MCGImageSplitHBITMAPWithMask(HDC p_dc, MCGImageRef p_image, HBITMAP &r_bitmap, HBITMAP &r_mask);
extern bool create_temporary_dib(HDC p_dc, uint4 p_width, uint4 p_height, HBITMAP& r_bitmap, void*& r_bits);

///////////////////////////////////////////////////////////////////////////////

MCGDIMetaContext::MCGDIMetaContext(const MCRectangle& p_page)
	: MCMetaContext(p_page)
{
}

MCGDIMetaContext::~MCGDIMetaContext(void)
{
}

void MCGDIMetaContext::render(HDC p_dc, const MCPrinterRectangle& p_src_rect, const MCPrinterRectangle& p_dst_rect)
{
	m_dc = p_dc;

	int32_t t_dpi_x, t_dpi_y;
	t_dpi_x = GetDeviceCaps(m_dc, LOGPIXELSX);
	t_dpi_y = GetDeviceCaps(m_dc, LOGPIXELSY);

	int32_t t_origin_x, t_origin_y;
	t_origin_x = GetDeviceCaps(m_dc, PHYSICALOFFSETX);
	t_origin_y = GetDeviceCaps(m_dc, PHYSICALOFFSETY);

	int32_t t_width, t_height;
	t_width = GetDeviceCaps(m_dc, PHYSICALWIDTH);
	t_height = GetDeviceCaps(m_dc, PHYSICALHEIGHT);

	int32_t t_device_left, t_device_top, t_device_right, t_device_bottom;
	t_device_left = (int32_t)floor(p_dst_rect . left * t_dpi_x / 72.0) - t_origin_x;
	t_device_top = (int32_t)floor(p_dst_rect . top * t_dpi_y / 72.0) - t_origin_y;
	t_device_right = (int32_t)floor(p_dst_rect . right * t_dpi_x / 72.0) - t_origin_x;
	t_device_bottom = (int32_t)floor(p_dst_rect . bottom * t_dpi_y / 72.0) - t_origin_y;

	int32_t t_logical_left, t_logical_top, t_logical_right, t_logical_bottom;
	t_logical_left = (int32_t)floor(p_src_rect . left);
	t_logical_top = (int32_t)floor(p_src_rect . top);
	t_logical_right = (int32_t)floor(p_src_rect . right);
	t_logical_bottom = (int32_t)floor(p_src_rect . bottom);

	SetMapMode(m_dc, MM_ANISOTROPIC);
	SetTextAlign(m_dc, TA_LEFT | TA_BASELINE);
	SetWindowOrgEx(m_dc, t_logical_left, t_logical_top, NULL);
	SetWindowExtEx(m_dc, t_logical_right - t_logical_left, t_logical_bottom - t_logical_top, NULL);
	SetViewportOrgEx(m_dc, t_device_left, t_device_top, NULL);
	SetViewportExtEx(m_dc, t_device_right - t_device_left, t_device_bottom - t_device_top, NULL);

	execute();
}

static inline DWORD colour_to_pixel(const MCColor& p_colour)
{
	return RGB(p_colour . red >> 8, p_colour . green >> 8, p_colour . blue >> 8);
}

extern void gdi_do_arc(HDC p_dc, HDC p_mask_dc, bool p_fill, int4 p_left, int4 p_top, int4 p_right, int4 p_bottom, int4 p_start, int4 p_end);

static void resolve_dashes(int2 p_offset, uint1* p_data, uint4 p_length, DWORD*& r_out_data, uint4& r_out_length)
{
	bool t_on;
	t_on = true;

	uint2 t_start;
	t_start = 0;
	
	r_out_data = new (nothrow) DWORD[p_length + 2];

	while(p_offset >= p_data[t_start])
	{
		p_offset -= p_data[t_start++];
		t_start %= p_length;
		t_on = !t_on;
	}

	uint2 t_current;
	t_current = 0;

	r_out_length = p_length;

	if (!t_on)
	{
		r_out_data[t_current++] = 0;
		r_out_length += 1;
	}

	r_out_data[t_current++] = p_data[t_start++] - p_offset;

	for(uint4 t_index = 1; t_index < p_length; ++t_index)
	{
		r_out_data[t_current++] = p_data[t_start++];
		t_start %= p_length;
	}

	if (p_offset != 0)
	{
		r_out_data[t_current++] = p_offset;
		r_out_length++;
	}
}

bool MCGDIMetaContext::candomark(MCMark *mark)
{
	// printing transformed images does not seem to work reliably
	if (mark -> type == MARK_TYPE_IMAGE && mark -> image . descriptor . has_transform)
	{
		// we can handle scaled images through StretchBlt, only return false here
		// if the transform includes rotation
		MCGAffineTransform t_transform = mark -> image . descriptor . transform;
		if (t_transform.b != 0 || t_transform.c != 0)
			return false;
	}
	// Group marks are only generated precisely when the (most feable)
	// system context cannot render it.
	return mark -> type != MARK_TYPE_GROUP;
}

inline MCRectangle MCGDIInsetRectangle(const MCRectangle &p_rect, uint32_t p_inset)
{
	/* TODO - fix half pixels lost when insetting by odd integers */
	return MCRectangleMake(p_rect.x + p_inset / 2,
		p_rect.y + p_inset / 2,
		MCMax(0, (int32_t)p_rect.width - p_inset),
		MCMax(0, (int32_t)p_rect.height - p_inset));
}


// OXT-Beyond: the text of a mark is printed in units this many times smaller
// than those of everything else. GDI takes a whole number of them for the width
// of a font.
#define TEXT_SCALE 16

// OXT-Beyond: the font to print a text in, that is as wide as the layout has
// measured it. DirectWrite, which measures all text and draws it on the screen,
// takes the textSize for the size of the letters. The font that the screen has
// a handle of (w32flst.cpp) is made for the height of a line, which is another
// size, and text that was printed in it was up to 13% too large or 16% too small:
// the pieces of a line ran into each other or stood apart. Only a stack whose
// formatForPrinting is true had it printed at the right size, in whole points,
// and has it so still (p_scale 1).
static HFONT MCGDICreateTextFont(MCFontStruct *p_font, int p_scale)
{
	LOGFONTW t_logfont;
	if (GetObjectW((HFONT)p_font -> fid, sizeof(LOGFONTW), &t_logfont) == 0)
		return nil;

	t_logfont . lfHeight = -(int32_t)p_font -> size * p_scale;
	return CreateFontIndirectW(&t_logfont);
}

// OXT-Beyond: the font, made from the one selected into p_dc, that draws the
//   text at the width the layout measured it at, for a face whose width
//   a LOGFONT cannot hold (MCGFontGetPlatformFaceStretch): GDI knows a
//   condensed or expanded face only by its family, and draws the family's
//   normal width. nil for every other font, and whenever the widths cannot be
//   found or already agree.
static HFONT MCGDIFontAtMeasuredWidth(HDC p_dc, MCFontRef p_font, int p_scale, MCStringRef p_text, const unichar_t *p_chars, uindex_t p_char_count)
{
	if (MCGFontGetPlatformFaceStretch(MCFontGetFontStruct(p_font) -> fid) == 5)
		return nil;

	MCGFloat t_measured;
	t_measured = MCFontMeasureTextFloat(p_font, p_text, MCGAffineTransformMakeIdentity()) * p_scale;

	SIZE t_extent;
	TEXTMETRICW t_metrics;
	LOGFONTW t_logfont;
	if (!GetTextExtentPoint32W(p_dc, p_chars, p_char_count, &t_extent) || t_extent . cx <= 0 || t_measured <= 0 ||
		!GetTextMetricsW(p_dc, &t_metrics) || t_metrics . tmAveCharWidth <= 0 ||
		GetObjectW(GetCurrentObject(p_dc, OBJ_FONT), sizeof(LOGFONTW), &t_logfont) == 0)
		return nil;

	int32_t t_width;
	t_width = (int32_t)(t_metrics . tmAveCharWidth * t_measured / t_extent . cx + 0.5);
	if (t_width < 1 || t_width == t_metrics . tmAveCharWidth)
		return nil;

	t_logfont . lfWidth = t_width;
	return CreateFontIndirectW(&t_logfont);
}

static void MCGDIDrawText(HDC p_dc, MCMark *p_mark)
{
	MCFontStruct *f;
	f = MCFontGetFontStruct(p_mark -> text . font);

	MCAutoStringRef t_text;
	if (p_mark -> text . unicode_override)
		/* UNCHECKED */ MCStringCreateWithChars((const unichar_t *)p_mark -> text . data, p_mark -> text . length, &t_text);
	else
		/* UNCHECKED */ MCStringCreateWithNativeChars((const char_t *)p_mark -> text . data, p_mark -> text . length, &t_text);

	int t_scale;
	t_scale = f -> printer ? 1 : TEXT_SCALE;

	MCAutoStringRefAsWString t_chars;
	HFONT t_font;
	t_font = MCGDICreateTextFont(f, t_scale);
	if (t_font == nil || *t_text == nil || !t_chars . Lock(*t_text))
	{
		if (t_font != nil)
			DeleteObject(t_font);
		return;
	}

	POINT t_origin;
	SIZE t_extent;
	GetWindowOrgEx(p_dc, &t_origin);
	GetWindowExtEx(p_dc, &t_extent);
	SetWindowOrgEx(p_dc, t_origin . x * t_scale, t_origin . y * t_scale, NULL);
	SetWindowExtEx(p_dc, t_extent . cx * t_scale, t_extent . cy * t_scale, NULL);

	HGDIOBJ t_old_font;
	t_old_font = SelectObject(p_dc, t_font);

	HFONT t_width_font;
	t_width_font = MCGDIFontAtMeasuredWidth(p_dc, p_mark -> text . font, t_scale, *t_text, *t_chars, t_chars . Size());
	if (t_width_font != nil)
		SelectObject(p_dc, t_width_font);

	int t_x, t_y;
	t_x = p_mark -> text . position . x * t_scale;
	t_y = p_mark -> text . position . y * t_scale;

	// The characters of a font of symbols go by their numbers in the font, and
	// GDI gets there from the bytes only.
	if (!p_mark -> text . unicode_override && GetTextCharset(p_dc) == SYMBOL_CHARSET)
		TextOutA(p_dc, t_x, t_y, (LPCSTR)p_mark -> text . data, p_mark -> text . length);
	else
		ExtTextOutW(p_dc, t_x, t_y, p_mark -> text . right_to_left ? ETO_RTLREADING : 0, NULL, *t_chars, t_chars . Size(), NULL);

	SelectObject(p_dc, t_old_font);
	DeleteObject(t_font);
	if (t_width_font != nil)
		DeleteObject(t_width_font);

	SetWindowOrgEx(p_dc, t_origin . x, t_origin . y, NULL);
	SetWindowExtEx(p_dc, t_extent . cx, t_extent . cy, NULL);
}

void MCGDIMetaContext::domark(MCMark *p_mark)
{
	HDC t_dc;
	HGDIOBJ t_old_pen = NULL;
	HGDIOBJ t_old_brush = NULL;
	
	t_dc = m_dc;

	RECT t_clip;
	t_clip . left = p_mark -> clip . x;
	t_clip . top = p_mark -> clip . y;
	t_clip . right = p_mark -> clip . x + p_mark -> clip . width;
	t_clip . bottom = p_mark -> clip . y + p_mark -> clip . height;
	LPtoDP(m_dc, (POINT *)&t_clip, 2);
	HRGN t_clip_rgn;
	t_clip_rgn = CreateRectRgnIndirect(&t_clip);
	SelectClipRgn(m_dc, t_clip_rgn);
	DeleteObject(t_clip_rgn);

	bool t_is_geometric_mark;
	t_is_geometric_mark = (p_mark -> type != MARK_TYPE_TEXT && p_mark -> type != MARK_TYPE_IMAGE && p_mark -> type != MARK_TYPE_IMAGE);

	bool t_is_pattern_fill, t_is_stroke;
	t_is_pattern_fill = false;
	t_is_stroke = false;
	
    // MM-2014-04-23: [[ Bug 11884 ]] If possible, we should let GDI handle insetting, using the PS_INSIDEFRAME pen type.
    //  This only works for stroking solid lines, so for fills and dashed strokes, inset ourselves.
	bool t_should_inset;
	t_should_inset = false;
	
	if (p_mark -> stroke != NULL)
	{
		uint4 t_style;
		uint4 t_width;
		LOGBRUSH t_brush;

		if (p_mark -> stroke -> width == 0)
		{
			t_style = PS_JOIN_MITER | PS_ENDCAP_FLAT | PS_GEOMETRIC | PS_INSIDEFRAME;
			t_width = 1;
		}
		else
		{
			t_style = PS_GEOMETRIC;
			
			// MW-2012-02-28: [[ Bug 9997 ]] Map the internal join style to GDI flags. Previously
			//   this wasn't being done causing incorrect line styles when printing.
			switch(p_mark -> stroke -> join)
			{
			case JoinRound:
				t_style |= PS_JOIN_ROUND;
				break;
			case JoinMiter:
				t_style |= PS_JOIN_MITER;
				break;
			case JoinBevel:
				t_style |= PS_JOIN_BEVEL;
				break;
			}

			switch(p_mark -> stroke -> cap)
			{
			case CapButt:
				t_style |= PS_ENDCAP_FLAT;
				break;
			case CapRound:
				t_style |= PS_ENDCAP_ROUND;
				break;
			case CapProjecting:
				t_style |= PS_ENDCAP_SQUARE;
				break;
			}

			t_width = p_mark -> stroke -> width;

            // MM-2014-04-23: [[ Bug 11884 ]] If we want to inset this mark, use the PS_INSIDEFRAME pen type.
			uint2 t_inset;
			switch(p_mark -> type)
			{
				case MARK_TYPE_RECTANGLE:
					t_inset = p_mark -> rectangle . inset;
					break;
				case MARK_TYPE_ROUND_RECTANGLE:
					t_inset = p_mark -> round_rectangle . inset;
					break;
				case MARK_TYPE_ARC:
					t_inset = p_mark -> arc . inset;
					break;
				default:
					t_inset = 0;
					break;
			}
			if (t_width < 2 || t_inset > 0)
				t_style |= PS_INSIDEFRAME;
		}

		if (p_mark -> fill -> style == FillSolid || !t_is_geometric_mark)
		{
			t_brush . lbStyle = BS_SOLID;
			t_brush . lbHatch = 0;
		}
		else if (p_mark -> fill -> style == FillTiled)
		{
			t_is_pattern_fill = true;
			t_is_stroke = true;

			t_brush . lbStyle = BS_SOLID;
			t_brush . lbHatch = 0;
		}
		else
		{
			static HBITMAP s_stipple = NULL;
			static uint4 s_stipple_data[8] =
			{
			   0xAAAAAAAA, 0x55555555, 0xAAAAAAAA,
			   0x55555555, 0xAAAAAAAA, 0x55555555,
			   0xAAAAAAAA, 0x55555555
			};
			if (s_stipple == NULL)
				s_stipple = CreateBitmap(32, 8, 1, 1, s_stipple_data);

			t_brush . lbStyle = BS_PATTERN;
			t_brush . lbHatch = (LONG)s_stipple;
		}

		DWORD *t_dashes;
		t_dashes = NULL;

		uint4 t_dash_length;
		t_dash_length = 0;

		if (p_mark -> stroke -> dash . length != 0)
		{
			t_style |= PS_USERSTYLE;
			
			resolve_dashes(p_mark -> stroke -> dash . offset, p_mark -> stroke -> dash . data, p_mark -> stroke -> dash . length, t_dashes, t_dash_length);

            // MM-2014-04-23: [[ Bug 11884 ]] For dashed lines, we can't use the PS_INSIDEFRAME, so we must inset ourselves.
			t_should_inset = true;
		}

		t_brush . lbColor = colour_to_pixel(p_mark -> fill -> colour);
		t_old_pen = SelectObject(t_dc, ExtCreatePen(t_style, t_width, &t_brush, t_dash_length, t_dashes));
		SelectObject(t_dc, GetStockObject(NULL_BRUSH));

		if (t_dashes != NULL)
			delete t_dashes;
	}
	else if (p_mark -> fill != NULL)
	{
		LOGBRUSH t_brush;
		if (p_mark -> fill -> style == FillSolid || !t_is_geometric_mark)
		{
			t_brush . lbStyle = BS_SOLID;
			t_brush . lbHatch = 0;
		}
		else if (p_mark -> fill -> style == FillTiled)
		{
			t_is_pattern_fill = true;

			t_brush . lbStyle = BS_SOLID;
			t_brush . lbHatch = 0;
		}
		else
		{
			static HBITMAP s_stipple = NULL;
			static uint4 s_stipple_data[8] =
			{
			   0xAAAAAAAA, 0x55555555, 0xAAAAAAAA,
			   0x55555555, 0xAAAAAAAA, 0x55555555,
			   0xAAAAAAAA, 0x55555555
			};
			if (s_stipple == NULL)
				s_stipple = CreateBitmap(32, 8, 1, 1, s_stipple_data);

			t_brush . lbStyle = BS_PATTERN;
			t_brush . lbHatch = (LONG)s_stipple;

			if (p_mark -> fill -> style == FillStippled)
			{
				SetTextColor(t_dc, colour_to_pixel(p_mark -> fill -> colour));
				SetBkColor(t_dc, 0x808080);
			}
			else if (p_mark -> fill -> style == FillOpaqueStippled)
			{
				SetTextColor(t_dc, colour_to_pixel(p_mark -> fill -> colour));
				SetBkColor(t_dc, 0x000000);
			}
		}

		t_brush . lbColor = colour_to_pixel(p_mark -> fill -> colour);
		t_old_brush = SelectObject(t_dc, CreateBrushIndirect(&t_brush));

		POINT t_origin;
		t_origin.x = p_mark->fill->origin.x;
		t_origin.y = p_mark->fill->origin.y;
		LPtoDP(t_dc, &t_origin, 1);

		SetBrushOrgEx(t_dc, t_origin.x, t_origin.y, NULL);
		SelectObject(t_dc, GetStockObject(NULL_PEN));
		
        // MM-2014-04-23: [[ Bug 11884 ]] For fills, we can't use the PS_INSIDEFRAME, so we must inset ourselves.
		t_should_inset = true;
	}
	else
	{
		SelectObject(t_dc, GetStockObject(NULL_PEN));
		SelectObject(t_dc, GetStockObject(NULL_BRUSH));
		
        // MM-2014-04-23: [[ Bug 11884 ]] For fills, we can't use the PS_INSIDEFRAME, so we must inset ourselves.
		t_should_inset = true;
	}

	if (t_is_pattern_fill)
		BeginPath(t_dc);

	switch(p_mark -> type)
	{
		case MARK_TYPE_LINE:
			MoveToEx(t_dc, p_mark -> line . start . x, p_mark -> line . start . y, NULL);
			LineTo(t_dc, p_mark -> line . end . x, p_mark -> line . end . y);
		break;

		case MARK_TYPE_POLYGON:
		{
			POINT *t_points;
			t_points = new (nothrow) POINT[p_mark -> polygon . count];
			if (t_points == NULL)
				break;

			for(uint4 t_vertex = 0; t_vertex < p_mark -> polygon . count; ++t_vertex)
			{
				t_points[t_vertex] . x = p_mark -> polygon . vertices[t_vertex] . x;
				t_points[t_vertex] . y = p_mark -> polygon . vertices[t_vertex] . y;
			}
					
			if (p_mark -> stroke != NULL)
				Polyline(t_dc, t_points, p_mark -> polygon . count);
			else
				Polygon(t_dc, t_points, p_mark -> polygon . count);

			delete t_points;
		}
		break;

		case MARK_TYPE_TEXT:
			SetTextColor(t_dc, colour_to_pixel(p_mark -> fill -> colour));
			if (p_mark -> text . background != NULL)
			{
				SetBkColor(t_dc, colour_to_pixel(p_mark -> text . background -> colour));
				SetBkMode(t_dc, OPAQUE);
			}
			else
				SetBkMode(t_dc, TRANSPARENT);
			MCGDIDrawText(t_dc, p_mark);
		break;

		case MARK_TYPE_RECTANGLE:
		{
			if (t_should_inset)
				p_mark->rectangle.bounds = MCGDIInsetRectangle(p_mark->rectangle.bounds, p_mark->rectangle.inset);
			
			Rectangle(t_dc, p_mark -> rectangle . bounds . x, p_mark -> rectangle . bounds . y,
											p_mark -> rectangle . bounds . x + p_mark -> rectangle . bounds . width,
											p_mark -> rectangle . bounds . y + p_mark -> rectangle . bounds . height);
		}
		break;

		case MARK_TYPE_ROUND_RECTANGLE:
		{
			if (t_should_inset)
				p_mark->round_rectangle.bounds = MCGDIInsetRectangle(p_mark->round_rectangle.bounds, p_mark->round_rectangle.inset);
			
			RoundRect(t_dc, p_mark -> round_rectangle . bounds . x, p_mark -> round_rectangle . bounds . y,
											p_mark -> round_rectangle . bounds . x + p_mark -> round_rectangle . bounds . width,
											p_mark -> round_rectangle . bounds . y + p_mark -> round_rectangle . bounds . height, p_mark -> round_rectangle . radius,
											p_mark -> round_rectangle . radius);
		}
		break;

		case MARK_TYPE_ARC:
			if (t_should_inset)
				p_mark->arc.bounds = MCGDIInsetRectangle(p_mark->arc.bounds, p_mark->arc.inset);
			
			gdi_do_arc(t_dc, NULL, p_mark -> stroke == NULL, p_mark -> arc . bounds . x, p_mark -> arc . bounds . y, p_mark -> arc . bounds . x + p_mark -> arc . bounds . width, p_mark -> arc . bounds . y + p_mark -> arc . bounds . height, p_mark -> arc . start, p_mark -> arc . start + p_mark -> arc . angle);
			if (p_mark -> stroke != NULL)
			{
				if (p_mark -> arc . complete)
				{
					int2 cx = p_mark -> arc . bounds . x + (p_mark -> arc . bounds . width >> 1);
					int2 cy = p_mark -> arc . bounds . y + (p_mark -> arc . bounds . height >> 1);
					real8 torad = M_PI * 2.0 / 360.0;
					real8 tw = (real8)p_mark -> arc . bounds . width;
					real8 th = (real8)p_mark -> arc . bounds . height;
					real8 sa = (real8)p_mark -> arc . start * torad;
					
					int2 dx = cx + (int2)(cos(sa) * tw / 2.0);
					int2 dy = cy - (int2)(sin(sa) * th / 2.0);
					MoveToEx(t_dc, dx, dy, NULL);
					LineTo(t_dc, cx, cy);

					sa = (real8)(p_mark -> arc . start + p_mark -> arc . angle) * torad;
					dx = cx + (int2)(cos(sa) * tw / 2.0);
					dy = cy - (int2)(sin(sa) * th / 2.0);
					LineTo(t_dc, dx, dy);
				}
			}
		break;

		case MARK_TYPE_IMAGE:
		{
			// OXT-Beyond: has a DC in no-UI mode too (w32dc.h)
			HDC t_src_dc;
			t_src_dc = MCWin32GetScreenSourceDC();

			// Work out source/dst sizes and decompressed bitmap
			HBITMAP t_src_bitmap = nil;
			HBITMAP t_src_mask = nil;
			uint32_t t_src_width, t_src_height, t_dst_width, t_dst_height;

			int32_t t_src_x = p_mark->image.dx - p_mark->image.sx;
			int32_t t_src_y = p_mark->image.dy - p_mark->image.sy;

			DWORD t_err;
			if (p_mark->image.descriptor.image != nil)
			{
				/* UNCHECKED */ MCGImageSplitHBITMAPWithMask(t_src_dc, p_mark->image.descriptor.image, t_src_bitmap, t_src_mask);
				t_src_width = MCGImageGetWidth(p_mark->image.descriptor.image);
				t_src_height = MCGImageGetHeight(p_mark->image.descriptor.image);
			}

			if (!p_mark->image.descriptor.has_transform)
			{
				t_dst_width = t_src_width;
				t_dst_height = t_src_height;
			}
			else
			{
				// here, we only handle scaling transforms
				MCGAffineTransform t_transform = p_mark->image.descriptor.transform;

				MCGPoint t_topleft = MCGPointApplyAffineTransform(MCGPointMake(t_src_x, t_src_y), t_transform);
				MCGPoint t_bottomright = MCGPointApplyAffineTransform(MCGPointMake(t_src_x + t_src_width, t_src_y + t_src_height), t_transform);

				t_dst_width = t_bottomright.x - t_topleft.x;
				t_dst_height = t_bottomright.y - t_topleft.y;
			}

			// Pass JPEG data straight through to the printer, if it supports such data.
			bool t_handled;
			t_handled = false;
			if (p_mark -> image . descriptor . data_type == kMCImageDataJPEG)
			{
				DWORD t_test;
				t_test = CHECKJPEGFORMAT;
				if (ExtEscape(t_dc, QUERYESCSUPPORT, sizeof(t_test), (LPCSTR)&t_test, 0, 0) > 0 &&
					ExtEscape(t_dc, CHECKJPEGFORMAT, p_mark -> image . descriptor . data_size, (LPCSTR)p_mark -> image . descriptor . data_bits, sizeof(t_test), (LPSTR)&t_test) > 0 &&
					t_test == 1)
				{
					BITMAPINFO t_bitmap;
					memset(&t_bitmap, 0, sizeof(t_bitmap));
					t_bitmap . bmiHeader . biSize = sizeof(BITMAPINFOHEADER);
					t_bitmap . bmiHeader . biWidth = t_src_width;
					t_bitmap . bmiHeader . biHeight = -(signed)t_src_height; // top-down image
					t_bitmap . bmiHeader . biPlanes = 1;
					t_bitmap . bmiHeader . biBitCount = 0;
					t_bitmap . bmiHeader . biCompression = BI_JPEG;
					t_bitmap . bmiHeader . biSizeImage = p_mark -> image . descriptor . data_size;

					if (StretchDIBits(t_dc,
							t_src_x, t_src_y, t_dst_width, t_dst_height,
							0, 0, t_src_width, t_src_height,
							p_mark -> image . descriptor . data_bits,
							&t_bitmap,
							DIB_RGB_COLORS,
							SRCCOPY) != GDI_ERROR)
						t_handled = true;
				}
			}
			
			if (!t_handled)
			{
				HGDIOBJ t_old_bitmap;
				t_old_bitmap = SelectObject(t_src_dc, t_src_bitmap);
				StretchBlt(t_dc, t_src_x, t_src_y, t_dst_width, t_dst_height,
							t_src_dc, 0, 0, t_src_width, t_src_height,
							SRCCOPY);
				SelectObject(t_src_dc, t_old_bitmap);
			}

			if (t_src_bitmap != nil)
				DeleteObject(t_src_bitmap);
			if (t_src_mask != nil)
				DeleteObject(t_src_mask);
			RestoreDC(t_dc, -1);
			SetGraphicsMode(t_dc, GM_COMPATIBLE);
		}
		break;
	}

	if (t_is_pattern_fill)
	{
		// Set the clip path to the area we want to fill
		EndPath(t_dc);
		if (t_is_stroke)
			WidenPath(t_dc);
		SelectClipPath(t_dc, RGN_AND);

		// Compute the region we need to tile
		RECT t_clip;
		GetClipBox(t_dc, &t_clip);

		MCGImageRef t_image;
		MCGAffineTransform t_transform;

		// IM-2014-05-13: [[ HiResPatterns ]] Update pattern access to use lock function
		if (MCPatternLockForContextTransform(p_mark->fill->pattern, MCGAffineTransformMakeIdentity(), t_image, t_transform))
		{
			MCGRectangle t_src_rect;
			t_src_rect = MCGRectangleMake(0, 0,
				MCGImageGetWidth(t_image), MCGImageGetHeight(t_image));

			MCGRectangle t_dst_rect;
			t_dst_rect = MCGRectangleApplyAffineTransform(t_src_rect, t_transform);

			// Now create a suitable pattern by tiling out the selected pattern to be
			// at least 32x32

			int32_t t_x_tiles, t_y_tiles;
			t_x_tiles = ceilf(32.0 / t_dst_rect.size.width);
			t_y_tiles = ceilf(32.0 / t_dst_rect.size.height);

			int32_t t_width, t_height;
			t_width = ceilf(t_x_tiles * t_dst_rect.size.width);
			t_height = ceilf(t_y_tiles * t_dst_rect.size.height);

			HDC t_src_dc;
			t_src_dc = CreateCompatibleDC(m_dc);

			// draw the pattern image into a bitmap
			HBITMAP t_pattern = nil;
			void *t_bits = nil;
			/* UNCHECKED */ create_temporary_dib(t_src_dc, t_width, t_height, t_pattern, t_bits);
			MCGContextRef t_context = nil;
			/* UNCHECKED */ MCGContextCreateWithPixels(t_width, t_height, t_width * sizeof(uint32_t), t_bits, true, t_context);

			// IM-2013-08-14: [[ ResIndependence ]] Apply pattern scale factor
			// MM-2014-01-27: [[ UpdateImageFilters ]] Updated to use new libgraphics image filter types (was nearest).
			MCGContextSetFillPattern(t_context, t_image, t_transform, kMCGImageFilterNone);
			MCGContextAddRectangle(t_context, MCGRectangleMake(0, 0, t_width, t_height));
			MCGContextFill(t_context);

			MCGContextRelease(t_context);

			MCPatternUnlock(p_mark->fill->pattern, t_image);


			// Finally adjust the starting position based on origin, and tile the clip.
			int32_t x, y;
			x = p_mark -> fill -> origin . x;
			y = p_mark -> fill -> origin . y;
			while(x > t_clip . left)
				x -= t_width;
			while(x + t_width < t_clip . left)
				x += t_width;
			while(y > t_clip . top)
				y -= t_height;
			while(y + t_height < t_clip . top)
				y += t_height;

			SelectObject(t_src_dc, t_pattern);
			for(; y < t_clip . bottom; y += t_height)
				for(int32_t tx = x; tx < t_clip . right; tx += t_width)
					BitBlt(m_dc, tx, y, t_width, t_height, t_src_dc, 0, 0, SRCCOPY);

			if (t_pattern != nil)
				DeleteObject(t_pattern);
			if (t_src_dc != nil)
				DeleteDC(t_src_dc);
		}
	}

	if (t_old_pen != NULL)
		DeleteObject(SelectObject(t_dc, t_old_pen));

	if (t_old_brush != NULL)
		DeleteObject(SelectObject(t_dc, t_old_brush));

	SelectClipRgn(t_dc, NULL);
}

#define SCALE 4

bool MCGDIMetaContext::begincomposite(const MCRectangle& p_mark_clip, MCGContextRef &r_context)
{
	bool t_success = true;

	MCGContextRef t_context = nil;
	void *t_bits = nil;

	HBITMAP t_bitmap;
	t_bitmap = nil;

	uint4 t_scale = SCALE;

	uint32_t t_width, t_height;
	t_width = p_mark_clip . width * t_scale;
	t_height = p_mark_clip . height * t_scale;

	// OXT-Beyond: has a DC in no-UI mode too (w32dc.h)
	t_success = create_temporary_dib(MCWin32GetScreenSourceDC(), t_width, t_height, t_bitmap, t_bits);

	if (t_success)
		t_success = MCGContextCreateWithPixels(t_width, t_height, t_width * sizeof(uint32_t), t_bits, true, t_context);
	
	if (t_success)
	{
		MCGContextScaleCTM(t_context, t_scale, t_scale);
		MCGContextTranslateCTM(t_context, -(MCGFloat)p_mark_clip . x, -(MCGFloat)p_mark_clip . y);

		m_composite_context = t_context;
		m_composite_bitmap = t_bitmap;
		m_composite_rect = p_mark_clip;

		r_context = m_composite_context;
	}
	else
	{
		MCGContextRelease(t_context);
		
		if (t_bitmap != nil)
			DeleteObject(t_bitmap);
	}

	return t_success;
}

void MCGDIMetaContext::endcomposite(MCRegionRef p_clip_region)
{
	POINT t_old_org;
	SIZE t_old_ext;
	GetWindowOrgEx(m_dc, &t_old_org);
	GetWindowExtEx(m_dc, &t_old_ext);

	SetWindowOrgEx(m_dc, t_old_org . x * SCALE, t_old_org . y * SCALE, NULL);
	SetWindowExtEx(m_dc, t_old_ext . cx * SCALE, t_old_ext . cy * SCALE, NULL);

	uint4 t_scale = SCALE;
	if (p_clip_region == NULL)
		SelectClipRgn(m_dc, NULL);
	else
		MCRegionConvertToDeviceAndClip(p_clip_region, (MCSysContextHandle)m_dc);

	// OXT-Beyond: has a DC in no-UI mode too (w32dc.h)
	HDC t_src_dc = MCWin32GetScreenSourceDC();
	SelectObject(t_src_dc, m_composite_bitmap);

	BitBlt(m_dc, m_composite_rect . x * SCALE, m_composite_rect . y * SCALE, m_composite_rect . width * SCALE, m_composite_rect . height * SCALE, t_src_dc, 0, 0, SRCCOPY);

	if (p_clip_region != NULL)
	{
		MCRegionDestroy(p_clip_region);
		SelectClipRgn(m_dc, NULL);
	}

	SetWindowOrgEx(m_dc, t_old_org . x, t_old_org . y, NULL);
	SetWindowExtEx(m_dc, t_old_ext . cx, t_old_ext . cy, NULL);

	MCGContextRelease(m_composite_context);
	m_composite_context = nil;

	DeleteObject(m_composite_bitmap);
	m_composite_bitmap = nil;
}
