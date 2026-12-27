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

#include "gtest/gtest.h"

#include "prefix.h"

#include "engine_with_objects.h"

#include "bitmapeffect.h"
#include "exec-printing.h"
#include "font.h"
#include "gradient.h"
#include "graphicscontext.h"
#include "imagelist.h"
#include "path.h"
#include "printer.h"

#include "customprinter.h"
#include "graphics_util.h"

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

// (The engine of a server prints nothing)
#if !defined(MODE_SERVER)

////////////////////////////////////////////////////////////////////////////////

// What a card becomes on paper (metacontext.h, customprinter.cpp). Its objects draw as they do
// on the screen, and what they draw is written down. When the card is done, each thing goes to
// the printer, and what the printer can't do goes there as a picture, four pixels to the point,
// in which the screen's code draws it with all that is behind it.
//
// The printer here writes down what it is told. It can do as much as a test lets it.

namespace
{

typedef std::vector<std::string> Lines;

typedef std::function<void(MCContext&)> Drawing;

std::string number(double p_number)
{
	char t_text[32];
	snprintf(t_text, sizeof(t_text), "%.6g", p_number);
	return strcmp(t_text, "-0") == 0 ? "0" : t_text;
}

std::string numbers(std::initializer_list<double> p_numbers)
{
	std::string t_text;
	for(double t_number : p_numbers)
		t_text += (t_text . empty() ? "" : ",") + number(t_number);
	return t_text;
}

std::string colour(double p_red, double p_green, double p_blue)
{
	char t_text[16];
	snprintf(t_text, sizeof(t_text), "#%02x%02x%02x", (int)(p_red * 255 + 0.5), (int)(p_green * 255 + 0.5), (int)(p_blue * 255 + 0.5));
	return t_text;
}

// The pixels of a picture, a word for each
struct Picture
{
	uint32_t width = 0;
	uint32_t height = 0;
	std::vector<uint32_t> pixels;

	// How clear a pixel is not: 0 where there is nothing, and 255 where nothing shows through.
	// (It is the last byte of a pixel on every system.)
	int Cover(uint32_t x, uint32_t y) const { return pixels[y * width + x] >> 24; }
};

Picture picture(uint32_t p_width, uint32_t p_height, const void *p_data)
{
	Picture t_picture;
	t_picture . width = p_width;
	t_picture . height = p_height;
	t_picture . pixels . assign((const uint32_t *)p_data, (const uint32_t *)p_data + p_width * p_height);
	return t_picture;
}

// Empty if the two are the same picture
std::string difference(const Picture& p_paper, const Picture& p_screen)
{
	if (p_paper . width != p_screen . width || p_paper . height != p_screen . height)
		return numbers({(double)p_paper . width, (double)p_paper . height}) + " pixels on paper, " +
			numbers({(double)p_screen . width, (double)p_screen . height}) + " on the screen";

	int t_count = 0;
	std::string t_first;
	for(uint32_t i = 0; i < p_paper . pixels . size(); i++)
		if (p_paper . pixels[i] != p_screen . pixels[i] && t_count++ == 0)
		{
			char t_text[96];
			snprintf(t_text, sizeof(t_text), "%08x on paper and %08x on the screen at %u,%u", p_paper . pixels[i], p_screen . pixels[i], i % p_paper . width, i / p_paper . width);
			t_first = t_text;
		}
	return t_count == 0 ? "" : std::to_string(t_count) + " pixels differ: " + t_first;
}

////////////////////////////////////////////////////////////////////////////////

class Paper: public MCCustomPrintingDevice
{
public:
	// What it can do beside paths in one colour, and pictures that hide what is behind them
	bool gradients = false;
	bool patterns = false;
	bool holes = false;
	bool clear_pictures = false;
	bool jpegs = false;
	bool groups = false;

	// What it fails at: the first word of a line
	std::string fails_at;

	// What it was told, and the pictures that it was given
	Lines lines;
	std::vector<Picture> pictures;

	// (It is the test's, and not made with new)
	void Destroy(void) override { lines . push_back("gone"); }

	bool CanRenderPaint(const MCCustomPrinterPaint& p_paint) override
	{
		switch(p_paint . type)
		{
		case kMCCustomPrinterPaintSolid: return true;
		case kMCCustomPrinterPaintPattern: return patterns;
		case kMCCustomPrinterPaintGradient: return gradients && (p_paint . gradient . type == kMCCustomPrinterGradientLinear || p_paint . gradient . type == kMCCustomPrinterGradientRadial);
		default: return false;
		}
	}

	bool CanRenderImage(const MCCustomPrinterImage& p_image) override
	{
		switch(p_image . type)
		{
		case kMCCustomPrinterImageRawXRGB: return true;
		case kMCCustomPrinterImageRawMRGB: return holes;
		case kMCCustomPrinterImageRawARGB: return clear_pictures;
		case kMCCustomPrinterImageJPEG: return jpegs;
		default: return false;
		}
	}

	bool CanRenderGroup(const MCCustomPrinterGroup& p_group) override
	{
		return groups || (p_group . opacity == 1 && p_group . blend_mode == kMCCustomPrinterBlendSrcOver);
	}

	const char *GetError(void) override { return m_failed ? "out of paper" : nullptr; }

	bool BeginDocument(const MCCustomPrinterDocument& p_document) override
	{
		std::string t_line = std::string("document ") + (p_document . title != nullptr ? p_document . title : "(no title)");
		if (p_document . filename != nullptr)
			t_line += std::string(" to ") + p_document . filename;
		Lines t_options;
		for(uint32_t i = 0; i < p_document . option_count; i++)
			t_options . push_back(std::string(" ") + p_document . option_keys[i] + "=" + p_document . option_values[i]);
		std::sort(t_options . begin(), t_options . end());
		for(const std::string& t_option : t_options)
			t_line += t_option;
		return Say(t_line);
	}

	void AbortDocument(void) override { Say("cancelled"); }
	bool EndDocument(void) override { return Say("finished"); }

	bool BeginPage(const MCCustomPrinterPage& p_page) override
	{
		return Say("page " + numbers({p_page . width, p_page . height}) + (p_page . scale != 1 ? " scale " + number(p_page . scale) : ""));
	}

	bool EndPage(void) override { return Say("shown"); }

	bool BeginGroup(const MCCustomPrinterGroup& p_group) override
	{
		return Say("group ink " + std::to_string(p_group . blend_mode) + " at " + number(p_group . opacity) + Within(p_group . region));
	}

	bool EndGroup(void) override { return Say("grouped"); }

	bool FillPath(const MCCustomPrinterPath& p_path, MCCustomPrinterFillRule p_rule, const MCCustomPrinterPaint& p_paint, const MCCustomPrinterTransform& p_transform, const MCCustomPrinterRectangle& p_clip) override
	{
		return Say(std::string("fill") + (p_rule == kMCCustomPrinterFillEvenOdd ? " evenodd" : "") + Path(p_path) + "; " + Paint(p_paint) + Transform(p_transform) + Within(p_clip));
	}

	bool StrokePath(const MCCustomPrinterPath& p_path, const MCCustomPrinterStroke& p_stroke, const MCCustomPrinterPaint& p_paint, const MCCustomPrinterTransform& p_transform, const MCCustomPrinterRectangle& p_clip) override
	{
		std::string t_line = "stroke" + Path(p_path) + "; " + Paint(p_paint) + "; " + number(p_stroke . thickness);
		t_line += p_stroke . cap_style == kMCCustomPrinterCapButt ? " butt" : p_stroke . cap_style == kMCCustomPrinterCapRound ? " round" : " square";
		t_line += p_stroke . join_style == kMCCustomPrinterJoinBevel ? " bevel" : p_stroke . join_style == kMCCustomPrinterJoinRound ? " round" : " miter " + number(p_stroke . miter_limit);
		for(uint32_t i = 0; i < p_stroke . dash_count; i++)
			t_line += (i == 0 ? " dashes " : ",") + number(p_stroke . dashes[i]);
		if (p_stroke . dash_count != 0)
			t_line += " from " + number(p_stroke . dash_offset);
		return Say(t_line + Transform(p_transform) + Within(p_clip));
	}

	bool DrawImage(const MCCustomPrinterImage& p_image, const MCCustomPrinterTransform& p_transform, const MCCustomPrinterRectangle& p_clip) override
	{
		std::string t_line = "picture " + numbers({(double)p_image . width, (double)p_image . height});
		if (p_image . type == kMCCustomPrinterImageJPEG)
			t_line += " jpeg " + std::string((const char *)p_image . data, p_image . data_size);
		else
		{
			t_line += p_image . type == kMCCustomPrinterImageRawXRGB ? "" : p_image . type == kMCCustomPrinterImageRawMRGB ? " with holes" : " clear";
			pictures . push_back(picture(p_image . width, p_image . height, p_image . data));
		}
		return Say(t_line + Transform(p_transform) + Within(p_clip));
	}

	bool DrawText(const MCCustomPrinterGlyph *, uint32_t, const char *p_bytes, uint32_t p_byte_count, const uint32_t *, const MCCustomPrinterFont& p_font, const MCCustomPrinterPaint& p_paint, const MCCustomPrinterTransform& p_transform, const MCCustomPrinterRectangle& p_clip) override
	{
		return Say("text " + std::string(p_bytes, p_byte_count) + "; " + Paint(p_paint) + "; " + number(p_font . size) + Transform(p_transform) + Within(p_clip));
	}

	bool MakeAnchor(const MCCustomPrinterPoint& p_position, const char *p_name) override
	{
		return Say(std::string("anchor ") + p_name + " at " + numbers({p_position . x, p_position . y}));
	}

	bool MakeLink(const MCCustomPrinterRectangle& p_area, const char *p_link, MCCustomPrinterLinkType p_type) override
	{
		return Say(std::string("link ") + p_link + " of type " + std::to_string(p_type) + Within(p_area));
	}

	bool MakeBookmark(const MCCustomPrinterPoint& p_position, const char *p_title, uint32_t p_depth, bool p_closed) override
	{
		return Say(std::string("bookmark ") + p_title + " at " + numbers({p_position . x, p_position . y}) + " depth " + std::to_string(p_depth) + (p_closed ? " closed" : ""));
	}

private:
	bool Say(const std::string& p_line)
	{
		lines . push_back(p_line);
		if (p_line . substr(0, p_line . find(' ')) == fails_at)
			m_failed = true;
		return !m_failed;
	}

	static std::string Path(const MCCustomPrinterPath& p_path)
	{
		std::string t_text;
		const MCCustomPrinterPoint *t_point = p_path . coords;
		for(const MCCustomPrinterPathCommand *t_command = p_path . commands; *t_command != kMCCustomPrinterPathEnd; t_command++)
		{
			int t_count = 1;
			switch(*t_command)
			{
			case kMCCustomPrinterPathClose: t_text += " close"; t_count = 0; break;
			case kMCCustomPrinterPathMoveTo: t_text += " from"; break;
			case kMCCustomPrinterPathLineTo: t_text += " to"; break;
			case kMCCustomPrinterPathCubicTo: t_text += " curve"; t_count = 3; break;
			case kMCCustomPrinterPathQuadraticTo: t_text += " bend"; t_count = 2; break;
			default: return t_text + " (no such command)";
			}
			for(; t_count > 0; t_count--, t_point++)
				t_text += " " + numbers({t_point -> x, t_point -> y});
		}
		return t_text;
	}

