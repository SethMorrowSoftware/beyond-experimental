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

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "globals.h"
#include "engine-settings.h"
#include "exec.h"
#include "exec-interface.h"
#include "files-settings.h"
#include "image.h"
#include "imagelist.h"
#include "interface-settings.h"
#include "redraw.h"
#include "scriptflow.h"
#include "securemode.h"
#include "sellst.h"
#include "stack.h"
#include "stackfileformat.h"
#include "stacklst.h"
#include "startup.h"
#include "uidc.h"
#include "urlresult.h"
#include "util.h"

#include <string>
#include <vector>

// An engine can start in a process that had one before: Android keeps the
// process of an app that was closed, and the engine's library loaded in it, so
// the variables are not made again. X_clear_globals (globals.cpp) gives them
// the values that they have in a new process.
//
// Here are the settings that scripts make and that one file of the engine
// keeps. Each begins as it always has, and begins so again, whatever the
// scripts of the engine before left in it.

// (exec-interface2.cpp: the cursor of an id. For the busy cursor's, the next
// of its eight pictures)
extern void OXTInterfaceSetCursor(OXTExecContext& ctxt, uinteger_t& r_id, bool p_is_default, OXTCursorRef& r_cursor);

namespace
{

class settings_at_start : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		m_ctxt = new OXTExecContext(nil, nil, nil);
		start();
	}

	void TearDown() override
	{
		end();
		delete m_ctxt;
		OXTFinalize();
	}

	// What an engine does for these settings as it starts...
	void start(const char *p_engine = "/folder/engine")
	{
		X_clear_globals();
		OXTStartupSetEnginePath(OXTSTR(p_engine));
		OXTPatternsInitialize();
		OXTOpenStacksInitialize();
		// (that of an engine without windows)
		OXTScreenReplace(new OXTUIDC);
		OXTInterfaceInitialize(*m_ctxt);
	}

	// ...and to be rid of what they need, as it ends. The settings stay as they
	// are: the next start is what sets them
	void end(void)
	{
		delete OXTscreen;
		OXTScreenReplace(nil);
		OXTOpenStacksFinalize();
		OXTPatternsFinalize();
		OXTStartupFinalize();
	}

	template<typename T>
	void begins_again(void (*p_get)(OXTExecContext&, T&), void (*p_set)(OXTExecContext&, T), T p_begins, T p_other)
	{
		T t_value = p_other;
		p_get(*m_ctxt, t_value);
		EXPECT_EQ(p_begins, t_value);

		p_set(*m_ctxt, p_other);
		p_get(*m_ctxt, t_value);
		EXPECT_EQ(p_other, t_value);

		end();
		start();
		p_get(*m_ctxt, t_value);
		EXPECT_EQ(p_begins, t_value);
	}

	void begins_again(void (*p_get)(OXTExecContext&, bool&), void (*p_set)(OXTExecContext&, bool), bool p_begins)
	{
		begins_again<bool>(p_get, p_set, p_begins, !p_begins);
	}

	static std::string text(OXTStringRef p_string)
	{
		return p_string == nil ? "(none)" : OXTStringGetCString(p_string);
	}

	std::string text_of(void (*p_get)(OXTExecContext&, OXTStringRef&))
	{
		OXTAutoStringRef t_text;
		p_get(*m_ctxt, &t_text);
		return text(*t_text);
	}

	void begins_again(void (*p_get)(OXTExecContext&, OXTStringRef&), void (*p_set)(OXTExecContext&, OXTStringRef), const char *p_other)
	{
		std::string t_begins = text_of(p_get);

		p_set(*m_ctxt, OXTSTR(p_other));
		EXPECT_EQ(p_other, text_of(p_get));

		end();
		start();
		EXPECT_EQ(t_begins, text_of(p_get));
	}

	std::string name_of(void (*p_get)(OXTExecContext&, OXTInterfaceNamedColor&))
	{
		OXTInterfaceNamedColor t_color;
		t_color . name = nil;
		p_get(*m_ctxt, t_color);
		std::string t_name = text(t_color . name);
		OXTInterfaceNamedColorFree(*m_ctxt, t_color);
		return t_name;
	}

	void begins_with_no_name(void (*p_get)(OXTExecContext&, OXTInterfaceNamedColor&), void (*p_set)(OXTExecContext&, const OXTInterfaceNamedColor&))
	{
		EXPECT_EQ("(none)", name_of(p_get));

		OXTInterfaceNamedColor t_color;
		t_color . color . red = 0xffff;
		t_color . color . green = t_color . color . blue = 0;
		t_color . name = OXTSTR("red");
		p_set(*m_ctxt, t_color);
		EXPECT_EQ("red", name_of(p_get));

		end();
		start();
		EXPECT_EQ("(none)", name_of(p_get));
	}

	// "255,0,0"
	std::string color_of(void (*p_get)(OXTExecContext&, OXTInterfaceNamedColor&))
	{
		OXTInterfaceNamedColor t_color;
		t_color . name = nil;
		p_get(*m_ctxt, t_color);
		std::string t_text = std::to_string(t_color . color . red >> 8) + "," +
		                     std::to_string(t_color . color . green >> 8) + "," +
		                     std::to_string(t_color . color . blue >> 8);
		OXTInterfaceNamedColorFree(*m_ctxt, t_color);
		return t_text;
	}

	std::vector<uinteger_t> dashes(void)
	{
		uindex_t t_count = 0;
		uinteger_t *t_dashes = nil;
		OXTInterfaceGetDashes(*m_ctxt, t_count, t_dashes);
		std::vector<uinteger_t> t_list(t_dashes, t_dashes + t_count);
		OXTMemoryDeleteArray(t_dashes);
		return t_list;
	}

	// "10,20,30,40", its left, top, width and height
	std::string window_bounds(void)
	{
		OXTRectangle t_rect;
		OXTInterfaceGetWindowBoundingRect(*m_ctxt, t_rect);
		return std::to_string(t_rect . x) + "," + std::to_string(t_rect . y) + "," +
		       std::to_string(t_rect . width) + "," + std::to_string(t_rect . height);
	}

	uinteger_t next_busy_cursor(void)
	{
		uinteger_t t_id = PI_BUSY;
		OXTCursorRef t_cursor = nil;
		OXTInterfaceSetCursor(*m_ctxt, t_id, false, t_cursor);
		return t_id;
	}

	OXTExecContext *m_ctxt = nullptr;
};

} // namespace

