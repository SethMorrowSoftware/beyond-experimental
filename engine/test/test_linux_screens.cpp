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

// (the engine of a server has no screens)
#if defined(_LINUX_DESKTOP) && !defined(MODE_SERVER)

#include "lnx-screens.h"

#include "util.h"

#include <string>
#include <vector>

////////////////////////////////////////////////////////////////////////////////

// What a Linux desktop says of its panels and of its scale (lnx-screens.cpp), with no X
// server: it is made here

namespace
{

std::string text(const OXTRectangle& p_rect)
{
	return std::to_string(p_rect . x) + "," + std::to_string(p_rect . y) + " " + std::to_string(p_rect . width) + "x" + std::to_string(p_rect . height);
}

// What a strut leaves of a monitor. The X screen is 3200 x 1080: a monitor of 1280 x 1024 and
// at the right of it one of 1920 x 1080
std::string left_of(OXTRectangle p_monitor, const std::vector<unsigned long>& p_strut)
{
	EXPECT_EQ(12u, p_strut . size());
	OXTLinuxApplyStrut(p_strut . data(), 3200, 1080, p_monitor);
	return text(p_monitor);
}

const OXTRectangle kLeft = {0, 0, 1280, 1024};
const OXTRectangle kRight = {1280, 0, 1920, 1080};

}

TEST(linux_screens, panels_take_an_edge_of_the_monitor_they_are_on)
{
	// At the top of the left monitor
	std::vector<unsigned long> t_top = {0, 0, 30, 0, 0, 0, 0, 0, 0, 1279, 0, 0};
	EXPECT_EQ("0,30 1280x994", left_of(kLeft, t_top));
	EXPECT_EQ("1280,0 1920x1080", left_of(kRight, t_top));

	// At the bottom of the right one
	std::vector<unsigned long> t_bottom = {0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 1280, 3199};
	EXPECT_EQ("0,0 1280x1024", left_of(kLeft, t_bottom));
	EXPECT_EQ("1280,0 1920x1040", left_of(kRight, t_bottom));

	// At the left of the left one, and at the right of the right one
	std::vector<unsigned long> t_left = {64, 0, 0, 0, 0, 1023, 0, 0, 0, 0, 0, 0};
	EXPECT_EQ("64,0 1216x1024", left_of(kLeft, t_left));
	EXPECT_EQ("1280,0 1920x1080", left_of(kRight, t_left));
	std::vector<unsigned long> t_right = {0, 100, 0, 0, 0, 0, 0, 1079, 0, 0, 0, 0};
	EXPECT_EQ("0,0 1280x1024", left_of(kLeft, t_right));
	EXPECT_EQ("1280,0 1820x1080", left_of(kRight, t_right));
}

TEST(linux_screens, panels_between_two_monitors_are_on_one_of_them)
// What such a one takes is counted from the edge of the X screen, across the other monitor
{
	std::vector<unsigned long> t_left_of_right = {1280 + 64, 0, 0, 0, 0, 1079, 0, 0, 0, 0, 0, 0};
	EXPECT_EQ("0,0 1280x1024", left_of(kLeft, t_left_of_right));
	EXPECT_EQ("1344,0 1856x1080", left_of(kRight, t_left_of_right));

	std::vector<unsigned long> t_right_of_left = {0, 1920 + 64, 0, 0, 0, 0, 0, 1023, 0, 0, 0, 0};
	EXPECT_EQ("0,0 1216x1024", left_of(kLeft, t_right_of_left));
	EXPECT_EQ("1280,0 1920x1080", left_of(kRight, t_right_of_left));

	// The left monitor ends 56 above the bottom of the X screen
	std::vector<unsigned long> t_bottom_of_left = {0, 0, 0, 56 + 30, 0, 0, 0, 0, 0, 0, 0, 1279};
	EXPECT_EQ("0,0 1280x994", left_of(kLeft, t_bottom_of_left));
	EXPECT_EQ("1280,0 1920x1080", left_of(kRight, t_bottom_of_left));
}

