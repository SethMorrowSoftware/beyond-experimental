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

#include "graphics.h"
#include "graphics_util.h"

#include "mblandroidwindow.h"

#include <android/bitmap.h>
#include <pthread.h>

// The window of the app: the view and its bitmap (mblandroidwindow.h)

////////////////////////////////////////////////////////////////////////////////

// The bitmap containing the current visible state of the view
static OXTAndroidBitmap s_bitmap = {nullptr, 0, 0, 0, 0, 0};
static pthread_mutex_t s_bitmap_mutex;

////////////////////////////////////////////////////////////////////////////////

void OXTAndroidWindowBegin(void)
{
	// Clear the bitmap properties
	s_bitmap.bitmap = nil;
	s_bitmap.width = 0;
	s_bitmap.height = 0;

	// Initialize bitmap mutex
	pthread_mutex_init(&s_bitmap_mutex, NULL);
}

void OXTAndroidWindowEnd(JNIEnv *env)
{
	// Finalize bitmap mutex
	pthread_mutex_destroy(&s_bitmap_mutex);

	// Free the global bitmap ref (if any)
	if (s_bitmap.bitmap != nullptr)
	{
		env -> DeleteGlobalRef(s_bitmap.bitmap);
		s_bitmap.bitmap = nullptr;
	}
}

bool OXTAndroidWindowSetBitmap(JNIEnv *env, int x, int y, jobject bitmap)
{
	bool t_had_one;
	t_had_one = (s_bitmap.bitmap != nil);

	if (s_bitmap.bitmap != nil)
	{
		env -> DeleteGlobalRef(s_bitmap.bitmap);
		s_bitmap.bitmap = nil;
	}

	s_bitmap.bitmap = env -> NewGlobalRef(bitmap);

	AndroidBitmapInfo t_info;
	AndroidBitmap_getInfo(env, bitmap, &t_info);
	s_bitmap.width = t_info . width;
	s_bitmap.height = t_info . height;
	s_bitmap.stride = t_info . stride;
	
	s_bitmap.x = x;
	s_bitmap.y = y;

	return t_had_one;
}

const OXTAndroidBitmap& OXTAndroidWindowGetBitmap(void)
{
	return s_bitmap;
}

OXTRectangle OXTAndroidWindowGetBounds(void)
{
	return OXTRectangleMake(s_bitmap.x, s_bitmap.y, s_bitmap.width, s_bitmap.height);
}
