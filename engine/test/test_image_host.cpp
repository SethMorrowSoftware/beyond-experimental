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

#include "exec.h"
#include "context.h"
#include "graphics_util.h"
#include "graphicscontext.h"
#include "image.h"
#include "image-host.h"
#include "imagebitmap.h"
#include "lockmessages.h"
#include "magnify.h"
#include "startup.h"

// What an image asks of the rest of the engine while a stack called Magnify shows it eight times
// as large (image-host.h). The engine's own answers are in the script tests
// (tests/lcs/core/interface/magnify.livecodescript); here a test gives its own.

namespace
{

class TestHost : public MCImageHost
{
public:
	int sizes = 0;
	uinteger_t width = 0;
	uinteger_t height = 0;
	MCStack *opened = nil;
	MCStack *beside = nil;
	MCCard *drawn = nil;
	MCRectangle part = {0, 0, 0, 0};
	int cursors = 0;
	MCStack *cursor_in = nil;
	MCStack *cursor_of = nil;

	void SetLargestSize(MCExecContext& ctxt, MCStack *p_stack, uinteger_t p_width, uinteger_t p_height) override
	{
		sizes += 1;
		width = p_width;
		height = p_height;
	}

	void OpenPalette(MCStack *p_stack, MCStack *p_beside) override
	{
		opened = p_stack;
		beside = p_beside;
	}

	// The card is white here, with one red pixel: the second from the left in the second row of
	// what is asked for
	void DrawCard(MCCard *p_card, MCContext *p_context, const MCRectangle& p_part) override
	{
		drawn = p_card;
		part = p_part;
		MCColor t_color;
		t_color . red = t_color . green = t_color . blue = 65535;
		p_context -> setforeground(t_color);
		p_context -> setfillstyle(FillSolid, nil, 0, 0);
		p_context -> fillrect(p_part);
		t_color . green = t_color . blue = 0;
		p_context -> setforeground(t_color);
		p_context -> fillrect(MCRectangleMake(p_part . x + 1, p_part . y + 1, 1, 1));
	}

	void ShareCursor(MCStack *p_stack, MCStack *p_other) override
	{
		cursors += 1;
		cursor_in = p_stack;
		cursor_of = p_other;
	}
};

// It counts as open from the start, so that it needs no font (a test has none) when it opens
class TestMagnifier : public MCMagnify
{
public:
	TestMagnifier(void)
	{
		opened = 1;
	}

	~TestMagnifier(void) override
	{
		opened = 0;
	}
};

class image_host : public EngineWithObjects
{
protected:
	void SetUp() override
	{
		EngineWithObjects::SetUp();
		// (a stack called Magnify that is not open is looked for on the disk, and macOS asks
		// where the engine is for that)
		MCStartupSetEnginePath(MCSTR("/usr/bin/engine"));
		// (no script is told of what is made here)
		MCMessagesLocked t_locked;
		m_stack = add_stack("Host", 400, 300);
		m_image = new MCImage;
		add(m_image, m_stack, 1001, MCRectangleMake(10, 20, 100, 60));
		MCImageSetHost(&m_host);
	}

	void TearDown() override
	{
		MCEngineConnectImages();
		MCStartupFinalize();
		EngineWithObjects::TearDown();
	}

	static MCStack *add_stack(const char *p_name, uint2 p_width, uint2 p_height)
	{
		MCStack *t_stack = make_stack();
		t_stack -> setparent(MCdispatcher);
		t_stack -> setname_cstring(p_name);
		t_stack -> appendcard(make_card(t_stack, "a"));
		t_stack -> setrect(MCRectangleMake(0, 0, p_width, p_height));
		t_stack -> getcards() -> setrect(MCRectangleMake(0, 0, p_width, p_height));
		MCdispatcher -> appendstack(t_stack);
		return t_stack;
	}

	static void add(MCControl *p_control, MCStack *p_stack, uint32_t p_id, const MCRectangle& p_rect)
	{
		p_control -> setparent(p_stack -> getcards());
		p_control -> setid(p_id);
		p_control -> setrect(p_rect);
		p_stack -> appendcontrol(p_control);
		p_stack -> getcards() -> newcontrol(p_control, False);
	}

	// The stack that magnifies, as the IDE has it
	void add_magnifier(void)
	{
		MCMessagesLocked t_locked;
		m_window = add_stack("Magnify", 100, 100);
		m_magnifier = new TestMagnifier;
		add(m_magnifier, m_window, 1002, MCRectangleMake(0, 0, 256, 256));
	}

