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

// OXT-Beyond: how many points a part of the Windows theme needs
// (theme-pixels.h). Its size in pixels was taken for points, so a slider's
// knob was half as large again at 150 percent, on top of the screen's scale.
// And when the theme's pictures, a check mark or the arrow of a menu, are fitted
// into a place that is larger than on the screen: they were left as small as
// they are, and a check box was a quarter of its size on a printed page.

#include "gtest/gtest.h"

#include "theme-pixels.h"

// The fewest whole pixels that p_points points hold, wherever they begin.
static int32_t FewestWholePixels(int32_t p_points, int32_t p_dpi)
{
	int32_t t_fewest = INT32_MAX;
	// After 96 points the pixels begin at the same places again
	for (int32_t t_start = 0; t_start < 96; t_start++)
	{
		int32_t t_first = (t_start * p_dpi + 95) / 96;
		int32_t t_end = ((t_start + p_points) * p_dpi) / 96;
		if (t_end - t_first < t_fewest)
			t_fewest = t_end - t_first;
	}
	return t_fewest;
}

TEST(theme_pixels, nothing_changes_at_100_percent)
{
	for (int32_t i = 0; i <= 200; i++)
		EXPECT_EQ(i, MCThemePointsForPixels(i, 96));
}

TEST(theme_pixels, a_sliders_knob_keeps_its_size)
// The knob of Windows 10 and 11, whose picture is 11 by 19 pixels at 100
// percent and 15 by 27 at 150. It was 15 by 27 points there.
{
	EXPECT_EQ(11, MCThemePointsForPixels(11, 96));
	EXPECT_EQ(19, MCThemePointsForPixels(19, 96));
	EXPECT_EQ(11, MCThemePointsForPixels(15, 144));
	EXPECT_EQ(19, MCThemePointsForPixels(27, 144));

	// 200 percent, where a point is two whole pixels
	EXPECT_EQ(11, MCThemePointsForPixels(22, 192));
	EXPECT_EQ(11, MCThemePointsForPixels(21, 192));
	EXPECT_EQ(19, MCThemePointsForPixels(38, 192));
}

TEST(theme_pixels, holds_the_whole_part_and_no_more)
// The scales that Windows offers, and some that people set by hand.
{
	const int32_t t_dpis[] = { 96, 106, 115, 120, 133, 144, 168, 192, 216, 240, 288, 336, 384, 480 };
	for (int32_t t_dpi : t_dpis)
		for (int32_t t_pixels = 1; t_pixels <= 80; t_pixels++)
		{
			int32_t t_points = MCThemePointsForPixels(t_pixels, t_dpi);
			EXPECT_GE(FewestWholePixels(t_points, t_dpi), t_pixels)
				<< t_pixels << " pixels at " << t_dpi << " dpi do not always fit into " << t_points << " points";
			EXPECT_LT(FewestWholePixels(t_points - 1, t_dpi), t_pixels)
				<< t_pixels << " pixels at " << t_dpi << " dpi fit into fewer than " << t_points << " points";
		}
}

TEST(theme_pixels, no_part_grows)
// The scales that Windows offers, from 100 percent up in steps of 25: a part
// takes no more points than it did, when its pixels were taken for points. The
// one exception is a line of one or two pixels at 125 percent, which needs a
// point more to be whole everywhere.
{
	for (int32_t t_dpi = 96; t_dpi <= 480; t_dpi += 24)
		for (int32_t t_pixels = 1; t_pixels <= 80; t_pixels++)
		{
			int32_t t_most = t_pixels;
			if (t_dpi == 120 && t_pixels <= 2)
				t_most = t_pixels + 1;
			EXPECT_LE(MCThemePointsForPixels(t_pixels, t_dpi), t_most) << t_pixels << " pixels at " << t_dpi << " dpi";
		}
}