// What text written to a file ends its lines with (files-settings.cpp)

TEST_F(settings_at_start, the_textLineEndings)
{
	// 0 is "default", and 3 is "crlf"
	begins_again<intenum_t>(OXTFilesGetTextLineEndings, OXTFilesSetTextLineEndings, 0, 3);
	EXPECT_EQ(kOXTStringLineEndingStyleLegacyNative, OXTFilesTextLineEndingStyle());
}

// Those of files, and of the programs that scripts start (files-settings.cpp)

TEST_F(settings_at_start, the_fileType)
{
	EXPECT_EQ("ttxtTEXT", text_of(OXTFilesGetFileType));
	begins_again(OXTFilesGetFileType, OXTFilesSetFileType, "OXTbDATA");
}

TEST_F(settings_at_start, another_type_for_some_files)
{
	{
		OXTFilesFileTypeOverride t_type(OXTSTR("OXTbSTAK"));
		EXPECT_EQ("OXTbSTAK", text(OXTFilesFileSettings() . file_type));
	}
	EXPECT_EQ("ttxtTEXT", text(OXTFilesFileSettings() . file_type));

	{
		OXTFilesFileTypeOverride t_type(OXTSTR("OXTbSTAK"));
		t_type . Restore();
		EXPECT_EQ("ttxtTEXT", text(OXTFilesFileSettings() . file_type));

		// (from here on it has nothing left to put back)
		OXTFilesSetFileType(*m_ctxt, OXTSTR("OXTbDATA"));
	}
	EXPECT_EQ("OXTbDATA", text(OXTFilesFileSettings() . file_type));
}

TEST_F(settings_at_start, the_serialControlString)
{
	EXPECT_EQ("baud=9600 parity=N data=8 stop=1", text_of(OXTFilesGetSerialControlString));
	begins_again(OXTFilesGetSerialControlString, OXTFilesSetSerialControlString, "baud=300");
}

TEST_F(settings_at_start, how_programs_are_started)
{
	// (the shellCommand is what the system sets as it starts, which none does here)
	EXPECT_EQ("", text_of(OXTFilesGetShellCommand));
	begins_again(OXTFilesGetShellCommand, OXTFilesSetShellCommand, "/bin/other");
	begins_again(OXTFilesGetHideConsoleWindows, OXTFilesSetHideConsoleWindows, false);
	begins_again(OXTFilesGetCloseEndedProcesses, OXTFilesSetCloseEndedProcesses, false);
}

// Whether times are written with AM and PM (exec-datetime.cpp)

TEST_F(settings_at_start, the_twelveHourTime)
{
	begins_again(OXTDateTimeGetTwelveTime, OXTDateTimeSetTwelveTime, true);
}

// The settings of old stacks (exec-legacy.cpp)

TEST_F(settings_at_start, the_userLevel)
{
	begins_again<uinteger_t>(OXTLegacyGetUserLevel, OXTLegacySetUserLevel, 8, 3);
}

TEST_F(settings_at_start, the_userModify)
{
	bool t_value = false;
	OXTLegacyGetUserModify(*m_ctxt, t_value);
	EXPECT_TRUE(t_value);
	OXTLegacySetUserModify(*m_ctxt, false);
	OXTLegacyGetUserModify(*m_ctxt, t_value);
	EXPECT_TRUE(t_value);
}

TEST_F(settings_at_start, the_blindTyping)
{
	begins_again(OXTLegacyGetBlindTyping, OXTLegacySetBlindTyping, true);
}

TEST_F(settings_at_start, the_powerKeys)
{
	begins_again(OXTLegacyGetPowerKeys, OXTLegacySetPowerKeys, true);
}

TEST_F(settings_at_start, the_longWindowTitles)
{
	begins_again(OXTLegacyGetLongWindowTitles, OXTLegacySetLongWindowTitles, false);
}

TEST_F(settings_at_start, the_hcImportStat)
{
	begins_again(OXTLegacyGetHcImportStat, OXTLegacySetHcImportStat, "Loading stack Other...");
}

TEST_F(settings_at_start, the_scriptTextFont)
{
	EXPECT_EQ("", text_of(OXTLegacyGetScriptTextFont));
	begins_again(OXTLegacyGetScriptTextFont, OXTLegacySetScriptTextFont, "Courier");
}

