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

#ifndef __OXT_ANDROID_WINDOW__
#define __OXT_ANDROID_WINDOW__

// The window that an app has on Android: a view of Java's with a bitmap, into which the engine draws
// the stack (mblandroidstack.cpp). With acceleratedRendering the stack is drawn with OpenGL instead
// (mblandroidopengl.h).

#include <jni.h>

// The activity begins and ends (on Android's thread)
void OXTAndroidWindowBegin(void);
void OXTAndroidWindowEnd(JNIEnv *env);

// Android gives the view another bitmap, at another place maybe. Whether it had one before
bool OXTAndroidWindowSetBitmap(JNIEnv *env, int x, int y, jobject bitmap);

// The bitmap, which is nil until there is something to draw into, and its place on the screen. All in
// pixels, bar the stride
struct OXTAndroidBitmap
{
	jobject bitmap;
	int x, y;
	int width, height;
	int stride;
};
const OXTAndroidBitmap& OXTAndroidWindowGetBitmap(void);

// Its place and its size
OXTRectangle OXTAndroidWindowGetBounds(void);

#endif
