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
#include "printed_card.h"

#include "printer.h"
#include "startup.h"

#if defined(_WINDOWS_DESKTOP)
#include "w32printer-drawing.h"
#elif defined(TARGET_PLATFORM_MACOS_X)
#include "osxprefix.h"
#include "osxprinter-drawing.h"
#endif

// (Linux prints to a PDF, and the web and Android do as well: test_printed_drawing.cpp)
#if (defined(_WINDOWS_DESKTOP) || defined(TARGET_PLATFORM_MACOS_X)) && !defined(MODE_SERVER)

////////////////////////////////////////////////////////////////////////////////

// What a card becomes on the paper of a printer of Windows or the Mac
// (w32printer-drawing.cpp, osxprinter-drawing.cpp). The system draws it here into a picture
// with four pixels to the point, which is compared with what the screen's code draws.
//
// The two can't be the same to the pixel: a line of the screen goes through the middle of a
// point and Windows' through its corner, and each has its own way round a curve. So a pixel of
// the one has to look like something that lies within three quarters of a point in the other,
// but for a few at the end of a line or where two of them meet.

using namespace printed_card;

namespace
{

const uint32_t k_width = 40;
const uint32_t k_height = 30;
const uint32_t k_scale = 4;
const int k_reach = 3;
// (what each has as its own way round a curve)
const int k_near = 2;
// (four square points)
const int k_few = 64;

#if defined(_WINDOWS_DESKTOP)

CardPicture printed(const Drawing& p_draw)
{
	BITMAPINFO t_info;
	memset(&t_info, 0, sizeof(t_info));
	t_info . bmiHeader . biSize = sizeof(t_info . bmiHeader);
	t_info . bmiHeader . biWidth = k_width * k_scale;
	// (from the top down)
	t_info . bmiHeader . biHeight = -(LONG)(k_height * k_scale);
	t_info . bmiHeader . biPlanes = 1;
	t_info . bmiHeader . biBitCount = 32;

	CardPicture t_picture;
	void *t_pixels = nullptr;
	HDC t_dc = CreateCompatibleDC(NULL);
	HBITMAP t_bitmap = CreateDIBSection(t_dc, &t_info, DIB_RGB_COLORS, &t_pixels, NULL, 0);
	EXPECT_NE(t_bitmap, (HBITMAP)NULL);
	if (t_bitmap != NULL)
	{
		HGDIOBJ t_old_bitmap = SelectObject(t_dc, t_bitmap);
		memset(t_pixels, 0xff, k_width * k_height * k_scale * k_scale * 4);
		{
			OXTGDIMetaContext t_card(OXTRectangleMake(0, 0, k_width, k_height));
			p_draw(t_card);
			// (Paper is measured in points. The little that is added is for the division.)
			OXTPrinterRectangle t_paper = {0, 0,
				k_width * k_scale * 72.0 / GetDeviceCaps(t_dc, LOGPIXELSX) + 0.01, k_height * k_scale * 72.0 / GetDeviceCaps(t_dc, LOGPIXELSY) + 0.01};
			t_card . render(t_dc, OXTPrinterRectangle{0, 0, k_width, k_height}, t_paper);
		}
		GdiFlush();
		t_picture = picture(k_width * k_scale, k_height * k_scale, t_pixels);
		SelectObject(t_dc, t_old_bitmap);
		DeleteObject(t_bitmap);
	}
	DeleteDC(t_dc);
	return t_picture;
}

#else

CardPicture printed(const Drawing& p_draw)
{
	std::vector<uint32_t> t_pixels(k_width * k_height * k_scale * k_scale, 0xffffffff);

	CGColorSpaceRef t_colours = CGColorSpaceCreateDeviceRGB();
	CGContextRef t_paper = CGBitmapContextCreate(&t_pixels[0], k_width * k_scale, k_height * k_scale, 8, k_width * k_scale * 4, t_colours, (uint32_t)kCGImageAlphaNoneSkipFirst | (uint32_t)kCGBitmapByteOrder32Host);
	CGColorSpaceRelease(t_colours);
	EXPECT_NE(t_paper, (CGContextRef)nullptr);
	if (t_paper != nullptr)
	{
		CGContextScaleCTM(t_paper, k_scale, k_scale);
		// (How soft the pixels of a picture get on paper is for the printer to say)
		CGContextSetInterpolationQuality(t_paper, kCGInterpolationNone);
		{
			OXTQuartzMetaContext t_card(OXTRectangleMake(0, 0, k_width, k_height), k_width, k_height);
			p_draw(t_card);
			t_card . render(t_paper, OXTPrinterRectangle{0, 0, k_width, k_height}, OXTPrinterRectangle{0, 0, k_width, k_height}, true);
		}
		CGContextFlush(t_paper);
		CGContextRelease(t_paper);
	}
	return picture(k_width * k_scale, k_height * k_scale, &t_pixels[0]);
}

#endif

// How many pixels of a picture have one of the three colours lighter or darker than all that
// lies around their place in the other one, up to so many pixels away. (What would lie around
// those at the edge isn't in the picture.)
int strange_pixels(const CardPicture& p_picture, const CardPicture& p_other, int p_reach, std::string& x_first)
{
	int t_count = 0;
	for(int y = p_reach; y < (int)p_picture . height - p_reach; y++)
		for(int x = p_reach; x < (int)p_picture . width - p_reach; x++)
			for(int t_shift = 0; t_shift <= 16; t_shift += 8)
			{
				int t_least = 255, t_most = 0;
				for(int v = y - p_reach; v <= y + p_reach; v++)
					for(int u = x - p_reach; u <= x + p_reach; u++)
					{
						int t_value = p_other . pixels[v * p_other . width + u] >> t_shift & 255;
						t_least = OXTMin(t_least, t_value);
						t_most = OXTMax(t_most, t_value);
					}
				int t_value = p_picture . pixels[y * p_picture . width + x] >> t_shift & 255;
				if (t_value >= t_least - 24 && t_value <= t_most + 24)
					continue;
				if (t_count++ == 0)
				{
					char t_text[64];
					snprintf(t_text, sizeof(t_text), " (%06x at %d,%d)", p_picture . pixels[y * p_picture . width + x] & 0xffffff, x, y);
					x_first += t_text;
				}
				break;
			}
	return t_count;
}

// Empty if the paper has what the screen shows, but for so many pixels
std::string unlike(const Drawing& p_draw, int p_reach = k_reach, int p_few = k_few)
{
	// (As every card, it begins with its own colour, which what is seen through or has an ink
	// is mixed with)
	Drawing t_card = [&p_draw](OXTContext& x_card)
	{
		draw_with_defaults(x_card, [](OXTContext& c)
		{
			c . setforeground(colour_of(255, 255, 255));
			c . fillrect(OXTRectangleMake(0, 0, k_width, k_height), false);
		});
		draw_with_defaults(x_card, p_draw);
	};
	CardPicture t_paper = printed(t_card), t_screen = shown(t_card);
	if (t_paper . pixels . size() != t_screen . pixels . size())
		return "no picture";

	std::string t_too_much, t_missing;
	int t_too_much_count = strange_pixels(t_paper, t_screen, p_reach, t_too_much);
	int t_missing_count = strange_pixels(t_screen, t_paper, p_reach, t_missing);
	if (t_too_much_count <= p_few && t_missing_count <= p_few)
		return "";
	return std::to_string(t_too_much_count) + " pixels of the paper are strange to the screen" + t_too_much + ", and " +
		std::to_string(t_missing_count) + " of the screen to the paper" + t_missing;
}

class printer_drawing: public EngineWithObjects
{
protected:
	void SetUp() override
	{
		EngineWithObjects::SetUp();
		// (As in an engine that is started with -ui: Windows takes the device context of a
		// picture from the screen if there is one, and that of these tests has none)
		m_has_ui = OXTStartupHasUI();
		OXTStartupSetHasUI(false);
	}

