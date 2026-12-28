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
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "aclip.h"
#include "card.h"
#include "clipsound.h"
#include "currentstacks.h"
#include "globals.h"
#include "osspec.h"
#include "param.h"
#include "stack.h"
#include "uidc.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// The audio clip that plays, if one does: it starts and ends here, and the script hears of its
// end. (What is in a clip, and its files, are in aclip.cpp. What makes it sound is clipsound.cpp.)

MCAudioClipHandle MCAudioClip::playingclip;
MCStackHandle MCAudioClip::messagestack;
MCClipSound *MCAudioClip::playingsound = nil;
Boolean MCAudioClip::looping;

MCAudioClip *MCAudioClip::getplaying(void)
{
	return playingclip . IsValid() ? playingclip . Get() : nil;
}

void MCAudioClip::setplaying(MCAudioClip *clip)
{
	playingclip = clip;
}

MCStack *MCAudioClip::getmessagestack(void)
{
	return messagestack . IsValid() ? messagestack . Get() : nil;
}

void MCAudioClip::setmessagestack(MCStack *newstack)
{
	messagestack = newstack;
}

void MCAudioClip::initializeplaying(void)
{
	playingclip = nil;
	messagestack = nil;
}

Boolean MCAudioClip::isdisposable()
{
	return disposable;
}

void MCAudioClip::setlooping(Boolean loop)
{
	looping = loop;
}

Boolean MCAudioClip::play()
{
	if (playingsound == nil)
	{
		MCClipSamples t_samples;
		t_samples . data = (const uint8_t *)samples;
		t_samples . size = size;
		t_samples . format = format;
		t_samples . channels = nchannels;
		t_samples . width = swidth;
		t_samples . rate = rate;
		playingsound = MCClipSound::play(t_samples, loudness, looping == True);
		if (playingsound == nil)
		{
			// (It cannot be heard, but the script hears of it when it would have ended)
			MCParameter *newparam = new (nothrow) MCParameter;
			newparam->setvalueref_argument(getname());
			MCscreen->addmessage(MCDefaultStackGet()->getcurcard(), MCM_play_stopped, MCS_time() + t_samples . seconds(), newparam);
			return False;
		}
	}
	if (getmessagestack() == nil)
		messagestack = MCDefaultStackGet();

	if (!playingsound->isplaying())
	{
		stop(False);
		return False;
	}
	return True;
}

void MCAudioClip::stop(Boolean abort)
{
	MCscreen->cancelmessageobject(this, NULL);

	delete playingsound;
	playingsound = nil;
}

void MCAudioClip::lookagain(void)
{
	if (getplaying() != nil)
		MCscreen->addtimer(getplaying(), MCM_internal, 0);
}

///////////////////////////////////////////////////////////////////////////////

uint2 MCS_getplayloudness()
{
	return MCClipSound::getplayloudness(MCAudioClip::getplayingsound());
}

void MCS_setplayloudness(uint2 p_loudness)
{
	MCClipSound::setplayloudness(MCAudioClip::getplayingsound(), p_loudness);
}

///////////////////////////////////////////////////////////////////////////////

// (util.h)
static void MCU_play_message()
{
	// (The script that hears of it may delete the clip)
	MCAudioClipHandle t_clip;
	t_clip = MCAudioClip::getplaying();
	MCAudioClip::setplaying(nil);
    // PM-2014-12-22: [[ Bug 14269 ]] Nil checks to prevent a crash
	if (!t_clip . IsValid())
		return;
	MCStack *sptr = MCAudioClip::getmessagestack();
	if (sptr != NULL)
	{
		MCAudioClip::setmessagestack(nil);
		sptr->getcurcard()->message_with_valueref_args(MCM_play_stopped, t_clip->getname());
	}
	if (t_clip . IsValid() && t_clip->isdisposable())
		delete t_clip . Get();
}

void MCU_play()
{
	MCAudioClip *t_clip = MCAudioClip::getplaying();
	if (t_clip != nil && !t_clip->play())
		MCU_play_message();
}

void MCU_play_stop()
{
	MCAudioClip *t_clip = MCAudioClip::getplaying();
	if (t_clip != nil)
	{
		t_clip->stop(True);
		MCU_play_message();
	}
}
