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

#ifndef __OXT_ANDROID_OPENGL__
#define __OXT_ANDROID_OPENGL__

// The view that shows a stack with acceleratedRendering: Java's OpenGLView, which lies behind the
// view with the bitmap (mblandroidwindow.h) and is seen when that one is hidden

#include <jni.h>
#include <GLES3/gl3.h>
#include "glcontext.h"

// Whether the stack is drawn with OpenGL, and whether one sees that yet
bool OXTAndroidOpenGLIsOn(void);
bool OXTAndroidOpenGLIsVisible(void);
void OXTAndroidOpenGLSetVisible(bool visible);

// The context, nil when the stack is not drawn with OpenGL
OXTGLContextRef OXTPlatformGetOpenGLContext(void);

// Shows what has been drawn
void OXTAndroidOpenGLSwap(void);

////////// On Android's thread, as the surface of the view comes and goes

void OXTAndroidOpenGLSurfaceCreated(JNIEnv *env, jobject view);

// Whether there was no view until now
bool OXTAndroidOpenGLSetView(JNIEnv *env, jobject view);
void OXTAndroidOpenGLForgetView(JNIEnv *env);

////////// And on the engine's thread

void OXTAndroidOpenGLSurfaceReady(bool is_new);
void OXTAndroidOpenGLSurfaceLost(void);

#endif