TEST_F(settings_at_start, the_scriptTextSize)
{
	begins_again<uinteger_t>(OXTLegacyGetScriptTextSize, OXTLegacySetScriptTextSize, 0, 14);
}

TEST_F(settings_at_start, the_soundChannel)
{
	begins_again<uinteger_t>(OXTLegacyGetSoundChannel, OXTLegacySetSoundChannel, 0, 2);
}

TEST_F(settings_at_start, the_vcPlayer)
{
	begins_again(OXTLegacyGetVcPlayer, OXTLegacySetVcPlayer, "mplayer");
}

TEST_F(settings_at_start, the_screenVCSharedMemory)
{
	begins_again(OXTLegacyGetVcSharedMemory, OXTLegacySetVcSharedMemory, false);
}

TEST_F(settings_at_start, the_screenNoPixmaps)
{
	begins_again(OXTLegacyGetNoPixmaps, OXTLegacySetNoPixmaps, false);
}

TEST_F(settings_at_start, many_shapes_with_one_drag)
{
	begins_again(OXTLegacyGetMultiple, OXTLegacySetMultiple, false);
	begins_again<uinteger_t>(OXTLegacyGetMultiSpace, OXTLegacySetMultiSpace, 1, 9);
}

// (the engine goes by these three)
TEST_F(settings_at_start, the_textArrows)
{
	begins_again(OXTInterfaceGetTextArrows, OXTInterfaceSetTextArrows, true);
	EXPECT_TRUE(OXTInterfaceControlSettings() . text_arrows);
	OXTInterfaceSetTextArrows(*m_ctxt, false);
	EXPECT_FALSE(OXTInterfaceControlSettings() . text_arrows);
}

TEST_F(settings_at_start, the_lowResolutionTimers)
{
	begins_again(OXTLegacyGetLowResolutionTimers, OXTLegacySetLowResolutionTimers, false);
	EXPECT_FALSE(OXTClockUsesLowResolutionTimers());
	OXTLegacySetLowResolutionTimers(*m_ctxt, true);
	EXPECT_TRUE(OXTClockUsesLowResolutionTimers());
}

TEST_F(settings_at_start, the_privateColors)
{
	begins_again(OXTLegacyGetPrivateColors, OXTLegacySetPrivateColors, false);
}

// The settings of the interface (exec-interface2.cpp)

TEST_F(settings_at_start, the_pointerFocus)
{
	begins_again(OXTInterfaceGetPointerFocus, OXTInterfaceSetPointerFocus, true);
}

TEST_F(settings_at_start, the_dontUseNS)
{
	begins_again(OXTInterfaceGetDontUseNavigationServices, OXTInterfaceSetDontUseNavigationServices, false);
}

TEST_F(settings_at_start, the_screenSharedMemory)
{
	begins_again(OXTInterfaceGetSharedMemory, OXTInterfaceSetSharedMemory, false);
}

TEST_F(settings_at_start, the_names_of_the_colors)
{
	begins_with_no_name(OXTInterfaceGetPenColor, OXTInterfaceSetPenColor);
	begins_with_no_name(OXTInterfaceGetBrushColor, OXTInterfaceSetBrushColor);
	begins_with_no_name(OXTInterfaceGetAccentColor, OXTInterfaceSetAccentColor);
	begins_with_no_name(OXTInterfaceGetHiliteColor, OXTInterfaceSetHiliteColor);
	begins_with_no_name(OXTInterfaceGetSelectionHandleColor, OXTInterfaceSetSelectionHandleColor);
}

// (The screen says which they are, and that of a computer with a desktop asks the system.
// The one here is that of an engine without windows)
TEST_F(settings_at_start, the_colors_that_the_system_gives)
{
	EXPECT_EQ("0,0,128", color_of(OXTInterfaceGetHiliteColor));
	EXPECT_EQ("0,0,128", color_of(OXTInterfaceGetAccentColor));
	EXPECT_EQ("0,0,0", color_of(OXTInterfaceGetSelectionHandleColor));

	OXTInterfaceNamedColor t_color;
	t_color . color . red = 0xffff;
	t_color . color . green = t_color . color . blue = 0;
	t_color . name = nil;
	OXTInterfaceSetHiliteColor(*m_ctxt, t_color);
	OXTInterfaceSetAccentColor(*m_ctxt, t_color);
	OXTInterfaceSetSelectionHandleColor(*m_ctxt, t_color);
	EXPECT_EQ("255,0,0", color_of(OXTInterfaceGetHiliteColor));
	EXPECT_EQ("255,0,0", color_of(OXTInterfaceGetAccentColor));
	EXPECT_EQ("255,0,0", color_of(OXTInterfaceGetSelectionHandleColor));

	end();
	start();
	EXPECT_EQ("0,0,128", color_of(OXTInterfaceGetHiliteColor));
	EXPECT_EQ("0,0,128", color_of(OXTInterfaceGetAccentColor));
	EXPECT_EQ("0,0,0", color_of(OXTInterfaceGetSelectionHandleColor));
}

// (0 is "Motif", which it is where the system has no theme, and 2 is "Windows 95")
TEST_F(settings_at_start, the_lookAndFeel)
{
	begins_again<intenum_t>(OXTInterfaceGetLookAndFeel, OXTInterfaceSetLookAndFeel, LF_MOTIF, LF_WIN95);
}

