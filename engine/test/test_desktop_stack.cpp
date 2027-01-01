/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE.  See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "gtest/gtest.h"

#include <string>

#include "prefix.h"

// (the engine of a server has no windows)
#if !defined(MODE_SERVER)

#if defined(_LINUX_DESKTOP)
#include "lnxprefix.h"
#endif

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "stack.h"

#if defined(_MAC_DESKTOP)
#include "platform.h"
#endif

#include "dskstack.h"

#if defined(_LINUX_DESKTOP)
#include "lnxdc.h"
#include "lnx-window.h"
#endif

////////////////////////////////////////////////////////////////////////////////

namespace
{

OXTRectangle rect_of(int p_x, int p_y, int p_width, int p_height)
{
	OXTRectangle t_rect;
	t_rect.x = p_x;
	t_rect.y = p_y;
	t_rect.width = p_width;
	t_rect.height = p_height;
	return t_rect;
}

void expect_rect(const OXTRectangle& p_rect, int p_x, int p_y, int p_width, int p_height)
{
	EXPECT_EQ(p_rect.x, p_x);
	EXPECT_EQ(p_rect.y, p_y);
	EXPECT_EQ(p_rect.width, p_width);
	EXPECT_EQ(p_rect.height, p_height);
}

// A stack as it is made: it can be resized, and what is around it is for the mode to say
OXTWindowTraits plain_stack(Window_mode p_mode)
{
	OXTWindowTraits t_traits;
	t_traits.mode = p_mode;
	t_traits.is_resizable = true;
	t_traits.has_decorations = false;
	t_traits.decorations = 0;
	t_traits.has_shape = false;
	t_traits.is_composited = false;
	t_traits.is_translucent = false;
	t_traits.ignores_mouse = false;
	t_traits.width = 300;
	return t_traits;
}

OXTWindowTraits decorated_stack(Window_mode p_mode, uint32_t p_decorations)
{
	OXTWindowTraits t_traits = plain_stack(p_mode);
	t_traits.has_decorations = true;
	t_traits.decorations = p_decorations;
	return t_traits;
}

const Window_mode kMenus[] = {WM_PULLDOWN, WM_POPUP, WM_OPTION, WM_CASCADE, WM_COMBO};

}  // namespace

////////////////////////////////////////////////////////////////////////////////

TEST(DesktopStack, FrameStaysAsWideOnEachSide)
{
	// A title bar of 20 and an edge of 1, 2 and 5
	const OXTRectangle t_content = rect_of(200, 150, 300, 200);
	const OXTRectangle t_frame = rect_of(199, 130, 303, 225);
	expect_rect(OXTWindowGetRectWithFrame(t_content, t_content, t_frame), 199, 130, 303, 225);
	expect_rect(OXTWindowGetRectWithFrame(rect_of(-50, 0, 10, 700), t_content, t_frame), -51, -20, 13, 725);
	// None
	expect_rect(OXTWindowGetRectWithFrame(rect_of(5, 6, 7, 8), t_content, t_content), 5, 6, 7, 8);
}

////////////////////////////////////////////////////////////////////////////////

#if defined(_WINDOWS_DESKTOP)

namespace
{

struct WindowsStyle
{
	uint32_t style, ex_style;
	explicit WindowsStyle(const OXTWindowTraits& p_traits)
	{
		OXTWin32GetWindowStyle(p_traits, style, ex_style);
	}
	bool has(uint32_t p_style) const { return (style & p_style) == p_style; }
	bool has_ex(uint32_t p_style) const { return (ex_style & p_style) == p_style; }
};

}  // namespace

TEST(WindowsWindowStyle, EachModeWithoutDecorations)
{
	EXPECT_EQ(WindowsStyle(plain_stack(WM_TOP_LEVEL)).style, uint32_t(WS_OVERLAPPEDWINDOW));
	EXPECT_EQ(WindowsStyle(plain_stack(WM_TOP_LEVEL)).ex_style, 0u);
	EXPECT_EQ(WindowsStyle(plain_stack(WM_TOP_LEVEL_LOCKED)).style, uint32_t(WS_OVERLAPPEDWINDOW));

	WindowsStyle t_modeless(plain_stack(WM_MODELESS));
	EXPECT_TRUE(t_modeless.has(WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME));
	EXPECT_EQ(t_modeless.ex_style, uint32_t(WS_EX_TOOLWINDOW));

	WindowsStyle t_palette(plain_stack(WM_PALETTE));
	EXPECT_TRUE(t_palette.has(WS_CAPTION | WS_SYSMENU | WS_THICKFRAME));
	EXPECT_FALSE(t_palette.has(WS_POPUP));
	EXPECT_EQ(t_palette.ex_style, uint32_t(WS_EX_TOOLWINDOW));

	for (Window_mode t_mode : {WM_MODAL, WM_SHEET})
	{
		WindowsStyle t_modal(plain_stack(t_mode));
		EXPECT_TRUE(t_modal.has(WS_CAPTION | WS_POPUP | WS_THICKFRAME));
		EXPECT_FALSE(t_modal.has(WS_SYSMENU));
		EXPECT_EQ(t_modal.ex_style, uint32_t(WS_EX_DLGMODALFRAME | WS_EX_TOOLWINDOW));
	}

	for (Window_mode t_mode : kMenus)
	{
		EXPECT_EQ(WindowsStyle(plain_stack(t_mode)).style, uint32_t(WS_POPUP));
		EXPECT_EQ(WindowsStyle(plain_stack(t_mode)).ex_style, uint32_t(WS_EX_TOPMOST | WS_EX_TOOLWINDOW));
	}
}

