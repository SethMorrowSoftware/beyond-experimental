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
#include "oxtio.h"

#include "handler.h"

#include "exec.h"
#include "mblsyntax.h"

////////////////////////////////////////////////////////////////////////////////

static OXTExecEnumTypeElementInfo _kOXTSoundAudioCategoryElementInfo[] =
{
    { "ambient", kOXTSoundAudioCategoryAmbient, false},
    { "solo ambient", kOXTSoundAudioCategorySoloAmbient, false},
    { "playback", kOXTSoundAudioCategoryPlayback, false},
    { "record", kOXTSoundAudioCategoryRecord, false},
    { "play and record", kOXTSoundAudioCategoryPlayAndRecord, false},
    { "audio processing", kOXTSoundAudioCategoryAudioProcessing, false}
};

static OXTExecEnumTypeInfo _kOXTSoundAudioCategoryTypeInfo =
{
    "Sound.AudioCategory",
    sizeof(_kOXTSoundAudioCategoryElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
    _kOXTSoundAudioCategoryElementInfo
};

OXTExecEnumTypeInfo* kOXTSoundAudioCategoryTypeInfo = &_kOXTSoundAudioCategoryTypeInfo;

static OXTExecEnumTypeElementInfo _kOXTSoundChannelStatusElementInfo[] =
{
    { "stopped", kOXTSoundChannelStatusStopped, false},
    { "paused", kOXTSoundChannelStatusPaused, false},
    { "playing", kOXTSoundChannelStatusPlaying, false}
};

static OXTExecEnumTypeInfo _kOXTSoundChannelStatusTypeInfo =
{
    "Sound.ChannelStatus",
    sizeof(_kOXTSoundChannelStatusElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
    _kOXTSoundChannelStatusElementInfo
};

OXTExecEnumTypeInfo* kOXTSoundChannelStatusTypeInfo = &_kOXTSoundChannelStatusTypeInfo;

static OXTExecEnumTypeElementInfo _kOXTSoundChannelPlayTypeElementInfo[] =
{
    { "play now", kOXTSoundChannelPlayNow, false},
    { "play next", kOXTSoundChannelPlayNext, false},
    { "play looping", kOXTSoundChannelPlayLooping, false}
};

static OXTExecEnumTypeInfo _kOXTSoundChannelPlayTypeInfo =
{
    "Sound.ChannelPlayType",
    sizeof(_kOXTSoundChannelPlayTypeElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
    _kOXTSoundChannelPlayTypeElementInfo
};

OXTExecEnumTypeInfo* kOXTSoundChannelPlayType = &_kOXTSoundChannelPlayTypeInfo;

////////////////////////////////////////////////////////////////////////////////

void OXTSoundExecPlaySoundOnChannel(OXTExecContext& ctxt, OXTStringRef p_channel, OXTStringRef p_file, intenum_t p_type)
{
    bool t_success;
	t_success = true;
    
    OXTObjectHandle t_handle;
    t_handle = nil;
    if (t_success)
        t_handle = ctxt.GetHandleOfCaller();
    
	if (t_success)
        t_success = OXTSystemPlaySoundOnChannel(p_channel, p_file, (OXTSoundChannelPlayType)p_type, t_handle);
	if (!t_success)
    {
		ctxt.SetTheResultToStaticCString("could not play sound");
    }
}

void OXTSoundExecStopPlayingOnChannel(OXTExecContext& ctxt, OXTStringRef p_channel)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemStopSoundChannel(p_channel);
	if (!t_success)
		ctxt.SetTheResultToStaticCString("could not find channel");
}

void OXTSoundExecPausePlayingOnChannel(OXTExecContext& ctxt, OXTStringRef p_channel)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemPauseSoundChannel(p_channel);
	if (!t_success)
		ctxt.SetTheResultToStaticCString("could not find channel");
}

void OXTSoundExecResumePlayingOnChannel(OXTExecContext& ctxt, OXTStringRef p_channel)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemResumeSoundChannel(p_channel);
	if (!t_success)
		ctxt.SetTheResultToStaticCString("could not find channel");
}

void OXTSoundExecDeleteSoundChannel(OXTExecContext& ctxt, OXTStringRef p_channel)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemDeleteSoundChannel(p_channel);
	if (!t_success)
		ctxt.SetTheResultToStaticCString("could not find channel");
}

void OXTSoundSetVolumeOfChannel(OXTExecContext& ctxt, OXTStringRef p_channel, int32_t p_volume)
{
    bool t_success;
	t_success = true;
    
    if (t_success)
    {
        if (p_volume < 0)
            p_volume = 0;
        else if (p_volume > 100)
            p_volume = 100;
    }
    
	if (t_success)
        t_success = OXTSystemSetSoundChannelVolume(p_channel, p_volume);
    
	if (t_success)
        return;
    
	ctxt.SetTheResultToStaticCString("could not find channel");
    ctxt.Throw();
}

void OXTSoundGetVolumeOfChannel(OXTExecContext& ctxt, OXTStringRef p_channel, int32_t& r_volume)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemSoundChannelVolume(p_channel, r_volume);
    
	if (t_success)
        return;
    
	ctxt.SetTheResultToStaticCString("could not find channel");
    ctxt.Throw();
}

void OXTSoundGetStatusOfChannel(OXTExecContext& ctxt, OXTStringRef p_channel, intenum_t& r_status)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemSoundChannelStatus(p_channel, r_status);
    
	if (t_success)
        return;
    
	ctxt.SetTheResultToStaticCString("could not find channel");
    ctxt.Throw();
}

void OXTSoundGetSoundOfChannel(OXTExecContext& ctxt, OXTStringRef p_channel, OXTStringRef &r_sound)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemSoundOnChannel(p_channel, r_sound);
    
	if (t_success)
        return;
    
	ctxt.SetTheResultToStaticCString("could not find channel");
    ctxt.Throw();
}

void OXTSoundGetNextSoundOfChannel(OXTExecContext& ctxt, OXTStringRef p_channel, OXTStringRef &r_sound)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemNextSoundOnChannel(p_channel, r_sound);
    
	if (t_success)
        return;
    
	ctxt.SetTheResultToStaticCString("could not find channel");
    ctxt.Throw();
}

void OXTSoundGetSoundChannels(OXTExecContext& ctxt, OXTStringRef &r_channels)
{
    bool t_success;
	t_success = true;
    
	if (t_success)
        t_success = OXTSystemListSoundChannels(r_channels);
    
	if (t_success)
        return;
    
    ctxt.SetTheResultToStaticCString("could not find channel");
    ctxt.Throw();
}

// MM-2012-09-07: Added support for setting the category of the current audio session (how mute button is handled etc.
void OXTSoundSetAudioCategory(OXTExecContext &ctxt, intenum_t p_category)
{
    if(OXTSystemSetAudioCategory(p_category))
        return;
    
    ctxt.SetTheResultToStaticCString("unable to set audio category");
    ctxt.Throw();
    
}
