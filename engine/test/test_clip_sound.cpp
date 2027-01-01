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

#include <vector>

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "aclip.h"
#include "clipsound.h"

// What plays a clip gets its samples in one of two forms, whichever the clip keeps them in
// (clipsound.h).

namespace
{

template <size_t N> OXTClipSamples samples_of(const uint8_t (&p_bytes)[N], int p_format, uint32_t p_channels, uint32_t p_width)
{
	OXTClipSamples t_samples;
	t_samples . data = p_bytes;
	t_samples . size = N;
	t_samples . format = p_format;
	t_samples . channels = p_channels;
	t_samples . width = p_width;
	t_samples . rate = 8000;
	return t_samples;
}

std::vector<uint8_t> played(const OXTClipSamples& p_samples, uint32_t p_width)
{
	OXTClipFile t_file;
	if (!t_file . make(kOXTAudioFileWave, p_samples))
		return std::vector<uint8_t>();
	OXTClipSamples t_wave = t_file . samples();
	EXPECT_EQ(p_width, t_wave . width);
	EXPECT_EQ(p_samples . channels, t_wave . channels);
	EXPECT_EQ(p_samples . rate, t_wave . rate);
	EXPECT_EQ(kOXTAudioSampleUnsignedLinear, t_wave . format);
	return std::vector<uint8_t>(t_wave . data, t_wave . data + t_wave . size);
}

typedef std::vector<uint8_t> Bytes;

}

TEST(clip_sound, formats_are_those_of_a_clip)
{
	EXPECT_EQ((int)AF_SLINEAR, (int)kOXTAudioSampleSignedLinear);
	EXPECT_EQ((int)AF_MULAW, (int)kOXTAudioSampleMulaw);
	EXPECT_EQ((int)AF_ULINEAR, (int)kOXTAudioSampleUnsignedLinear);
}

TEST(clip_sound, samples_are_as_players_want_them)
{
	static const uint8_t kEight[] = { 0x00, 0x7F, 0x80, 0xFF };
	EXPECT_EQ((Bytes { 0x80, 0xFF, 0x00, 0x7F }), played(samples_of(kEight, AF_SLINEAR, 1, 1), 1));
	EXPECT_EQ((Bytes { 0x00, 0x7F, 0x80, 0xFF }), played(samples_of(kEight, AF_ULINEAR, 1, 1), 1));

	static const uint8_t kSixteen[] = { 0x12, 0x34, 0xFE, 0xDC };
	EXPECT_EQ((Bytes { 0x34, 0x12, 0xDC, 0xFE }), played(samples_of(kSixteen, AF_SLINEAR, 2, 2), 2));
	EXPECT_EQ((Bytes { 0x12, 0x34, 0xFE, 0xDC }), played(samples_of(kSixteen, AF_ULINEAR, 2, 2), 2));

	static const uint8_t kMore[] = { 0x12, 0x34, 0x56, 0xFE, 0xDC, 0xBA };
	EXPECT_EQ((Bytes { 0x56, 0x34, 0x12, 0xBA, 0xDC, 0xFE }), played(samples_of(kMore, AF_SLINEAR, 1, 3), 3));

	// (G.711's silence, and the loudest there is)
	static const uint8_t kMulaw[] = { 0xFF, 0x80 };
	EXPECT_EQ((Bytes { 0x00, 0x00, 0x7C, 0x7D }), played(samples_of(kMulaw, AF_MULAW, 1, 1), 2));
}

TEST(clip_sound, file_is_made_again)
{
	static const uint8_t kOne[] = { 1, 2 }, kOther[] = { 3 };
	OXTClipFile t_file;
	EXPECT_EQ(nullptr, t_file . data());
	ASSERT_TRUE(t_file . make(kOXTAudioFileWave, samples_of(kOne, AF_ULINEAR, 1, 1)));
	EXPECT_EQ(2u, t_file . samples() . size);
	ASSERT_TRUE(t_file . make(kOXTAudioFileWave, samples_of(kOther, AF_ULINEAR, 1, 1)));
	EXPECT_EQ(1u, t_file . samples() . size);
	EXPECT_EQ(3, t_file . samples() . data[0]);
	ASSERT_TRUE(t_file . make(kOXTAudioFileAu, samples_of(kOne, AF_ULINEAR, 1, 1)));
	EXPECT_EQ(26u, t_file . size());
	EXPECT_EQ(0, memcmp(t_file . data(), ".snd", 4));
}