// What scripts may not do any more (securemode.cpp). There is no way back from it until
// the engine ends
TEST_F(settings_at_start, the_secureMode)
{
	bool t_value = true;
	OXTEngineGetSecureMode(*m_ctxt, t_value);
	EXPECT_FALSE(t_value);
	OXTEngineSetSecureMode(*m_ctxt, true);
	OXTEngineGetSecureMode(*m_ctxt, t_value);
	EXPECT_TRUE(t_value);
	EXPECT_TRUE(OXTSecureModeIsHelper());

	end();
	start();
	OXTEngineGetSecureMode(*m_ctxt, t_value);
	EXPECT_FALSE(t_value);
	EXPECT_FALSE(OXTSecureModeIsHelper());
}

TEST_F(settings_at_start, the_penColor_and_the_brushColor)
{
	EXPECT_EQ("0,0,0", color_of(OXTInterfaceGetPenColor));
	EXPECT_EQ("255,255,255", color_of(OXTInterfaceGetBrushColor));

	// What the system's appearance makes of them, as it changes on Windows
	OXTColor t_red = {0xFFFF, 0, 0};
	OXTColor t_blue = {0, 0, 0xFFFF};
	OXTInterfaceChangePaintColors(t_red, t_blue);
	EXPECT_EQ("255,0,0", color_of(OXTInterfaceGetPenColor));
	EXPECT_EQ("0,0,255", color_of(OXTInterfaceGetBrushColor));

	// Those that the dropper tool picks
	OXTInterfacePickPenColor(t_blue);
	EXPECT_EQ("0,0,255", color_of(OXTInterfaceGetPenColor));
	EXPECT_EQ("0,0,255", color_of(OXTInterfaceGetBrushColor));
	OXTInterfacePickBrushColor(t_red);
	EXPECT_EQ("0,0,255", color_of(OXTInterfaceGetPenColor));
	EXPECT_EQ("255,0,0", color_of(OXTInterfaceGetBrushColor));

	end();
	start();
	EXPECT_EQ("0,0,0", color_of(OXTInterfaceGetPenColor));
	EXPECT_EQ("255,255,255", color_of(OXTInterfaceGetBrushColor));
}

// "reset paint" makes these as they begin. The rest of what it does, and the
// settings that it makes others of than they begin as, or leaves alone, are in
// tests/lcs/core/interface/paint-tools.livecodescript
TEST_F(settings_at_start, reset_paint_and_the_colors)
{
	OXTColor t_red = {0xFFFF, 0, 0};
	OXTInterfaceChangePaintColors(t_red, t_red);
	OXTInterfaceResetPaintToolSettings();
	EXPECT_EQ("0,0,0", color_of(OXTInterfaceGetPenColor));
	EXPECT_EQ("255,255,255", color_of(OXTInterfaceGetBrushColor));
}

TEST_F(settings_at_start, the_tools_pictures)
{
	uinteger_t t_id = 0;
	OXTInterfaceGetBrush(*m_ctxt, t_id);
	EXPECT_EQ(8u, t_id);
	OXTInterfaceGetSpray(*m_ctxt, t_id);
	EXPECT_EQ(34u, t_id);
	OXTInterfaceGetEraser(*m_ctxt, t_id);
	EXPECT_EQ(2u, t_id);

	uinteger_t *t_pattern = &t_id;
	OXTInterfaceGetPenPattern(*m_ctxt, t_pattern);
	EXPECT_EQ(nullptr, t_pattern);
	t_pattern = &t_id;
	OXTInterfaceGetBrushPattern(*m_ctxt, t_pattern);
	EXPECT_EQ(nullptr, t_pattern);
}

TEST_F(settings_at_start, the_busy_cursor)
{
	// It turns: eight pictures, then the first again
	for (uinteger_t i = 0; i < 20; i++)
		EXPECT_EQ(uinteger_t(PI_BUSY1 + i % 8), next_busy_cursor());

	end();
	start();
	EXPECT_EQ(uinteger_t(PI_BUSY1), next_busy_cursor());
	EXPECT_EQ(uinteger_t(PI_BUSY2), next_busy_cursor());
}

TEST_F(settings_at_start, what_the_paint_tools_draw_with)
{
	begins_again(OXTInterfaceGetFilled, OXTInterfaceSetFilled, false);
	begins_again(OXTInterfaceGetCentered, OXTInterfaceSetCentered, false);
	begins_again(OXTInterfaceGetRoundEnds, OXTInterfaceSetRoundEnds, false);
	begins_again(OXTInterfaceGetGrid, OXTInterfaceSetGrid, true);
	begins_again<uinteger_t>(OXTInterfaceGetGridSize, OXTInterfaceSetGridSize, 4, 10);
	begins_again<uinteger_t>(OXTInterfaceGetLineSize, OXTInterfaceSetLineSize, 0, 9);
	begins_again<uinteger_t>(OXTInterfaceGetPolySides, OXTInterfaceSetPolySides, 4, 7);
	begins_again<uinteger_t>(OXTInterfaceGetSlices, OXTInterfaceSetSlices, 16, 8);
	begins_again<uinteger_t>(OXTInterfaceGetStartAngle, OXTInterfaceSetStartAngle, 0, 45);
	begins_again<uinteger_t>(OXTInterfaceGetArcAngle, OXTInterfaceSetArcAngle, 360, 90);
	begins_again<uinteger_t>(OXTInterfaceGetRoundRadius, OXTInterfaceSetRoundRadius, 15, 40);
}