	static std::string Paint(const MCCustomPrinterPaint& p_paint)
	{
		switch(p_paint . type)
		{
		case kMCCustomPrinterPaintSolid:
			return colour(p_paint . solid . red, p_paint . solid . green, p_paint . solid . blue);
		case kMCCustomPrinterPaintPattern:
			return "pattern " + numbers({(double)p_paint . pattern . image . width, (double)p_paint . pattern . image . height}) + Transform(p_paint . pattern . transform);
		case kMCCustomPrinterPaintGradient:
		{
			std::string t_text = p_paint . gradient . type == kMCCustomPrinterGradientLinear ? "linear" : "radial";
			for(uint32_t i = 0; i < p_paint . gradient . stop_count; i++)
			{
				const MCCustomPrinterGradientStop& t_stop = p_paint . gradient . stops[i];
				t_text += " " + number(t_stop . offset) + ":" + colour(t_stop . color . red, t_stop . color . green, t_stop . color . blue) + (t_stop . alpha != 1 ? "/" + number(t_stop . alpha) : "");
			}
			if (p_paint . gradient . mirror)
				t_text += " mirrored";
			if (p_paint . gradient . wrap)
				t_text += " wrapped";
			if (p_paint . gradient . repeat != 1)
				t_text += " " + std::to_string(p_paint . gradient . repeat) + " times";
			return t_text + Transform(p_paint . gradient . transform);
		}
		default:
			return "(no paint)";
		}
	}

	static std::string Transform(const MCCustomPrinterTransform& t)
	{
		std::string t_text;
		if (t . scale_x != 1 || t . scale_y != 1 || t . skew_x != 0 || t . skew_y != 0)
			t_text += " by " + numbers({t . scale_x, t . skew_x, t . skew_y, t . scale_y});
		if (t . translate_x != 0 || t . translate_y != 0)
			t_text += " at " + numbers({t . translate_x, t . translate_y});
		return t_text;
	}

	// (all of the card goes without saying)
	static std::string Within(const MCCustomPrinterRectangle& p_rect)
	{
		if (p_rect . left == 0 && p_rect . top == 0 && p_rect . right == 40 && p_rect . bottom == 30)
			return "";
		return " in " + numbers({p_rect . left, p_rect . top, p_rect . right, p_rect . bottom});
	}

	bool m_failed = false;
};

////////////////////////////////////////////////////////////////////////////////

MCColor colour_of(uint8_t p_red, uint8_t p_green, uint8_t p_blue)
{
	MCColor t_color;
	t_color . red = (uint16_t)(p_red * 257);
	t_color . green = (uint16_t)(p_green * 257);
	t_color . blue = (uint16_t)(p_blue * 257);
	return t_color;
}

const MCColor k_red = colour_of(255, 0, 0);
const MCColor k_green = colour_of(0, 128, 0);
const MCColor k_blue = colour_of(0, 0, 255);

// A picture in which every pixel is of another colour. p_cover says how clear each is not
MCGImageRef image_of(uint32_t p_width, uint32_t p_height, std::function<uint8_t(uint32_t x, uint32_t y)> p_cover = nullptr)
{
	MCGRaster t_raster;
	t_raster . format = p_cover ? kMCGRasterFormat_ARGB : kMCGRasterFormat_xRGB;
	t_raster . width = p_width;
	t_raster . height = p_height;
	t_raster . stride = p_width * 4;
	std::vector<uint32_t> t_pixels;
	for(uint32_t y = 0; y < p_height; y++)
		for(uint32_t x = 0; x < p_width; x++)
			t_pixels . push_back(MCGPixelPackNative((uint8_t)(x * 20), (uint8_t)(y * 25), (uint8_t)(x * y), p_cover ? p_cover(x, y) : 255));
	if (p_cover)
		for(uint32_t& t_pixel : t_pixels)
			t_pixel = MCGPixelPreMultiplyNative(t_pixel);
	t_raster . pixels = &t_pixels[0];

	MCGImageRef t_image = nil;
	EXPECT_TRUE(MCGImageCreateWithRaster(t_raster, t_image));
	return t_image;
}

MCImageDescriptor descriptor_of(MCGImageRef p_image)
{
	MCImageDescriptor t_descriptor = MCImageDescriptor();
	t_descriptor . filter = kMCGImageFilterNone;
	t_descriptor . x_scale = t_descriptor . y_scale = 1;
	t_descriptor . image = p_image;
	t_descriptor . data_type = kMCImageDataNone;
	return t_descriptor;
}

// A gradient from red to blue, that is as clear as p_alpha says at its end
struct Gradient
{
	explicit Gradient(MCGradientFillKind p_kind, uint8_t p_alpha = 255)
	{
		memset(&fill, 0, sizeof(fill));
		stops[0] . offset = 0;
		stops[0] . color = 0xFFFF0000;
		stops[1] . offset = STOP_INT_MAX;
		stops[1] . color = p_alpha << 24 | 0x0000FF;
		fill . kind = p_kind;
		fill . quality = kMCGradientQualityNormal;
		fill . repeat = 1;
		fill . ramp = stops;
		fill . ramp_length = 2;
		fill . origin . x = 5, fill . origin . y = 6;
		fill . primary . x = 25, fill . primary . y = 6;
		fill . secondary . x = 5, fill . secondary . y = 26;
	}

	MCGradientFill fill;
	MCGradientFillStop stops[2];
};

class printed_drawing: public EngineWithObjects
{
protected:
	void SetUp() override
	{
		EngineWithObjects::SetUp();
		m_printer = new MCCustomPrinter(MCSTR("paper"), &paper);
		m_printer -> Initialize();
	}

	void TearDown() override
	{
		delete m_printer;
		MCPrintingFinalize();
		EngineWithObjects::TearDown();
	}

	// (The document is at its first line, and the page at its second)
	MCPrinterDevice *begin(void)
	{
		MCPrinterDevice *t_device = nullptr;
		EXPECT_EQ(m_printer -> DoBeginPrint(MCSTR("test"), t_device), PRINTER_RESULT_SUCCESS);
		return t_device;
	}

	// Prints a card of 40 by 30, or another part of it, at the top left of the page
	MCPrinterResult print(MCPrinterDevice *p_device, const Drawing& p_draw, MCPrinterRectangle p_from = {0, 0, 40, 30}, MCPrinterRectangle p_into = {0, 0, 40, 30})
	{
		MCContext *t_context = nullptr;
		MCPrinterResult t_result = p_device -> Begin(p_from, p_into, t_context);
		if (t_result != PRINTER_RESULT_SUCCESS)
			return t_result;
		p_draw(*t_context);
		return p_device -> End(t_context);
	}

	// What the paper is told of a card
	Lines printed(const Drawing& p_draw, MCPrinterRectangle p_from = {0, 0, 40, 30}, MCPrinterRectangle p_into = {0, 0, 40, 30})
	{
		paper . lines . clear();
		paper . pictures . clear();
		MCPrinterDevice *t_device = begin();
		EXPECT_EQ(print(t_device, p_draw, p_from, p_into), PRINTER_RESULT_SUCCESS);
		EXPECT_EQ(m_printer -> DoEndPrint(t_device), PRINTER_RESULT_SUCCESS);

		Lines t_lines(paper . lines);
		EXPECT_GE(t_lines . size(), 4u);
		if (t_lines . size() < 4)
			return t_lines;
		EXPECT_EQ(Lines(t_lines . begin(), t_lines . begin() + 2), Lines({"document test", "page 612,792"}));
		EXPECT_EQ(Lines(t_lines . end() - 2, t_lines . end()), Lines({"shown", "finished"}));
		return Lines(t_lines . begin() + 2, t_lines . end() - 2);
	}

	// Draws an object with an opacity and an ink of its own
	static void draw_object(MCContext& x_card, uint8_t p_opacity, uint8_t p_ink, const Drawing& p_draw)
	{
		x_card . setopacity(p_opacity);
		x_card . setfunction(p_ink);
		x_card . begin(true);
		x_card . setopacity(255);
		x_card . setfunction(GXcopy);
		x_card . setforeground(colour_of(0, 0, 0));
		x_card . setfillstyle(FillSolid, nil, 0, 0);
		x_card . setlineatts(0, LineSolid, CapButt, JoinBevel);
		x_card . setquality(QUALITY_DEFAULT);
		p_draw(x_card);
		x_card . end();
	}

	// The same as one that is seen through a little, so that this is no printer for it
	static Drawing seen_through(const Drawing& p_draw)
	{
		return [p_draw](MCContext& x_card) { draw_object(x_card, 254, GXcopy, p_draw); };
	}

	// The picture that all of the card is on paper, which is the last one that the printer gets
	Picture mixed(const Drawing& p_draw)
	{
		Lines t_lines = printed(p_draw);
		EXPECT_EQ(t_lines . empty() ? "" : t_lines . back(), "picture 160,120 clear by 0.25,0,0,0.25");
		return paper . pictures . empty() ? Picture() : paper . pictures . back();
	}

	// The picture that the screen's code makes of the card
	static Picture shown(const Drawing& p_draw)
	{
		Picture t_picture;
		MCGContextRef t_pixels = nil;
		EXPECT_TRUE(MCGContextCreate(160, 120, true, t_pixels));
		MCGContextScaleCTM(t_pixels, 4, 4);
		{
			MCGraphicsContext t_screen(t_pixels);
			t_screen . setclip(MCRectangleMake(0, 0, 40, 30));
			p_draw(t_screen);
		}
		MCGImageRef t_image = nil;
		MCGRaster t_raster;
		EXPECT_TRUE(MCGContextCopyImage(t_pixels, t_image));
		EXPECT_TRUE(MCGImageGetRaster(t_image, t_raster));
		t_picture = picture(t_raster . width, t_raster . height, t_raster . pixels);
		for(uint32_t& t_pixel : t_picture . pixels)
			t_pixel = MCGPixelFromNative(kMCCustomPrinterImagePixelFormat, t_pixel);
		MCGImageRelease(t_image);
		MCGContextRelease(t_pixels);
		return t_picture;
	}

	Paper paper;
	MCCustomPrinter *m_printer = nullptr;
};

} // namespace

////////////////////////////////////////////////////////////////////////////////

