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
#include "objdefs.h"

#include <graphics.h>

//#include "sysdefs.h"
#include "image.h"
//#include "imagebitmap.h"
#include "image_rep.h"

////////////////////////////////////////////////////////////////////////////////

// Image representation using OXTGImageRef
class OXTGImageImageRep : public OXTImageRep
{
public:
	OXTGImageImageRep(OXTGImageRef p_image);
	virtual ~OXTGImageImageRep();
	
	virtual OXTImageRepType GetType();
	virtual uint32_t GetDataCompression();
	
	virtual uindex_t GetFrameCount();
	virtual bool GetFrameDuration(uindex_t p_index, uint32_t &r_duration);
	
	virtual bool LockBitmap(uindex_t p_index, OXTGFloat p_density, OXTImageBitmap *&r_bitmap);
	virtual void UnlockBitmap(uindex_t p_index, OXTImageBitmap *p_bitmap);
	
	virtual bool LockImageFrame(uindex_t p_index, OXTGFloat p_density, OXTGImageFrame& r_frame);
	virtual void UnlockImageFrame(uindex_t p_index, OXTGImageFrame& p_frame);
	
	virtual bool GetGeometry(uindex_t &r_width, uindex_t &r_height);
	
	//////////
	
	virtual bool GetMetadata(OXTImageMetadata& r_metadata);
	
private:
	bool EnsureBitmap();
	void ReleaseBitmap();
	
	OXTGImageFrame m_frame;
	OXTImageBitmap *m_bitmap;
};

////////////////////////////////////////////////////////////////////////////////

OXTGImageImageRep::OXTGImageImageRep(OXTGImageRef p_image) :
    m_bitmap(nil)
{
	m_frame.x_scale = 1.0;
	m_frame.y_scale = 1.0;
	m_frame.image = OXTGImageRetain(p_image);
}

OXTGImageImageRep::~OXTGImageImageRep()
{
	ReleaseBitmap();
	
	OXTGImageRelease(m_frame.image);
	m_frame.image = nil;
}

OXTImageRepType OXTGImageImageRep::GetType()
{
	return kOXTImageRepGImage;
}

uint32_t OXTGImageImageRep::GetDataCompression()
{
	return F_RLE;
}

uindex_t OXTGImageImageRep::GetFrameCount()
{
	return 1;
}

bool OXTGImageImageRep::GetFrameDuration(uindex_t p_index, uint32_t &r_duration)
{
	if (p_index > 0)
		return false;
	
	r_duration = 0;
	return true;
}

bool OXTGImageImageRep::LockBitmap(uindex_t p_index, OXTGFloat p_density, OXTImageBitmap *&r_bitmap)
{
	if (p_index > 0)
		return false;
	
	if (!EnsureBitmap())
		return false;

	Retain();
	
	r_bitmap = m_bitmap;
	
	return true;
}

void OXTGImageImageRep::UnlockBitmap(uindex_t p_index, OXTImageBitmap *p_bitmap)
{
	if (p_index > 0)
		return;
	
	Release();
}

bool OXTGImageImageRep::LockImageFrame(uindex_t p_index, OXTGFloat p_density, OXTGImageFrame &r_frame)
{
	if (p_index > 0)
		return false;
	
	Retain();
	r_frame = m_frame;
	return true;
}

void OXTGImageImageRep::UnlockImageFrame(uindex_t p_index, OXTGImageFrame &p_frame)
{
	if (p_index > 0)
		return;
	
	Release();
}

bool OXTGImageImageRep::GetGeometry(uindex_t &r_width, uindex_t &r_height)
{
	r_width = OXTGImageGetWidth(m_frame.image);
	r_height = OXTGImageGetHeight(m_frame.image);
	
	return true;
}

bool OXTGImageImageRep::GetMetadata(OXTImageMetadata &r_metadata)
{
	OXTMemoryClear(&r_metadata, sizeof(OXTImageMetadata));
	return true;
}

////////////////////////////////////////////////////////////////////////////////

extern bool OXTImageBitmapCreateWithPixels(void *p_pixels, uint32_t p_stride, uint32_t p_width, uint32_t p_height, OXTImageBitmap *&r_bitmap);

bool OXTGImageImageRep::EnsureBitmap()
{
	if (m_bitmap != nil)
		return true;
	
	bool t_success;
	t_success = true;
	
	OXTGRaster t_raster;
	if (t_success)
		t_success = OXTGImageGetRaster(m_frame.image, t_raster);
	
	OXTImageBitmap *t_bitmap;
	t_bitmap = nil;
	
	if (t_success)
		t_success = OXTImageBitmapCreateWithPixels(t_raster.pixels, t_raster.stride, t_raster.width, t_raster.height, t_bitmap);
	
	if (t_success)
	{
		t_bitmap->has_alpha = t_bitmap->has_transparency = t_raster.format == kOXTGRasterFormat_ARGB;
		
		if (t_bitmap->has_transparency)
			OXTImageBitmapUnpremultiply(t_bitmap);
	}
	
	if (t_success)
		m_bitmap = t_bitmap;
	
	return t_success;
}

void OXTGImageImageRep::ReleaseBitmap()
{
	if (m_bitmap != nil)
		OXTImageFreeBitmap(m_bitmap);
	m_bitmap = nil;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTImageRepCreateWithGImage(OXTGImageRef p_image, OXTImageRep *&r_image_rep)
{
	OXTGImageImageRep *t_rep;
	t_rep = new (nothrow) OXTGImageImageRep(p_image);
	
	if (t_rep == nil)
		return false;
	
	r_image_rep = t_rep;
	return true;
}

////////////////////////////////////////////////////////////////////////////////
