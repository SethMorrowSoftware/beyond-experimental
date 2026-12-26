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

#ifndef __MC_LINUX_WINDOW__
#define __MC_LINUX_WINDOW__

// The window of a stack on Linux (lnx-window.cpp): what the window manager is told of it and
// asked for it. The window manager is a program of its own. It does what it is asked for a
// window when it comes to it, or does not do it at all.

#include "dskstack.h"

////////////////////////////////////////////////////////////////////////////////

// What was asked for a window, and with that what it can still become. Until the window
// manager has done it, the window's place and size are the old ones. Taking those for what
// the window will have went wrong:
//
// - A stack made wider and narrower again in one go stayed wide. For the second change the
//   window seemed to have the size already, and the window manager, which had not even begun
//   with the first, was not asked for it.
//
// - A stack hidden and shown, or closed and opened, in one go moved up by the height of its
//   title bar. The window manager takes a window that is hidden out of its frame, and mutter,
//   metacity and marco leave it where the frame was. The engine did not know that yet and did
//   not ask for the stack's place.
//
// - A stack made, given its size and gone to in one go could lose that size. mutter puts a
//   window into its frame some time after it was shown, and gives it the size again that it
//   had when the frame was begun.
//
// All rects and sizes are in the screen's pixels, and times are those of MCS_time().
class MCLinuxWindowRequests
{
public:
	// The window has been made with this rect
	void made(const MCRectangle& p_rect) { m_asked = p_rect; }

	// It is to have p_wanted, and has p_has now. r_move and r_resize say what the window
	// manager is to be asked for. It is not asked for a place unless p_place is set.
	void ask(const MCRectangle& p_wanted, const MCRectangle& p_has, bool p_place, real8 p_now, bool& r_move, bool& r_resize);

	// The window comes up on the screen. When it has been there before, it is asked for its
	// rect first, whatever rect it has: returns_to_screen() says so, once
	bool returns_to_screen();
	void opens(real8 p_now);

	// The window manager says that the window has this size. True when that is one it had
	// before the one it was asked for, while it was being opened: it is to be asked for that
	// one again, and the stack keeps its own
	bool configured(int p_width, int p_height, real8 p_now);

	// The rect it will have, while the window manager has not said anything
	bool is_waiting() const { return m_is_waiting; }
	const MCRectangle& get_asked() const { return m_asked; }

private:
	enum { kOldSizes = 4 };

	// The rect that was asked for last, and until when the window may still be on its way
	// there. After that it has the place and the size it seems to have, also when a person
	// gave it those
	MCRectangle m_asked = {0, 0, 0, 0};
	real8 m_asked_until = 0;
	bool m_is_waiting = false;

	// The window has been on the screen before, and is asked for its rect the next time
	// whatever it has
	bool m_was_shown = false;
	bool m_ask_always = false;

	// Until when a window that was shown may still be put into its frame, and the sizes since
	// then that were asked for before the last one
	real8 m_opening_until = 0;
	int m_old_widths[kOldSizes], m_old_heights[kOldSizes];
	uindex_t m_old_count = 0;
	// How often the last one has been asked for again
	uindex_t m_asked_again = 0;
};

// When it was asked for a rect, those of a window: the window manager has said that it has
// this size (true if the stack is to keep its own), and the rect it will have (false if it has
// that already)
bool MCLinuxWindowConfigured(GdkWindow *window, gint width, gint height);
bool MCLinuxWindowGetAskedRect(GdkWindow *window, MCRectangle& r_rect);

////////////////////////////////////////////////////////////////////////////////

// What the window manager is told that a stack's window is, and what it is asked to put
// around it and to let a person do
struct MCLinuxWindowStyle
{
	GdkWindowTypeHint type;
	// The window manager leaves it alone: a menu, for example
	bool is_unmanaged;
	// GDK_DECOR_... and GDK_FUNC_...
	int decorations;
	int functions;
};

MCLinuxWindowStyle MCLinuxGetWindowStyle(const MCWindowTraits& p_traits);

////////////////////////////////////////////////////////////////////////////////

#endif
