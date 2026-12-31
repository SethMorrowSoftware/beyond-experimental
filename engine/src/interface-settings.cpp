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
#include "objdefs.h"
#include "parsedef.h"
#include "util.h"

#include "interface-settings-change.h"

////////////////////////////////////////////////////////////////////////////////

static OXTInterfaceAllSettings s_settings;

OXTInterfaceAllSettings& OXTInterfaceChangeSettings(void)
{
	return s_settings;
}

static_assert(OXTPaintToolSettings() . round_radius == DEFAULT_RADIUS,
              "the roundRadius begins as the radius of a round rect graphic");

const OXTPaintToolSettings& OXTInterfacePaintToolSettings(void)
{
	return s_settings . paint_tools;
}

const OXTPointerSettings& OXTInterfacePointerSettings(void)
{
	return s_settings . pointer;
}

const OXTRateSettings& OXTInterfaceRateSettings(void)
{
	return s_settings . rates;
}

const OXTWindowSettings& OXTInterfaceWindowSettings(void)
{
	return s_settings . windows;
}

const OXTControlSettings& OXTInterfaceControlSettings(void)
{
	return s_settings . controls;
}

const OXTFormatSettings& OXTInterfaceFormatSettings(void)
{
	return s_settings . formats;
}

const OXTSystemColorSettings& OXTInterfaceSystemColorSettings(void)
{
	return s_settings . system_colors;
}

const Linkatts& OXTInterfaceLinkSettings(void)
{
	return s_settings . links;
}

void OXTInterfaceChangeSystemColors(const OXTSystemColorSettings& p_colors)
{
	s_settings . system_colors = p_colors;
}

// Blue, red when it is clicked and purple once it has been, underlined; the colors have
// no names
static Linkatts default_links(void)
{
	Linkatts t_links;
	t_links . color = OXTColor{0, 0, 0xEFBE};
	t_links . colorname = nil;
	t_links . hilitecolor = OXTColor{0xFFFF, 0, 0};
	t_links . hilitecolorname = nil;
	t_links . visitedcolor = OXTColor{0x5144, 0x1861, 0x8038};
	t_links . visitedcolorname = nil;
	t_links . underline = True;
	return t_links;
}

// X_clear_globals calls this, long before OXTInterfaceInitialize: the screen and
// the template objects are made between the two, and may read a setting
void OXTInterfaceInitializeSettings(void)
{
	s_settings = OXTInterfaceAllSettings();
	s_settings . links = default_links();
}

void OXTInterfaceFinalizeSettings(void)
{
	OXTValueRelease(s_settings . formats . stack_file_type);
	s_settings . formats . stack_file_type = nil;
	OXTValueRelease(s_settings . links . colorname);
	OXTValueRelease(s_settings . links . hilitecolorname);
	OXTValueRelease(s_settings . links . visitedcolorname);
	s_settings . links = default_links();
}

////////////////////////////////////////////////////////////////////////////////

void OXTInterfaceChangePaintColors(const OXTColor& p_pen, const OXTColor& p_brush)
{
	s_settings . paint_tools . pen_color = p_pen;
	s_settings . paint_tools . brush_color = p_brush;
}

void OXTInterfaceChangeDragSpeed(uint2 p_speed)
{
	s_settings . rates . drag_speed = p_speed;
}

void OXTInterfaceChangeIdleRate(int4 p_rate)
{
	s_settings . rates . idle_rate = p_rate;
}

void OXTInterfaceChangeWindowBoundingRect(const OXTRectangle& p_rect)
{
	s_settings . windows . bounding_rect = p_rect;
}

void OXTInterfaceChangePrivateColors(bool p_value)
{
	s_settings . windows . private_colors = p_value;
}

void OXTInterfaceChangeRelayerGroupedControls(bool p_value)
{
	s_settings . controls . relayer_grouped_controls = p_value;
}

void OXTInterfaceChangeUnderlineHyperTalkGroups(bool p_value)
{
	s_settings . controls . underline_hypertalk_groups = p_value;
}

void OXTInterfaceChangeUnderlineLinks(bool p_value)
{
	s_settings . links . underline = p_value;
}

OXTHiddenImagesAreOpened::OXTHiddenImagesAreOpened(void)
	: m_before(s_settings . controls . buffer_hidden_images)
{
	s_settings . controls . buffer_hidden_images = true;
}

OXTHiddenImagesAreOpened::~OXTHiddenImagesAreOpened(void)
{
	s_settings . controls . buffer_hidden_images = m_before;
}

// (util.h)
void OXTU_snap(int2 &p)
{
	const OXTPaintToolSettings& t_tools = OXTInterfacePaintToolSettings();
	if (!t_tools . grid)
		return;
	p = (p + (t_tools . grid_size >> 1)) / t_tools . grid_size * t_tools . grid_size;
}