TEST(WindowsWindowStyle, OneThatCannotBeResized)
{
	OXTWindowTraits t_traits = plain_stack(WM_TOP_LEVEL);
	t_traits.is_resizable = false;
	WindowsStyle t_style(t_traits);
	EXPECT_TRUE(t_style.has(WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX));
	EXPECT_EQ(t_style.style & (WS_THICKFRAME | WS_MAXIMIZEBOX), 0u);

	// ... nor maximized, whatever its decorations say
	t_traits = decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_MAXIMIZE);
	t_traits.is_resizable = false;
	EXPECT_EQ(WindowsStyle(t_traits).style & (WS_THICKFRAME | WS_MAXIMIZEBOX), 0u);
}

TEST(WindowsWindowStyle, Decorations)
{
	EXPECT_EQ(WindowsStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE)).style, uint32_t(WS_CAPTION | WS_THICKFRAME));
	EXPECT_EQ(WindowsStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_MENU)).style, uint32_t(WS_CAPTION | WS_SYSMENU | WS_THICKFRAME));
	EXPECT_TRUE(WindowsStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_MINIMIZE)).has(WS_MINIMIZEBOX | WS_SYSMENU));
	EXPECT_TRUE(WindowsStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_MAXIMIZE)).has(WS_MAXIMIZEBOX | WS_SYSMENU));
	EXPECT_TRUE(WindowsStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_UTILITY)).has_ex(WS_EX_TOPMOST));
	EXPECT_TRUE(WindowsStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_FORCETASKBAR)).has_ex(WS_EX_APPWINDOW));

	// None at all: a bare window that isn't in the taskbar, however the stack is open
	for (Window_mode t_mode : {WM_TOP_LEVEL, WM_MODELESS, WM_PALETTE, WM_MODAL})
	{
		EXPECT_EQ(WindowsStyle(decorated_stack(t_mode, 0)).style, uint32_t(WS_POPUP));
		EXPECT_EQ(WindowsStyle(decorated_stack(t_mode, 0)).ex_style, uint32_t(WS_EX_TOOLWINDOW));
	}
}

TEST(WindowsWindowStyle, SeenThroughAndClickedThrough)
{
	OXTWindowTraits t_traits = plain_stack(WM_TOP_LEVEL);
	t_traits.is_translucent = true;
	EXPECT_EQ(WindowsStyle(t_traits).style, uint32_t(WS_OVERLAPPEDWINDOW));
	EXPECT_EQ(WindowsStyle(t_traits).ex_style, uint32_t(WS_EX_LAYERED));

	// Windows draws no frame for a window with an alpha channel
	t_traits.is_composited = true;
	EXPECT_EQ(WindowsStyle(t_traits).style, uint32_t(WS_POPUP));
	EXPECT_EQ(WindowsStyle(t_traits).ex_style, uint32_t(WS_EX_LAYERED));

	t_traits = plain_stack(WM_TOP_LEVEL);
	t_traits.ignores_mouse = true;
	EXPECT_EQ(WindowsStyle(t_traits).ex_style, uint32_t(WS_EX_LAYERED | WS_EX_TRANSPARENT));
}

#endif  // _WINDOWS_DESKTOP

////////////////////////////////////////////////////////////////////////////////

#if defined(_MAC_DESKTOP)

namespace
{

// What is in the title bar: t for the title itself, c close, m minimize, z zoom, and r when
// it can be resized
std::string boxes_of(const OXTWindowTraits& p_traits)
{
	OXTMacWindowStyle t_style = OXTMacGetWindowStyle(p_traits);
	std::string t_boxes;
	if (t_style.has_title) t_boxes += 't';
	if (t_style.has_close_box) t_boxes += 'c';
	if (t_style.has_collapse_box) t_boxes += 'm';
	if (t_style.has_zoom_box) t_boxes += 'z';
	if (t_style.has_size_box) t_boxes += 'r';
	return t_boxes;
}

}  // namespace

