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

#ifndef PRINTED_CARD_H
#define PRINTED_CARD_H

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "bitmapeffect.h"
#include "context.h"
#include "customprinter.h"
#include "gradient.h"
#include "graphics_util.h"
#include "graphicscontext.h"
#include "imagelist.h"
#include "path.h"

#include <functional>
#include <string>
#include <vector>

// What the tests of printing draw on a card of 40 by 30 points, and what it is on the screen

namespace printed_card
{

typedef std::function<void(OXTContext&)> Drawing;

// The pixels of a picture, a word for each
struct CardPicture
{
	uint32_t width = 0;
	uint32_t height = 0;
	std::vector<uint32_t> pixels;

	// How clear a pixel is not: 0 where there is nothing, and 255 where nothing shows through.
	// (It is the last byte of a pixel on every system.)
	int Cover(uint32_t x, uint32_t y) const { return pixels[y * width + x] >> 24; }
};

inline CardPicture picture(uint32_t p_width, uint32_t p_height, const void *p_data)
{
	CardPicture t_picture;
	t_picture . width = p_width;
	t_picture . height = p_height;
	t_picture . pixels . assign((const uint32_t *)p_data, (const uint32_t *)p_data + p_width * p_height);
	return t_picture;
}

// Empty if the two are the same picture
inline std::string difference(const CardPicture& p_paper, const CardPicture& p_screen)
{
	if (p_paper . width != p_screen . width || p_paper . height != p_screen . height)
		return std::to_string(p_paper . width) + "," + std::to_string(p_paper . height) + " pixels on paper, " +
			std::to_string(p_screen . width) + "," + std::to_string(p_screen . height) + " on the screen";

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

inline OXTColor colour_of(uint8_t p_red, uint8_t p_green, uint8_t p_blue)
{
	OXTColor t_color;
	t_color . red = (uint16_t)(p_red * 257);
	t_color . green = (uint16_t)(p_green * 257);
	t_color . blue = (uint16_t)(p_blue * 257);
	return t_color;
}

inline const OXTColor k_red = colour_of(255, 0, 0);
inline const OXTColor k_green = colour_of(0, 128, 0);
inline const OXTColor k_blue = colour_of(0, 0, 255);

// A picture in which every pixel is of another colour. p_cover says how clear each is not
inline OXTGImageRef image_of(uint32_t p_width, uint32_t p_height, std::function<uint8_t(uint32_t x, uint32_t y)> p_cover = nullptr)
{
	OXTGRaster t_raster;
	t_raster . format = p_cover ? kOXTGRasterFormat_ARGB : kOXTGRasterFormat_xRGB;
	t_raster . width = p_width;
	t_raster . height = p_height;
	t_raster . stride = p_width * 4;
	std::vector<uint32_t> t_pixels;
	for(uint32_t y = 0; y < p_height; y++)
		for(uint32_t x = 0; x < p_width; x++)
			t_pixels . push_back(OXTGPixelPackNative((uint8_t)(x * 20), (uint8_t)(y * 25), (uint8_t)(x * y), p_cover ? p_cover(x, y) : 255));
	if (p_cover)
		for(uint32_t& t_pixel : t_pixels)
			t_pixel = OXTGPixelPreMultiplyNative(t_pixel);
	t_raster . pixels = &t_pixels[0];

	OXTGImageRef t_image = nil;
	EXPECT_TRUE(OXTGImageCreateWithRaster(t_raster, t_image));
	return t_image;
}

inline OXTImageDescriptor descriptor_of(OXTGImageRef p_image)
{
	OXTImageDescriptor t_descriptor = OXTImageDescriptor();
	t_descriptor . filter = kOXTGImageFilterNone;
	t_descriptor . x_scale = t_descriptor . y_scale = 1;
	t_descriptor . image = p_image;
	t_descriptor . data_type = kOXTImageDataNone;
	return t_descriptor;
}

// A gradient from red to blue, that is as clear as p_alpha says at its end
struct Gradient
{
	explicit Gradient(OXTGradientFillKind p_kind, uint8_t p_alpha = 255)
	{
		memset(&fill, 0, sizeof(fill));
		stops[0] . offset = 0;
		stops[0] . color = 0xFFFF0000;
		stops[1] . offset = STOP_INT_MAX;
		stops[1] . color = p_alpha << 24 | 0x0000FF;
		fill . kind = p_kind;
		fill . quality = kOXTGradientQualityNormal;
		fill . repeat = 1;
		fill . ramp = stops;
		fill . ramp_length = 2;
		fill . origin . x = 5, fill . origin . y = 6;
		fill . primary . x = 25, fill . primary . y = 6;
		fill . secondary . x = 5, fill . secondary . y = 26;
	}

	OXTGradientFill fill;
	OXTGradientFillStop stops[2];
};

////////////////////////////////////////////////////////////////////////////////

// Draws an object with nothing set yet
inline void draw_with_defaults(OXTContext& x_card, const Drawing& p_draw)
{
	x_card . setopacity(255);
	x_card . setfunction(GXcopy);
	x_card . setforeground(colour_of(0, 0, 0));
	x_card . setfillstyle(FillSolid, nil, 0, 0);
	x_card . setlineatts(0, LineSolid, CapButt, JoinBevel);
	x_card . setquality(QUALITY_DEFAULT);
	p_draw(x_card);
}

// Draws an object with an opacity and an ink of its own
inline void draw_object(OXTContext& x_card, uint8_t p_opacity, uint8_t p_ink, const Drawing& p_draw)
{
	x_card . setopacity(p_opacity);
	x_card . setfunction(p_ink);
	x_card . begin(true);
	draw_with_defaults(x_card, p_draw);
	x_card . end();
}

// The same as one that is seen through a little, so that this is no printer for it
inline Drawing seen_through(const Drawing& p_draw)
{
	return [p_draw](OXTContext& x_card) { draw_object(x_card, 254, GXcopy, p_draw); };
}

// The picture that the screen's code makes of the card
inline CardPicture shown(const Drawing& p_draw)
{
	CardPicture t_picture;
	OXTGContextRef t_pixels = nil;
	EXPECT_TRUE(OXTGContextCreate(160, 120, true, t_pixels));
	OXTGContextScaleCTM(t_pixels, 4, 4);
	{
		OXTGraphicsContext t_screen(t_pixels);
		t_screen . setclip(OXTRectangleMake(0, 0, 40, 30));
		p_draw(t_screen);
	}
	OXTGImageRef t_image = nil;
	OXTGRaster t_raster;
	EXPECT_TRUE(OXTGContextCopyImage(t_pixels, t_image));
	EXPECT_TRUE(OXTGImageGetRaster(t_image, t_raster));
	t_picture = picture(t_raster . width, t_raster . height, t_raster . pixels);
	for(uint32_t& t_pixel : t_picture . pixels)
		t_pixel = OXTGPixelFromNative(kOXTCustomPrinterImagePixelFormat, t_pixel);
	OXTGImageRelease(t_image);
	OXTGContextRelease(t_pixels);
	return t_picture;
}

////////////////////////////////////////////////////////////////////////////////

// Something of each kind that an object draws, each with a name
class CardDrawings
{
public:
	struct Named
	{
		const char *name;
		Drawing draw;
	};
	std::vector<Named> drawings;

	CardDrawings(void);
	CardDrawings(const CardDrawings&) = delete;
	CardDrawings& operator = (const CardDrawings&) = delete;
	~CardDrawings(void);

	// (nil if there is none of that name)
	Drawing Get(const std::string& p_name) const
	{
		for(const Named& t_drawing : drawings)
			if (p_name == t_drawing . name)
				return t_drawing . draw;
		return nullptr;
	}

private:
	uint8_t m_dashes[3] = {5, 3, 1};
	OXTPoint m_corner[3] = {{3, 4}, {30, 6}, {4, 10}};
	OXTPoint m_star[5] = {{20, 2}, {28, 28}, {4, 12}, {36, 12}, {12, 28}};

	OXTGImageRef m_opaque = nil;
	OXTGImageRef m_with_holes = nil;
	OXTGImageRef m_clear = nil;
	OXTImageDescriptor m_plain;
	OXTImageDescriptor m_turned;
	OXTImageDescriptor m_small;
	OXTPatternRef m_pattern = nil;
	Gradient m_gradients[7] =
	{
		Gradient(kOXTGradientKindLinear, 100), Gradient(kOXTGradientKindRadial), Gradient(kOXTGradientKindConical), Gradient(kOXTGradientKindDiamond),
		Gradient(kOXTGradientKindSpiral), Gradient(kOXTGradientKindXY), Gradient(kOXTGradientKindSqrtXY),
	};
	OXTBitmapEffects m_shadow;
};

inline CardDrawings::CardDrawings(void)
{
	m_opaque = image_of(12, 9);
	m_with_holes = image_of(12, 9, [](uint32_t x, uint32_t y) { return (x + y) % 3 == 0 ? 0 : 255; });
	m_clear = image_of(12, 9, [](uint32_t x, uint32_t y) { return (uint8_t)(x * y * 2); });
	m_plain = descriptor_of(m_opaque);
	m_turned = descriptor_of(m_clear);
	m_turned . has_transform = true;
	m_turned . transform = OXTGAffineTransformMake(1.5f, 0.5f, -0.5f, 1.5f, 6, 1);
	m_small = descriptor_of(m_opaque);
	m_small . x_scale = 2;
	m_small . y_scale = 3;

	OXTGRaster t_raster;
	EXPECT_TRUE(OXTGImageGetRaster(m_opaque, t_raster));
	EXPECT_TRUE(OXTPatternCreate(t_raster, 1, kOXTGImageFilterNone, m_pattern));

	for(Gradient& t_gradient : m_gradients)
		t_gradient . fill . ramp = t_gradient . stops;

	memset(&m_shadow, 0, sizeof(m_shadow));
	m_shadow . mask = kOXTBitmapEffectTypeDropShadowBit;
	OXTShadowEffect& t_drop = m_shadow . effects[kOXTBitmapEffectTypeDropShadow] . shadow;
	t_drop . color = 0xC0000000;
	t_drop . blend_mode = kOXTBitmapEffectBlendModeNormal;
	t_drop . size = 3;
	t_drop . spread = 0;
	t_drop . angle = 60;
	t_drop . distance = 4;
	t_drop . knockout = true;

	drawings =
	{
		{"thin lines", [this](OXTContext& c) { c . setforeground(k_red); c . drawline(2, 3, 30, 20); c . setforeground(k_blue); c . drawlines(m_corner, 3, false); }},
		{"line ends", [](OXTContext& c)
		{
			c . setlineatts(6, LineSolid, CapRound, JoinBevel); c . drawline(8, 6, 30, 6);
			c . setlineatts(6, LineSolid, CapProjecting, JoinBevel); c . drawline(8, 14, 30, 14);
			c . setlineatts(6, LineSolid, CapButt, JoinBevel); c . drawline(8, 22, 30, 22);
		}},
		{"line ends beside arrows", [](OXTContext& c)
		{
			c . setlineatts(6, LineSolid, CapRound | NoEndCap, JoinBevel); c . drawline(8, 6, 30, 6);
			c . setlineatts(6, LineSolid, CapButt | NoStartCap, JoinBevel); c . drawline(8, 14, 30, 14);
		}},
		{"dashes, and then none", [this](OXTContext& c)
		{
			c . setdashes(2, m_dashes, 3); c . setlineatts(3, LineOnOffDash, CapButt, JoinRound); c . drawline(2, 5, 36, 5);
			c . setlineatts(3, LineSolid, CapButt, JoinRound); c . drawline(2, 15, 36, 15);
		}},
		{"round corners", [this](OXTContext& c) { c . setlineatts(6, LineSolid, CapButt, JoinRound); c . drawlines(m_corner, 3, false); }},
		{"a corner that is as long as it can be", [this](OXTContext& c) { c . setlineatts(3, LineSolid, CapButt, JoinMiter); c . setmiterlimit(20); c . drawlines(m_corner, 3, false); }},
		{"a corner that is too long", [this](OXTContext& c) { c . setlineatts(3, LineSolid, CapButt, JoinMiter); c . setmiterlimit(2); c . drawlines(m_corner, 3, false); }},
		{"a closed polygon", [this](OXTContext& c) { c . setlineatts(3, LineSolid, CapButt, JoinRound); c . drawlines(m_corner, 3, true); }},
		{"a filled polygon", [this](OXTContext& c) { c . setforeground(k_green); c . fillpolygon(m_corner, 3); }},
		{"rectangles", [](OXTContext& c)
		{
			c . setlineatts(4, LineSolid, CapButt, JoinMiter);
			c . setmiterlimit(10);
			c . setforeground(k_green); c . fillrect(OXTRectangleMake(3, 3, 15, 20), false);
			c . setforeground(k_red); c . drawrect(OXTRectangleMake(3, 3, 15, 20), false);
			c . setforeground(k_green); c . fillrect(OXTRectangleMake(21, 3, 15, 20), true);
			c . setforeground(k_red); c . drawrect(OXTRectangleMake(21, 3, 15, 20), true);
		}},
		{"what is inside of a border", [](OXTContext& c) { c . setlineatts(9, LineSolid, CapButt, JoinMiter); c . fillrect(OXTRectangleMake(3, 3, 30, 20), true); }},
		{"several rectangles", [](OXTContext& c) { OXTRectangle t[] = {OXTRectangleMake(1, 2, 3, 4), OXTRectangleMake(10, 12, 13, 4)}; c . fillrects(t, 2); }},
		{"round rectangles", [](OXTContext& c)
		{
			c . setlineatts(4, LineSolid, CapButt, JoinBevel);
			c . setforeground(k_green); c . fillroundrect(OXTRectangleMake(3, 3, 15, 20), 9, false);
			c . setforeground(k_red); c . drawroundrect(OXTRectangleMake(3, 3, 15, 20), 9, false);
			c . setforeground(k_green); c . fillroundrect(OXTRectangleMake(21, 3, 15, 20), 9, true);
			c . setforeground(k_red); c . drawroundrect(OXTRectangleMake(21, 3, 15, 20), 9, true);
		}},
		{"what is inside of a round border", [](OXTContext& c) { c . setlineatts(9, LineSolid, CapButt, JoinMiter); c . fillroundrect(OXTRectangleMake(3, 3, 30, 20), 12, true); }},
		{"arcs", [](OXTContext& c)
		{
			c . setlineatts(4, LineSolid, CapButt, JoinBevel);
			c . setforeground(k_green); c . fillarc(OXTRectangleMake(3, 3, 15, 20), 30, 200, false);
			c . setforeground(k_red); c . drawarc(OXTRectangleMake(3, 3, 15, 20), 30, 200, false);
			c . setforeground(k_green); c . fillarc(OXTRectangleMake(21, 3, 15, 20), 30, 200, true);
			c . setforeground(k_red); c . drawsegment(OXTRectangleMake(21, 3, 15, 20), 30, 200, true);
		}},
		{"what is inside of an oval's border", [](OXTContext& c) { c . setlineatts(9, LineSolid, CapButt, JoinMiter); c . fillarc(OXTRectangleMake(3, 3, 30, 20), 0, 360, true); }},
		{"a star with a hole", [this](OXTContext& c) { OXTPath *t = OXTPath::create_polypolygon(m_star, 5, true); c . setforeground(k_red); c . fillpath(t, true); t -> release(); }},
		{"a star without one", [this](OXTContext& c) { OXTPath *t = OXTPath::create_polypolygon(m_star, 5, true); c . setforeground(k_red); c . fillpath(t, false); t -> release(); }},
		{"the line of a star", [this](OXTContext& c) { OXTPath *t = OXTPath::create_polypolygon(m_star, 5, true); c . setlineatts(2, LineSolid, CapButt, JoinMiter); c . setmiterlimit(10); c . drawpath(t); t -> release(); }},
		{"pictures", [this](OXTContext& c)
		{
			c . drawimage(m_plain, 0, 0, 12, 9, 2, 3);
			c . drawimage(descriptor_of(m_with_holes), 0, 0, 12, 9, 6, 8);
			c . drawimage(descriptor_of(m_clear), 0, 0, 12, 9, 20, 3);
			c . drawimage(m_plain, 3, 2, 5, 4, 20, 20);
		}},
		{"a picture that is turned", [this](OXTContext& c) { c . drawimage(m_turned, 0, 0, 40, 30, 0, 0); }},
		{"a picture with more pixels than it is large", [this](OXTContext& c) { c . drawimage(m_small, 0, 0, 6, 3, 5, 6); }},
		{"a pattern", [this](OXTContext& c) { c . setforeground(k_red); c . setfillstyle(FillTiled, m_pattern, 3, 2); c . fillrect(OXTRectangleMake(4, 5, 30, 20), false); }},
		{"a pattern, and then a colour", [this](OXTContext& c)
		{
			c . setforeground(k_red); c . setfillstyle(FillTiled, m_pattern, 3, 2); c . fillrect(OXTRectangleMake(4, 5, 30, 10), false);
			c . setforeground(k_red); c . setfillstyle(FillSolid, nil, 0, 0); c . fillrect(OXTRectangleMake(4, 18, 30, 10), false);
		}},
		{"a pattern that is missing", [](OXTContext& c) { c . setforeground(k_red); c . setfillstyle(FillStippled, nil, 0, 0); c . fillrect(OXTRectangleMake(4, 5, 30, 20), false); }},
		{"gradients", [this](OXTContext& c)
		{
			c . setquality(QUALITY_SMOOTH);
			for(Gradient& t_gradient : m_gradients)
			{
				int i = (int)(&t_gradient - m_gradients);
				c . setforeground(k_red);
				c . setgradient(&t_gradient . fill);
				c . fillrect(OXTRectangleMake((int16_t)(i * 5), 5, 5, 20), false);
				c . setgradient(nullptr);
			}
		}},
		{"what is seen through", [](OXTContext& c)
		{
			c . setforeground(k_red); c . fillrect(OXTRectangleMake(4, 5, 20, 20), false);
			c . setopacity(100); c . begin(true); c . setopacity(255);
			c . setforeground(k_blue); c . fillrect(OXTRectangleMake(14, 8, 20, 10), false);
			c . end();
		}},
		{"what comes after that", [](OXTContext& c)
		{
			c . setopacity(100); c . setfunction(GXblendDifference); c . begin(true); c . setopacity(255); c . setfunction(GXcopy);
			c . setforeground(k_blue); c . fillrect(OXTRectangleMake(4, 5, 20, 10), false);
			c . end();
			c . setopacity(255); c . setfunction(GXcopy);
			c . setforeground(k_red); c . fillrect(OXTRectangleMake(14, 8, 20, 10), false);
		}},
		{"inks", [](OXTContext& c)
		{
			c . setforeground(k_red); c . fillrect(OXTRectangleMake(4, 5, 20, 20), false);
			c . setfunction(GXblendDifference); c . begin(true); c . setfunction(GXblendSrcOver);
			c . setforeground(colour_of(200, 90, 40)); c . fillrect(OXTRectangleMake(14, 8, 20, 10), false);
			c . end();
		}},
		{"a shadow", [this](OXTContext& c)
		{
			c . setforeground(k_green); c . fillrect(OXTRectangleMake(0, 0, 20, 30), false);
			if (c . begin_with_effects(&m_shadow, OXTRectangleMake(8, 8, 16, 12)))
			{
				c . setforeground(k_red); c . fillrect(OXTRectangleMake(8, 8, 16, 12), false);
				c . end();
			}
		}},
		{"a part of the card", [](OXTContext& c)
		{
			c . save(); c . cliprect(OXTRectangleMake(5, 6, 10, 10)); c . fillrect(OXTRectangleMake(0, 0, 40, 30), false); c . restore();
			c . setforeground(k_red); c . fillrect(OXTRectangleMake(20, 20, 40, 30), false);
		}},
	};
}

inline CardDrawings::~CardDrawings(void)
{
	OXTPatternRelease(m_pattern);
	OXTGImageRelease(m_opaque);
	OXTGImageRelease(m_with_holes);
	OXTGImageRelease(m_clear);
}

}

#endif