	void magnify(bool p_magnify)
	{
		MCMessagesLocked t_locked;
		MCExecContext ctxt(m_image, nil, nil);
		m_image -> SetMagnify(ctxt, p_magnify);
	}

	TestHost m_host;
	MCStack *m_stack = nil;
	MCImage *m_image = nil;
	MCStack *m_window = nil;
	MCMagnify *m_magnifier = nil;
};

} // namespace

TEST_F(image_host, without_the_stack_there_is_nothing_to_open)
{
	magnify(true);
	EXPECT_EQ(0, m_host . sizes);
	EXPECT_EQ(nullptr, m_host . opened);
	EXPECT_EQ(nullptr, MCImage::getmagnified());
}

TEST_F(image_host, the_stack_opens_beside_the_image_and_is_no_larger_than_all_of_it)
{
	add_magnifier();
	magnify(true);
	EXPECT_EQ(m_image, MCImage::getmagnified());
	EXPECT_EQ(1, m_host . sizes);
	EXPECT_EQ(800u, m_host . width);
	EXPECT_EQ(480u, m_host . height);
	EXPECT_EQ(m_window, m_host . opened);
	EXPECT_EQ(m_stack, m_host . beside);
	// It begins with 32 by 32 pixels of it
	EXPECT_EQ(256, m_window -> getrect() . width);
	EXPECT_EQ(256, m_window -> getrect() . height);

	magnify(false);
	EXPECT_EQ(nullptr, MCImage::getmagnified());
	EXPECT_EQ(1, m_host . sizes);
}

TEST_F(image_host, each_pixel_of_the_card_is_eight_by_eight)
{
	add_magnifier();
	magnify(true);
	m_magnifier -> open();
	EXPECT_EQ(m_magnifier, MCMagnify::getopen());

	MCImageBitmap *t_bitmap = nil;
	ASSERT_TRUE(MCImageBitmapCreate(256, 256, t_bitmap));
	MCGContextRef t_pixels = nil;
	ASSERT_TRUE(MCGContextCreateWithPixels(t_bitmap -> width, t_bitmap -> height, t_bitmap -> stride, t_bitmap -> data, true, t_pixels));
	{
		MCGraphicsContext t_context(t_pixels);
		m_magnifier -> draw(&t_context, MCRectangleMake(0, 0, 256, 256), false, false);
	}
	MCGContextRelease(t_pixels);

	// The part around the middle of the image, which is at 60,50 of the card
	EXPECT_EQ(m_stack -> getcurcard(), m_host . drawn);
	EXPECT_EQ(44, m_host . part . x);
	EXPECT_EQ(34, m_host . part . y);
	EXPECT_EQ(32, m_host . part . width);
	EXPECT_EQ(32, m_host . part . height);

	uint32_t t_red = MCImageBitmapGetPixel(t_bitmap, 8, 8);
	uint32_t t_white = MCImageBitmapGetPixel(t_bitmap, 0, 0);
	EXPECT_NE(t_red, t_white);
	int t_reds = 0;
	int t_whites = 0;
	for (uindex_t y = 0; y < 256; y++)
		for (uindex_t x = 0; x < 256; x++)
		{
			bool t_in = x >= 8 && x < 16 && y >= 8 && y < 16;
			if (MCImageBitmapGetPixel(t_bitmap, x, y) == (t_in ? t_red : t_white))
				(t_in ? t_reds : t_whites) += 1;
		}
	EXPECT_EQ(64, t_reds);
	EXPECT_EQ(256 * 256 - 64, t_whites);
	MCImageFreeBitmap(t_bitmap);

	m_magnifier -> close();
	EXPECT_EQ(nullptr, MCMagnify::getopen());
	EXPECT_EQ(nullptr, MCImage::getmagnified());
}

TEST_F(image_host, the_pointer_is_that_of_the_image_once_it_comes_in)
{
	add_magnifier();
	m_magnifier -> open();

	// Nothing is magnified
	EXPECT_FALSE(m_magnifier -> mfocus(20, 20));
	EXPECT_EQ(0, m_host . cursors);

	magnify(true);
	EXPECT_TRUE(m_magnifier -> mfocus(20, 20));
	EXPECT_EQ(1, m_host . cursors);
	EXPECT_EQ(m_window, m_host . cursor_in);
	EXPECT_EQ(m_stack, m_host . cursor_of);
	EXPECT_TRUE(m_magnifier -> mfocus(30, 30));
	EXPECT_EQ(1, m_host . cursors) << "it is still in";

	m_magnifier -> munfocus();
	EXPECT_TRUE(m_magnifier -> mfocus(30, 30));
	EXPECT_EQ(2, m_host . cursors);
	m_magnifier -> close();
}