TEST(MacWindowStyle, EachModeWithoutDecorations)
{
	for (Window_mode t_mode : {WM_TOP_LEVEL, WM_TOP_LEVEL_LOCKED, WM_MODELESS})
	{
		EXPECT_EQ(OXTMacGetWindowStyle(plain_stack(t_mode)).style, kOXTPlatformWindowStyleDocument);
		EXPECT_EQ(boxes_of(plain_stack(t_mode)), "tcmzr");
	}
	for (Window_mode t_mode : {WM_PALETTE, WM_DRAWER})
	{
		EXPECT_EQ(OXTMacGetWindowStyle(plain_stack(t_mode)).style, kOXTPlatformWindowStylePalette);
		EXPECT_EQ(boxes_of(plain_stack(t_mode)), "tcr");
	}
	for (Window_mode t_mode : {WM_MODAL, WM_SHEET})
	{
		EXPECT_EQ(OXTMacGetWindowStyle(plain_stack(t_mode)).style, kOXTPlatformWindowStyleDialog);
		EXPECT_EQ(boxes_of(plain_stack(t_mode)), "tr");
	}
	for (Window_mode t_mode : kMenus)
	{
		EXPECT_EQ(OXTMacGetWindowStyle(plain_stack(t_mode)).style, kOXTPlatformWindowStylePopUp);
		EXPECT_EQ(boxes_of(plain_stack(t_mode)), "");
	}
	EXPECT_EQ(OXTMacGetWindowStyle(plain_stack(WM_TOOLTIP)).style, kOXTPlatformWindowStyleToolTip);
	EXPECT_EQ(boxes_of(plain_stack(WM_TOOLTIP)), "");
}

TEST(MacWindowStyle, Decorations)
{
	EXPECT_EQ(boxes_of(decorated_stack(WM_TOP_LEVEL, WD_TITLE)), "tr");
	EXPECT_EQ(boxes_of(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_CLOSE)), "tcr");
	EXPECT_EQ(boxes_of(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_MINIMIZE | WD_MAXIMIZE)), "tmzr");
	EXPECT_EQ(boxes_of(decorated_stack(WM_TOP_LEVEL, 0)), "");

	// Those that a window of its kind doesn't have are left out
	EXPECT_EQ(boxes_of(decorated_stack(WM_PALETTE, WD_TITLE | WD_CLOSE | WD_MINIMIZE | WD_MAXIMIZE)), "tczr");
	EXPECT_EQ(boxes_of(decorated_stack(WM_MODAL, WD_TITLE | WD_CLOSE | WD_MINIMIZE | WD_MAXIMIZE)), "tr");
	EXPECT_EQ(boxes_of(decorated_stack(WM_PULLDOWN, WD_TITLE | WD_CLOSE)), "");

	// A system window is above the others, however the stack is open
	EXPECT_EQ(OXTMacGetWindowStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_UTILITY)).style, kOXTPlatformWindowStyleUtility);
	EXPECT_EQ(OXTMacGetWindowStyle(decorated_stack(WM_MODAL, WD_UTILITY)).style, kOXTPlatformWindowStyleUtility);
}

TEST(MacWindowStyle, ShapesAndSizes)
{
	OXTWindowTraits t_traits = plain_stack(WM_TOP_LEVEL);
	t_traits.is_resizable = false;
	EXPECT_EQ(boxes_of(t_traits), "tcmz");

	t_traits = decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_CLOSE);
	t_traits.has_shape = true;
	EXPECT_EQ(boxes_of(t_traits), "");
}

#endif  // _MAC_DESKTOP

////////////////////////////////////////////////////////////////////////////////

#if defined(_LINUX_DESKTOP)

