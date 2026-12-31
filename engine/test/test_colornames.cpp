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

// OXT-Beyond: the texts that a script can write for a color (colornames.h). That the table of
// the names is in order is held in test_rgb.cpp.

#include "script_language.h"

#include "colornames.h"

#include <algorithm>

namespace
{

class colornames : public ScriptLanguage
{
protected:
	// The color that a text stands for, in sixteen bits each, or "none"
	std::string color(const char *p_text)
	{
		OXTAutoStringRef t_text;
		EXPECT_TRUE(OXTStringCreateWithCString(p_text, &t_text));
		OXTColor t_color;
		t_color.red = t_color.green = t_color.blue = 1;
		if (!OXTColorParse(*t_text, t_color, nullptr))
			return "none";
		char t_result[32];
		sprintf(t_result, "%04x %04x %04x", t_color.red, t_color.green, t_color.blue);
		return t_result;
	}
};

} // namespace

TEST_F(colornames, reads_a_name)
{
	EXPECT_EQ(color("red"), "ffff 0000 0000");
	EXPECT_EQ(color("RED"), "ffff 0000 0000");
	EXPECT_EQ(color("AliceBlue"), "efef f7f7 ffff");
	EXPECT_EQ(color("light sea green"), "2020 b2b2 aaaa");
	EXPECT_EQ(color(" light\tsea green\n"), "2020 b2b2 aaaa");
	EXPECT_EQ(color("gray50"), "8080 8080 8080");
	EXPECT_EQ(color("YellowGreen"), "9a9a cdcd 3232");
	EXPECT_EQ(color("redd"), "none");
	EXPECT_EQ(color("re"), "none");
	EXPECT_EQ(color("not a color"), "none");
	EXPECT_EQ(color(""), "none");
	EXPECT_EQ(color("   "), "none");
}

TEST_F(colornames, reads_hexadecimal_digits)
{
	EXPECT_EQ(color("#f00"), "ffff 0000 0000");
	EXPECT_EQ(color("#1a2"), "1111 aaaa 2222");
	EXPECT_EQ(color("#12AbF0"), "1212 abab f0f0");
	EXPECT_EQ(color("#123456789"), "1231 4564 7897");
	EXPECT_EQ(color("#123456789abc"), "1234 5678 9abc");
	EXPECT_EQ(color("#"), "none");
	EXPECT_EQ(color("#12"), "none");
	EXPECT_EQ(color("#1234"), "none");
	EXPECT_EQ(color("#12345678"), "none");
	EXPECT_EQ(color("#ggg"), "none");
	EXPECT_EQ(color(" #f00"), "none");
}

TEST_F(colornames, reads_numbers)
{
	EXPECT_EQ(color("0,0,0"), "0000 0000 0000");
	EXPECT_EQ(color("1,128,255"), "0101 8080 ffff");
	EXPECT_EQ(color(" 1 , 128 , 255 "), "0101 8080 ffff");
	EXPECT_EQ(color("1,2"), "none");
	EXPECT_EQ(color("1,2,"), "none");
	EXPECT_EQ(color("1,2,3,4"), "none");
	EXPECT_EQ(color("1,red,3"), "none");
	EXPECT_EQ(color("1.5"), "none");

	// One number is a place in the colors that a screen of 256 had, from 1
	EXPECT_EQ(color("1"), "ffff ffff ffff");
	EXPECT_EQ(color("2"), "ffff ffff cccc");
	EXPECT_EQ(color("36"), "ffff 0000 0000");
	EXPECT_EQ(color("256"), "0000 0000 0000");
	EXPECT_EQ(color("0"), "ffff ffff ffff");
	EXPECT_EQ(color("-7"), "ffff ffff ffff");
	EXPECT_EQ(color("1000"), "0000 0000 0000");
}