TEST(theme_pixels, no_size_or_no_screen_changes_nothing)
{
	EXPECT_EQ(0, MCThemePointsForPixels(0, 144));
	EXPECT_EQ(-3, MCThemePointsForPixels(-3, 144));
	EXPECT_EQ(15, MCThemePointsForPixels(15, 0));
	EXPECT_EQ(15, MCThemePointsForPixels(15, -1));
}

TEST(theme_pixels, a_picture_is_fitted_into_a_larger_place)
{
	// A page is drawn at four times the card's size, whatever the screen's scale
	const float t_screens[] = { 1, 1.25f, 1.5f, 1.75f, 2, 2.5f, 3 };
	for (float t_screen : t_screens)
		EXPECT_TRUE(MCThemePictureNeedsFitting(4, t_screen)) << "on a page, with a screen of " << t_screen;

	// A stack twice as large as usual
	for (float t_screen : t_screens)
		EXPECT_TRUE(MCThemePictureNeedsFitting(2 * t_screen, t_screen)) << "twice the size on a screen of " << t_screen;
}

TEST(theme_pixels, nothing_changes_on_the_screen)
{
	// At every scale that Windows offers: the usual size, a little larger, and
	// smaller, as a snapshot of the card's own size is on a scaled screen
	for (int32_t t_dpi = 96; t_dpi <= 480; t_dpi += 24)
	{
		float t_screen = t_dpi / 96.0f;
		EXPECT_FALSE(MCThemePictureNeedsFitting(t_screen, t_screen)) << t_dpi;
		EXPECT_FALSE(MCThemePictureNeedsFitting(1.2f * t_screen, t_screen)) << t_dpi;
		EXPECT_FALSE(MCThemePictureNeedsFitting(1, t_screen)) << t_dpi;
	}
	EXPECT_FALSE(MCThemePictureNeedsFitting(4, 0));
}

TEST(theme_pixels, a_picture_is_drawn_as_large_as_on_the_screen)
{
	// A check box, 13 points large, at 100, 125, 150, 175 and 200 percent. The
	// first three are the sizes of Windows' own pictures for these scales
	EXPECT_EQ(13, MCThemePicturePixels(13, 1));
	EXPECT_EQ(16, MCThemePicturePixels(13, 1.25f));
	EXPECT_EQ(20, MCThemePicturePixels(13, 1.5f));
	EXPECT_EQ(23, MCThemePicturePixels(13, 1.75f));
	EXPECT_EQ(26, MCThemePicturePixels(13, 2));

	// A knob's place, which MCThemePointsForPixels made large enough for its
	// picture, is large enough in pixels again
	for (int32_t t_dpi = 96; t_dpi <= 480; t_dpi += 24)
		for (int32_t t_pixels = 1; t_pixels <= 120; t_pixels++)
			EXPECT_LE(t_pixels, MCThemePicturePixels(MCThemePointsForPixels(t_pixels, t_dpi), t_dpi / 96.0f))
				<< t_pixels << " at " << t_dpi;

	// Never nothing
	EXPECT_EQ(1, MCThemePicturePixels(1, 1));
	EXPECT_EQ(1, MCThemePicturePixels(0, 1));
}

TEST(theme_pixels, what_Windows_enlarges_is_left_to_it)
// The sizes that Windows Server 2022 and 2025 answer: in its place on the screen
// and in the one on a page, for a check box of 13 points and a knob of 11 by 19.
{
	// At 100 percent both stay as they are
	EXPECT_FALSE(MCThemePictureGrows(13, 13, 13, 52));
	EXPECT_FALSE(MCThemePictureGrows(11, 11, 11, 44));
	EXPECT_FALSE(MCThemePictureGrows(19, 19, 19, 76));

	// At 125, 150 and 175 percent they grow
	EXPECT_TRUE(MCThemePictureGrows(16, 16, 52, 52));
	EXPECT_TRUE(MCThemePictureGrows(14, 14, 44, 44));
	EXPECT_TRUE(MCThemePictureGrows(22, 24, 70, 76));
	EXPECT_TRUE(MCThemePictureGrows(20, 20, 52, 52));
	EXPECT_TRUE(MCThemePictureGrows(29, 29, 75, 76));
	EXPECT_TRUE(MCThemePictureGrows(23, 23, 52, 52));
	EXPECT_TRUE(MCThemePictureGrows(32, 33, 75, 76));

	// Also in a place that is only as much larger as a picture has to be to be
	// fitted, and where that place gets a pixel more or less
	EXPECT_FALSE(MCThemePictureGrows(13, 13, 13, 16));
	EXPECT_FALSE(MCThemePictureGrows(13, 13, 13, 17));
	EXPECT_TRUE(MCThemePictureGrows(16, 16, 20, 20));
	EXPECT_TRUE(MCThemePictureGrows(22, 24, 27, 30));

	// A larger picture that still doesn't fill the place, as a theme with
	// pictures of several sizes may take
	EXPECT_FALSE(MCThemePictureGrows(13, 13, 26, 52));

	// No answer
	EXPECT_FALSE(MCThemePictureGrows(0, 13, 0, 52));
}

