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

#include "aclipexport.h"
#include "aclipimport.h"

#include <memory>
#include <string>

// What an audioClip takes of a sound file (aclipimport.h), and that it takes
// nothing from beyond the file's end, whatever a damaged one says of itself.
// (What comes of it in a script is in tests/lcs/core/multimedia/sound-file-kinds)

namespace
{

std::string number(uint32_t p_value, int p_bytes, bool p_big_endian)
{
	std::string t_bytes;
	for (int i = 0; i < p_bytes; i++)
	{
		char t_byte = (char)(p_value >> (8 * i));
		t_bytes . insert(p_big_endian ? t_bytes . begin() : t_bytes . end(), t_byte);
	}
	return t_bytes;
}

std::string big(uint32_t p_value, int p_bytes = 4)
{
	return number(p_value, p_bytes, true);
}

std::string little(uint32_t p_value, int p_bytes = 4)
{
	return number(p_value, p_bytes, false);
}

const std::string kSamples = "0123456789";

std::string wave(void)
{
	return "RIFF" + little(0) + "WAVE" +
	       "LIST" + little(3) + "abc" +
	       "fmt " + little(16) + little(1, 2) + little(2, 2) + little(22050) +
	       little(44100) + little(2, 2) + little(8, 2) +
	       "data" + little(10) + kSamples + "LIST" + little(2) + "de";
}

std::string aiff(void)
{
	return "FORM" + big(0) + "AIFF" +
	       "ANNO" + big(3) + "abc" + std::string(1, '\0') +
	       "COMM" + big(18) + big(2, 2) + big(5) + big(8, 2) +
	       big(0x400D, 2) + big(22050u << 17) + big(0) +
	       "SSND" + big(18) + big(0) + big(0) + kSamples + "ANNO" + big(2) + "de";
}

std::string au(void)
{
	return ".snd" + big(28) + big(10) + big(2) + big(22050) + big(2) + "abcd" + kSamples;
}

// The file as the engine has it: a block of its size and no byte more, so that
// a memory checker sees each read beyond it
bool find(const std::string& p_file, OXTAudioFileSound& r_sound)
{
	std::unique_ptr<uint8_t[]> t_file(new uint8_t[p_file . size()]);
	memcpy(t_file . get(), p_file . data(), p_file . size());
	r_sound = {0, 0, kOXTAudioSampleSignedLinear, 1, 1, 8000};
	return OXTAudioDecodeFile(t_file . get(), p_file . size(), r_sound);
}

// What is found, in words
std::string found(const std::string& p_file)
{
	OXTAudioFileSound t_sound;
	if (!find(p_file, t_sound))
		return "nothing";
	EXPECT_LE(t_sound . start, p_file . size());
	EXPECT_LE(t_sound . size, p_file . size() - t_sound . start);
	return std::to_string(t_sound . channels) + " x " +
	       std::to_string(t_sound . width) + " at " +
	       std::to_string(t_sound . rate) + ": " +
	       p_file . substr(t_sound . start, t_sound . size);
}

} // namespace

TEST(audio_files, whole)
{
	EXPECT_EQ("2 x 1 at 22050: 0123456789", found(wave()));
	EXPECT_EQ("2 x 1 at 22050: 0123456789", found(aiff()));
	EXPECT_EQ("2 x 1 at 22050: 0123456789", found(au()));
	EXPECT_EQ("1 x 1 at 11000: 0123456789", found(kSamples));

	OXTAudioFileSound t_sound;
	EXPECT_TRUE(find(wave(), t_sound));
	EXPECT_EQ(kOXTAudioSampleUnsignedLinear, t_sound . format);
	EXPECT_TRUE(find(aiff(), t_sound));
	EXPECT_EQ(kOXTAudioSampleSignedLinear, t_sound . format);
}

TEST(audio_files, kinds_of_au_samples)
{
	static const struct { uint32_t encoding; int format; int width; } kKinds[] = {
		{0, kOXTAudioSampleMulaw, 1}, {1, kOXTAudioSampleMulaw, 1},
		{2, kOXTAudioSampleSignedLinear, 1}, {3, kOXTAudioSampleSignedLinear, 2},
		{4, kOXTAudioSampleSignedLinear, 3}, {5, kOXTAudioSampleSignedLinear, 3},
		// (of which the engine knows nothing)
		{6, kOXTAudioSampleSignedLinear, 1},
	};
	for (const auto& t_kind : kKinds)
	{
		std::string t_file = au();
		t_file . replace(12, 4, big(t_kind . encoding));
		OXTAudioFileSound t_sound;
		EXPECT_TRUE(find(t_file, t_sound));
		EXPECT_EQ(t_kind . format, t_sound . format) << t_kind . encoding;
		EXPECT_EQ(t_kind . width, t_sound . width) << t_kind . encoding;
	}
}