TEST(LinuxWindowStyle, EachModeWithoutDecorations)
{
	const int t_all = GDK_DECOR_RESIZEH | GDK_DECOR_TITLE | GDK_DECOR_MENU | GDK_DECOR_MINIMIZE | GDK_DECOR_MAXIMIZE;
	const int t_any = GDK_FUNC_RESIZE | GDK_FUNC_MOVE | GDK_FUNC_MINIMIZE | GDK_FUNC_MAXIMIZE | GDK_FUNC_CLOSE;
	for (Window_mode t_mode : {WM_TOP_LEVEL, WM_TOP_LEVEL_LOCKED, WM_MODELESS})
	{
		OXTLinuxWindowStyle t_style = OXTLinuxGetWindowStyle(plain_stack(t_mode));
		EXPECT_EQ(t_style.type, GDK_WINDOW_TYPE_HINT_NORMAL);
		EXPECT_FALSE(t_style.is_unmanaged);
		EXPECT_EQ(t_style.decorations, t_all);
		EXPECT_EQ(t_style.functions, t_any);
	}

	// A palette asks for its border too, and has no button to minimize it
	OXTLinuxWindowStyle t_palette = OXTLinuxGetWindowStyle(plain_stack(WM_PALETTE));
	EXPECT_EQ(t_palette.type, GDK_WINDOW_TYPE_HINT_UTILITY);
	EXPECT_EQ(t_palette.decorations, (t_all & ~GDK_DECOR_MINIMIZE) | GDK_DECOR_BORDER);
	EXPECT_EQ(t_palette.functions, t_any & ~GDK_FUNC_MINIMIZE);

	for (Window_mode t_mode : {WM_MODAL, WM_SHEET})
	{
		OXTLinuxWindowStyle t_dialog = OXTLinuxGetWindowStyle(plain_stack(t_mode));
		EXPECT_EQ(t_dialog.type, GDK_WINDOW_TYPE_HINT_DIALOG);
		EXPECT_FALSE(t_dialog.is_unmanaged);
		EXPECT_EQ(t_dialog.decorations, GDK_DECOR_RESIZEH | GDK_DECOR_TITLE | GDK_DECOR_MAXIMIZE);
	}

	for (Window_mode t_mode : kMenus)
		EXPECT_TRUE(OXTLinuxGetWindowStyle(plain_stack(t_mode)).is_unmanaged);
	EXPECT_EQ(OXTLinuxGetWindowStyle(plain_stack(WM_PULLDOWN)).type, GDK_WINDOW_TYPE_HINT_DROPDOWN_MENU);
	EXPECT_EQ(OXTLinuxGetWindowStyle(plain_stack(WM_POPUP)).type, GDK_WINDOW_TYPE_HINT_POPUP_MENU);
	EXPECT_EQ(OXTLinuxGetWindowStyle(plain_stack(WM_COMBO)).type, GDK_WINDOW_TYPE_HINT_COMBO);
	EXPECT_EQ(OXTLinuxGetWindowStyle(plain_stack(WM_TOOLTIP)).type, GDK_WINDOW_TYPE_HINT_TOOLTIP);
	EXPECT_TRUE(OXTLinuxGetWindowStyle(plain_stack(WM_TOOLTIP)).is_unmanaged);
}

TEST(LinuxWindowStyle, SmallAndOfOneSize)
{
	// One that is too narrow for them has no button to minimize it
	OXTWindowTraits t_traits = plain_stack(WM_TOP_LEVEL);
	t_traits.width = DECORATION_MINIMIZE_WIDTH;
	EXPECT_EQ(OXTLinuxGetWindowStyle(t_traits).decorations & GDK_DECOR_MINIMIZE, 0);
	t_traits.width++;
	EXPECT_NE(OXTLinuxGetWindowStyle(t_traits).decorations & GDK_DECOR_MINIMIZE, 0);

	t_traits.is_resizable = false;
	EXPECT_EQ(OXTLinuxGetWindowStyle(t_traits).decorations, GDK_DECOR_TITLE | GDK_DECOR_BORDER | GDK_DECOR_MENU | GDK_DECOR_MINIMIZE);
	EXPECT_EQ(OXTLinuxGetWindowStyle(t_traits).functions, GDK_FUNC_MOVE | GDK_FUNC_MINIMIZE | GDK_FUNC_CLOSE);
}

TEST(LinuxWindowStyle, Decorations)
{
	OXTLinuxWindowStyle t_style = OXTLinuxGetWindowStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_CLOSE));
	EXPECT_EQ(t_style.decorations, GDK_DECOR_RESIZEH | GDK_DECOR_TITLE | GDK_DECOR_BORDER);
	EXPECT_EQ(t_style.functions, GDK_FUNC_RESIZE | GDK_FUNC_CLOSE | GDK_FUNC_MOVE);

	t_style = OXTLinuxGetWindowStyle(decorated_stack(WM_TOP_LEVEL, WD_TITLE | WD_MENU | WD_MINIMIZE | WD_MAXIMIZE));
	EXPECT_EQ(t_style.decorations, GDK_DECOR_RESIZEH | GDK_DECOR_TITLE | GDK_DECOR_BORDER | GDK_DECOR_MENU | GDK_DECOR_MINIMIZE | GDK_DECOR_MAXIMIZE);
	EXPECT_EQ(t_style.functions, GDK_FUNC_RESIZE | GDK_FUNC_MINIMIZE | GDK_FUNC_MAXIMIZE | GDK_FUNC_MOVE);

	// None at all: a person can't do anything with it
	t_style = OXTLinuxGetWindowStyle(decorated_stack(WM_TOP_LEVEL, 0));
	EXPECT_EQ(t_style.decorations, 0);
	EXPECT_EQ(t_style.functions, 0);

	// One with a shape has nothing around it, and can be moved
	t_style = OXTLinuxGetWindowStyle(decorated_stack(WM_TOP_LEVEL, WD_SHAPE));
	EXPECT_EQ(t_style.decorations, 0);
	EXPECT_EQ(t_style.functions, GDK_FUNC_MOVE);
}

////////////////////////////////////////////////////////////////////////////////

