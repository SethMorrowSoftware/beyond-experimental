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


#ifndef CLIPSOUND_H
#define CLIPSOUND_H

#include "aclipexport.h"

// What plays an audioClip (aclip.h). Each system has a class of its own that does it, in
// lnx-clipsound.cpp, w32-clipsound.cpp, mac-clipsound.mm and em-clipsound.cpp. Servers have
// none, and phones play files instead (mblsound.cpp).

// The samples of a clip, as the clip keeps them
struct OXTClipSamples
{
	const uint8_t *data;
	uint32_t size;
	// One of OXTAudioSampleFormat
	int format;
	uint32_t channels;
	// The bytes of a sample, and how many there are each second
	uint32_t width;
	uint32_t rate;

	// How long they play
	double seconds(void) const;
};

// These samples, of the form that a kOXTAudioFileWave has them in (below), so many thousandths
// as loud, 1000 at the most
void OXTClipSamplesMakeQuieter(uint8_t *x_samples, size_t p_size, uint32_t p_width, uint32_t p_thousandths);

// The playLoudness, of 100, as a volume of 0xFFFF, which Windows has, and back again. Those
// that a playLoudness can be are what they were then
uint2 OXTClipSoundGetVolume(uint2 p_loudness);
uint2 OXTClipSoundGetLoudness(uint2 p_volume);

// The same samples as a sound file, in the form that those who play sounds understand: 8
// bits without a sign, or more with one and the lowest byte first (kOXTAudioFileWave), or
// 8 bits and more with a sign and the highest byte first (kOXTAudioFileAu)
class OXTClipFile
{
public:
	OXTClipFile(void);
	~OXTClipFile(void);
	OXTClipFile(const OXTClipFile&) = delete;
	OXTClipFile& operator = (const OXTClipFile&) = delete;

	// False for samples that nothing can play: ones of more than 24 bits, for example
	bool make(OXTAudioFileContainer p_container, const OXTClipSamples& p_samples);

	const uint8_t *data(void) const { return m_file; }
	size_t size(void) const { return m_size; }

	// What is in it without its first lines (of kOXTAudioFileWave only)
	OXTClipSamples samples(void) const { return m_samples; }

private:
	uint8_t *m_file;
	size_t m_size;
	OXTClipSamples m_samples;
};

// A sound that plays, until it is deleted
class OXTClipSound
{
public:
	// Plays these samples, once or again and again. They are needed no longer than this
	// takes. nil if there is nothing here to play them on.
	static OXTClipSound *play(const OXTClipSamples& p_samples, uint2 p_loudness, bool p_looping);

	virtual ~OXTClipSound(void) {}

	// Whether there is still something to hear. This is asked again and again (PLAY_RATE),
	// so what is given to the system piece by piece is given then
	virtual bool isplaying(void) = 0;

	// `the playLoudness`, from 0 to 100, while this sound plays, or none does (nil)
	static uint2 getplayloudness(OXTClipSound *p_playing);
	static void setplayloudness(OXTClipSound *p_playing, uint2 p_loudness);
};

#endif