TEST_F(printed_drawing, lines_go_from_pixel_to_pixel)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . setforeground(k_red);
		p_card . drawline(2, 3, 20, 13);
		p_card . setlineatts(5, LineSolid, CapRound, JoinRound);
		p_card . drawline(2, 3, 20, 3);
		MCLineSegment t_segments[] = {{1, 2, 3, 4}, {5, 6, 7, 8}};
		p_card . setlineatts(2, LineSolid, CapProjecting, JoinMiter);
		p_card . drawsegments(t_segments, 2);
		p_card . setlineatts(2, LineSolid, CapButt, JoinBevel);
		MCPoint t_points[] = {{1, 1}, {30, 1}, {30, 20}};
		p_card . drawlines(t_points, 3, false);
		p_card . drawlines(t_points, 3, true);
	}), Lines({
		// (a line of no width is as thin as a pixel of the card)
		"stroke from 2.5,3.5 to 20.5,13.5; #ff0000; 1 butt miter 10",
		"stroke from 2.5,3.5 to 20.5,3.5; #ff0000; 5 round round",
		"stroke from 1.5,2.5 to 3.5,4.5; #ff0000; 2 square miter 10",
		"stroke from 5.5,6.5 to 7.5,8.5; #ff0000; 2 square miter 10",
		"stroke from 1.5,1.5 to 30.5,1.5 to 30.5,20.5; #ff0000; 2 butt bevel",
		"stroke from 1.5,1.5 to 30.5,1.5 to 30.5,20.5 close; #ff0000; 2 butt bevel",
	}));
}

TEST_F(printed_drawing, dashes)
{
	const uint8_t k_dashes[] = {4, 2, 1};
	EXPECT_EQ(printed([&k_dashes](MCContext& p_card)
	{
		p_card . setdashes(3, k_dashes, 3);
		p_card . setlineatts(2, LineOnOffDash, CapButt, JoinMiter);
		p_card . setmiterlimit(4);
		p_card . drawline(0, 0, 20, 0);
	}), Lines({"stroke from 0.5,0.5 to 20.5,0.5; #000000; 2 butt miter 4 dashes 4,2,1 from 3"}));
}

// Each of the things that can be set for a line stays as it is when another one changes
TEST_F(printed_drawing, lines_stay_as_they_were_set)
{
	const uint8_t k_dashes[] = {4, 2};
	EXPECT_EQ(printed([&k_dashes](MCContext& p_card)
	{
		p_card . setlineatts(8, LineSolid, CapRound, JoinMiter);
		p_card . drawline(0, 0, 20, 0);
		p_card . setmiterlimit(3);
		p_card . drawline(0, 5, 20, 5);
		p_card . setdashes(0, k_dashes, 2);
		p_card . drawline(0, 10, 20, 10);
		p_card . setlineatts(8, LineOnOffDash, CapRound, JoinMiter);
		p_card . drawline(0, 15, 20, 15);
	}), Lines({
		"stroke from 0.5,0.5 to 20.5,0.5; #000000; 8 round miter 10",
		"stroke from 0.5,5.5 to 20.5,5.5; #000000; 8 round miter 3",
		// (these are there for lines that have dashes)
		"stroke from 0.5,10.5 to 20.5,10.5; #000000; 8 round miter 3",
		"stroke from 0.5,15.5 to 20.5,15.5; #000000; 8 round miter 3 dashes 4,2 from 0",
	}));
}

// A line that has an arrow at an end says so with its line ends (graphic.cpp), which only the
// drawing of long ago asked for
TEST_F(printed_drawing, line_ends_beside_an_arrow)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . setlineatts(4, LineSolid, CapRound | NoEndCap, JoinRound);
		p_card . drawline(2, 2, 20, 2);
		p_card . setlineatts(4, LineSolid, CapButt | NoStartCap | NoEndCap, JoinRound);
		p_card . drawline(2, 9, 20, 9);
	}), Lines({
		"stroke from 2.5,2.5 to 20.5,2.5; #000000; 4 round round",
		"stroke from 2.5,9.5 to 20.5,9.5; #000000; 4 butt round",
	}));
}

TEST_F(printed_drawing, rectangles)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . setforeground(k_blue);
		p_card . fillrect(MCRectangleMake(2, 3, 10, 8), false);
		p_card . drawrect(MCRectangleMake(2, 3, 10, 8), false);
		MCRectangle t_rects[] = {MCRectangleMake(0, 0, 1, 1), MCRectangleMake(5, 5, 2, 3)};
		p_card . fillrects(t_rects, 2);
		// (inside of a border)
		p_card . setlineatts(4, LineSolid, CapButt, JoinMiter);
		p_card . fillrect(MCRectangleMake(2, 3, 20, 18), true);
		p_card . drawrect(MCRectangleMake(2, 3, 20, 18), true);
		// (as thin as a line)
		p_card . setlineatts(0, LineSolid, CapButt, JoinMiter);
		p_card . drawrect(MCRectangleMake(2, 3, 20, 1), false);
		p_card . drawrect(MCRectangleMake(2, 3, 1, 20), false);
		// (nothing at all)
		p_card . drawrect(MCRectangleMake(2, 3, 0, 20), false);
	}), Lines({
		"fill from 2,3 to 12,3 to 12,11 to 2,11 close; #0000ff",
		"stroke from 2.5,3.5 to 11.5,3.5 to 11.5,10.5 to 2.5,10.5 close; #0000ff; 1 butt miter 10",
		"fill from 0,0 to 1,0 to 1,1 to 0,1 close; #0000ff",
		"fill from 5,5 to 7,5 to 7,8 to 5,8 close; #0000ff",
		"fill from 4,5 to 20,5 to 20,19 to 4,19 close; #0000ff",
		"stroke from 4.5,5.5 to 19.5,5.5 to 19.5,18.5 to 4.5,18.5 close; #0000ff; 4 butt miter 10",
		"stroke from 2.5,3.5 to 21.5,3.5; #0000ff; 1 butt miter 10",
		"stroke from 2.5,3.5 to 2.5,22.5; #0000ff; 1 butt miter 10",
		"stroke; #0000ff; 1 butt miter 10",
	}));
}

TEST_F(printed_drawing, polygons)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . setforeground(k_green);
		MCPoint t_points[] = {{10, 2}, {30, 25}, {4, 20}};
		p_card . fillpolygon(t_points, 3);
		p_card . setlineatts(0, LineSolid, CapButt, JoinMiter);
		p_card . drawlines(t_points, 3, true);
	}), Lines({
		"fill from 10.5,2.5 to 30.5,25.5 to 4.5,20.5 close; #008000",
		"stroke from 10.5,2.5 to 30.5,25.5 to 4.5,20.5 close; #008000; 1 butt miter 10",
	}));
}

TEST_F(printed_drawing, round_shapes)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . fillroundrect(MCRectangleMake(0, 0, 20, 20), 20, false);
		p_card . drawroundrect(MCRectangleMake(0, 0, 21, 21), 10, false);
		p_card . fillarc(MCRectangleMake(0, 0, 20, 10), 0, 360, false);
		p_card . fillarc(MCRectangleMake(0, 0, 20, 10), 90, 90, false);
		p_card . drawarc(MCRectangleMake(0, 0, 21, 11), 0, 360, false);
		p_card . drawarc(MCRectangleMake(0, 0, 21, 11), 90, 90, false);
		p_card . drawsegment(MCRectangleMake(0, 0, 21, 11), 90, 90, false);
		// (inside of a border)
		p_card . setlineatts(4, LineSolid, CapButt, JoinBevel);
		p_card . fillroundrect(MCRectangleMake(0, 0, 24, 24), 20, true);
		p_card . drawroundrect(MCRectangleMake(0, 0, 25, 25), 20, true);
		p_card . fillarc(MCRectangleMake(0, 0, 24, 14), 90, 90, true);
		p_card . drawarc(MCRectangleMake(0, 0, 25, 15), 90, 90, true);
		p_card . drawsegment(MCRectangleMake(0, 0, 25, 15), 90, 90, true);
	}), Lines({
		"fill from 10,0 curve 15.5,0 20,4.5 20,10 to 20,10 curve 20,15.5 15.5,20 10,20 to 10,20 curve 4.5,20 0,15.5 0,10 to 0,10 curve 0,4.5 4.5,0 10,0 close; #000000",
		"stroke from 15.5,0.5 curve 18,0.5 20.5,3 20.5,5.5 to 20.5,15.5 curve 20.5,18 18,20.5 15.5,20.5 to 5.5,20.5 curve 3,20.5 0.5,18 0.5,15.5 to 0.5,5.5 curve 0.5,3 3,0.5 5.5,0.5 close; #000000; 1 butt miter 10",
		"fill from 20,5 curve 20,2.5 15.5,0 10,0 curve 4.5,0 0,2 0,4.5 curve 0,7 4,10 9.5,10 curve 15,10 20,7.5 20,5 to 10,5 close; #000000",
		"fill from 10,0 curve 4.5,0 0,2 0,4.5 to 10,5 close; #000000",
		"stroke from 20.5,5.5 curve 20.5,3 16,0.5 10.5,0.5 curve 5,0 0.5,2.5 0.5,5 curve 0,7.5 4.5,10.5 10,10.5 curve 15.5,10.5 20.5,8 20.5,5.5 close; #000000; 1 butt miter 10",
		"stroke from 10.5,0.5 curve 5,0 0.5,2.5 0.5,5; #000000; 1 butt miter 10",
		"stroke from 10.5,0.5 curve 5,0 0.5,2.5 0.5,5 to 10.5,5.5 close; #000000; 1 butt miter 10",
		"fill from 12,2 curve 17.5,2 22,6.5 22,12 to 22,12 curve 22,17.5 17.5,22 12,22 to 12,22 curve 6.5,22 2,17.5 2,12 to 2,12 curve 2,6.5 6.5,2 12,2 close; #000000",
		"stroke from 12.5,2.5 curve 18,2.5 22.5,7 22.5,12.5 to 22.5,12.5 curve 22.5,18 18,22.5 12.5,22.5 to 12.5,22.5 curve 7,22.5 2.5,18 2.5,12.5 to 2.5,12.5 curve 2.5,7 7,2.5 12.5,2.5 close; #000000; 4 butt bevel",
		"fill from 12,2 curve 6.5,1.5 2,4 2,6.5 to 12,7 close; #000000",
		"stroke from 12.5,2.5 curve 7,2.5 2.5,4.5 2.5,7; #000000; 4 butt bevel",
		"stroke from 12.5,2.5 curve 7,2.5 2.5,4.5 2.5,7 to 12.5,7.5 close; #000000; 4 butt bevel",
	}));
}

TEST_F(printed_drawing, paths)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . setforeground(k_red);
		// A star, whose middle belongs to it or not as its fill rule says
		MCPoint t_points[] = {{20, 2}, {28, 28}, {4, 12}, {36, 12}, {12, 28}};
		MCPath *t_star = MCPath::create_polypolygon(t_points, 5, true);
		p_card . fillpath(t_star, true);
		p_card . fillpath(t_star, false);
		p_card . setlineatts(3, LineSolid, CapButt, JoinRound);
		p_card . drawpath(t_star);
		t_star -> release();
	}), Lines({
		"fill evenodd from 20.5,2.5 to 28.5,28.5 to 4.5,12.5 to 36.5,12.5 to 12.5,28.5 close; #ff0000",
		"fill from 20.5,2.5 to 28.5,28.5 to 4.5,12.5 to 36.5,12.5 to 12.5,28.5 close; #ff0000",
		"stroke from 20.5,2.5 to 28.5,28.5 to 4.5,12.5 to 36.5,12.5 to 12.5,28.5 close; #ff0000; 3 butt round",
	}));
}