namespace
{

// A window and its window manager, which does what it is asked for when it comes to it
class LinuxWindowRequests : public ::testing::Test
{
protected:
	static std::string what(bool p_move, bool p_resize)
	{
		return p_move && p_resize ? "both" : p_move ? "move" : p_resize ? "resize" : "";
	}

	// The stack is to have this rect. What the window manager is asked for: "", "move",
	// "resize" or "both"
	std::string ask(int p_x, int p_y, int p_width, int p_height, bool p_place = true)
	{
		bool t_move, t_resize;
		requests.ask(rect_of(p_x, p_y, p_width, p_height), has, p_place, now, t_move, t_resize);
		return what(t_move, t_resize);
	}

	// The window manager gives it this rect, and says so. Whether the stack gets that too,
	// and in "again" what the window manager is asked for then
	bool is_news(int p_x, int p_y, int p_width, int p_height)
	{
		has = rect_of(p_x, p_y, p_width, p_height);
		return is_news_that(p_x, p_y, p_width, p_height);
	}
	// It says that the window has this rect. The window has another one at this moment
	bool is_news_that(int p_x, int p_y, int p_width, int p_height)
	{
		bool t_move, t_resize;
		const bool t_is_news = requests.configured(rect_of(p_x, p_y, p_width, p_height), has, now, t_move, t_resize);
		again = what(t_move, t_resize);
		if (t_is_news)
			expect_rect(requests.get_rect(), has.x, has.y, has.width, has.height);
		return t_is_news;
	}
	bool is_news(int p_width, int p_height) { return is_news(has.x, has.y, p_width, p_height); }

	// Nothing has come for some time. Whether the stack is to have what the window has
	bool believe() { return requests.believe(has, now); }

	OXTLinuxWindowRequests requests;
	OXTRectangle has = rect_of(200, 150, 300, 200);
	std::string again;
	real8 now = 1000;
};

}  // namespace

TEST_F(LinuxWindowRequests, OnlyWhatIsDifferent)
{
	requests.made(has);
	EXPECT_EQ(ask(200, 150, 300, 200), "");
	EXPECT_FALSE(requests.is_waiting());
	EXPECT_EQ(ask(210, 150, 300, 200), "move");
	EXPECT_TRUE(requests.is_waiting());
	expect_rect(requests.get_rect(), 210, 150, 300, 200);
	EXPECT_TRUE(is_news(210, 150, 300, 200));
	EXPECT_FALSE(requests.is_waiting());
	EXPECT_EQ(ask(210, 150, 300, 250), "resize");
	EXPECT_EQ(ask(0, 0, 100, 100), "both");
}

TEST_F(LinuxWindowRequests, WiderAndNarrowerInOneGo)
{
	// (It stayed wide: it seemed to have the size already)
	requests.made(has);
	EXPECT_EQ(ask(200, 150, 500, 200), "resize");
	EXPECT_EQ(ask(200, 150, 300, 200), "resize");

	// Much later, a size that it has is one that a person gave it, and needs no request
	now += 10;
	EXPECT_TRUE(is_news(400, 200));
	EXPECT_EQ(ask(200, 150, 400, 200), "");
}

TEST_F(LinuxWindowRequests, PlaceThatTheWindowManagerChooses)
{
	requests.made(has);
	EXPECT_EQ(ask(0, 0, 300, 200, false), "");
	EXPECT_EQ(ask(0, 0, 400, 200, false), "resize");
	// The place it will have is still the one it has
	expect_rect(requests.get_rect(), 200, 150, 400, 200);
	EXPECT_TRUE(is_news(20, 40, 400, 200));
	EXPECT_FALSE(requests.is_waiting());
}

TEST_F(LinuxWindowRequests, ShownAgain)
{
	// A new window comes up where it was made
	requests.made(has);
	EXPECT_FALSE(requests.returns_to_screen());
	EXPECT_EQ(ask(200, 150, 300, 200), "");
	requests.opens(now);

	// The next time it is asked for its rect whatever it has, once
	EXPECT_TRUE(requests.returns_to_screen());
	EXPECT_EQ(ask(200, 150, 300, 200), "both");
	requests.opens(now);
	now += 10;
	EXPECT_EQ(ask(200, 150, 300, 200), "");
}