TEST_F(colornames, gives_the_name_back)
{
	// What a script has written, when that was a name. (An object keeps it, and gives it
	// as the color again)
	OXTStringRef t_name = OXTValueRetain(OXTSTR("old"));
	OXTColor t_color;
	EXPECT_TRUE(OXTColorParse(OXTSTR("Light Sea Green"), t_color, &t_name));
	ASSERT_NE(t_name, nullptr);
	EXPECT_EQ(text_of(t_name), "Light Sea Green");
	EXPECT_TRUE(OXTColorParse(OXTSTR("#f00"), t_color, &t_name));
	ASSERT_NE(t_name, nullptr);
	EXPECT_EQ(text_of(t_name), "#f00");
	EXPECT_TRUE(OXTColorParse(OXTSTR("1,2,3"), t_color, &t_name));
	EXPECT_EQ(t_name, nullptr);
	t_name = OXTValueRetain(OXTSTR("old"));
	EXPECT_FALSE(OXTColorParse(OXTSTR("none"), t_color, &t_name));
	EXPECT_EQ(t_name, nullptr);
}

TEST_F(colornames, lists_the_names)
{
	OXTAutoStringRef t_names;
	ASSERT_TRUE(OXTColorListNames(&t_names));
	std::string t_text = text_of(*t_names);
	EXPECT_EQ(t_text.substr(0, 23), "AliceBlue\nAntiqueWhite\n");
	EXPECT_EQ(t_text.substr(t_text.size() - 12), "\nYellowGreen");
	EXPECT_EQ(std::count(t_text.begin(), t_text.end(), '\n') + 1, 552);
}

// The rest of the engine asks the screen, which has no other colors
TEST_F(colornames, are_the_same_on_a_screen)
{
	OXTUIDC t_screen;
	OXTAutoStringRef t_names, t_names_of_screen;
	ASSERT_TRUE(OXTColorListNames(&t_names) && t_screen.getcolornames(&t_names_of_screen));
	EXPECT_EQ(text_of(*t_names_of_screen), text_of(*t_names));

	for (const char *t_text : { "light sea green", "#20B2AA", "32,178,170", "36", "no color" })
	{
		OXTAutoStringRef t_string;
		ASSERT_TRUE(OXTStringCreateWithCString(t_text, &t_string));

		OXTColor t_color = {}, t_color_of_screen = {};
		OXTStringRef t_name = nullptr, t_name_of_screen = nullptr;
		EXPECT_EQ(OXTColorParse(*t_string, t_color, &t_name),
				  t_screen.parsecolor(*t_string, t_color_of_screen, &t_name_of_screen)) << t_text;
		EXPECT_EQ(t_color.red, t_color_of_screen.red) << t_text;
		EXPECT_EQ(t_color.green, t_color_of_screen.green) << t_text;
		EXPECT_EQ(t_color.blue, t_color_of_screen.blue) << t_text;
		EXPECT_EQ(t_name, t_name_of_screen) << t_text;
		OXTValueRelease(t_name);
		OXTValueRelease(t_name_of_screen);

		OXTColor t_found = {}, t_found_by_screen = {};
		EXPECT_EQ(OXTColorLookup(*t_string, &t_found), t_screen.lookupcolor(*t_string, &t_found_by_screen)) << t_text;
		EXPECT_EQ(t_found.green, t_found_by_screen.green) << t_text;
	}
}

TEST_F(colornames, are_colors_points_and_rectangles_to_a_script)
{
	EXPECT_EQ(value("\"light sea green\" is a color"), "true");
	EXPECT_EQ(value("\"no color\" is not a color"), "true");
	EXPECT_EQ(value("\"1,2\" is a point"), "true");
	EXPECT_EQ(value("\"1,x\" is a point"), "false");
	EXPECT_EQ(value("\"1,2,3,4\" is a rectangle"), "true");
	EXPECT_EQ(value("\"1,2,3\" is not a rectangle"), "true");
	EXPECT_EQ(value("\"1,2\" is within \"0,0,2,3\""), "true");
	EXPECT_EQ(value("\"2,3\" is not within \"0,0,2,3\""), "true");
}