TEST_F(printed_drawing, a_card_goes_to_its_place_on_the_page)
{
	Drawing t_draw = [](MCContext& p_card)
	{
		p_card . drawline(10, 5, 20, 5);
		p_card . setclip(MCRectangleMake(12, 0, 4, 100));
		p_card . drawline(10, 6, 20, 6);
		p_card . cliprect(MCRectangleMake(0, 0, 14, 10));
		EXPECT_EQ(p_card . getclip() . width, 2);
		p_card . drawline(10, 7, 20, 7);
		p_card . clearclip();
		p_card . save();
		p_card . cliprect(MCRectangleMake(0, 0, 14, 10));
		p_card . drawline(10, 8, 20, 8);
		p_card . restore();
		p_card . drawline(10, 9, 20, 9);
	};
	// The part from 10,5 to 30,25, twice as large, at 100,200
	EXPECT_EQ(printed(t_draw, {10, 5, 30, 25}, {100, 200, 140, 240}), Lines({
		"stroke from 10.5,5.5 to 20.5,5.5; #000000; 1 butt miter 10 by 2,0,0,2 at 80,190 in 100,200,140,240",
		"stroke from 10.5,6.5 to 20.5,6.5; #000000; 1 butt miter 10 by 2,0,0,2 at 80,190 in 104,190,112,390",
		"stroke from 10.5,7.5 to 20.5,7.5; #000000; 1 butt miter 10 by 2,0,0,2 at 80,190 in 104,190,108,210",
		"stroke from 10.5,8.5 to 20.5,8.5; #000000; 1 butt miter 10 by 2,0,0,2 at 80,190 in 100,200,108,210",
		"stroke from 10.5,9.5 to 20.5,9.5; #000000; 1 butt miter 10 by 2,0,0,2 at 80,190 in 100,200,140,240",
	}));
	// (what lies beside the page is left out)
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . drawline(10, 5, 20, 5);
	}, {0, 0, 40, 30}, {600, 780, 640, 810}), Lines({
		"stroke from 10.5,5.5 to 20.5,5.5; #000000; 1 butt miter 10 at 600,780 in 600,780,612,792",
	}));
}

TEST_F(printed_drawing, groups)
{
	paper . groups = true;
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		// An object that hides what is behind it, and one that is all of one thing, need no group
		p_card . setopacity(255);
		p_card . setfunction(GXcopy);
		p_card . begin(false);
		p_card . drawline(0, 0, 10, 0);
		p_card . begin(true);
		p_card . drawline(0, 1, 10, 1);
		p_card . end();
		p_card . end();
		// One that is seen through, in a part of the card
		p_card . save();
		p_card . setclip(MCRectangleMake(5, 6, 20, 10));
		p_card . setopacity(51);
		p_card . begin(false);
		p_card . setopacity(255);
		p_card . drawline(0, 2, 10, 2);
		p_card . end();
		p_card . restore();
		// One with an ink, and one in it
		p_card . setfunction(GXblendMultiply);
		p_card . begin(true);
		p_card . setfunction(GXblendSrcOver);
		p_card . drawline(0, 3, 10, 3);
		p_card . setopacity(102);
		p_card . begin(true);
		p_card . setopacity(255);
		p_card . drawline(0, 4, 10, 4);
		p_card . end();
		p_card . drawline(0, 5, 10, 5);
		p_card . end();
	}), Lines({
		"stroke from 0.5,0.5 to 10.5,0.5; #000000; 1 butt miter 10",
		"stroke from 0.5,1.5 to 10.5,1.5; #000000; 1 butt miter 10",
		"group ink 2 at 0.2 in 5,6,25,16",
		"stroke from 0.5,2.5 to 10.5,2.5; #000000; 1 butt miter 10 in 5,6,25,16",
		"grouped",
		"group ink 12 at 1",
		"stroke from 0.5,3.5 to 10.5,3.5; #000000; 1 butt miter 10",
		"group ink 2 at 0.4",
		"stroke from 0.5,4.5 to 10.5,4.5; #000000; 1 butt miter 10",
		"grouped",
		"stroke from 0.5,5.5 to 10.5,5.5; #000000; 1 butt miter 10",
		"grouped",
	}));
}

TEST_F(printed_drawing, gradients)
{
	paper . gradients = true;
	Gradient t_linear(kMCGradientKindLinear);
	Gradient t_radial(kMCGradientKindRadial, 51);
	t_radial . fill . mirror = true;
	t_radial . fill . wrap = true;
	t_radial . fill . repeat = 3;
	Gradient t_diamond(kMCGradientKindDiamond);
	EXPECT_EQ(printed([&](MCContext& p_card)
	{
		p_card . setforeground(k_green);
		p_card . setgradient(&t_linear . fill);
		p_card . fillrect(MCRectangleMake(5, 6, 20, 20), false);
		p_card . setgradient(&t_radial . fill);
		p_card . drawrect(MCRectangleMake(5, 6, 20, 20), false);
		p_card . setgradient(nullptr);
		p_card . setforeground(k_green);
		p_card . fillrect(MCRectangleMake(5, 6, 1, 1), false);
		// (of a kind that this printer hasn't)
		p_card . setclip(MCRectangleMake(5, 6, 20, 20));
		p_card . setgradient(&t_diamond . fill);
		p_card . fillrect(MCRectangleMake(5, 6, 20, 20), false);
		p_card . setgradient(nullptr);
	}), Lines({
		"fill from 5,6 to 25,6 to 25,26 to 5,26 close; linear 0:#ff0000 1:#0000ff by 20,0,0,20 at 5,6",
		"stroke from 5.5,6.5 to 24.5,6.5 to 24.5,25.5 to 5.5,25.5 close; radial 0:#ff0000 1:#0000ff/0.2 mirrored wrapped 3 times by 20,0,0,20 at 5,6; 1 butt miter 10",
		"fill from 5,6 to 6,6 to 6,7 to 5,7 close; #008000",
		"picture 80,80 with holes by 0.25,0,0,0.25 at 5,6 in 5,6,25,26",
	}));
}

TEST_F(printed_drawing, patterns)
{
	MCGImageRef t_tile = image_of(8, 6);
	MCGRaster t_raster;
	ASSERT_TRUE(MCGImageGetRaster(t_tile, t_raster));
	MCPatternRef t_pattern = nil;
	ASSERT_TRUE(MCPatternCreate(t_raster, 1, kMCGImageFilterNone, t_pattern));
	Drawing t_draw = [&](MCContext& p_card)
	{
		p_card . setclip(MCRectangleMake(4, 5, 20, 10));
		p_card . setforeground(k_red);
		p_card . setfillstyle(FillTiled, t_pattern, 3, 2);
		uint2 t_style;
		MCPatternRef t_set;
		int2 t_x, t_y;
		p_card . getfillstyle(t_style, t_set, t_x, t_y);
		EXPECT_EQ(t_style, FillTiled);
		EXPECT_EQ(t_set, t_pattern);
		EXPECT_EQ(numbers({(double)t_x, (double)t_y}), "3,2");
		p_card . fillrect(MCRectangleMake(4, 5, 20, 10), false);
		p_card . setforeground(k_blue);
		p_card . setfillstyle(FillSolid, nil, 0, 0);
		p_card . fillrect(MCRectangleMake(4, 5, 1, 1), false);
	};
	EXPECT_EQ(printed(t_draw), Lines({
		"picture 80,40 with holes by 0.25,0,0,0.25 at 4,5 in 4,5,24,15",
		"fill from 4,5 to 5,5 to 5,6 to 4,6 close; #0000ff in 4,5,24,15",
	}));
	paper . patterns = true;
	EXPECT_EQ(printed(t_draw), Lines({
		"fill from 4,5 to 24,5 to 24,15 to 4,15 close; pattern 8,6 at 3,2 in 4,5,24,15",
		"fill from 4,5 to 5,5 to 5,6 to 4,6 close; #0000ff in 4,5,24,15",
	}));
	ASSERT_EQ(paper . pictures . size(), 0u);
	MCPatternRelease(t_pattern);
	MCGImageRelease(t_tile);
}

// An object that has a pattern for its background can have a colour for what comes after that
TEST_F(printed_drawing, a_colour_after_a_pattern)
{
	paper . patterns = true;
	MCGImageRef t_tile = image_of(8, 6);
	MCGRaster t_raster;
	ASSERT_TRUE(MCGImageGetRaster(t_tile, t_raster));
	MCPatternRef t_pattern = nil;
	ASSERT_TRUE(MCPatternCreate(t_raster, 1, kMCGImageFilterNone, t_pattern));
	EXPECT_EQ(printed([&](MCContext& p_card)
	{
		p_card . setforeground(k_red);
		p_card . setfillstyle(FillTiled, t_pattern, 3, 2);
		p_card . fillrect(MCRectangleMake(4, 5, 20, 10), false);
		p_card . setfillstyle(FillSolid, nil, 0, 0);
		p_card . fillrect(MCRectangleMake(4, 5, 1, 1), false);
		p_card . setfillstyle(FillTiled, t_pattern, 3, 2);
		p_card . fillrect(MCRectangleMake(4, 5, 20, 10), false);
		p_card . setforeground(k_red);
		p_card . fillrect(MCRectangleMake(4, 5, 1, 1), false);
	}), Lines({
		"fill from 4,5 to 24,5 to 24,15 to 4,15 close; pattern 8,6 at 3,2",
		"fill from 4,5 to 5,5 to 5,6 to 4,6 close; #ff0000",
		"fill from 4,5 to 24,5 to 24,15 to 4,15 close; pattern 8,6 at 3,2",
		"fill from 4,5 to 5,5 to 5,6 to 4,6 close; #ff0000",
	}));
	MCPatternRelease(t_pattern);
	MCGImageRelease(t_tile);
}

