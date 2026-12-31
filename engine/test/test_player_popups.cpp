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

// (the players of the other systems have a controller of the system's own, or none)
#ifdef FEATURE_PLATFORM_PLAYER

#include "engine_with_objects.h"

#include "inputstate.h"
#include "lockmessages.h"
#include "player.h"
#include "player-popups.h"
#include "util.h"

// When the controller of a player on macOS and Windows opens its two windows, for how loud and how
// fast it plays (player-popups.h). The windows are the engine's own; here a test only counts them.

namespace
{

class TestPopups : public OXTPlayerPopups
{
public:
	int volumes = 0;
	int closed = 0;
	int rates = 0;
	OXTPlayer *player = nil;

	void OpenVolume(OXTPlayer *p_player) override
	{
		volumes += 1;
		player = p_player;
	}

	void CloseVolume(void) override
	{
		closed += 1;
	}

	void OpenRate(OXTPlayer *p_player) override
	{
		rates += 1;
		player = p_player;
	}
};

class player_popups : public EngineWithObjects
{
protected:
	void SetUp() override
	{
		EngineWithObjects::SetUp();
		// (no script is told of what is made here)
		OXTMessagesLocked t_locked;
		m_stack = make_stack();
		m_stack -> setparent(OXTdispatcher);
		m_stack -> setname_cstring("Host");
		m_stack -> appendcard(make_card(m_stack, "a"));
		OXTdispatcher -> appendstack(m_stack);
		m_player = new OXTPlayer;
		m_player -> setparent(m_stack -> getcards());
		m_player -> setid(1001);
		OXTRectangle t_rect;
		OXTU_set_rect(t_rect, 0, 0, 300, 126);
		m_player -> setrect(t_rect);
		m_player -> setflag(True, F_SHOW_CONTROLLER);
		m_player -> setflag(False, F_SHOW_BORDER);
		// (it doesn't get the keyboard)
		m_player -> setflag(False, F_TRAVERSAL_ON);
		m_stack -> appendcontrol(m_player);
		m_stack -> getcards() -> newcontrol(m_player, False);
		OXTPlayerSetPopups(&m_popups);
	}

	void TearDown() override
	{
		OXTInputSetModifiers(0);
		EngineWithObjects::TearDown();
		OXTEngineConnectPlayerPopups();
	}

	// The controller is the lowest 26 pixels, with a square button at the left for how loud it
	// plays, and two at the right to go back and on
	void press(int2 p_x, uint2 p_modifiers)
	{
		OXTMessagesLocked t_locked;
		OXTInputSetModifiers(p_modifiers);
		m_player -> mfocus(p_x, 113);
		m_player -> mdown(Button1);
		m_player -> mup(Button1, false);
	}

	TestPopups m_popups;
	OXTStack *m_stack = nil;
	OXTPlayer *m_player = nil;
};

const int2 kVolume = 13;
const int2 kBack = 261;
const int2 kOn = 287;

} // namespace

TEST_F(player_popups, the_loudspeaker_opens_the_window_for_how_loud_it_plays)
{
	press(kVolume, 0);
	EXPECT_EQ(1, m_popups . volumes);
	EXPECT_EQ(m_player, m_popups . player);
	EXPECT_EQ(0, m_popups . rates);

	// Another press only ends that
	press(kVolume, 0);
	EXPECT_EQ(1, m_popups . volumes);
	press(kVolume, 0);
	EXPECT_EQ(2, m_popups . volumes);

	// So does the window, when it closes
	m_player -> popup_closed();
	press(kVolume, 0);
	EXPECT_EQ(3, m_popups . volumes);
}

TEST_F(player_popups, back_and_on_with_the_shift_key_open_the_window_for_how_fast_it_plays)
{
	press(kBack, MS_SHIFT);
	EXPECT_EQ(1, m_popups . rates);
	EXPECT_EQ(m_player, m_popups . player);
	press(kOn, MS_SHIFT);
	EXPECT_EQ(2, m_popups . rates);
	EXPECT_EQ(0, m_popups . volumes);
}

TEST_F(player_popups, there_is_nothing_to_press_without_a_controller)
{
	m_player -> setflag(False, F_SHOW_CONTROLLER);
	press(kVolume, 0);
	press(kBack, MS_SHIFT);
	EXPECT_EQ(0, m_popups . volumes);
	EXPECT_EQ(0, m_popups . rates);
}

TEST_F(player_popups, a_player_that_closes_closes_the_window_for_how_loud_it_plays)
{
	OXTMessagesLocked t_locked;
	m_player -> close();
	EXPECT_EQ(1, m_popups . closed);
}

#endif