	void TearDown() override
	{
		OXTStartupSetHasUI(m_has_ui);
		EngineWithObjects::TearDown();
	}

private:
	bool m_has_ui = true;
};

} // namespace

////////////////////////////////////////////////////////////////////////////////

TEST_F(printer_drawing, paper_has_what_the_screen_shows)
{
	CardDrawings t_card;
	for(auto& t_drawing : t_card . drawings)
	{
		std::string t_name = t_drawing . name;
		std::string t_unlike = unlike([&](OXTContext& c)
		{
			// (A graphic with a gradient is a group on a printer, see OXTGraphic::draw)
			c . begin(t_name == "gradients");
			t_drawing . draw(c);
			c . end();
		});
		EXPECT_EQ(t_unlike, "") << t_name;
	}
}

// The comparison does see what it is there for
TEST_F(printer_drawing, a_line_too_many_is_seen)
{
	bool t_on_screen = false;
	EXPECT_NE(unlike([&t_on_screen](OXTContext& c)
	{
		c . setforeground(k_red);
		c . drawline(5, 5, 30, 5);
		// (The paper comes first)
		if (t_on_screen)
			c . drawline(5, 15, 30, 15);
		t_on_screen = true;
	}), "");
}

// A line goes once round a closed polygon, with a corner where it began
TEST_F(printer_drawing, corners)
{
	for(bool t_closed : {false, true})
		for(double t_limit : {1.0, 2.0, 10.0})
			EXPECT_EQ(unlike([=](OXTContext& c)
			{
				OXTPoint t_points[] = {{6, 24}, {20, 6}, {34, 24}};
				c . setlineatts(4, LineSolid, CapButt, JoinMiter);
				c . setmiterlimit((OXTGFloat)t_limit);
				c . drawlines(t_points, 3, t_closed);
			}), "") << (t_closed ? "closed" : "open") << ", miterLimit " << t_limit;
}

