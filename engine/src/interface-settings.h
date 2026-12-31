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

#ifndef __OXT_INTERFACE_SETTINGS__
#define __OXT_INTERFACE_SETTINGS__

#include "parsedef.h"
#include "stackfileformat.h"

#include "pointer-settings.h"

// The settings of the interface that belong to no object, in groups by what
// they are for. Scripts make them with global properties, and only the functions
// of those properties, in exec-interface2.cpp, change them, and the dropper tool,
// which picks a color (interface-settings-change.h): the rest of the engine can
// only read them, here.
// All of it is on the thread that scripts run on.
//
// A setting begins as it says here, and does so again when an engine starts in
// a process that had one before (OXTInterfaceInitializeSettings). For some, a
// screen that opens then asks the system.

////////////////////////////////////////////////////////////////////////////////

// What the paint tools draw with. The grid and the centered are for the pointer
// tool too, and the slices for all that is turned with the Shift key down
struct OXTPaintToolSettings
{
	bool filled = false;
	bool centered = false;
	bool round_ends = false;
	bool grid = true;
	uint2 grid_size = 4;
	uint2 line_size = 0;
	uint2 poly_sides = 4;
	uint2 slices = 16;
	uint2 start_angle = 0;
	uint2 arc_angle = 360;
	// (DEFAULT_RADIUS, of objdefs.h)
	uint2 round_radius = 15;
	// nil when there are none
	const uint1 *dashes = nil;
	uint2 dash_count = 0;
	// The penColor and the brushColor, black and white, and the pictures that are
	// drawn in their place when there are any (penPattern, brushPattern)
	OXTColor pen_color = {0, 0, 0};
	OXTColor brush_color = {0xFFFF, 0xFFFF, 0xFFFF};
	OXTPatternRef pen_pattern = nil;
	OXTPatternRef brush_pattern = nil;
};

const OXTPaintToolSettings& OXTInterfacePaintToolSettings(void);

// How fast things go: in milliseconds, and the two speeds in pixels a second
struct OXTRateSettings
{
	// How long nothing has gone on when idle is sent, and then how often
	int4 idle_rate = 200;
	// How long the caret is seen, and then is not
	uint2 blink_rate = 600;
	uint2 repeat_rate = 50;
	uint2 repeat_delay = 250;
	uint2 typing_rate = 100;
	uint2 sync_rate = 20;
	uint2 effect_rate = 2000;
	uint2 move_speed = 200;
	// 0 is at once. It lasts as long as the message that a script sets it in
	uint2 drag_speed = 0;
	// 0 is no tool tips
	uint2 tool_tip_delay = 500;
};

const OXTRateSettings& OXTInterfaceRateSettings(void);

// Which windows come to the front, which dialogs are the system's, and whose
// colors are used
struct OXTWindowSettings
{
	bool raise_menus = true;
	bool raise_palettes = true;
	bool activate_palettes = true;
	// MW-2007-07-05: [[ Bug 2288 ]] What is usual on each system
#ifdef _MACOSX
	bool hide_palettes = true;
#else
	bool hide_palettes = false;
#endif
	bool raise_windows = false;
	bool hide_backdrop = false;
	bool use_system_window_color = false;
	bool use_desktop_appearance = false;
	// (then, when there is a screen, whether it has them: OXTInterfaceInitialize)
	bool system_file_selector = true;
	bool system_color_selector = true;
	bool system_print_selector = true;
	// The part of the screen that a stack opens in (windowBoundingRect). A screen
	// that opens says which: all of it but for the system's own bars
	OXTRectangle bounding_rect = {0, 0, 0, 0};
	// Whether the windows have tables of colors of their own (privateColors), as those of an
	// X11 screen of 256 colors had. Such a screen says so as it opens. Only scripts ask for it
	bool private_colors = false;
};

const OXTWindowSettings& OXTInterfaceWindowSettings(void);