TEST(linux_screens, windows_that_keep_nothing_free_take_nothing)
{
	EXPECT_EQ("0,0 1280x1024", left_of(kLeft, std::vector<unsigned long>(12, 0)));
	// Only from where to where, with no width
	EXPECT_EQ("0,0 1280x1024", left_of(kLeft, {0, 0, 0, 0, 0, 1023, 0, 1023, 0, 1279, 0, 1279}));
}

////////////////////////////////////////////////////////////////////////////////

namespace
{

// 0 when it is no scale
int scale_of(const char *p_string)
{
	int t_scale = 0;
	return OXTLinuxScaleFromString(p_string, t_scale) ? t_scale : 0;
}

int scale_of_resources(const std::string& p_text)
{
	int t_scale = 0;
	return OXTLinuxScaleFromResources(p_text . data(), p_text . size(), t_scale) ? t_scale : 0;
}

}

TEST(linux_screens, scale_in_a_string)
{
	EXPECT_EQ(1, scale_of("1"));
	EXPECT_EQ(2, scale_of("2"));
	EXPECT_EQ(8, scale_of("8"));
	EXPECT_EQ(0, scale_of(nullptr));
	EXPECT_EQ(0, scale_of(""));
	EXPECT_EQ(0, scale_of("0"));
	EXPECT_EQ(0, scale_of("-2"));
	EXPECT_EQ(0, scale_of("9"));
	EXPECT_EQ(0, scale_of("1.5"));
	EXPECT_EQ(0, scale_of("2x"));
	EXPECT_EQ(0, scale_of("two"));
	EXPECT_EQ(0, scale_of("99999999999999999999"));
}

TEST(linux_screens, scale_that_the_dpi_gives)
{
	// Twice 96 less a margin, and from there each whole multiple
	EXPECT_EQ(2, scale_of_resources("Xft.dpi:\t192\n"));
	EXPECT_EQ(2, scale_of_resources("Xft.dpi:\t168\n"));
	EXPECT_EQ(0, scale_of_resources("Xft.dpi:\t167\n"));
	EXPECT_EQ(0, scale_of_resources("Xft.dpi:\t96\n"));
	EXPECT_EQ(3, scale_of_resources("Xft.dpi:\t288\n"));
	EXPECT_EQ(2, scale_of_resources("Xft.dpi:\t192.5\n"));
	EXPECT_EQ(8, scale_of_resources("Xft.dpi:\t9600\n"));

	// Between others, as the last line without an end, and the last one counts
	EXPECT_EQ(2, scale_of_resources("*color:\tred\nXft.dpi:\t192\nXft.hinting:\t1\n"));
	EXPECT_EQ(2, scale_of_resources("*color:\tred\nXft.dpi: 192"));
	EXPECT_EQ(3, scale_of_resources("Xft.dpi:\t192\nXft.dpi:\t288\n"));

	// Others, nothing, and no numbers
	EXPECT_EQ(0, scale_of_resources(""));
	EXPECT_EQ(0, scale_of_resources("*Xft.dpi:\t192\n"));
	EXPECT_EQ(0, scale_of_resources("Xft.dpi:"));
	EXPECT_EQ(0, scale_of_resources("Xft.dpi:\thigh\n"));
	EXPECT_EQ(0, scale_of_resources("Xft.dpi:\t-192\n"));
	EXPECT_EQ(0, scale_of_resources("Xft.dpi:\t0\n"));
}

////////////////////////////////////////////////////////////////////////////////

namespace
{

// Builds an _XSETTINGS_SETTINGS property
class Settings
{
public:
	explicit Settings(bool p_msb_first) : m_msb_first(p_msb_first)
	{
		m_data = {uint8_t(p_msb_first ? 1 : 0), 0, 0, 0};
		card32(7); // serial
		card32(0); // how many
	}

	void integer(const std::string& p_name, int32_t p_value) { begin(0, p_name); card32(uint32_t(p_value)); }
	void string(const std::string& p_name, const std::string& p_value) { begin(1, p_name); card32(uint32_t(p_value . size())); padded(p_value); }
	void colour(const std::string& p_name) { begin(2, p_name); card32(0x11112222); card32(0x3333ffff); }
	void unknown(const std::string& p_name) { begin(9, p_name); card32(2); }