// A shape that is filled is as large as on the screen, to the last pixel: so two that lie side
// by side have nothing between them, and nothing looks out of the line around one.
TEST_F(printer_drawing, filled_shapes_have_their_size)
{
	const OXTRectangle k_bounds[] = {OXTRectangleMake(4, 3, 32, 24), OXTRectangleMake(7, 5, 13, 9), OXTRectangleMake(30, 20, 1, 1)};
	for(const OXTRectangle& r : k_bounds)
		// (0 is a shape without a line around it)
		for(int t_line : {0, 1, 2, 3, 6})
		{
			if (t_line >= r . width || t_line >= r . height)
				continue;
			auto t_fill = [=](const std::function<void(OXTContext&, bool)>& p_fill) -> Drawing
			{
				return [=](OXTContext& c)
				{
					c . setforeground(k_red);
					if (t_line != 0)
						c . setlineatts(t_line, LineSolid, CapButt, JoinMiter);
					p_fill(c, t_line != 0);
				};
			};
			std::string t_where = std::to_string(r . width) + " by " + std::to_string(r . height) + ", in a line of " + std::to_string(t_line);
			EXPECT_EQ(unlike(t_fill([=](OXTContext& c, bool p_inside) { c . fillrect(r, p_inside); }), 0, 0), "") << "a box of " << t_where;
			EXPECT_EQ(unlike(t_fill([=](OXTContext& c, bool p_inside) { c . fillroundrect(r, 9, p_inside); }), k_near, 4), "") << "a round box of " << t_where;
			EXPECT_EQ(unlike(t_fill([=](OXTContext& c, bool p_inside) { c . fillarc(r, 0, 360, p_inside); }), k_near, 4), "") << "an oval of " << t_where;
			EXPECT_EQ(unlike(t_fill([=](OXTContext& c, bool p_inside) { c . fillarc(r, 30, 200, p_inside); }), k_near, 4), "") << "a piece of an oval of " << t_where;
		}
}

