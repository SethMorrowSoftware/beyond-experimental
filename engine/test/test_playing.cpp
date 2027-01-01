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
#include "card.h"
#include "lockmessages.h"
#include "player.h"
#include "stack.h"

// The clip that plays and the stack that hears of its end (aclip.h), and the players that
// are ready to play (player.h). A script can delete each of them while it is in use.

namespace
{

class playing : public EngineWithObjects
{
protected:
	// A player that is ready to play
	static OXTPlayer *make_player(void)
	{
		OXTPlayer *t_player = new OXTPlayer;
#ifndef FEATURE_PLATFORM_PLAYER
		t_player -> addtoplayers();
#endif
		return t_player;
	}
};

TEST_F(playing, no_clip_plays_at_the_start)
{
	EXPECT_EQ(nullptr, OXTAudioClip::getplaying());
	EXPECT_EQ(nullptr, OXTAudioClip::getmessagestack());
}

// The player of a video clip deletes itself when it stops, so also when its card closes
// while it plays: nothing may be written to it then
class clip_player : public OXTPlayer
{
public:
	static constexpr size_t kSize = 65536;
	static constexpr unsigned char kGone = 0xA5;
	static unsigned char *s_gone;

	static void *operator new(size_t p_size)
	{
		return p_size <= kSize ? ::operator new(kSize) : nullptr;
	}

	static void operator delete(void *p_memory)
	{
		memset(p_memory, kGone, kSize);
		s_gone = static_cast<unsigned char *>(p_memory);
	}
};

unsigned char *clip_player::s_gone = nullptr;

TEST_F(playing, player_of_a_clip_is_left_alone_when_it_has_stopped)
{
	OXTMessagesLocked t_locked;
	OXTStack *t_stack = make_stack();
	OXTCard *t_card = make_card(t_stack, "a");
	OXTPlayer *t_player = new clip_player;
	t_player -> setparent(t_card);
	t_player -> setfilename(OXTSTR("clip"), OXTSTR("no such file"), False);
	EXPECT_TRUE(t_player -> isdisposable());
	// (As it is while it plays. It is not opened first, which needs fonts)
	t_player -> setstate(True, CS_PREPARED);
	t_player -> close();

	ASSERT_NE(nullptr, clip_player::s_gone);
	size_t t_changed = 0;
	for (size_t i = 0; i < clip_player::kSize; i++)
		t_changed += clip_player::s_gone[i] != clip_player::kGone;
	EXPECT_EQ(0u, t_changed);
	::operator delete(clip_player::s_gone);
	clip_player::s_gone = nullptr;
	delete t_card;
	delete t_stack;
}

TEST_F(playing, clip_that_is_deleted_plays_no_more)
{
	OXTAudioClip *t_clip = new OXTAudioClip;
	OXTAudioClip *t_other = new OXTAudioClip;
	OXTAudioClip::setplaying(t_clip);
	EXPECT_EQ(t_clip, OXTAudioClip::getplaying());
	delete t_other;
	EXPECT_EQ(t_clip, OXTAudioClip::getplaying());
	delete t_clip;
	EXPECT_EQ(nullptr, OXTAudioClip::getplaying());
}

TEST_F(playing, clip_that_is_played_is_the_only_one)
{
	OXTAudioClip *t_clip = new OXTAudioClip;
	OXTAudioClip *t_next = new OXTAudioClip;
	OXTAudioClip::setplaying(t_clip);
	OXTAudioClip::setplaying(t_next);
	EXPECT_EQ(t_next, OXTAudioClip::getplaying());
	delete t_clip;
	EXPECT_EQ(t_next, OXTAudioClip::getplaying());
	OXTAudioClip::setplaying(nil);
	EXPECT_EQ(nullptr, OXTAudioClip::getplaying());
	delete t_next;
}

TEST_F(playing, stack_that_is_deleted_hears_of_no_clip)
{
	OXTStack *t_stack = make_stack();
	OXTStack *t_other = make_stack();
	OXTAudioClip::setmessagestack(t_stack);
	EXPECT_EQ(t_stack, OXTAudioClip::getmessagestack());
	delete t_other;
	EXPECT_EQ(t_stack, OXTAudioClip::getmessagestack());

	// (Also when the clip has gone before it)
	OXTAudioClip *t_clip = new OXTAudioClip;
	OXTAudioClip::setplaying(t_clip);
	delete t_clip;
	EXPECT_EQ(t_stack, OXTAudioClip::getmessagestack());
	delete t_stack;
	EXPECT_EQ(nullptr, OXTAudioClip::getmessagestack());
}

TEST_F(playing, none_is_kept_for_the_next_engine)
{
	OXTStack *t_stack = make_stack();
	OXTAudioClip *t_clip = new OXTAudioClip;
	OXTAudioClip::setplaying(t_clip);
	OXTAudioClip::setmessagestack(t_stack);
	OXTAudioClip::initializeplaying();
	EXPECT_EQ(nullptr, OXTAudioClip::getplaying());
	EXPECT_EQ(nullptr, OXTAudioClip::getmessagestack());
	delete t_clip;
	delete t_stack;
}

TEST_F(playing, last_player_comes_first)
{
	// (The template player is there on macOS and Windows)
	OXTPlayer *t_before = OXTPlayer::getplayers();
	OXTPlayer *t_one = make_player();
	OXTPlayer *t_two = make_player();
	OXTPlayer *t_three = make_player();
	EXPECT_EQ(t_three, OXTPlayer::getplayers());
	EXPECT_EQ(t_two, t_three -> getnextplayer() . Get());
	EXPECT_EQ(t_one, t_two -> getnextplayer() . Get());
	EXPECT_EQ(t_before, t_one -> getnextplayer() . Get());

	// One that goes leaves the others in their order
	delete t_two;
	EXPECT_EQ(t_three, OXTPlayer::getplayers());
	EXPECT_EQ(t_one, t_three -> getnextplayer() . Get());
	delete t_three;
	EXPECT_EQ(t_one, OXTPlayer::getplayers());
	delete t_one;
	EXPECT_EQ(t_before, OXTPlayer::getplayers());
}

TEST_F(playing, player_that_is_ready_no_more_can_be_added_again)
{
	OXTPlayer *t_before = OXTPlayer::getplayers();
	OXTPlayer *t_one = make_player();
	OXTPlayer *t_two = make_player();
	t_one -> removefromplayers();
	EXPECT_EQ(t_two, OXTPlayer::getplayers());
	EXPECT_EQ(t_before, t_two -> getnextplayer() . Get());
	EXPECT_EQ(nullptr, t_one -> getnextplayer() . Get());
	// (Nothing happens to the others when it is not in the list)
	t_one -> removefromplayers();
	EXPECT_EQ(t_two, OXTPlayer::getplayers());
	t_one -> addtoplayers();
	EXPECT_EQ(t_one, OXTPlayer::getplayers());
	EXPECT_EQ(t_two, t_one -> getnextplayer() . Get());
	delete t_one;
	delete t_two;
	EXPECT_EQ(t_before, OXTPlayer::getplayers());
}

}