TEST_F(settings_at_start, the_dashes)
{
	EXPECT_EQ(std::vector<uinteger_t>(), dashes());

	uinteger_t t_dashes[] = {4, 2, 255};
	OXTInterfaceSetDashes(*m_ctxt, 3, t_dashes);
	EXPECT_EQ(std::vector<uinteger_t>(t_dashes, t_dashes + 3), dashes());

	end();
	start();
	EXPECT_EQ(std::vector<uinteger_t>(), dashes());
}

TEST_F(settings_at_start, how_fast_things_go)
{
	begins_again<uinteger_t>(OXTInterfaceGetRepeatRate, OXTInterfaceSetRepeatRate, 50, 5);
	begins_again<uinteger_t>(OXTInterfaceGetRepeatDelay, OXTInterfaceSetRepeatDelay, 250, 5);
	begins_again<uinteger_t>(OXTInterfaceGetTypeRate, OXTInterfaceSetTypeRate, 100, 5);
	begins_again<uinteger_t>(OXTInterfaceGetSyncRate, OXTInterfaceSetSyncRate, 20, 5);
	begins_again<uinteger_t>(OXTInterfaceGetEffectRate, OXTInterfaceSetEffectRate, 2000, 5);
	begins_again<uinteger_t>(OXTInterfaceGetMoveSpeed, OXTInterfaceSetMoveSpeed, 200, 5);
	begins_again<uinteger_t>(OXTInterfaceGetTooltipDelay, OXTInterfaceSetTooltipDelay, 500, 5);
	begins_again<uinteger_t>(OXTInterfaceGetBlinkRate, OXTInterfaceSetBlinkRate, 600, 5);
	begins_again<uinteger_t>(OXTInterfaceGetDragSpeed, OXTInterfaceSetDragSpeed, 0, 5);
}

TEST_F(settings_at_start, how_often_idle_is_sent)
{
	begins_again<uinteger_t>(OXTInterfaceGetIdleRate, OXTInterfaceSetIdleRate, 200, 50);
	// (a tick is a sixtieth of a second)
	begins_again<uinteger_t>(OXTInterfaceGetIdleTicks, OXTInterfaceSetIdleTicks, 12, 3);

	// A script cannot ask for no time at all between two, and an external can
	OXTInterfaceSetIdleRate(*m_ctxt, 0);
	EXPECT_EQ(1, OXTInterfaceRateSettings() . idle_rate);
	OXTInterfaceSetIdleTicks(*m_ctxt, 0);
	EXPECT_EQ(1, OXTInterfaceRateSettings() . idle_rate);
	OXTInterfaceChangeIdleRate(0);
	EXPECT_EQ(0, OXTInterfaceRateSettings() . idle_rate);
}

TEST_F(settings_at_start, what_a_double_click_and_a_drag_are)
{
	begins_again<uinteger_t>(OXTInterfaceGetDoubleTime, OXTInterfaceSetDoubleTime, 250, 5);
	begins_again<uinteger_t>(OXTInterfaceGetDoubleDelta, OXTInterfaceSetDoubleDelta, 4, 5);
	begins_again<uinteger_t>(OXTInterfaceGetDragDelta, OXTInterfaceSetDragDelta, 4, 5);
}

TEST_F(settings_at_start, which_windows_are_in_front_and_how_they_look)
{
	begins_again(OXTInterfaceGetRaiseMenus, OXTInterfaceSetRaiseMenus, true);
	begins_again(OXTInterfaceGetRaisePalettes, OXTInterfaceSetRaisePalettes, true);
	begins_again(OXTInterfaceGetActivatePalettes, OXTInterfaceSetActivatePalettes, true);
#ifdef _MACOSX
	begins_again(OXTInterfaceGetHidePalettes, OXTInterfaceSetHidePalettes, true);
#else
	begins_again(OXTInterfaceGetHidePalettes, OXTInterfaceSetHidePalettes, false);
#endif
	begins_again(OXTInterfaceGetRaiseWindows, OXTInterfaceSetRaiseWindows, false);
	begins_again(OXTInterfaceGetHideBackdrop, OXTInterfaceSetHideBackdrop, false);
	begins_again(OXTInterfaceGetUseSystemWindowColor, OXTInterfaceSetUseSystemWindowColor, false);
	begins_again(OXTInterfaceGetUseDesktopAppearance, OXTInterfaceSetUseDesktopAppearance, false);
}

// The system's dialogs are used where the screen has them, which that of an
// engine without windows has not
TEST_F(settings_at_start, whose_dialogs_are_used)
{
	begins_again(OXTInterfaceGetSystemFileSelector, OXTInterfaceSetSystemFileSelector, false);
	begins_again(OXTInterfaceGetSystemColorSelector, OXTInterfaceSetSystemColorSelector, false);
	begins_again(OXTInterfaceGetSystemPrintSelector, OXTInterfaceSetSystemPrintSelector, false);
}