TEST_F(LinuxWindowRequests, OldSizeWhileItOpens)
{
	// mutter puts it into its frame with the size it was shown with
	requests.made(has);
	requests.opens(now);
	EXPECT_EQ(ask(200, 150, 500, 400), "resize");
	EXPECT_FALSE(is_news(300, 200));
	EXPECT_EQ(again, "resize");
	EXPECT_TRUE(requests.is_waiting());
	expect_rect(requests.get_rect(), 200, 150, 500, 400);
	EXPECT_TRUE(is_news(500, 400));
	EXPECT_FALSE(requests.is_waiting());

	// One that doesn't give in is asked three times, and believed when it says no more
	EXPECT_FALSE(is_news(300, 200));
	EXPECT_EQ(again, "resize");
	EXPECT_FALSE(is_news(300, 200));
	EXPECT_EQ(again, "resize");
	EXPECT_FALSE(is_news(300, 200));
	EXPECT_EQ(again, "");
	EXPECT_TRUE(believe());
	EXPECT_TRUE(is_news(300, 200));
	EXPECT_FALSE(requests.is_waiting());
	expect_rect(requests.get_rect(), 200, 150, 300, 200);

	// And when it does after all, the stack has the size it was given
	EXPECT_TRUE(is_news(500, 400));
	expect_rect(requests.get_rect(), 200, 150, 500, 400);
}

TEST_F(LinuxWindowRequests, OldSizeWhenTheComputerIsBusy)
{
	// For seconds the window manager doesn't come to the window. The stack has the size it was
	// given all the time
	requests.made(has);
	requests.opens(now);
	EXPECT_EQ(ask(200, 150, 500, 400), "resize");
	for (int i = 0; i < 12; i++)
	{
		now += 0.3;
		EXPECT_LT(requests.get_believed_at(), now) << i;
		EXPECT_FALSE(believe()) << i;
		EXPECT_GT(requests.get_believed_at(), now) << i;
		EXPECT_TRUE(requests.is_waiting()) << i;
	}
	expect_rect(requests.get_rect(), 200, 150, 500, 400);

	// It does one thing after the other then. The size that the window had when its frame was
	// begun comes last
	EXPECT_TRUE(is_news(500, 400));
	now += 1.8;
	EXPECT_FALSE(is_news(300, 200));
	EXPECT_EQ(again, "resize");
	now += 0.3;
	EXPECT_FALSE(believe());
	now += 0.8;
	EXPECT_FALSE(believe());
	EXPECT_TRUE(is_news(500, 400));
	EXPECT_FALSE(requests.is_waiting());

	// A person who gives it that size later has it
	now += 2.5;
	EXPECT_TRUE(is_news(300, 200));
}

TEST_F(LinuxWindowRequests, NeverAWordAboutItsSize)
{
	// It isn't waited for without end
	requests.made(has);
	requests.opens(now);
	EXPECT_EQ(ask(200, 150, 500, 400), "resize");
	now += 5;
	EXPECT_FALSE(believe());
	now += 5.5;
	EXPECT_TRUE(believe());
	EXPECT_TRUE(is_news(300, 200));
	EXPECT_FALSE(requests.is_waiting());
}

TEST_F(LinuxWindowRequests, BelievedTooEarly)
{
	// It is said to have the old size, is asked again as often as can be, and nothing comes.
	// The window manager has only been slow: the old size is still an old one after that
	requests.made(has);
	requests.opens(now);
	EXPECT_EQ(ask(200, 150, 500, 400), "resize");
	for (int i = 0; i < 2; i++)
		EXPECT_FALSE(is_news(300, 200)) << i;
	EXPECT_EQ(again, "resize");
	EXPECT_TRUE(is_news(500, 400));
	EXPECT_TRUE(believe());
	EXPECT_TRUE(is_news(500, 400));
	EXPECT_FALSE(is_news(300, 200));
	EXPECT_EQ(again, "resize");
}

TEST_F(LinuxWindowRequests, ElsewhereWhenTheComputerIsBusy)
{
	// The first word about it comes late, and is that it is at the top left of the screen
	requests.made(has);
	requests.opens(now);
	now += 3;
	EXPECT_FALSE(is_news(0, 0, 300, 200));
	expect_rect(requests.get_rect(), 200, 150, 300, 200);
	now += 0.8;
	EXPECT_FALSE(is_news(0, 0, 300, 200));
	EXPECT_TRUE(is_news(200, 150, 300, 200));

	// One that stays there for a second after that is there
	requests.opens(now);
	now += 3;
	EXPECT_FALSE(is_news(0, 0, 300, 200));
	now += 1.1;
	EXPECT_TRUE(is_news(0, 0, 300, 200));
}

TEST_F(LinuxWindowRequests, OldPlaceWhileItOpens)
{
	requests.made(has);
	requests.opens(now);
	EXPECT_EQ(ask(400, 300, 300, 200), "move");
	EXPECT_FALSE(is_news(200, 150, 300, 200));
	EXPECT_EQ(again, "move");
	EXPECT_EQ(ask(400, 300, 500, 400), "both");
	EXPECT_FALSE(is_news(200, 150, 300, 200));
	EXPECT_EQ(again, "both");
	EXPECT_TRUE(is_news(400, 300, 500, 400));
}