// Where the printer can't do a thing, the picture that it gets instead is what the screen shows
TEST_F(printed_drawing, a_picture_of_what_the_screen_shows)
{
	paper . clear_pictures = true;

	const uint8_t k_dashes[] = {5, 3, 1};
	MCPoint k_corner[] = {{3, 4}, {30, 6}, {4, 10}};
	MCPoint k_star[] = {{20, 2}, {28, 28}, {4, 12}, {36, 12}, {12, 28}};

	MCGImageRef t_opaque = image_of(12, 9);
	MCGImageRef t_with_holes = image_of(12, 9, [](uint32_t x, uint32_t y) { return (x + y) % 3 == 0 ? 0 : 255; });
	MCGImageRef t_clear = image_of(12, 9, [](uint32_t x, uint32_t y) { return (uint8_t)(x * y * 2); });
	MCImageDescriptor t_plain = descriptor_of(t_opaque);
	MCImageDescriptor t_turned = descriptor_of(t_clear);
	t_turned . has_transform = true;
	t_turned . transform = MCGAffineTransformMake(1.5f, 0.5f, -0.5f, 1.5f, 6, 1);
	MCImageDescriptor t_small = descriptor_of(t_opaque);
	t_small . x_scale = 2;
	t_small . y_scale = 3;

	MCGRaster t_raster;
	ASSERT_TRUE(MCGImageGetRaster(t_opaque, t_raster));
	MCPatternRef t_pattern = nil;
	ASSERT_TRUE(MCPatternCreate(t_raster, 1, kMCGImageFilterNone, t_pattern));

	Gradient t_gradients[] =
	{
		Gradient(kMCGradientKindLinear, 100), Gradient(kMCGradientKindRadial), Gradient(kMCGradientKindConical), Gradient(kMCGradientKindDiamond),
		Gradient(kMCGradientKindSpiral), Gradient(kMCGradientKindXY), Gradient(kMCGradientKindSqrtXY),
	};
	for(Gradient& t_gradient : t_gradients)
		t_gradient . fill . ramp = t_gradient . stops;

	MCBitmapEffects t_shadow;
	memset(&t_shadow, 0, sizeof(t_shadow));
	t_shadow . mask = kMCBitmapEffectTypeDropShadowBit;
	MCShadowEffect& t_drop = t_shadow . effects[kMCBitmapEffectTypeDropShadow] . shadow;
	t_drop . color = 0xC0000000;
	t_drop . blend_mode = kMCBitmapEffectBlendModeNormal;
	t_drop . size = 3;
	t_drop . spread = 0;
	t_drop . angle = 60;
	t_drop . distance = 4;
	t_drop . knockout = true;

	struct
	{
		const char *name;
		Drawing draw;
	}
	k_drawings[] =
	{
		{"thin lines", [&](MCContext& c) { c . setforeground(k_red); c . drawline(2, 3, 30, 20); c . setforeground(k_blue); c . drawlines(k_corner, 3, false); }},
		{"line ends", [&](MCContext& c)
		{
			c . setlineatts(6, LineSolid, CapRound, JoinBevel); c . drawline(8, 6, 30, 6);
			c . setlineatts(6, LineSolid, CapProjecting, JoinBevel); c . drawline(8, 14, 30, 14);
			c . setlineatts(6, LineSolid, CapButt, JoinBevel); c . drawline(8, 22, 30, 22);
		}},
		{"line ends beside arrows", [&](MCContext& c)
		{
			c . setlineatts(6, LineSolid, CapRound | NoEndCap, JoinBevel); c . drawline(8, 6, 30, 6);
			c . setlineatts(6, LineSolid, CapButt | NoStartCap, JoinBevel); c . drawline(8, 14, 30, 14);
		}},
		{"dashes, and then none", [&](MCContext& c)
		{
			c . setdashes(2, k_dashes, 3); c . setlineatts(3, LineOnOffDash, CapButt, JoinRound); c . drawline(2, 5, 36, 5);
			c . setlineatts(3, LineSolid, CapButt, JoinRound); c . drawline(2, 15, 36, 15);
		}},
		{"round corners", [&](MCContext& c) { c . setlineatts(6, LineSolid, CapButt, JoinRound); c . drawlines(k_corner, 3, false); }},
		{"a corner that is as long as it can be", [&](MCContext& c) { c . setlineatts(3, LineSolid, CapButt, JoinMiter); c . setmiterlimit(20); c . drawlines(k_corner, 3, false); }},
		{"a corner that is too long", [&](MCContext& c) { c . setlineatts(3, LineSolid, CapButt, JoinMiter); c . setmiterlimit(2); c . drawlines(k_corner, 3, false); }},
		{"a closed polygon", [&](MCContext& c) { c . setlineatts(3, LineSolid, CapButt, JoinRound); c . drawlines(k_corner, 3, true); }},
		{"a filled polygon", [&](MCContext& c) { c . setforeground(k_green); c . fillpolygon(k_corner, 3); }},
		{"rectangles", [&](MCContext& c)
		{
			c . setlineatts(4, LineSolid, CapButt, JoinMiter);
			c . setmiterlimit(10);
			c . setforeground(k_green); c . fillrect(MCRectangleMake(3, 3, 15, 20), false);
			c . setforeground(k_red); c . drawrect(MCRectangleMake(3, 3, 15, 20), false);
			c . setforeground(k_green); c . fillrect(MCRectangleMake(21, 3, 15, 20), true);
			c . setforeground(k_red); c . drawrect(MCRectangleMake(21, 3, 15, 20), true);
		}},
		{"what is inside of a border", [&](MCContext& c) { c . setlineatts(9, LineSolid, CapButt, JoinMiter); c . fillrect(MCRectangleMake(3, 3, 30, 20), true); }},
		{"several rectangles", [&](MCContext& c) { MCRectangle t[] = {MCRectangleMake(1, 2, 3, 4), MCRectangleMake(10, 12, 13, 4)}; c . fillrects(t, 2); }},
		{"round rectangles", [&](MCContext& c)
		{
			c . setlineatts(4, LineSolid, CapButt, JoinBevel);
			c . setforeground(k_green); c . fillroundrect(MCRectangleMake(3, 3, 15, 20), 9, false);
			c . setforeground(k_red); c . drawroundrect(MCRectangleMake(3, 3, 15, 20), 9, false);
			c . setforeground(k_green); c . fillroundrect(MCRectangleMake(21, 3, 15, 20), 9, true);
			c . setforeground(k_red); c . drawroundrect(MCRectangleMake(21, 3, 15, 20), 9, true);
		}},
		{"what is inside of a round border", [&](MCContext& c) { c . setlineatts(9, LineSolid, CapButt, JoinMiter); c . fillroundrect(MCRectangleMake(3, 3, 30, 20), 12, true); }},
		{"arcs", [&](MCContext& c)
		{
			c . setlineatts(4, LineSolid, CapButt, JoinBevel);
			c . setforeground(k_green); c . fillarc(MCRectangleMake(3, 3, 15, 20), 30, 200, false);
			c . setforeground(k_red); c . drawarc(MCRectangleMake(3, 3, 15, 20), 30, 200, false);
			c . setforeground(k_green); c . fillarc(MCRectangleMake(21, 3, 15, 20), 30, 200, true);
			c . setforeground(k_red); c . drawsegment(MCRectangleMake(21, 3, 15, 20), 30, 200, true);
		}},
		{"what is inside of an oval's border", [&](MCContext& c) { c . setlineatts(9, LineSolid, CapButt, JoinMiter); c . fillarc(MCRectangleMake(3, 3, 30, 20), 0, 360, true); }},
		{"a star with a hole", [&](MCContext& c) { MCPath *t = MCPath::create_polypolygon(k_star, 5, true); c . setforeground(k_red); c . fillpath(t, true); t -> release(); }},
		{"a star without one", [&](MCContext& c) { MCPath *t = MCPath::create_polypolygon(k_star, 5, true); c . setforeground(k_red); c . fillpath(t, false); t -> release(); }},
		{"the line of a star", [&](MCContext& c) { MCPath *t = MCPath::create_polypolygon(k_star, 5, true); c . setlineatts(2, LineSolid, CapButt, JoinMiter); c . setmiterlimit(10); c . drawpath(t); t -> release(); }},
		{"pictures", [&](MCContext& c)
		{
			c . drawimage(t_plain, 0, 0, 12, 9, 2, 3);
			c . drawimage(descriptor_of(t_with_holes), 0, 0, 12, 9, 6, 8);
			c . drawimage(descriptor_of(t_clear), 0, 0, 12, 9, 20, 3);
			c . drawimage(t_plain, 3, 2, 5, 4, 20, 20);
		}},
		{"a picture that is turned", [&](MCContext& c) { c . drawimage(t_turned, 0, 0, 40, 30, 0, 0); }},
		{"a picture with more pixels than it is large", [&](MCContext& c) { c . drawimage(t_small, 0, 0, 6, 3, 5, 6); }},
		{"a pattern", [&](MCContext& c) { c . setforeground(k_red); c . setfillstyle(FillTiled, t_pattern, 3, 2); c . fillrect(MCRectangleMake(4, 5, 30, 20), false); }},
		{"a pattern, and then a colour", [&](MCContext& c)
		{
			c . setforeground(k_red); c . setfillstyle(FillTiled, t_pattern, 3, 2); c . fillrect(MCRectangleMake(4, 5, 30, 10), false);
			c . setforeground(k_red); c . setfillstyle(FillSolid, nil, 0, 0); c . fillrect(MCRectangleMake(4, 18, 30, 10), false);
		}},
		{"a pattern that is missing", [&](MCContext& c) { c . setforeground(k_red); c . setfillstyle(FillStippled, nil, 0, 0); c . fillrect(MCRectangleMake(4, 5, 30, 20), false); }},
		{"gradients", [&](MCContext& c)
		{
			c . setquality(QUALITY_SMOOTH);
			for(Gradient& t_gradient : t_gradients)
			{
				int i = (int)(&t_gradient - t_gradients);
				c . setforeground(k_red);
				c . setgradient(&t_gradient . fill);
				c . fillrect(MCRectangleMake((int16_t)(i * 5), 5, 5, 20), false);
				c . setgradient(nullptr);
			}
		}},
		{"what is seen through", [&](MCContext& c)
		{
			c . setforeground(k_red); c . fillrect(MCRectangleMake(4, 5, 20, 20), false);
			c . setopacity(100); c . begin(true); c . setopacity(255);
			c . setforeground(k_blue); c . fillrect(MCRectangleMake(14, 8, 20, 10), false);
			c . end();
		}},
		{"what comes after that", [&](MCContext& c)
		{
			c . setopacity(100); c . setfunction(GXblendDifference); c . begin(true); c . setopacity(255); c . setfunction(GXcopy);
			c . setforeground(k_blue); c . fillrect(MCRectangleMake(4, 5, 20, 10), false);
			c . end();
			c . setopacity(255); c . setfunction(GXcopy);
			c . setforeground(k_red); c . fillrect(MCRectangleMake(14, 8, 20, 10), false);
		}},
		{"inks", [&](MCContext& c)
		{
			c . setforeground(k_red); c . fillrect(MCRectangleMake(4, 5, 20, 20), false);
			c . setfunction(GXblendDifference); c . begin(true); c . setfunction(GXblendSrcOver);
			c . setforeground(colour_of(200, 90, 40)); c . fillrect(MCRectangleMake(14, 8, 20, 10), false);
			c . end();
		}},
		{"a shadow", [&](MCContext& c)
		{
			c . setforeground(k_green); c . fillrect(MCRectangleMake(0, 0, 20, 30), false);
			if (c . begin_with_effects(&t_shadow, MCRectangleMake(8, 8, 16, 12)))
			{
				c . setforeground(k_red); c . fillrect(MCRectangleMake(8, 8, 16, 12), false);
				c . end();
			}
		}},
		{"a part of the card", [&](MCContext& c)
		{
			c . save(); c . cliprect(MCRectangleMake(5, 6, 10, 10)); c . fillrect(MCRectangleMake(0, 0, 40, 30), false); c . restore();
			c . setforeground(k_red); c . fillrect(MCRectangleMake(20, 20, 40, 30), false);
		}},
	};
	for(auto& t_drawing : k_drawings)
		EXPECT_EQ(difference(mixed(seen_through(t_drawing . draw)), shown(seen_through(t_drawing . draw))), "") << t_drawing . name;

	MCPatternRelease(t_pattern);
	MCGImageRelease(t_opaque);
	MCGImageRelease(t_with_holes);
	MCGImageRelease(t_clear);
}

