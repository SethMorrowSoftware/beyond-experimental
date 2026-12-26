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

#include "aclip.h"
#include "player.h"

// The clip that plays and the stack that hears of its end (aclip.h), and the players that
// are ready to play (player.h). A script can delete each of them while it is in use.

namespace
{

class playing : public EngineWithObjects
{
protected:
	// A player that is ready to play
	static MCPlayer *make_player(void)
	{
		MCPlayer *t_player = new MCPlayer;
#ifndef FEATURE_PLATFORM_PLAYER
		t_player -> addtoplayers();
#endif
		return t_player;
	}
};

TEST_F(playing, no_clip_plays_at_the_start)
{
	EXPECT_EQ(nullptr, MCAudioClip::getplaying());
	EXPECT_EQ(nullptr, MCAudioClip::getmessagestack());
}

TEST_F(playing, clip_that_is_deleted_plays_no_more)
{
	MCAudioClip *t_clip = new MCAudioClip;
	MCAudioClip *t_other = new MCAudioClip;
	MCAudioClip::setplaying(t_clip);
	EXPECT_EQ(t_clip, MCAudioClip::getplaying());
	delete t_other;
	EXPECT_EQ(t_clip, MCAudioClip::getplaying());
	delete t_clip;
	EXPECT_EQ(nullptr, MCAudioClip::getplaying());
}

TEST_F(playing, clip_that_is_played_is_the_only_one)
{
	MCAudioClip *t_clip = new MCAudioClip;
	MCAudioClip *t_next = new MCAudioClip;
	MCAudioClip::setplaying(t_clip);
	MCAudioClip::setplaying(t_next);
	EXPECT_EQ(t_next, MCAudioClip::getplaying());
	delete t_clip;
	EXPECT_EQ(t_next, MCAudioClip::getplaying());
	MCAudioClip::setplaying(nil);
	EXPECT_EQ(nullptr, MCAudioClip::getplaying());
	delete t_next;
}

TEST_F(playing, stack_that_is_deleted_hears_of_no_clip)
{
	MCStack *t_stack = make_stack();
	MCStack *t_other = make_stack();
	MCAudioClip::setmessagestack(t_stack);
	EXPECT_EQ(t_stack, MCAudioClip::getmessagestack());
	delete t_other;
	EXPECT_EQ(t_stack, MCAudioClip::getmessagestack());

	// (Also when the clip has gone before it)
	MCAudioClip *t_clip = new MCAudioClip;
	MCAudioClip::setplaying(t_clip);
	delete t_clip;
	EXPECT_EQ(t_stack, MCAudioClip::getmessagestack());
	delete t_stack;
	EXPECT_EQ(nullptr, MCAudioClip::getmessagestack());
}

TEST_F(playing, none_is_kept_for_the_next_engine)
{
	MCStack *t_stack = make_stack();
	MCAudioClip *t_clip = new MCAudioClip;
	MCAudioClip::setplaying(t_clip);
	MCAudioClip::setmessagestack(t_stack);
	MCAudioClip::initializeplaying();
	EXPECT_EQ(nullptr, MCAudioClip::getplaying());
	EXPECT_EQ(nullptr, MCAudioClip::getmessagestack());
	delete t_clip;
	delete t_stack;
}

TEST_F(playing, last_player_comes_first)
{
	// (The template player is there on macOS and Windows)
	MCPlayer *t_before = MCPlayer::getplayers();
	MCPlayer *t_one = make_player();
	MCPlayer *t_two = make_player();
	MCPlayer *t_three = make_player();
	EXPECT_EQ(t_three, MCPlayer::getplayers());
	EXPECT_EQ(t_two, t_three -> getnextplayer() . Get());
	EXPECT_EQ(t_one, t_two -> getnextplayer() . Get());
	EXPECT_EQ(t_before, t_one -> getnextplayer() . Get());

	// One that goes leaves the others in their order
	delete t_two;
	EXPECT_EQ(t_three, MCPlayer::getplayers());
	EXPECT_EQ(t_one, t_three -> getnextplayer() . Get());
	delete t_three;
	EXPECT_EQ(t_one, MCPlayer::getplayers());
	delete t_one;
	EXPECT_EQ(t_before, MCPlayer::getplayers());
}

TEST_F(playing, player_that_is_ready_no_more_can_be_added_again)
{
	MCPlayer *t_before = MCPlayer::getplayers();
	MCPlayer *t_one = make_player();
	MCPlayer *t_two = make_player();
	t_one -> removefromplayers();
	EXPECT_EQ(t_two, MCPlayer::getplayers());
	EXPECT_EQ(t_before, t_two -> getnextplayer() . Get());
	EXPECT_EQ(nullptr, t_one -> getnextplayer() . Get());
	// (Nothing happens to the others when it is not in the list)
	t_one -> removefromplayers();
	EXPECT_EQ(t_two, MCPlayer::getplayers());
	t_one -> addtoplayers();
	EXPECT_EQ(t_one, MCPlayer::getplayers());
	EXPECT_EQ(t_two, t_one -> getnextplayer() . Get());
	delete t_one;
	delete t_two;
	EXPECT_EQ(t_before, MCPlayer::getplayers());
}

}