TEST(clip_sound, what_nothing_can_play)
{
	static const uint8_t kBytes[] = { 1, 2, 3, 4, 5, 6, 7, 8 };
	OXTClipFile t_file;
	EXPECT_FALSE(t_file . make(kOXTAudioFileWave, samples_of(kBytes, AF_ULINEAR, 1, 4)));
	EXPECT_FALSE(t_file . make(kOXTAudioFileWave, samples_of(kBytes, AF_ULINEAR, 1, 0)));
	EXPECT_FALSE(t_file . make(kOXTAudioFileWave, samples_of(kBytes, AF_ULINEAR, 0, 1)));
	EXPECT_EQ(nullptr, t_file . data());
}

TEST(clip_sound, length_in_seconds)
{
	static const uint8_t kBytes[4000] = { 0 };
	EXPECT_DOUBLE_EQ(0.5, samples_of(kBytes, AF_ULINEAR, 1, 1) . seconds());
	EXPECT_DOUBLE_EQ(0.125, samples_of(kBytes, AF_ULINEAR, 2, 2) . seconds());
	// (One that cannot be played is over at once)
	EXPECT_DOUBLE_EQ(0.0, samples_of(kBytes, AF_ULINEAR, 0, 1) . seconds());
	EXPECT_DOUBLE_EQ(0.0, samples_of(kBytes, AF_ULINEAR, 1, 0) . seconds());
}

TEST(clip_sound, samples_are_made_quieter)
{
	struct { uint32_t width, thousandths; Bytes before, after; } kCases[] =
	{
		// (8 bits: 128 is silence)
		{ 1, 500, { 0, 64, 128, 192, 255 }, { 64, 96, 128, 160, 191 } },
		{ 1, 0, { 0, 128, 255 }, { 128, 128, 128 } },
		{ 1, 1000, { 0, 128, 255 }, { 0, 128, 255 } },
		{ 1, 2000, { 0, 128, 255 }, { 0, 128, 255 } },
		// 0x7FFE, -0x8000, -2 and 0
		{ 2, 500, { 0xFE, 0x7F, 0x00, 0x80, 0xFE, 0xFF, 0, 0 }, { 0xFF, 0x3F, 0x00, 0xC0, 0xFF, 0xFF, 0, 0 } },
		{ 2, 0, { 0xFE, 0x7F, 0x00, 0x80 }, { 0, 0, 0, 0 } },
		// 0x7FFFFE, -0x800000 and -2
		{ 3, 500, { 0xFE, 0xFF, 0x7F, 0, 0, 0x80, 0xFE, 0xFF, 0xFF }, { 0xFF, 0xFF, 0x3F, 0, 0, 0xC0, 0xFF, 0xFF, 0xFF } },
		{ 3, 1, { 0xE8, 0x03, 0 }, { 1, 0, 0 } },
	};
	for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); i++)
	{
		Bytes t_samples = kCases[i] . before;
		OXTClipSamplesMakeQuieter(t_samples . data(), t_samples . size(), kCases[i] . width, kCases[i] . thousandths);
		EXPECT_EQ(kCases[i] . after, t_samples) << i;
	}
}

// A script reads back what it has set. On Windows 0, 20, 40, 60 and 80 were one more
TEST(clip_sound, loudness_is_read_back_as_it_was_set)
{
	for (int t_loudness = 0; t_loudness <= 100; t_loudness++)
	{
		int t_volume = OXTClipSoundGetVolume((uint2)t_loudness);
		EXPECT_EQ(t_loudness * 0xFFFF / 100, t_volume);
		// (a system can keep it as another kind of number)
		for (int t_beside = -2; t_beside <= 2; t_beside++)
			if (t_volume + t_beside >= 0 && t_volume + t_beside <= 0xFFFF)
			{
				EXPECT_EQ(t_loudness, OXTClipSoundGetLoudness((uint2)(t_volume + t_beside))) << t_volume + t_beside;
			}
	}
}

// Any other volume, which the user has set, is what it was
TEST(clip_sound, loudness_of_other_volumes)
{
	int t_others = 0;
	for (int t_volume = 0; t_volume <= 0xFFFF; t_volume++)
	{
		int t_before = OXTU_min(t_volume * 100 / 0xFFFF + 1, 100);
		int t_now = OXTClipSoundGetLoudness((uint2)t_volume);
		if (t_now == t_before)
			continue;
		// (just above a whole hundredth)
		EXPECT_EQ(t_before - 1, t_now) << t_volume;
		EXPECT_LE(t_volume * 100 % 0xFFFF, 200) << t_volume;
		t_others++;
	}
	EXPECT_LE(t_others, 300);
}