// What the printer has drawn itself is in the picture of a thing above it too
TEST_F(printed_drawing, a_picture_has_what_lies_under_it)
{
	paper . clear_pictures = true;
	Gradient t_gradient(kMCGradientKindDiamond, 100);
	Drawing t_draw = [&](MCContext& p_card)
	{
		draw_object(p_card, 255, GXcopy, [](MCContext& c)
		{
			c . setlineatts(4, LineSolid, CapButt, JoinMiter);
			c . setmiterlimit(10);
			c . setforeground(k_green);
			c . fillrect(MCRectangleMake(1, 1, 18, 28), true);
			c . fillroundrect(MCRectangleMake(20, 1, 18, 13), 8, true);
			c . fillarc(MCRectangleMake(20, 15, 18, 13), 0, 360, true);
			c . setforeground(k_red);
			c . drawrect(MCRectangleMake(1, 1, 18, 28), true);
			c . drawroundrect(MCRectangleMake(20, 1, 18, 13), 8, true);
			c . drawarc(MCRectangleMake(20, 15, 18, 13), 0, 360, true);
		});
		draw_object(p_card, 255, GXcopy, [&](MCContext& c)
		{
			c . setgradient(&t_gradient . fill);
			c . setquality(QUALITY_SMOOTH);
			c . fillrect(MCRectangleMake(5, 5, 30, 20), false);
			c . setgradient(nullptr);
		});
	};
	EXPECT_EQ(difference(mixed(t_draw), shown(t_draw)), "");
	EXPECT_EQ(paper . pictures . size(), 1u);
}

// Something that the printer can't do is in an object that is seen through, which the printer can
TEST_F(printed_drawing, a_picture_in_a_group)
{
	paper . groups = true;
	paper . holes = true;
	paper . clear_pictures = true;
	Gradient t_gradient(kMCGradientKindDiamond);
	Drawing t_diamond = [&](MCContext& c)
	{
		c . setgradient(&t_gradient . fill);
		c . setquality(QUALITY_SMOOTH);
		c . fillrect(MCRectangleMake(5, 5, 20, 20), false);
		c . setgradient(nullptr);
	};
	EXPECT_EQ(printed([&](MCContext& p_card)
	{
		draw_object(p_card, 255, GXcopy, [](MCContext& c) { c . setforeground(k_red); c . fillrect(MCRectangleMake(0, 0, 40, 30), false); });
		draw_object(p_card, 51, GXcopy, [&](MCContext& c)
		{
			c . setforeground(k_blue);
			c . fillrect(MCRectangleMake(0, 0, 10, 10), false);
			t_diamond(c);
		});
	}), Lines({
		"fill from 0,0 to 40,0 to 40,30 to 0,30 close; #ff0000",
		"group ink 2 at 0.2",
		"fill from 0,0 to 10,0 to 10,10 to 0,10 close; #0000ff",
		"picture 160,120 with holes by 0.25,0,0,0.25",
		"grouped",
	}));
	ASSERT_EQ(paper . pictures . size(), 1u);
	// (its opacity is that of the group, which the printer sees to)
	EXPECT_EQ(difference(paper . pictures[0], shown(t_diamond)), "");
}

// What is mixed with the colours under it is not apart from them in a group that is seen
// through: all of the group is one picture then
TEST_F(printed_drawing, an_ink_and_an_effect_in_a_group)
{
	paper . groups = true;
	paper . holes = true;
	paper . clear_pictures = true;

	MCBitmapEffects t_glow;
	memset(&t_glow, 0, sizeof(t_glow));
	t_glow . mask = kMCBitmapEffectTypeOuterGlowBit;
	MCGlowEffect& t_outer_glow = t_glow . effects[kMCBitmapEffectTypeOuterGlow] . glow;
	t_outer_glow . color = 0xFFFFFF00;
	t_outer_glow . size = 5;
	t_outer_glow . spread = 80;

	Drawing t_square = [](MCContext& c) { c . setforeground(k_red); c . fillrect(MCRectangleMake(10, 10, 12, 10), false); };
	auto t_seen_through = [](const Drawing& p_above) -> Drawing
	{
		return [p_above](MCContext& p_card)
		{
			draw_object(p_card, 255, GXcopy, [](MCContext& c) { c . setforeground(k_green); c . fillrect(MCRectangleMake(0, 0, 40, 30), false); });
			draw_object(p_card, 100, GXcopy, [&](MCContext& c)
			{
				c . setforeground(k_blue);
				c . fillrect(MCRectangleMake(0, 0, 20, 20), false);
				p_above(c);
			});
		};
	};

	// (no printer has this ink)
	Drawing t_with_ink = t_seen_through([&](MCContext& c) { draw_object(c, 255, GXaddOver, t_square); });
	EXPECT_EQ(printed(t_with_ink), Lines({
		"fill from 0,0 to 40,0 to 40,30 to 0,30 close; #008000",
		"picture 160,120 with holes by 0.25,0,0,0.25",
	}));
	ASSERT_EQ(paper . pictures . size(), 1u);
	EXPECT_EQ(difference(paper . pictures[0], shown(t_with_ink)), "");

	for (auto t_mode : {kMCBitmapEffectBlendModeNormal, kMCBitmapEffectBlendModeMultiply})
	{
		t_outer_glow . blend_mode = t_mode;
		Drawing t_with_glow = [&](MCContext& c)
		{
			if (c . begin_with_effects(&t_glow, MCRectangleMake(10, 10, 12, 10)))
			{
				t_square(c);
				c . end();
			}
		};
		Lines t_lines = printed(t_seen_through(t_with_glow));
		ASSERT_EQ(paper . pictures . size(), 1u);
		if (t_mode == kMCBitmapEffectBlendModeNormal)
		{
			// it is as it would be on nothing, and the printer lays it over the rest of the group
			EXPECT_EQ(t_lines . size(), 5u);
			EXPECT_EQ(t_lines[1], "group ink 2 at 0.392157");
			EXPECT_EQ(t_lines . back(), "grouped");
		}
		else
		{
			EXPECT_EQ(t_lines . size(), 2u);
			EXPECT_EQ(difference(paper . pictures[0], shown(t_seen_through(t_with_glow))), "");
		}
	}
}

// A link is a place on the page, whether the printer draws the text there or gets a picture
TEST_F(printed_drawing, links_in_a_picture)
{
	paper . clear_pictures = true;
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		draw_object(p_card, 200, GXcopy, [](MCContext& c)
		{
			c . drawlink(MCSTR("first"), MCRectangleMake(3, 4, 20, 8));
			draw_object(c, 200, GXcopy, [](MCContext& d) { d . drawlink(MCSTR("second"), MCRectangleMake(3, 14, 20, 8)); });
			c . fillrect(MCRectangleMake(0, 0, 40, 30), false);
		});
	}), Lines({
		"picture 160,120 clear by 0.25,0,0,0.25",
		"link first of type 0 in 3,4,23,12",
		"link second of type 0 in 3,14,23,22",
	}));
}

// A line of one point is a dot with corners, as large as the line is wide (MM-2013-11-21:
// [[ Bug 11395 ]])
TEST_F(printed_drawing, a_dot)
{
	MCPoint t_point = {10, 12};
	EXPECT_EQ(printed([&t_point](MCContext& p_card)
	{
		p_card . setforeground(k_red);
		p_card . drawlines(&t_point, 1, false);
		p_card . setlineatts(5, LineSolid, CapRound, JoinRound);
		p_card . drawlines(&t_point, 1, true);
		p_card . setlineatts(4, LineSolid, CapRound, JoinRound);
		p_card . drawlines(&t_point, 1, false);
	}), Lines({
		"fill from 10,12 to 11,12 to 11,13 to 10,13 close; #ff0000",
		"fill from 8,10 to 13,10 to 13,15 to 8,15 close; #ff0000",
		"fill from 8.5,10.5 to 12.5,10.5 to 12.5,14.5 to 8.5,14.5 close; #ff0000",
	}));

	// (the screen makes it a quarter of a pixel larger)
	paper . clear_pictures = true;
	Drawing t_dot = [&t_point](MCContext& c) { c . setlineatts(5, LineSolid, CapRound, JoinRound); c . drawlines(&t_point, 1, false); };
	Drawing t_square = [](MCContext& c) { c . fillrect(MCRectangleMake(8, 10, 5, 5), false); };
	EXPECT_EQ(difference(mixed(seen_through(t_dot)), shown(seen_through(t_square))), "");
}

TEST_F(printed_drawing, pictures)
{
	MCGImageRef t_opaque = image_of(12, 9);
	MCGImageRef t_with_holes = image_of(12, 9, [](uint32_t x, uint32_t y) { return (x + y) % 3 == 0 ? 0 : 255; });
	MCGImageRef t_clear = image_of(12, 9, [](uint32_t x, uint32_t y) { return (uint8_t)(x * y); });
	char t_data[] = "(its file)";
	MCImageDescriptor t_jpeg = descriptor_of(t_opaque);
	t_jpeg . data_type = kMCImageDataJPEG;
	t_jpeg . data_bits = t_data;
	t_jpeg . data_size = 10;
	MCImageDescriptor t_turned = descriptor_of(t_opaque);
	t_turned . has_transform = true;
	t_turned . transform = MCGAffineTransformMake(0, 2, -2, 0, 10, 0);

	Drawing t_draw = [&](MCContext& p_card)
	{
		p_card . drawimage(descriptor_of(t_opaque), 0, 0, 12, 9, 3, 4);
		// (a part of it, that is cut off by the card too)
		p_card . drawimage(descriptor_of(t_opaque), 2, 1, 8, 7, 35, 4);
		p_card . drawimage(t_turned, 0, 0, 20, 20, 5, 6);
		p_card . drawimage(descriptor_of(t_with_holes), 0, 0, 12, 9, 3, 4);
		p_card . drawimage(descriptor_of(t_clear), 0, 0, 12, 9, 3, 4);
		p_card . drawimage(t_jpeg, 0, 0, 12, 9, 3, 4);
	};
	paper . holes = true;
	paper . clear_pictures = true;
	EXPECT_EQ(printed(t_draw), Lines({
		"picture 12,9 at 3,4 in 3,4,15,13",
		"picture 12,9 at 33,3 in 35,4,40,11",
		"picture 12,9 by 0,-2,2,0 at 15,6 in 5,6,25,26",
		"picture 12,9 with holes at 3,4 in 3,4,15,13",
		"picture 12,9 clear at 3,4 in 3,4,15,13",
		"picture 12,9 at 3,4 in 3,4,15,13",
	}));
	ASSERT_EQ(paper . pictures . size(), 6u);
	EXPECT_EQ(paper . pictures[4] . Cover(5, 6), 30);

	paper . jpegs = true;
	paper . holes = false;
	paper . clear_pictures = false;
	EXPECT_EQ(printed(t_draw), Lines({
		"picture 12,9 at 3,4 in 3,4,15,13",
		"picture 12,9 at 33,3 in 35,4,40,11",
		"picture 12,9 by 0,-2,2,0 at 15,6 in 5,6,25,26",
		"picture 48,36 with holes by 0.25,0,0,0.25 at 3,4 in 3,4,15,13",
		"picture 48,36 with holes by 0.25,0,0,0.25 at 3,4 in 3,4,15,13",
		"picture 12,9 jpeg (its file) at 3,4 in 3,4,15,13",
	}));
	MCGImageRelease(t_opaque);
	MCGImageRelease(t_with_holes);
	MCGImageRelease(t_clear);
}