TEST_F(LinuxWindowRequests, ElsewhereWhileItOpens)
{
	// It is at the top left of the screen until its frame has its place
	requests.made(has);
	requests.opens(now);
	EXPECT_FALSE(is_news(0, 0, 300, 200));
	EXPECT_EQ(again, "");
	EXPECT_TRUE(requests.is_waiting());
	EXPECT_GT(requests.get_believed_at(), now);
	expect_rect(requests.get_rect(), 200, 150, 300, 200);
	EXPECT_TRUE(is_news(200, 150, 300, 200));
	EXPECT_FALSE(requests.is_waiting());
	EXPECT_EQ(requests.get_believed_at(), 0);

	// Where a person moves it to is news at once
	EXPECT_TRUE(is_news(210, 155, 300, 200));

	// One that stays there for a second is there
	for (int i = 0; i < 3; i++)
	{
		EXPECT_FALSE(is_news(0, 0, 300, 200));
		now += 0.3;
		EXPECT_LT(requests.get_believed_at(), now);
		EXPECT_TRUE(believe());
	}
	now += 0.3;
	EXPECT_TRUE(is_news(0, 0, 300, 200));

	// So is one that comes there later, or whose place is left to the window manager
	requests.opens(now);
	EXPECT_TRUE(is_news(210, 155, 300, 200));
	now += 1.5;
	EXPECT_TRUE(is_news(0, 0, 300, 200));
	EXPECT_EQ(ask(210, 155, 300, 200, false), "");
	requests.opens(now);
	EXPECT_TRUE(is_news(0, 0, 300, 200));
}

TEST_F(LinuxWindowRequests, OpensWithoutAWord)
{
	// It has its rect from the start, so that nothing has to be asked for. The window can be
	// elsewhere at this moment, and what it has is only asked for when nothing is said
	requests.made(has);
	EXPECT_EQ(ask(200, 150, 300, 200), "");
	requests.opens(now);
	EXPECT_TRUE(requests.is_waiting());
	expect_rect(requests.get_rect(), 200, 150, 300, 200);
	EXPECT_GT(requests.get_believed_at(), now);
	EXPECT_LT(requests.get_believed_at(), now + 0.5);

	now += 0.5;
	EXPECT_TRUE(believe());
	EXPECT_TRUE(is_news(200, 150, 300, 200));
	EXPECT_FALSE(requests.is_waiting());
	EXPECT_EQ(requests.get_believed_at(), 0);

	// The window manager has put it elsewhere
	requests.opens(now);
	has = rect_of(230, 170, 300, 200);
	EXPECT_TRUE(believe());
	EXPECT_TRUE(is_news(230, 170, 300, 200));
}

TEST_F(LinuxWindowRequests, ElsewhereForNow)
{
	// openbox shows how a window that is restored comes up from the bottom of the screen, and
	// says from the start that it is where it ends: where a person had moved it, for example
	requests.made(has);
	EXPECT_TRUE(is_news(210, 155, 300, 200));
	has = rect_of(383, 1044, 300, 200);
	EXPECT_FALSE(is_news_that(210, 155, 300, 200));
	EXPECT_EQ(again, "");
	EXPECT_TRUE(requests.is_waiting());
	EXPECT_GT(requests.get_believed_at(), now + 0.15);
	expect_rect(requests.get_rect(), 210, 155, 300, 200);
	EXPECT_TRUE(is_news(210, 155, 300, 200));
	EXPECT_FALSE(requests.is_waiting());
	EXPECT_EQ(requests.get_believed_at(), 0);

	// A person moves it faster than the stack hears of it, which gets the newest place each
	// time
	has = rect_of(230, 175, 300, 200);
	EXPECT_TRUE(is_news_that(220, 165, 300, 200));
	has = rect_of(240, 185, 300, 200);
	EXPECT_FALSE(is_news_that(230, 175, 300, 200));
	EXPECT_TRUE(is_news_that(235, 180, 300, 200));
	expect_rect(requests.get_rect(), 240, 185, 300, 200);
}

TEST_F(LinuxWindowRequests, OldSizeLater)
{
	requests.made(has);
	requests.opens(now);
	EXPECT_EQ(ask(200, 150, 500, 400), "resize");
	EXPECT_TRUE(is_news(500, 400));
	now += 10;
	EXPECT_TRUE(is_news(300, 200));
}

TEST_F(LinuxWindowRequests, MaximizedAndRestoredWhileItOpens)
{
	// A person maximizes it at once, a script makes it narrower, which the window manager
	// does not do, and the person restores it
	requests.made(has);
	requests.opens(now);
	EXPECT_TRUE(is_news(0, 19, 1024, 749));
	EXPECT_EQ(ask(0, 19, 300, 749), "resize");
	EXPECT_FALSE(is_news(0, 19, 1024, 749));
	EXPECT_EQ(again, "");
	EXPECT_TRUE(believe());
	EXPECT_TRUE(is_news(0, 19, 1024, 749));
	EXPECT_TRUE(is_news(200, 150, 300, 200));
	EXPECT_FALSE(requests.is_waiting());
}

