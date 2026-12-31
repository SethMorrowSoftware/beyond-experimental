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


#include <Cocoa/Cocoa.h>

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "aclip.h"
#include "osspec.h"
#include "platform.h"
#include "startup.h"

#include "clipsound.h"

@interface com_runrev_livecode_MCSoundDelegate: NSObject<NSSoundDelegate>
{
    bool m_has_ended;
}

- (bool)hasEnded;
- (void)sound: (NSSound *)sound didFinishPlaying: (BOOL)finished;

@end

@implementation com_runrev_livecode_MCSoundDelegate

- (bool)hasEnded
{
    return m_has_ended;
}

- (void)sound: (NSSound *)sound didFinishPlaying: (BOOL)finished
{
    m_has_ended = true;
    OXTAudioClip::lookagain();
}

@end

namespace
{

class MacClipSound: public OXTClipSound
{
public:
    MacClipSound(void)
        : m_sound(nil), m_delegate(nil), m_deadline(0.0)
    {
    }

    virtual ~MacClipSound(void)
    {
        [m_sound setDelegate: nil];
        [m_sound stop];
        [m_sound release];
        [m_delegate release];
    }

    bool start(const OXTClipSamples& p_samples, uint2 p_loudness, bool p_looping);

    virtual bool isplaying(void)
    {
        if ([m_delegate hasEnded] || ![m_sound isPlaying])
            return false;
        return m_deadline == 0.0 || OXTS_time() < m_deadline;
    }

private:
    NSSound *m_sound;
    com_runrev_livecode_MCSoundDelegate *m_delegate;
    // Without windows (-ui) the main run loop does not run, so the sound never says that it
    // has finished, and "is playing" is true for ever. It is taken to have finished a second
    // after it is due to. 0 means that it says so itself.
    real8 m_deadline;
};

bool MacClipSound::start(const OXTClipSamples& p_samples, uint2 p_loudness, bool p_looping)
{
    OXTClipFile t_file;
    if (!t_file . make(kOXTAudioFileAu, p_samples))
        return false;

    m_sound = [[NSSound alloc] initWithData: [NSData dataWithBytes: t_file . data() length: t_file . size()]];
    if (m_sound == nil)
        return false;
    m_delegate = [[com_runrev_livecode_MCSoundDelegate alloc] init];
    [m_sound setDelegate: m_delegate];
    [m_sound setVolume: p_loudness / 100.0];
    [m_sound setLoops: p_looping];
    [m_sound play];

    if (!OXTStartupHasUI() && !p_looping)
        m_deadline = OXTS_time() + p_samples . seconds() + 1.0;
    return true;
}

}

OXTClipSound *OXTClipSound::play(const OXTClipSamples& p_samples, uint2 p_loudness, bool p_looping)
{
    MacClipSound *t_sound = new (nothrow) MacClipSound;
    if (t_sound != nil && !t_sound -> start(p_samples, p_loudness, p_looping))
    {
        delete t_sound;
        t_sound = nil;
    }
    return t_sound;
}

// It is the computer's own

uint2 OXTClipSound::getplayloudness(OXTClipSound *p_playing)
{
    double t_volume;
    OXTPlatformGetSystemProperty(kOXTPlatformSystemPropertyVolume, kOXTPlatformPropertyTypeDouble, &t_volume);
    return (uint2)(100.0 * t_volume + 0.5);
}

void OXTClipSound::setplayloudness(OXTClipSound *p_playing, uint2 p_loudness)
{
    double t_volume = p_loudness / 100.0;
    OXTPlatformSetSystemProperty(kOXTPlatformSystemPropertyVolume, kOXTPlatformPropertyTypeDouble, &t_volume);
}