// The line around a piece of an oval is one line, with its corners
TEST_F(printer_drawing, line_around_a_piece_of_an_oval)
{
	for(int t_line : {1, 3, 4, 5})
		for(bool t_closed : {true, false})
			for(int t_angle : {30, 90, 200, 300})
				EXPECT_EQ(unlike([=](OXTContext& c)
				{
					OXTRectangle r = OXTRectangleMake(5, 3, 30, 24);
					c . setforeground(k_blue);
					c . setlineatts(t_line, LineSolid, CapButt, JoinBevel);
					if (t_closed)
						c . drawsegment(r, 20, t_angle, true);
					else
						c . drawarc(r, 20, t_angle, true);
				}, k_near, 8), "") << t_angle << " degrees, " << (t_closed ? "closed" : "open") << ", a line of " << t_line;

	// (and of none of it there is nothing)
	EXPECT_EQ(unlike([](OXTContext& c) { c . setlineatts(3, LineSolid, CapButt, JoinBevel); c . drawsegment(OXTRectangleMake(5, 3, 30, 24), 20, 0, true); }, 0, 0), "");
}

// (An odd number of dashes and gaps goes round twice, and a system has room for a few of them)
TEST_F(printer_drawing, dashes)
{
	std::vector<uint8_t> t_many(20, 2);
	const std::vector<uint8_t> k_dashes[] = {{5}, {8, 3}, {8, 3, 2}, {1, 2, 3, 4, 5, 6}, t_many};
	for(const std::vector<uint8_t>& t_dashes : k_dashes)
		for(uint32_t t_from : {0u, 4u})
			EXPECT_EQ(unlike([&](OXTContext& c)
			{
				c . setforeground(k_blue);
				c . setdashes(t_from, &t_dashes[0], (uint32_t)t_dashes . size());
				c . setlineatts(3, LineOnOffDash, CapButt, JoinMiter);
				c . setmiterlimit(10);
				c . drawline(3, 5, 37, 5);
				c . drawrect(OXTRectangleMake(4, 12, 30, 14), true);
			}), "") << t_dashes . size() << " dashes, from " << t_from;
}

TEST_F(printer_drawing, one_page_after_another)
{
	Drawing t_square = [](OXTContext& c) { c . setforeground(k_red); c . fillrect(OXTRectangleMake(10, 10, 12, 10), false); };
	Drawing t_lines = [](OXTContext& c) { c . setlineatts(3, LineSolid, CapButt, JoinMiter); c . setmiterlimit(10); c . drawrect(OXTRectangleMake(3, 3, 30, 20), true); };
	// Nothing of a page is left for the next one: no colour, no line and no part of the paper
	EXPECT_EQ(unlike(t_square), "");
	EXPECT_EQ(unlike(t_lines), "");
	EXPECT_EQ(unlike(t_square), "");
}

#if defined(_WINDOWS_DESKTOP)
// How the shapes that are filled are given to a printer that has so many dots for a point of the
// card: 'w' for one that is filled in the winding mode, as GDI's own functions for them do, and
// 'a' for one in the alternate mode; and where the points of its lines are
struct Filled
{
	std::string modes, points;
	DWORD mode = ALTERNATE;
};