TEST_F(LinuxWindowRequests, InSteps)
{
	// The window manager is some steps behind. (The stack went back to where that was, and
	// the script went on from there)
	requests.made(has);
	for (int i = 1; i <= 100; i++)
	{
		EXPECT_EQ(ask(200 + i, 150, 300, 200), "move") << i;
		if (i > 5)
		{
			EXPECT_FALSE(is_news(200 + i - 5, 150, 300, 200)) << i;
		}
		EXPECT_EQ(again, "") << i;
		EXPECT_TRUE(requests.is_waiting()) << i;
		now += 0.001;
	}
	for (int i = 96; i <= 99; i++)
		EXPECT_FALSE(is_news(200 + i, 150, 300, 200)) << i;
	EXPECT_TRUE(is_news(300, 150, 300, 200));
	EXPECT_FALSE(requests.is_waiting());

	// The same with its size, and it hears of all steps at the end
	for (int i = 1; i <= 100; i++)
		EXPECT_EQ(ask(300, 150, 300 + i, 200 + i), "resize") << i;
	for (int i = 0; i <= 99; i++)
		EXPECT_FALSE(is_news(300, 150, 300 + i, 200 + i)) << i;
	EXPECT_TRUE(is_news(300, 150, 400, 300));
}

TEST_F(LinuxWindowRequests, ThereAndBack)
{
	requests.made(has);
	EXPECT_EQ(ask(200, 150, 400, 200), "resize");
	EXPECT_EQ(ask(200, 150, 300, 200), "resize");
	EXPECT_EQ(ask(200, 150, 400, 200), "resize");
	EXPECT_TRUE(is_news(400, 200));
	EXPECT_FALSE(is_news(300, 200));
	EXPECT_TRUE(is_news(400, 200));
}

TEST_F(LinuxWindowRequests, SaidTwice)
{
	// A person makes it narrower, and a script sets its width as soon as it hears that. Some
	// window managers say everything twice (xfwm4)
	requests.made(has);
	EXPECT_TRUE(is_news(240, 200));
	EXPECT_EQ(ask(200, 150, 250, 200), "resize");
	EXPECT_FALSE(is_news(240, 200));
	EXPECT_NE(requests.get_believed_at(), 0);
	EXPECT_TRUE(is_news(250, 200));
	EXPECT_EQ(requests.get_believed_at(), 0);
	EXPECT_TRUE(is_news(250, 200));

	// The person goes on
	EXPECT_TRUE(is_news(245, 200));
	EXPECT_TRUE(is_news(230, 200));
}

TEST_F(LinuxWindowRequests, NotDone)
{
	// When nothing more comes, the old size is the one the window has
	requests.made(has);
	EXPECT_EQ(ask(200, 150, 400, 200), "resize");
	EXPECT_EQ(requests.get_believed_at(), 0);
	EXPECT_FALSE(is_news(300, 200));
	const real8 t_first = requests.get_believed_at();
	EXPECT_GT(t_first, now);

	// (Another request takes time, too)
	now += 0.1;
	EXPECT_EQ(ask(200, 150, 410, 200), "resize");
	EXPECT_GT(requests.get_believed_at(), t_first);
	EXPECT_FALSE(is_news(300, 200));

	EXPECT_TRUE(believe());
	EXPECT_EQ(requests.get_believed_at(), 0);
	EXPECT_TRUE(is_news(300, 200));
	EXPECT_FALSE(requests.is_waiting());
}

TEST_F(LinuxWindowRequests, WhatAPersonDoesIsNews)
{
	requests.made(has);
	EXPECT_EQ(ask(200, 150, 400, 200), "resize");
	EXPECT_EQ(ask(200, 150, 500, 200), "resize");
	EXPECT_FALSE(is_news(400, 200));
	EXPECT_TRUE(is_news(450, 200));
	EXPECT_TRUE(is_news(400, 200));

	// Also when it is moved while a script is changing its size
	EXPECT_EQ(ask(200, 150, 300, 200), "resize");
	EXPECT_TRUE(is_news(210, 155, 300, 200));

	// Or when it is maximized where it was, while a script is moving it
	EXPECT_EQ(ask(250, 150, 300, 200), "move");
	EXPECT_TRUE(is_news(210, 155, 800, 600));
	EXPECT_TRUE(is_news(210, 155, 300, 200));

	// And soon after a script did
	EXPECT_EQ(ask(200, 150, 300, 200), "move");
	EXPECT_EQ(ask(100, 150, 300, 200), "move");
	EXPECT_TRUE(is_news(100, 150, 300, 200));
	now += 0.5;
	EXPECT_TRUE(is_news(200, 150, 300, 200));
}

#endif  // _LINUX_DESKTOP

#endif  // !MODE_SERVER