// What a widget draws comes as a picture of its own size
TEST_F(printed_drawing, what_draws_on_a_picture_itself)
{
	paper . clear_pictures = true;
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . setclip(MCRectangleMake(5, 6, 10, 8));
		MCGContextRef t_context = nil;
		ASSERT_TRUE(p_card . lockgcontext(t_context));
		MCGContextSetFillRGBAColor(t_context, 1, 0, 0, 0.5);
		MCGContextAddRectangle(t_context, MCGRectangleMake(6, 7, 100, 100));
		MCGContextFill(t_context);
		p_card . unlockgcontext(t_context);
		EXPECT_EQ(p_card . getclip() . width, 10);
	}), Lines({"picture 10,8 clear at 5,6 in 5,6,15,14"}));
	ASSERT_EQ(paper . pictures . size(), 1u);
	EXPECT_EQ(paper . pictures[0] . Cover(0, 0), 0);
	EXPECT_EQ(paper . pictures[0] . Cover(1, 1), 127);
	EXPECT_EQ(paper . pictures[0] . Cover(9, 7), 127);
}

// Pictures for screens with more pixels ("name@2x.png") are as large as the plain ones, and one
// with a centre grows in its centre only
TEST_F(printed_drawing, pictures_with_a_density_or_a_centre)
{
	MCGImageRef t_image = image_of(12, 9);
	MCImageDescriptor t_dense = descriptor_of(t_image);
	t_dense . x_scale = 2;
	t_dense . y_scale = 3;
	MCImageDescriptor t_turned = t_dense;
	t_turned . has_transform = true;
	t_turned . transform = MCGAffineTransformMake(0, 2, -2, 0, 10, 0);
	MCImageDescriptor t_centred = descriptor_of(t_image);
	t_centred . has_transform = true;
	t_centred . transform = MCGAffineTransformMake(2, 0, 0, 2, 0, 0);
	t_centred . has_center = true;
	t_centred . center = MCGRectangleMake(4, 3, 4, 3);
	EXPECT_EQ(printed([&](MCContext& p_card)
	{
		p_card . drawimage(t_dense, 0, 0, 6, 3, 3, 4);
		p_card . drawimage(t_turned, 0, 0, 20, 20, 3, 4);
		p_card . drawimage(t_centred, 0, 0, 24, 18, 3, 4);
	}), Lines({
		"picture 12,9 by 0.5,0,0,0.333333 at 3,4 in 3,4,9,7",
		"picture 12,9 by 0,-0.666667,1,0 at 13,4 in 3,4,23,24",
		"picture 96,72 with holes by 0.25,0,0,0.25 at 3,4 in 3,4,27,22",
	}));
	MCGImageRelease(t_image);
}

// (where there is nothing to draw on, the widget is passed over)
TEST_F(printed_drawing, a_widget_beside_the_page)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . save();
		p_card . cliprect(MCRectangleMake(5, 6, 0, 0));
		MCGContextRef t_context = nil;
		if (p_card . lockgcontext(t_context))
			p_card . unlockgcontext(t_context);
		p_card . restore();
		p_card . fillrect(MCRectangleMake(1, 2, 3, 4), false);
	}), Lines({"fill from 1,2 to 4,2 to 4,6 to 1,6 close; #000000"}));
}

TEST_F(printed_drawing, links_of_a_field)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		p_card . drawlink(MCSTR("https://example.org/"), MCRectangleMake(3, 4, 20, 8));
		MCAutoStringRef t_name;
		const unichar_t k_name[] = {0x5E9, 0x5DC};
		ASSERT_TRUE(MCStringCreateWithChars(k_name, 2, &t_name));
		p_card . drawlink(*t_name, MCRectangleMake(30, 4, 20, 8));
	}), Lines({
		"link https://example.org/ of type 0 in 3,4,23,12",
		"link \xD7\xA9\xD7\x9C of type 0 in 30,4,50,12",
	}));
}

////////////////////////////////////////////////////////////////////////////////

// Text, which the printer gets letter by letter, with the characters that they are for

#if defined(_LINUX_DESKTOP)

extern "C" int initialise_weak_link_glib();
extern "C" int initialise_weak_link_gobject();
extern void MCU_finalize_names();

class printed_text: public printed_drawing
{
protected:
	void SetUp() override
	{
		printed_drawing::SetUp();
		ASSERT_TRUE(MCSInitialize());
		X_initialize_names();
		// (Pango is loaded with the list of fonts)
		ASSERT_TRUE(initialise_weak_link_glib() != 0 && initialise_weak_link_gobject() != 0);
		MCGraphicsInitialize();
		ASSERT_TRUE(MCFontInitialize());
		ASSERT_TRUE(MCFontCreate(MCNAME("DejaVu Sans"), kMCFontStyleBold, 9, m_font));
	}

	void TearDown() override
	{
		MCFontRelease(m_font);
		MCFontFinalize();
		MCGraphicsFinalize();
		MCU_finalize_names();
		printed_drawing::TearDown();
	}

	MCStringRef string(std::initializer_list<unichar_t> p_characters)
	{
		MCStringRef t_string = nil;
		EXPECT_TRUE(MCStringCreateWithChars(p_characters . begin(), p_characters . size(), t_string));
		return t_string;
	}

	MCFontRef m_font = nil;
};

TEST_F(printed_text, text)
{
	MCAutoStringRef t_hebrew;
	t_hebrew . Give(string({0x5E9, 0x5DC, 0x5D5, 0x5DD, ' ', '1', '2'}));
	EXPECT_EQ(printed([&](MCContext& p_card)
	{
		p_card . setforeground(k_red);
		p_card . drawtext(3, 14, MCSTR("Office"), m_font, false, kMCDrawTextNoBreak);
		p_card . setforeground(k_blue);
		p_card . drawtext_substring(3.5, 24, MCSTR("Office"), MCRangeMake(1, 3), m_font, false, kMCDrawTextBreak);
		p_card . drawtext(3, 28, *t_hebrew, m_font, false, kMCDrawTextNoBreak, kMCDrawTextDirectionRTL);
		// (nothing at all)
		p_card . drawtext(3, 14, kMCEmptyString, m_font, false);
	}), Lines({
		"text Office; #ff0000; 9 at 3,14",
		"text ffi; #0000ff; 9 at 3,24",
		"text 12; #0000ff; 9 at 3,28",
		"text \xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D ; #0000ff; 9 at 3,28",
	}));
}

TEST_F(printed_text, a_picture_of_what_the_screen_shows)
{
	paper . clear_pictures = true;
	MCAutoStringRef t_hebrew;
	t_hebrew . Give(string({0x5E9, 0x5DC, 0x5D5, 0x5DD, ' ', '1', '2'}));
	struct
	{
		const char *name;
		Drawing draw;
	}
	k_drawings[] =
	{
		{"a word", [&](MCContext& c) { c . setforeground(k_red); c . drawtext(3, 14, MCSTR("Office"), m_font, false, kMCDrawTextNoBreak); }},
		{"a word that is written from right to left", [&](MCContext& c) { c . drawtext(3, 14, *t_hebrew, m_font, false, kMCDrawTextNoBreak, kMCDrawTextDirectionRTL); }},
		{"a word on a colour of its own", [&](MCContext& c) { c . setforeground(k_red); c . setbackground(k_green); c . drawtext(3, 14, MCSTR("Office"), m_font, true, kMCDrawTextNoBreak); }},
	};
	for(auto& t_drawing : k_drawings)
	{
		Picture t_shown = shown(seen_through(t_drawing . draw));
		int t_drawn = 0;
		for(uint32_t t_pixel : t_shown . pixels)
			t_drawn += t_pixel != 0;
		EXPECT_GT(t_drawn, 1000) << t_drawing . name;
		EXPECT_EQ(difference(mixed(seen_through(t_drawing . draw)), t_shown), "") << t_drawing . name;
	}
}

#endif

////////////////////////////////////////////////////////////////////////////////

// Nothing of a card, a line of it, and a card made as small as nothing: there is no scale
// for them
TEST_F(printed_drawing, nothing_of_a_card)
{
	Drawing t_draw = [](MCContext& p_card) { p_card . fillrect(MCRectangleMake(0, 0, 40, 30), false); p_card . drawline(1, 2, 30, 20); };
	for(MCPrinterRectangle t_rect : {MCPrinterRectangle{10, 10, 10, 10}, {10, 10, 30, 10}, {10, 10, 10, 30}})
	{
		EXPECT_EQ(printed(t_draw, t_rect, t_rect), Lines());
		EXPECT_EQ(printed(t_draw, t_rect), Lines());
		EXPECT_EQ(printed(t_draw, {0, 0, 40, 30}, t_rect), Lines());
	}
}

// (Only a damaged stack has such dashes. cairo takes none of them)
TEST_F(printed_drawing, dashes_without_a_length)
{
	EXPECT_EQ(printed([](MCContext& p_card)
	{
		uint1 t_dashes[2] = {0, 0};
		p_card . setlineatts(2, LineOnOffDash, CapRound, JoinMiter);
		p_card . setdashes(0, t_dashes, 2);
		p_card . drawline(1, 2, 3, 4);
	}), Lines({"stroke from 1.5,2.5 to 3.5,4.5; #000000; 2 round miter 10"}));
}

// The pages of a job: one is begun by the first thing that is on it