Filled filled(const Drawing& p_draw, double p_dots)
{
	HDC t_dc = CreateEnhMetaFileW(NULL, NULL, NULL, NULL);
	EXPECT_NE(t_dc, (HDC)NULL);
	{
		OXTGDIMetaContext t_card(OXTRectangleMake(0, 0, k_width, k_height));
		draw_with_defaults(t_card, p_draw);
		OXTPrinterRectangle t_paper = {0, 0,
			k_width * p_dots * 72.0 / GetDeviceCaps(t_dc, LOGPIXELSX) + 0.01, k_height * p_dots * 72.0 / GetDeviceCaps(t_dc, LOGPIXELSY) + 0.01};
		t_card . render(t_dc, OXTPrinterRectangle{0, 0, k_width, k_height}, t_paper);
	}
	HENHMETAFILE t_file = CloseEnhMetaFile(t_dc);

	Filled t_filled;
	EnumEnhMetaFile(NULL, t_file, [](HDC, HANDLETABLE *, const ENHMETARECORD *p_record, int, LPARAM p_filled) -> int
	{
		Filled& x_filled = *(Filled *)p_filled;
		if (p_record -> iType == EMR_SETPOLYFILLMODE)
			x_filled . mode = p_record -> dParm[0];
		else if (p_record -> iType == EMR_MOVETOEX || p_record -> iType == EMR_LINETO)
			x_filled . points += std::to_string((LONG)p_record -> dParm[0]) + "," + std::to_string((LONG)p_record -> dParm[1]) + " ";
		else if (p_record -> iType == EMR_FILLPATH)
			x_filled . modes += x_filled . mode == WINDING ? 'w' : 'a';
		return 1;
	}, &t_filled, NULL);
	DeleteEnhMetaFile(t_file);
	return t_filled;
}

TEST_F(printer_drawing, shapes_are_filled_as_gdi_does)
{
	EXPECT_EQ(filled([](OXTContext& c) { c . fillrect(OXTRectangleMake(4, 3, 32, 24), false); }, 1) . modes, "w");
	EXPECT_EQ(filled([](OXTContext& c) { c . fillroundrect(OXTRectangleMake(4, 3, 32, 24), 9, false); }, 1) . modes, "w");
	EXPECT_EQ(filled([](OXTContext& c) { c . fillarc(OXTRectangleMake(4, 3, 32, 24), 0, 360, false); }, 1) . modes, "w");
	EXPECT_EQ(filled([](OXTContext& c) { c . fillarc(OXTRectangleMake(4, 3, 32, 24), 30, 200, false); }, 1) . modes, "w");
}

// A box has the dots from its left and top edges up to those before its right and bottom ones,
// so that two of them that lie side by side have no dot between them and none in common
TEST_F(printer_drawing, a_box_begins_and_ends_with_a_dot)
{
	Drawing t_box = [](OXTContext& c) { c . fillrect(OXTRectangleMake(5, 3, 10, 7), false); };
	EXPECT_EQ(filled(t_box, 1) . points, "5,3 15,3 15,10 5,10 ");
	EXPECT_EQ(filled(t_box, 1.5) . points, "8,5 23,5 23,15 8,15 ");
	EXPECT_EQ(filled(t_box, 2.25) . points, "12,7 34,7 34,23 12,23 ");
	// (within a line that is one wide, half of which it has)
	EXPECT_EQ(filled([](OXTContext& c)
	{
		c . setlineatts(1, LineSolid, CapButt, JoinMiter);
		c . fillrect(OXTRectangleMake(5, 3, 10, 7), true);
	}, 3) . points, "17,11 44,11 44,29 17,29 ");
}

// What this printer can't draw is a picture of that part of the card, which is copied onto the
// page. Windows keeps a bitmap that is deleted while a device context has it.
TEST_F(printer_drawing, no_picture_stays_in_memory)
{
	CardDrawings t_card;
	int t_count = 0;
	for(auto& t_drawing : t_card . drawings)
	{
		if (t_drawing . name != std::string("a shadow"))
			continue;
		t_count++;
		// (What is made once and kept is there after the first)
		printed(t_drawing . draw);
		DWORD t_objects = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
		for(int i = 0; i < 20; i++)
			printed(t_drawing . draw);
		EXPECT_EQ(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS), t_objects);
	}
	EXPECT_EQ(t_count, 1);
}
#endif

#endif