TEST(theme_pixels, a_frame_keeps_its_pixels)
{
	// The button of a combo box 24 points high, and the little arrows
	EXPECT_EQ(2, MCThemePictureFrame(22, 22, 2, 1));
	EXPECT_EQ(3, MCThemePictureFrame(33, 33, 2, 1.5f));
	EXPECT_EQ(4, MCThemePictureFrame(44, 44, 2, 2));
	EXPECT_EQ(2, MCThemePictureFrame(16, 8, 2, 1));

	// The button at the end of a scrollbar, and of one so thin that its arrow,
	// which is 7 pixels high, leaves hardly more than the frame
	EXPECT_EQ(1, MCThemePictureFrame(17, 16, 1, 1));
	EXPECT_EQ(1, MCThemePictureFrame(17, 9, 1, 1));

	// Its arrow is 10 or 11 pixels high at 150 percent, in a button of 14: two
	// pixels of frame at each side would take an end off it
	EXPECT_EQ(1, MCThemePictureFrame(26, 24, 1, 1.5f));
	EXPECT_EQ(1, MCThemePictureFrame(26, 14, 1, 1.5f));
	EXPECT_EQ(2, MCThemePictureFrame(34, 18, 1, 2));

	// A check box is a picture as a whole
	EXPECT_EQ(0, MCThemePictureFrame(13, 13, 0, 1));
	EXPECT_EQ(0, MCThemePictureFrame(26, 26, 0, 2));

	// Too small to have an inside
	EXPECT_EQ(1, 5 - 2 * MCThemePictureFrame(5, 30, 2, 1));
	EXPECT_EQ(0, MCThemePictureFrame(4, 30, 2, 1));
	EXPECT_EQ(0, MCThemePictureFrame(30, 4, 2, 1));
	EXPECT_EQ(0, MCThemePictureFrame(0, 0, 2, 1));
}

TEST(theme_pixels, a_picture_goes_where_it_is_on_the_screen)
{
	// The inside of a 22 by 22 button on a page: from pixel 8 to 80 of 88
	EXPECT_EQ(8, MCThemePictureLine(2, 22, 88));
	EXPECT_EQ(80, MCThemePictureLine(20, 22, 88));

	for (int32_t t_size = 1; t_size <= 60; t_size++)
		for (int32_t t_place = t_size; t_place <= 5 * t_size; t_place++)
		{
			EXPECT_EQ(0, MCThemePictureLine(0, t_size, t_place));
			EXPECT_EQ(t_place, MCThemePictureLine(t_size, t_size, t_place));
			for (int32_t i = 1; i <= t_size; i++)
			{
				// Never closer together than on the screen, and at most half a
				// pixel from the exact place
				EXPECT_LE(MCThemePictureLine(i - 1, t_size, t_place), MCThemePictureLine(i, t_size, t_place));
				EXPECT_NEAR((double)i * t_place / t_size, MCThemePictureLine(i, t_size, t_place), 0.5);
			}
		}
	EXPECT_EQ(0, MCThemePictureLine(3, 0, 88));
}
