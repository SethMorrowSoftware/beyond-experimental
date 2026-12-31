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

#ifndef __OXT_BITMAP_EFFECT_BLUR__
#define __OXT_BITMAP_EFFECT_BLUR__

typedef struct OXTBitmapEffectBlur *OXTBitmapEffectBlurRef;

enum OXTBitmapEffectFilter
{
	// The faster (separated) 2*s*w*h algorithm.
	kOXTBitmapEffectFilterFastGaussian,

	// One pass box blur filter
	kOXTBitmapEffectFilterOnePassBox,

	// Two pass box blur filter
	kOXTBitmapEffectFilterTwoPassBox,

	// Three pass box blur filter
	kOXTBitmapEffectFilterThreePassBox
};

// This structure defines the parameters that affect the blur operation. At
// present it is only the radius and quality, but will include spread/range eventually.
struct OXTBitmapEffectBlurParameters
{
	int32_t radius;
	uint8_t spread;
	OXTBitmapEffectFilter filter;
};

// Start a blur effect using the given parameters, returning an opaque state
// object in r_blur.
//
// The output_rect defines the region in the plane for which mask values need
// to be computed. The input_rect defines the region in the plane that the
// provided 'pixels' pointer is defined. When generating the blurred mask, any
// pixels outside of the input region should be considered to be transparent.
// Note that the input pixels are ARGB (32-bit) and it is the alpha channel that
// is being blurred, while only an output mask (8-bit values) is required.
//
// MP-2013-02-05: [[ x64 ]] Change strides to be signed to avoid problems with
//   ptr arithmetic and promotions in 64-bit.
bool OXTBitmapEffectBlurBegin(const OXTBitmapEffectBlurParameters& params, const OXTRectangle& input_rect, const OXTRectangle& output_rect, uint32_t *src_pixels, int32_t src_stride, OXTBitmapEffectBlurRef& r_blur);

// Continue a blur effect by generating the next output scanline.
//
// The mask argument points to a buffer of mask values big enough for a single
// output scanline. (i.e. output_rect . width in size).
//
void OXTBitmapEffectBlurContinue(OXTBitmapEffectBlurRef blur, uint8_t *mask);

// End the blur effect, and clean up any temporary resources.
//
void OXTBitmapEffectBlurEnd(OXTBitmapEffectBlurRef blur);

#endif