// An AIFF file's rate is an 80-bit number, of which a clip keeps 16 bits of the
// whole part
TEST(audio_files, rates_of_aiff_files)
{
	static const struct { uint32_t exponent, mantissa; int rate; } kRates[] = {
		{0x400E, 44100u << 16, 44100}, {0x400E, 48000u << 16, 48000},
		{0x400B, 8000u << 19, 8000}, {0x400F, 96000u << 15, 96000 - 65536},
		{0x3FFF, 0xC0000000u, 1}, {0x3FFE, 0x80000000u, 0}, {0, 0, 0},
		{0xC00B, 8000u << 19, 65536 - 8000},
		// No number, and ones that no whole number of 32 bits holds
		{0x7FFF, 0, 0}, {0x401E, 0x80000000u, 0}, {0x7FFE, 0xFFFFFFFFu, 0},
		{0xFFFE, 0xFFFFFFFFu, 0},
	};
	for (const auto& t_rate : kRates)
	{
		std::string t_file = aiff();
		size_t t_at = t_file . find("COMM") + 16;
		t_file . replace(t_at, 6, big(t_rate . exponent, 2) + big(t_rate . mantissa));
		OXTAudioFileSound t_sound;
		EXPECT_TRUE(find(t_file, t_sound));
		EXPECT_EQ(t_rate . rate, t_sound . rate) << std::hex << t_rate . exponent;
	}
}

// Each file cut off at each byte: the samples that are there, or nothing where
// it ends before them
TEST(audio_files, cut_off)
{
	for (const std::string& t_whole : {wave(), aiff(), au()})
	{
		size_t t_samples = t_whole . find(kSamples);
		for (size_t t_size = 12; t_size <= t_whole . size(); t_size++)
		{
			std::string t_file = t_whole . substr(0, t_size);
			if (t_size < t_samples)
				EXPECT_EQ("nothing", found(t_file)) << t_whole . substr(0, 4) << t_size;
			else
				EXPECT_EQ("2 x 1 at 22050: " + t_file . substr(t_samples, kSamples . size()),
				          found(t_file)) << t_whole . substr(0, 4) << t_size;
		}
		// (Too short to say what it is, but for an AU file: that is one from its
		// first 4 bytes on)
		for (size_t t_size = 0; t_size < 12; t_size++)
			found(t_whole . substr(0, t_size));
	}
}

// Each four bytes of each file replaced with numbers that lead out of it, or
// back in it: nothing comes from outside of the file (find()'s block of memory),
// and it ends
TEST(audio_files, damaged)
{
	static const uint32_t kNumbers[] = {
		0, 1, 7, 8, 9, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xFFFFFFFE,
		0xFFFFFFF8, 0xFFFFFFF7, 0xFFFFFFF4, 0xFFFFFFEF, 0xFFFFFFE8, 0xFFFFFF00,
	};
	for (const std::string& t_whole : {wave(), aiff(), au()})
		for (size_t t_at = 4; t_at + 4 <= t_whole . size(); t_at++)
			for (uint32_t t_number : kNumbers)
			{
				std::string t_file = t_whole;
				found(t_file . replace(t_at, 4, big(t_number)));
				found(t_file . replace(t_at, 4, little(t_number)));
			}
}

// The engine's own files come back as they were
TEST(audio_files, that_the_engine_writes)
{
	const uint8_t *t_samples = (const uint8_t *)kSamples . data();
	for (int t_kind : {kOXTAudioFileWave, kOXTAudioFileAiff, kOXTAudioFileAu})
		for (uint32_t t_width = 1; t_width <= 3; t_width++)
		{
			uint32_t t_size = (uint32_t)kSamples . size() / t_width * t_width;
			int t_format = t_kind == kOXTAudioFileWave ? kOXTAudioSampleUnsignedLinear : kOXTAudioSampleSignedLinear;
			uint8_t *t_file;
			size_t t_file_size;
			ASSERT_TRUE(OXTAudioEncodeFile((OXTAudioFileContainer)t_kind, t_samples, t_size,
			                              t_format, 1, t_width, 44100, t_file, t_file_size));
			EXPECT_EQ("1 x " + std::to_string(t_width) + " at 44100: " + kSamples . substr(0, t_size),
			          found(std::string((const char *)t_file, t_file_size)));
			free(t_file);
		}
}