// What the keys and the pointer tool do, and how controls are shown
struct OXTControlSettings
{
	bool emacs_key_bindings = false;
	bool navigation_arrows = true;
	// Whether the arrow keys move the insertion point of the field that has it (textArrows)
	bool text_arrows = true;
	bool allow_inline_input = true;
	bool modifier_raw_keys = false;
	bool select_grouped_controls = false;
	bool relayer_grouped_controls = false;
	// The selectionMode: "intersect", or "surround" when this is false
	bool select_intersecting = true;
	bool proportional_thumbs = true;
	bool show_invisibles = false;
	// Whether HyperCard's grouped text, the link text of a stack whose
	// hyperTalkCompatible is true, is underlined (show groups, hide groups);
	// HyperCard began without
	bool underline_hypertalk_groups = false;
	// Whether an image that is hidden is opened with its card (bufferHiddenImages)
	bool buffer_hidden_images = false;
};

const OXTControlSettings& OXTInterfaceControlSettings(void);

// What pictures and stacks are saved as
struct OXTFormatSettings
{
	real8 screen_gamma = 2.2;
	uint2 jpeg_quality = 100;
	Export_format paint_compression = EX_PBM;
	// AL-2014-18-02: [[ UnicodeFileFormat ]] The current version is the default
	uint4 stack_file_version = kOXTStackFileFormatCurrentVersion;
	// For macOS: the creator of a stack's file and its type, four characters
	// each. (OXTInterfaceInitialize gives it one)
	OXTStringRef stack_file_type = nil;
};

const OXTFormatSettings& OXTInterfaceFormatSettings(void);

// The colors that the system has for its own controls. The screen says which they are when
// it opens, and a script can choose others
struct OXTSystemColorSettings
{
	// What is chosen in a list, a text or a menu (hiliteColor)
	OXTColor hilite_color = {0, 0, 0x8080};
	// The buttons and the menus that are chosen (accentColor)
	OXTColor accent_color = {0, 0, 0};
	// The handles of what the pointer tool has selected (selectionHandleColor)
	OXTColor selection_handle_color = {0, 0, 0};
};

const OXTSystemColorSettings& OXTInterfaceSystemColorSettings(void);

// How links look, but for those of a stack that has this of its own
// (OXTStack::getlinkatts): the linkColor, the linkHiliteColor, the linkVisitedColor and
// the underlineLinks
const Linkatts& OXTInterfaceLinkSettings(void);

////////////////////////////////////////////////////////////////////////////////

// The few that the engine itself changes too

// (any number, where the idleRate that a script sets is 1 or more)
void OXTInterfaceChangeIdleRate(int4 p_rate);
void OXTInterfaceChangeDragSpeed(uint2 p_speed);
void OXTInterfaceChangeRelayerGroupedControls(bool p_value);
void OXTInterfaceChangeUnderlineHyperTalkGroups(bool p_value);
void OXTInterfaceChangeUnderlineLinks(bool p_value);
void OXTInterfaceChangeWindowBoundingRect(const OXTRectangle& p_rect);
void OXTInterfaceChangePrivateColors(bool p_value);

// Without what a script's change of these does besides: the names of the colors stay
// as they are, and so do the patterns
void OXTInterfaceChangePaintColors(const OXTColor& p_pen, const OXTColor& p_brush);
// (the names of the colors stay here as well)
void OXTInterfaceChangeSystemColors(const OXTSystemColorSettings& p_colors);
// What a click with the dropper tool does
void OXTInterfacePickPenColor(const OXTColor& p_color);
void OXTInterfacePickBrushColor(const OXTColor& p_color);

// While there is one of these, an image that is hidden is opened as if the
// bufferHiddenImages were true: that of a text or of a cursor, which is seen there
class OXTHiddenImagesAreOpened
{
public:
	OXTHiddenImagesAreOpened(void);
	~OXTHiddenImagesAreOpened(void);
	OXTHiddenImagesAreOpened(const OXTHiddenImagesAreOpened&) = delete;
	OXTHiddenImagesAreOpened& operator = (const OXTHiddenImagesAreOpened&) = delete;

private:
	bool m_before;
};

////////////////////////////////////////////////////////////////////////////////

#endif