TEST_F(settings_at_start, what_the_keys_and_the_pointer_tool_do)
{
	begins_again(OXTInterfaceGetEmacsKeyBindings, OXTInterfaceSetEmacsKeyBindings, false);
	begins_again(OXTInterfaceGetNavigationArrows, OXTInterfaceSetNavigationArrows, true);
	begins_again(OXTInterfaceGetAllowInlineInput, OXTInterfaceSetAllowInlineInput, true);
	begins_again(OXTInterfaceGetModifierRawKeys, OXTInterfaceSetModifierRawKeys, false);
	begins_again<uinteger_t>(OXTInterfaceGetExtendKey, OXTInterfaceSetExtendKey, 5, 3);
	begins_again(OXTInterfaceGetSelectGroupedControls, OXTInterfaceSetSelectGroupedControls, false);
	begins_again(OXTInterfaceGetRelayerGroupedControls, OXTInterfaceSetRelayerGroupedControls, false);
	// 1 is "intersect", and 0 is "surround"
	begins_again<intenum_t>(OXTInterfaceGetSelectionMode, OXTInterfaceSetSelectionMode, 1, 0);
	begins_again(OXTInterfaceGetProportionalThumbs, OXTInterfaceSetProportionalThumbs, true);
	begins_again(OXTInterfaceGetShowInvisibles, OXTInterfaceSetShowInvisibles, false);

	// (setting it needs a stack)
	uinteger_t t_cursor = 1;
	OXTInterfaceGetDefaultCursor(*m_ctxt, t_cursor);
	EXPECT_EQ(0u, t_cursor);
}

TEST_F(settings_at_start, how_scripts_are_read)
{
	begins_again(OXTEngineGetExplicitVariables, OXTEngineSetExplicitVariables, false);
	begins_again(OXTEngineGetPreserveVariables, OXTEngineSetPreserveVariables, false);

	// (what "do" sets and gives back is the same setting)
	OXTEngineChangeExplicitVariables(true);
	bool t_value = false;
	OXTEngineGetExplicitVariables(*m_ctxt, t_value);
	EXPECT_TRUE(t_value);
	EXPECT_TRUE(OXTEngineScriptSettings() . explicit_variables);
	OXTEngineChangeExplicitVariables(false);
}

TEST_F(settings_at_start, what_stops_a_script)
{
	begins_again(OXTEngineGetAllowInterrupts, OXTEngineSetAllowInterrupts, true);

	// The keys that stop a script, where they may not
	OXTEngineSetAllowInterrupts(*m_ctxt, false);
	bool t_interrupt = true;
	OXTEngineEvalInterrupt(*m_ctxt, t_interrupt);
	EXPECT_FALSE(t_interrupt);
	EXPECT_FALSE(OXTEngineInterruptScript());
	OXTEngineEvalInterrupt(*m_ctxt, t_interrupt);
	EXPECT_TRUE(t_interrupt);

	// A script that is stopped, whatever the settings are
	EXPECT_FALSE(OXTEngineAreScriptsAborted());
	OXTEngineAbortScripts();
	EXPECT_TRUE(OXTEngineAreScriptsAborted());

	end();
	start();
	EXPECT_FALSE(OXTEngineIsInterrupted());
	EXPECT_FALSE(OXTEngineAreScriptsAborted());

	// The end of an abort, which the engine's loop calls
	OXTEngineAbortScripts();
	OXTEngineEndAbort();
	EXPECT_FALSE(OXTEngineAreScriptsAborted());
}

TEST_F(settings_at_start, the_end_of_the_engine)
{
	EXPECT_FALSE(OXTEngineIsQuitting());
	EXPECT_EQ(0, OXTEngineGetExitStatus());

	OXTEngineSetExitStatus(5);
	EXPECT_FALSE(OXTEngineIsQuitting());

	// (The handlers that run go on)
	OXTEngineQuit();
	EXPECT_TRUE(OXTEngineIsQuitting());
	EXPECT_FALSE(OXTExitToTop::IsAsked());

	OXTEngineCancelQuit();
	EXPECT_FALSE(OXTEngineIsQuitting());
	EXPECT_EQ(5, OXTEngineGetExitStatus());

	OXTEngineQuitAndExitHandlers();
	EXPECT_TRUE(OXTEngineIsQuitting());
	EXPECT_TRUE(OXTExitToTop::IsAsked());

	end();
	start();
	EXPECT_FALSE(OXTEngineIsQuitting());
	EXPECT_EQ(0, OXTEngineGetExitStatus());
}

TEST_F(settings_at_start, the_dialogData)
{
	// Nothing, which is not the same as empty
	OXTAutoValueRef t_value;
	OXTInterfaceGetDialogData(*m_ctxt, &t_value);
	EXPECT_EQ(static_cast<OXTValueRef>(kOXTNull), *t_value);

	OXTInterfaceSetDialogData(*m_ctxt, OXTSTR("OK"));
	t_value . Reset();
	OXTInterfaceGetDialogData(*m_ctxt, &t_value);
	EXPECT_TRUE(OXTValueIsEqualTo(OXTSTR("OK"), *t_value));

	end();
	start();
	t_value . Reset();
	OXTInterfaceGetDialogData(*m_ctxt, &t_value);
	EXPECT_EQ(static_cast<OXTValueRef>(kOXTNull), *t_value);
}