TEST_F(printed_drawing, pages)
{
	Drawing t_line = [](MCContext& p_card) { p_card . drawline(1, 2, 3, 4); };
	MCPrinterDevice *t_device = begin();
	EXPECT_EQ(paper . lines, Lines({"document test"}));
	// Two cards on the first page, none on the second, and only a place on the third
	EXPECT_EQ(print(t_device, t_line), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(print(t_device, [](MCContext&) {}), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(print(t_device, t_line), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(t_device -> Show(), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(t_device -> Show(), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(t_device -> Anchor("here", 5.5, 6), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(t_device -> Link("there", {1, 2, 3, 4}, kMCPrinterLinkAnchor), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(t_device -> Bookmark("Chapter 1", 7, 8.5, 2, true), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(m_printer -> DoEndPrint(t_device), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(paper . lines, Lines({
		"document test",
		"page 612,792",
		"stroke from 1.5,2.5 to 3.5,4.5; #000000; 1 butt miter 10",
		"stroke from 1.5,2.5 to 3.5,4.5; #000000; 1 butt miter 10",
		"shown",
		"page 612,792",
		"shown",
		"page 612,792",
		"anchor here at 5.5,6",
		"link there of type 1 in 1,2,3,4",
		"bookmark Chapter 1 at 7,8.5 depth 2 closed",
		"shown",
		"finished",
	}));

	// Nothing at all
	paper . lines . clear();
	t_device = begin();
	EXPECT_EQ(m_printer -> DoEndPrint(t_device), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(paper . lines, Lines({"document test", "finished"}));

	// A link and a bookmark can be the first of a page too
	for(int i = 0; i < 2; i++)
	{
		paper . lines . clear();
		t_device = begin();
		if (i == 0)
			EXPECT_EQ(t_device -> Link("there", {1, 2, 3, 4}, kMCPrinterLinkURI), PRINTER_RESULT_SUCCESS);
		else
			EXPECT_EQ(t_device -> Bookmark("Chapter 1", 7, 8.5, 0, false), PRINTER_RESULT_SUCCESS);
		EXPECT_EQ(m_printer -> DoEndPrint(t_device), PRINTER_RESULT_SUCCESS);
		EXPECT_EQ(paper . lines, Lines({
			"document test",
			"page 612,792",
			i == 0 ? "link there of type 2 in 1,2,3,4" : "bookmark Chapter 1 at 7,8.5 depth 0",
			"shown",
			"finished",
		}));
	}
}

TEST_F(printed_drawing, a_page_is_as_the_printer_is_set)
{
	MCPrinter *t_printer = MCPrintingGetPrinter();
	t_printer -> SetPageSize(300, 200);
	t_printer -> SetPageScale(2);
	MCPrinterDevice *t_device = begin();
	EXPECT_EQ(t_device -> Show(), PRINTER_RESULT_SUCCESS);
	t_printer -> SetPageOrientation(PRINTER_ORIENTATION_LANDSCAPE);
	EXPECT_EQ(t_device -> Show(), PRINTER_RESULT_SUCCESS);
	t_printer -> SetPageOrientation(PRINTER_ORIENTATION_REVERSE_LANDSCAPE);
	// (the page is 100 by 150 of the units that a card is placed in)
	EXPECT_EQ(print(t_device, [](MCContext& p_card) { p_card . drawline(1, 2, 3, 4); }, {0, 0, 400, 300}, {0, 0, 400, 300}), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(m_printer -> DoEndPrint(t_device), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(paper . lines, Lines({
		"document test",
		"page 300,200 scale 2",
		"shown",
		"page 200,300 scale 2",
		"shown",
		"page 200,300 scale 2",
		"stroke from 1.5,2.5 to 3.5,4.5; #000000; 1 butt miter 10 in 0,0,100,150",
		"shown",
		"finished",
	}));
}

// An object whose pattern is missing is drawn in dots of its two colours, which is for the
// screen's code to do
TEST_F(printed_drawing, a_pattern_that_is_missing)
{
	Drawing t_draw = [](MCContext& p_card)
	{
		p_card . setforeground(k_red);
		p_card . setfillstyle(FillStippled, nil, 0, 0);
		p_card . fillrect(MCRectangleMake(0, 0, 40, 30), false);
	};
	EXPECT_EQ(printed(t_draw), Lines({"picture 160,120 with holes by 0.25,0,0,0.25"}));
	ASSERT_EQ(paper . pictures . size(), 1u);
	EXPECT_EQ(difference(paper . pictures[0], shown(t_draw)), "");
}

TEST_F(printed_drawing, a_job_has_a_file_and_options)
{
	MCAutoArrayRef t_options;
	ASSERT_TRUE(MCArrayCreateMutable(&t_options));
	MCAutoStringRef t_title;
	const unichar_t k_title[] = {'A', 0x3B1};
	ASSERT_TRUE(MCStringCreateWithChars(k_title, 2, &t_title));
	ASSERT_TRUE(MCArrayStoreValue(*t_options, false, MCNAME("title"), *t_title));
	ASSERT_TRUE(MCArrayStoreValue(*t_options, false, MCNAME("author"), MCNAME("Nobody")));
	m_printer -> SetDeviceOptions(*t_options);
	m_printer -> SetDeviceOutput(PRINTER_OUTPUT_FILE, MCSTR("/tmp/test.pdf"));
	EXPECT_EQ(m_printer -> DoEndPrint(begin()), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(paper . lines, Lines({"document test to /tmp/test.pdf author=Nobody title=A\xCE\xB1", "finished"}));

	// A value that is no text
	paper . lines . clear();
	ASSERT_TRUE(MCArrayStoreValue(*t_options, false, MCNAME("title"), kMCTrue));
	m_printer -> SetDeviceOptions(*t_options);
	MCPrinterDevice *t_device = nullptr;
	EXPECT_EQ(m_printer -> DoBeginPrint(MCSTR("test"), t_device), PRINTER_RESULT_ERROR);
	EXPECT_EQ(t_device, nullptr);
	EXPECT_EQ(paper . lines, Lines());

	m_printer -> SetDeviceOptions(nil);
	EXPECT_EQ(m_printer -> DoEndPrint(begin()), PRINTER_RESULT_SUCCESS);
	EXPECT_EQ(paper . lines, Lines({"document test to /tmp/test.pdf", "finished"}));
}

// Once a job is cancelled, nothing more of it goes to the printer
TEST_F(printed_drawing, a_job_that_is_cancelled)
{
	Drawing t_line = [](MCContext& p_card) { p_card . drawline(1, 2, 3, 4); };
	MCPrinterDevice *t_device = begin();
	MCContext *t_context = nullptr;
	ASSERT_EQ(t_device -> Begin({0, 0, 40, 30}, {0, 0, 40, 30}, t_context), PRINTER_RESULT_SUCCESS);
	t_line(*t_context);
	EXPECT_EQ(t_device -> Cancel(), PRINTER_RESULT_CANCEL);
	Lines t_lines(paper . lines);
	EXPECT_EQ(t_lines, Lines({"document test", "page 612,792", "cancelled"}));
	EXPECT_EQ(t_device -> End(t_context), PRINTER_RESULT_CANCEL);
	EXPECT_EQ(t_device -> Cancel(), PRINTER_RESULT_CANCEL);
	EXPECT_EQ(print(t_device, t_line), PRINTER_RESULT_CANCEL);
	EXPECT_EQ(t_device -> Show(), PRINTER_RESULT_CANCEL);
	EXPECT_EQ(t_device -> Anchor("here", 5.5, 6), PRINTER_RESULT_CANCEL);
	EXPECT_EQ(t_device -> Link("there", {1, 2, 3, 4}, kMCPrinterLinkAnchor), PRINTER_RESULT_CANCEL);
	EXPECT_EQ(t_device -> Bookmark("Chapter 1", 7, 8.5, 2, true), PRINTER_RESULT_CANCEL);
	EXPECT_EQ(m_printer -> DoEndPrint(t_device), PRINTER_RESULT_CANCEL);
	EXPECT_EQ(paper . lines, t_lines);
}

// Whatever the printer fails at is the last thing that it is told, and the job says so
TEST_F(printed_drawing, a_printer_that_fails)
{
	paper . groups = true;
	paper . clear_pictures = true;
	MCGImageRef t_image = image_of(4, 3);
	Drawing t_draw = [&t_image](MCContext& p_card)
	{
		p_card . fillrect(MCRectangleMake(1, 2, 3, 4), false);
		p_card . setopacity(51);
		p_card . begin(true);
		p_card . setopacity(255);
		p_card . drawimage(descriptor_of(t_image), 0, 0, 4, 3, 0, 0);
		p_card . end();
		p_card . drawlink(MCSTR("there"), MCRectangleMake(1, 2, 3, 4));
		p_card . drawline(1, 2, 3, 4);
	};
	const char *k_calls[] = {"document", "page", "fill", "group", "picture", "grouped", "link", "stroke", "anchor", "bookmark", "shown", "finished"};
	const char *k_line_of[] = {"document test", "page 612,792"};
	for(const char *t_call : k_calls)
	{
		SCOPED_TRACE(t_call);
		Paper t_paper;
		t_paper . groups = true;
		t_paper . clear_pictures = true;
		t_paper . fails_at = t_call;
		MCCustomPrinter t_printer(MCSTR("paper"), &t_paper);
		t_printer . Initialize();
		MCPrinterDevice *t_device = nullptr;
		MCPrinterResult t_result = t_printer . DoBeginPrint(MCSTR("test"), t_device);
		if (t_call == k_calls[0])
		{
			EXPECT_EQ(t_result, PRINTER_RESULT_ERROR);
			EXPECT_EQ(t_device, nullptr);
			EXPECT_EQ(t_paper . lines, Lines({k_line_of[0]}));
			continue;
		}
		ASSERT_EQ(t_result, PRINTER_RESULT_SUCCESS);
		EXPECT_EQ(t_device -> Error(), nullptr);

		// (each step after the one that fails says so too)
		bool t_failed = false;
		auto t_step = [&](std::initializer_list<const char *> p_calls, MCPrinterResult p_result)
		{
			for(const char *t_one : p_calls)
				t_failed = t_failed || strcmp(t_one, t_call) == 0;
			EXPECT_EQ(p_result, t_failed ? PRINTER_RESULT_ERROR : PRINTER_RESULT_SUCCESS);
		};
		t_step({"page", "fill", "group", "picture", "grouped", "link", "stroke"}, print(t_device, t_draw));
		t_step({"anchor"}, t_device -> Anchor("here", 5.5, 6));
		t_step({}, t_device -> Link("there", {1, 2, 3, 4}, kMCPrinterLinkAnchor));
		t_step({"bookmark"}, t_device -> Bookmark("Chapter 1", 7, 8.5, 2, true));
		t_step({"shown"}, t_device -> Show());
		if (t_failed)
		{
			EXPECT_STREQ(t_device -> Error(), "out of paper");
			EXPECT_EQ(t_device -> Cancel(), PRINTER_RESULT_ERROR);
		}
		t_step({"finished"}, t_printer . DoEndPrint(t_device));
		EXPECT_EQ(t_paper . lines . back() . substr(0, strlen(t_call)), t_call);
	}
	MCGImageRelease(t_image);
}

#endif  // !MODE_SERVER
