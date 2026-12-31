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


#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "clipsound.h"

// The browser plays the samples (em-sound.js), at a playLoudness that is kept here

extern "C" uint32_t OXTEmscriptenSoundPlay(const void *p_samples, uint32_t p_size, uint32_t p_format, uint32_t p_width, uint32_t p_channels, uint32_t p_rate, uint32_t p_loudness, bool p_looping);
extern "C" bool OXTEmscriptenSoundIsPlaying(uint32_t p_sound);
extern "C" void OXTEmscriptenSoundStop(uint32_t p_sound);
extern "C" void OXTEmscriptenSoundSetVolume(uint32_t p_loudness);

namespace
{

class WebClipSound: public OXTClipSound
{
public:
	WebClipSound(uint32_t p_sound) : m_sound(p_sound) {}
	virtual ~WebClipSound(void) { OXTEmscriptenSoundStop(m_sound); }

	// (One that loops plays until it is stopped)
	virtual bool isplaying(void) { return OXTEmscriptenSoundIsPlaying(m_sound); }

private:
	uint32_t m_sound;
};

uint2 s_play_loudness = 100;

}

// Without the browser's Web Audio there is none
OXTClipSound *OXTClipSound::play(const OXTClipSamples& p_samples, uint2 p_loudness, bool p_looping)
{
	uint32_t t_sound = OXTEmscriptenSoundPlay(p_samples . data, p_samples . size, p_samples . format, p_samples . width,
	                                         p_samples . channels, p_samples . rate, p_loudness, p_looping);
	return t_sound != 0 ? new (nothrow) WebClipSound(t_sound) : nil;
}

uint2 OXTClipSound::getplayloudness(OXTClipSound *p_playing)
{
	return s_play_loudness;
}

void OXTClipSound::setplayloudness(OXTClipSound *p_playing, uint2 p_loudness)
{
	s_play_loudness = p_loudness;
	OXTEmscriptenSoundSetVolume(p_loudness);
}