// (show groups and hide groups draw the open stacks anew, which needs a screen)
TEST_F(settings_at_start, how_links_look)
{
	EXPECT_EQ("0,0,239", color_of(OXTInterfaceGetLinkColor));
	EXPECT_EQ("255,0,0", color_of(OXTInterfaceGetLinkHiliteColor));
	EXPECT_EQ("81,24,128", color_of(OXTInterfaceGetLinkVisitedColor));
	begins_with_no_name(OXTInterfaceGetLinkColor, OXTInterfaceSetLinkColor);
	begins_with_no_name(OXTInterfaceGetLinkHiliteColor, OXTInterfaceSetLinkHiliteColor);
	begins_with_no_name(OXTInterfaceGetLinkVisitedColor, OXTInterfaceSetLinkVisitedColor);
	begins_again(OXTInterfaceGetUnderlineLinks, OXTInterfaceSetUnderlineLinks, true);

	// (an engine that ends lets go of the names, and leaves the links as they begin)
	OXTInterfaceNamedColor t_color;
	t_color . color . red = t_color . color . green = t_color . color . blue = 0;
	t_color . name = OXTSTR("black");
	OXTInterfaceSetLinkColor(*m_ctxt, t_color);
	EXPECT_EQ("0,0,0", color_of(OXTInterfaceGetLinkColor));
	OXTInterfaceFinalize(*m_ctxt);
	EXPECT_EQ("(none)", name_of(OXTInterfaceGetLinkColor));
	EXPECT_EQ("0,0,239", color_of(OXTInterfaceGetLinkColor));
}

// (The screen of a computer with a desktop says how large it is when it opens)
TEST_F(settings_at_start, where_stacks_open)
{
	EXPECT_EQ("0,0,0,0", window_bounds());

	OXTRectangle t_rect;
	OXTU_set_rect(t_rect, 10, 20, 30, 40);
	OXTInterfaceSetWindowBoundingRect(*m_ctxt, t_rect);
	EXPECT_EQ("10,20,30,40", window_bounds());

	end();
	start();
	EXPECT_EQ("0,0,0,0", window_bounds());
}

TEST_F(settings_at_start, the_bufferHiddenImages)
{
	begins_again(OXTInterfaceGetBufferImages, OXTInterfaceSetBufferImages, false);
}

// That of a text or of a cursor is opened though it is hidden, whatever a script set
TEST_F(settings_at_start, hidden_images_that_are_seen_elsewhere)
{
	for (bool t_setting : {false, true})
	{
		OXTInterfaceSetBufferImages(*m_ctxt, t_setting);
		{
			OXTHiddenImagesAreOpened t_text;
			EXPECT_TRUE(OXTInterfaceControlSettings() . buffer_hidden_images);
			{
				OXTHiddenImagesAreOpened t_cursor;
				EXPECT_TRUE(OXTInterfaceControlSettings() . buffer_hidden_images);
			}
			EXPECT_TRUE(OXTInterfaceControlSettings() . buffer_hidden_images);
		}
		EXPECT_EQ(t_setting, OXTInterfaceControlSettings() . buffer_hidden_images);
	}
}

// How often the screen is locked (redraw.cpp)
TEST_F(settings_at_start, the_locks_of_the_screen)
{
	EXPECT_FALSE(OXTRedrawIsScreenLocked());
	OXTRedrawLockScreen();
	OXTRedrawLockScreen();
	EXPECT_TRUE(OXTRedrawIsScreenLocked());

	uint2 t_locks = 0;
	OXTRedrawSaveLockScreen(t_locks);
	EXPECT_EQ(2, t_locks);

	end();
	start();
	EXPECT_FALSE(OXTRedrawIsScreenLocked());

	// (what a handler does when it ends, to the locks of what called it)
	OXTRedrawRestoreLockScreen(t_locks);
	EXPECT_TRUE(OXTRedrawIsScreenLocked());
}

// How many waits go on (uidc.cpp)
TEST_F(settings_at_start, the_waitDepth)
{
	EXPECT_EQ(0, OXTscreen -> getwaitdepth());
}

TEST_F(settings_at_start, the_underline_of_HyperCards_grouped_text)
{
	EXPECT_FALSE(OXTInterfaceControlSettings() . underline_hypertalk_groups);
	OXTInterfaceChangeUnderlineHyperTalkGroups(true);
	EXPECT_TRUE(OXTInterfaceControlSettings() . underline_hypertalk_groups);

	end();
	start();
	EXPECT_FALSE(OXTInterfaceControlSettings() . underline_hypertalk_groups);
}

TEST_F(settings_at_start, what_pictures_and_stacks_are_saved_as)
{
	begins_again<double>(OXTInterfaceGetScreenGamma, OXTInterfaceSetScreenGamma, 2.2, 1.5);
	begins_again<uinteger_t>(OXTInterfaceGetJpegQuality, OXTInterfaceSetJpegQuality, 100, 50);
	begins_again<intenum_t>(OXTInterfaceGetPaintCompression, OXTInterfaceSetPaintCompression, EX_PBM, EX_PNG);

	OXTInterfaceStackFileVersion t_version;
	OXTInterfaceGetStackFileVersion(*m_ctxt, t_version);
	EXPECT_EQ(uint4(kOXTStackFileFormatCurrentVersion), t_version . version);
	t_version . version = kOXTStackFileFormatVersion_5_5;
	OXTInterfaceSetStackFileVersion(*m_ctxt, t_version);
	OXTInterfaceGetStackFileVersion(*m_ctxt, t_version);
	EXPECT_EQ(uint4(kOXTStackFileFormatVersion_5_5), t_version . version);

	end();
	start();
	OXTInterfaceGetStackFileVersion(*m_ctxt, t_version);
	EXPECT_EQ(uint4(kOXTStackFileFormatCurrentVersion), t_version . version);
}

