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

#ifndef __OXT_IMAGE_BITMAP_H__
#define __OXT_IMAGE_BITMAP_H__

#include "graphics.h"
#include "sysdefs.h"

////////////////////////////////////////////////////////////////////////////////

// An OXTImageBitmap is a non-premultiplied ARGB image, as decoded from the storage format
struct OXTImageBitmap
{
	uint32_t width;
	uint32_t height;
	uint32_t stride;
	uint32_t *data;
	
	bool has_transparency;
	bool has_alpha;
};

struct OXTImageIndexedBitmap
{
	uint32_t width;
	uint32_t height;
	uint32_t stride;
	uint8_t *data;

	uint32_t palette_size;
	uint32_t transparent_index;
	OXTColor *palette;
};

////////////////////////////////////////////////////////////////////////////////

bool OXTImageBitmapCreate(uindex_t p_width, uindex_t p_height, OXTImageBitmap *&r_bitmap);
void OXTImageFreeBitmap(OXTImageBitmap *p_bitmap);
bool OXTImageCopyBitmap(OXTImageBitmap *p_bitmap, OXTImageBitmap *&r_copy);
bool OXTImageCopyBitmapRegion(OXTImageBitmap *p_bitmap, OXTRectangle &p_region, OXTImageBitmap *&r_copy);

void OXTImageBitmapClear(OXTImageBitmap *p_bitmap);
void OXTImageBitmapClearRegion(OXTImageBitmap *p_bitmap, OXTRectangle p_region);
void OXTImageBitmapSet(OXTImageBitmap *p_bitmap, uint32_t p_pixel_value);
void OXTImageBitmapCopyRegionToBitmap(OXTImageBitmap *p_src, OXTImageBitmap *p_dst, int32_t sx, int32_t sy, int32_t dx, int32_t dy, uint32_t sw, uint32_t sh);
void OXTImageBitmapCopyRegionToBitmap(OXTImageBitmap *p_dst, OXTImageBitmap *p_src, OXTPoint p_dst_offset, OXTRectangle p_src_rect);
void OXTImageBitmapCopyRegionToBuffer(OXTImageBitmap *p_bitmap, int32_t p_sx, int32_t p_sy, int32_t p_sw, int32_t p_sh, uindex_t p_buffer_stride, uint8_t *p_buffer);
void OXTImageBitmapCopyRegionFromBuffer(OXTImageBitmap *p_bitmap, OXTRectangle &p_region, const uint8_t *p_buffer, uindex_t p_buffer_stride);

void OXTImageBitmapCheckTransparency(OXTImageBitmap *p_bitmap);
bool OXTImageBitmapHasTransparency(OXTImageBitmap *p_bitmap);
bool OXTImageBitmapHasTransparency(OXTImageBitmap *p_bitmap, bool &r_has_alpha);
uint32_t OXTImageBitmapGetPixel(OXTImageBitmap *p_bitmap, uindex_t x, uindex_t y);
void OXTImageBitmapSetPixel(OXTImageBitmap *p_bitmap, uindex_t x, uindex_t y, uint32_t p_pixel);

void OXTImageBitmapPremultiply(OXTImageBitmap *p_bitmap);
void OXTImageBitmapPremultiplyRegion(OXTImageBitmap *p_bitmap, int32_t p_sx, int32_t p_sy, int32_t p_sw, int32_t p_sh, uint32_t p_pixel_stride, uint32_t *p_pixel_ptr);
void OXTImageBitmapUnpremultiply(OXTImageBitmap *p_bitmap);
void OXTImageBitmapUnpremultiplyChecking(OXTImageBitmap *p_bitmap);
void OXTImageBitmapFixPremultiplied(OXTImageBitmap *p_bitmap);

//////////

bool OXTImageCreateIndexedBitmap(uindex_t p_width, uindex_t p_height, OXTImageIndexedBitmap *&r_indexed);
void OXTImageFreeIndexedBitmap(OXTImageIndexedBitmap *p_bitmap);

bool OXTImageIndexedBitmapHasTransparency(OXTImageIndexedBitmap *p_bitmap);
bool OXTImageIndexedBitmapAddTransparency(OXTImageIndexedBitmap *p_bitmap);

//////////

bool OXTImageConvertIndexedToBitmap(OXTImageIndexedBitmap *p_indexed, OXTImageBitmap *&r_bitmap);
bool OXTImageConvertBitmapToIndexed(OXTImageBitmap *p_bitmap, bool p_ignore_transparent, OXTImageIndexedBitmap *&r_indexed);
bool OXTImageForceBitmapToIndexed(OXTImageBitmap *p_bitmap, bool p_dither, OXTImageIndexedBitmap *&r_indexed);

//////////

void OXTImageBitmapExtractMask(OXTImageBitmap *p_bitmap, void *p_mask, uint32_t p_mask_stride, uint8_t p_threshold);

////////////////////////////////////////////////////////////////////////////////

struct OXTBitmapFrame
{
	OXTImageBitmap *image;
	uint32_t duration;
	
	// IM-2013-10-30: [[ FullscreenMode ]] add density value to image frames
	// IM-2014-08-07: [[ Bug 13021 ]] Split density into x / y scale components
	OXTGFloat x_scale;
	OXTGFloat y_scale;
};

void OXTImageFreeFrames(OXTBitmapFrame *p_frames, uindex_t p_count);

////////////////////////////////////////////////////////////////////////////////

// MW-2013-05-04: Methods to determine the type of potential image data.
bool OXTImageDataIsJPEG(OXTDataRef p_data);
bool OXTImageDataIsPNG(OXTDataRef p_data);
bool OXTImageDataIsGIF(OXTDataRef p_data);
bool OXTImageDataIsBMP(OXTDataRef p_data);

////////////////////////////////////////////////////////////////////////////////

// IM-2014-04-14: [[ ImageRepUpdate ]] Legacy bitmap conversion
OXTGRaster OXTImageBitmapGetOXTGRaster(OXTImageBitmap *p_bitmap, bool p_is_premultiplied);
OXTImageBitmap OXTImageBitmapFromOXTGRaster(const OXTGRaster &p_raster);
bool OXTImageBitmapCopyAsOXTGImage(OXTImageBitmap *p_bitmap, bool p_is_premultiplied, OXTGImageRef &r_image);
bool OXTImageBitmapCopyAsOXTGImageAndRelease(OXTImageBitmap *&x_bitmap, bool p_is_premultiplied, OXTGImageRef &r_image);
// IM-2014-09-02: [[ Bug 13295 ]] Add optional target size param.
bool OXTImageBitmapCreateWithTransformedOXTGImage(OXTGImageRef p_src, OXTGAffineTransform p_transform, OXTGImageFilter p_quality, const OXTGIntegerSize *p_target_size, OXTImageBitmap *&r_bitmap);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_IMAGE_BITMAP_H__