	// 0 when it isn't there
	int find(const char *p_name, size_t p_length = SIZE_MAX) const
	{
		// (a copy of its own size, so that a tool that watches the memory sees one byte too many)
		std::vector<uint8_t> t_data(m_data . begin(), m_data . begin() + OXTMin(p_length, m_data . size()));
		int32_t t_value = 0;
		return OXTLinuxXSettingsFindInteger(t_data . data(), t_data . size(), p_name, t_value) ? t_value : 0;
	}

	size_t size() const { return m_data . size(); }
	std::vector<uint8_t> m_data;

private:
	void card16(uint16_t p_value)
	{
		uint8_t t_high = p_value >> 8, t_low = p_value & 0xff;
		m_data . push_back(m_msb_first ? t_high : t_low);
		m_data . push_back(m_msb_first ? t_low : t_high);
	}
	void card32(uint32_t p_value)
	{
		if (m_msb_first) { card16(p_value >> 16); card16(p_value & 0xffff); }
		else { card16(p_value & 0xffff); card16(p_value >> 16); }
	}
	void padded(const std::string& p_value)
	{
		m_data . insert(m_data . end(), p_value . begin(), p_value . end());
		while (m_data . size() % 4 != 0)
			m_data . push_back(0);
	}
	void begin(uint8_t p_type, const std::string& p_name)
	{
		// One more
		m_data[m_msb_first ? 11 : 8] += 1;
		m_data . push_back(p_type);
		m_data . push_back(0);
		card16(uint16_t(p_name . size()));
		padded(p_name);
		card32(3); // when it changed last
	}

	bool m_msb_first;
};

const char kScale[] = "Gdk/WindowScalingFactor";

}

TEST(linux_screens, whole_number_of_the_desktops_settings)
{
	for (bool t_msb_first : {false, true})
	{
		Settings t_settings(t_msb_first);
		t_settings . string("Net/ThemeName", "Adwaita");
		t_settings . string("Gtk/FontName", "");
		t_settings . colour("Some/Colour");
		t_settings . integer("Xft/DPI", 98304);
		t_settings . integer(kScale, 2);
		t_settings . integer("Net/Last", -5);
		EXPECT_EQ(2, t_settings . find(kScale));
		EXPECT_EQ(98304, t_settings . find("Xft/DPI"));
		EXPECT_EQ(-5, t_settings . find("Net/Last"));

		// Another name, part of one, and one that is no number
		EXPECT_EQ(0, t_settings . find("Gdk/WindowScaling"));
		EXPECT_EQ(0, t_settings . find("Gdk/WindowScalingFactors"));
		EXPECT_EQ(0, t_settings . find("Net/ThemeName"));
		EXPECT_EQ(0, t_settings . find("Some/Colour"));
	}
}

TEST(linux_screens, settings_that_are_broken_off_are_not_read_past_their_end)
{
	Settings t_settings(false);
	t_settings . string("Net/ThemeName", "Adwaita-dark");
	t_settings . colour("Some/Colour");
	t_settings . integer(kScale, 2);
	for (size_t i = 0; i < t_settings . size(); i++)
		EXPECT_EQ(0, t_settings . find(kScale, i)) << i;
	EXPECT_EQ(2, t_settings . find(kScale));

	// A kind that isn't known can be of any size, so what follows it is not found
	Settings t_unknown(false);
	t_unknown . integer("Before", 4);
	t_unknown . unknown("Unknown");
	t_unknown . integer(kScale, 2);
	EXPECT_EQ(4, t_unknown . find("Before"));
	EXPECT_EQ(0, t_unknown . find(kScale));

	// Lengths that would go past the end
	Settings t_long(false);
	t_long . string("Net/ThemeName", "Adwaita");
	t_long . integer(kScale, 2);
	std::vector<uint8_t> t_whole = t_long . m_data;
	for (size_t i = 12; i < t_whole . size(); i++)
	{
		t_long . m_data = t_whole;
		t_long . m_data[i] = 0xff;
		// (Any answer is right, as long as nothing past the end is read)
		(void)t_long . find(kScale);
	}
}

#endif