TEST_F(settings_at_start, the_stackFileType)
{
	EXPECT_EQ("RevoRSTK", text_of(OXTInterfaceGetStackFileType));
	begins_again(OXTInterfaceGetStackFileType, OXTInterfaceSetStackFileType, "OXTbSTAK");

	// That of an engine whose own name begins with "rev" is MetaCard's
	end();
	start("/folder/revolution");
	EXPECT_EQ("MCRDMSTK", text_of(OXTInterfaceGetStackFileType));
	end();
	start("revolution");
	EXPECT_EQ("MCRDMSTK", text_of(OXTInterfaceGetStackFileType));
	end();
	start("/revolution/engine");
	EXPECT_EQ("RevoRSTK", text_of(OXTInterfaceGetStackFileType));
}

// Those of recordings, players and QuickTime's effects (exec-multimedia.cpp)

TEST_F(settings_at_start, what_a_recording_has)
{
	begins_again<uinteger_t>(OXTMultimediaGetRecordSampleSize, OXTMultimediaSetRecordSampleSize, 8, 16);
	begins_again<uinteger_t>(OXTMultimediaGetRecordChannels, OXTMultimediaSetRecordChannels, 1, 2);
	begins_again<double>(OXTMultimediaGetRecordRate, OXTMultimediaSetRecordRate, 22.05, 44.1);
}

TEST_F(settings_at_start, the_dontUseQT)
{
	begins_again(OXTMultimediaGetDontUseQt, OXTMultimediaSetDontUseQt, true);
}

TEST_F(settings_at_start, the_dontUseQTEffects)
{
	begins_again(OXTMultimediaGetDontUseQtEffects, OXTMultimediaSetDontUseQtEffects, true);
}

TEST_F(settings_at_start, the_qtIdleRate)
{
	begins_again<uinteger_t>(OXTMultimediaGetQtIdleRate, OXTMultimediaSetQtIdleRate, 50, 20);
}

TEST_F(settings_at_start, the_recordCompression)
{
	EXPECT_EQ("raw ", text_of(OXTMultimediaGetRecordCompression));
	begins_again(OXTMultimediaGetRecordCompression, OXTMultimediaSetRecordCompression, "ulaw");
}

TEST_F(settings_at_start, the_recordInput)
{
	EXPECT_EQ("dflt", text_of(OXTMultimediaGetRecordInput));
	begins_again(OXTMultimediaGetRecordInput, OXTMultimediaSetRecordInput, "imic");
}

// Those of sockets and URLs, and of the certificates that a secure one trusts
// (network-settings.cpp)

TEST_F(settings_at_start, how_sockets_are_opened)
{
	begins_again<double>(OXTNetworkGetSocketTimeout, OXTNetworkSetSocketTimeout, 10000, 500);
	begins_again(OXTNetworkGetAllowDatagramBroadcasts, OXTNetworkSetAllowDatagramBroadcasts, false);

	EXPECT_EQ("", text_of(OXTNetworkGetDefaultNetworkInterface));
	begins_again(OXTNetworkGetDefaultNetworkInterface, OXTNetworkSetDefaultNetworkInterface, "127.0.0.1");

	EXPECT_EQ("", text_of(OXTSecurityGetSslCertificates));
	begins_again(OXTSecurityGetSslCertificates, OXTSecuritySetSslCertificates, "/folder/one.pem");
}

// (X_open and X_close make it and let it go)
TEST_F(settings_at_start, what_the_last_URL_gave)
{
	OXTUrlResultInitialize();
	EXPECT_TRUE(OXTValueIsEmpty(OXTUrlResultGet()));

	EXPECT_TRUE(OXTUrlResultSet(OXTSTR("first")));
	OXTUrlResultAppend(OXTSTR(" and "));
	OXTUrlResultAppend(OXTSTR("second"));
	OXTAutoValueRef t_copy;
	EXPECT_TRUE(OXTUrlResultCopy(&t_copy));
	EXPECT_TRUE(OXTValueIsEqualTo(OXTSTR("first and second"), *t_copy));

	OXTUrlResultClear();
	EXPECT_TRUE(OXTValueIsEmpty(OXTUrlResultGet()));
	EXPECT_TRUE(OXTValueIsEqualTo(OXTSTR("first and second"), *t_copy));

	EXPECT_TRUE(OXTUrlResultSet(OXTSTR("left over")));
	OXTUrlResultFinalize();
	OXTUrlResultInitialize();
	EXPECT_TRUE(OXTValueIsEmpty(OXTUrlResultGet()));
	OXTUrlResultFinalize();
}

TEST_F(settings_at_start, the_httpHeaders)
{
	EXPECT_EQ("", text_of(OXTNetworkGetHttpHeaders));
	begins_again(OXTNetworkGetHttpHeaders, OXTNetworkSetHttpHeaders, "Accept: text/plain");
}

TEST_F(settings_at_start, the_httpProxy)
{
	EXPECT_EQ("", text_of(OXTNetworkGetHttpProxy));
	begins_again(OXTNetworkGetHttpProxy, OXTNetworkSetHttpProxy, "proxy.example.com:8080");
}

TEST_F(settings_at_start, the_ftpProxy)
{
	EXPECT_EQ("", text_of(OXTNetworkGetFtpProxy));
	begins_again(OXTNetworkGetFtpProxy, OXTNetworkSetFtpProxy, "proxy.example.com:8080");
}
