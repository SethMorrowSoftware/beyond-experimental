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

#ifndef __OXT_IMAGE_LOADER_H__
#define __OXT_IMAGE_LOADER_H__

#include "objdefs.h"

// Supported import formats
enum OXTImageLoaderFormat
{
	kOXTImageFormatUnknown,
	
	kOXTImageFormatGIF,
	kOXTImageFormatPNG,
	kOXTImageFormatJPEG,
	kOXTImageFormatMetafile,
	kOXTImageFormatBMP,
	kOXTImageFormatXBM,
	kOXTImageFormatXPM,
	kOXTImageFormatNetPBM,
	kOXTImageFormatXWD,
};

// Abstract class for reading an image in 2 stages - header data then bitmap data
class OXTImageLoader
{
public:
	OXTImageLoader(IO_handle p_stream);
	virtual ~OXTImageLoader();
	
	// Returns the image format understood by the loader
	virtual OXTImageLoaderFormat GetFormat() = 0;
	
	// Returns the width & height of the image
	bool GetGeometry(uint32_t &r_width, uint32_t &r_height);
	// Returns the image hotspot
	bool GetHotSpot(uint32_t &r_x, uint32_t &r_y);
	// Returns the image name or nil if not specified
	bool GetName(OXTStringRef &r_name);
	// Returns the number of frames in the image
	virtual bool GetFrameCount(uint32_t &r_frame_count);
    // Returns the metadata for the image
    bool GetMetadata(OXTImageMetadata &r_metadata);
	// Returns the decoded image bitmap frames
	bool GetFrames(OXTBitmapFrame *&r_frames, uint32_t &r_frame_count);
	
	// Returns the image bitmap frames, transferring ownership to the caller
	bool TakeFrames(OXTBitmapFrame *&r_frames, uint32_t &r_count);
	
	//////////

	// Returns an image loader class that can decode the specified image format
	static bool LoaderForStreamWithFormat(IO_handle p_stream, OXTImageLoaderFormat p_format, OXTImageLoader *&r_loader);
	// Returns an image loader class that can decode the image format identified by the stream contents
	static bool LoaderForStream(IO_handle p_stream, OXTImageLoader *&r_loader);
	// Returns the best guess of the image format based on the contents of the stream
	static bool IdentifyFormat(IO_handle p_stream, OXTImageLoaderFormat &r_format);

protected:
	// Implemented by subclasses to perform the image header loading
	virtual bool LoadHeader(uint32_t &r_width, uint32_t &r_height, uint32_t &r_xhot, uint32_t &r_yhot, OXTStringRef &r_name, uint32_t &r_frame_count, OXTImageMetadata &r_metadata) = 0;
	// Implemented by subclasses to perform the image bitmap frame loading
	virtual bool LoadFrames(OXTBitmapFrame *&r_frames, uint32_t &r_count) = 0;
	
	// Used by subclasses to get the data stream
	IO_handle GetStream();
	
	bool EnsureHeader();
	bool EnsureFrames();
	
private:
	
	bool m_header_loaded;
	bool m_frames_loaded;
	bool m_valid;
	
	IO_handle m_stream;
	
	uint32_t m_width;
	uint32_t m_height;
	uint32_t m_xhot;
	uint32_t m_yhot;
	
	OXTBitmapFrame *m_frames;
	uint32_t m_frame_count;
    
    OXTImageMetadata m_metadata;
	
	OXTStringRef m_name;
};

#endif // __OXT_IMAGE_LOADER_H__
