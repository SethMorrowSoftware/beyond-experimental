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

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtio.h"


#include "printer.h"
#include "scriptflow.h"
#include "globals.h"
#include "scriptresult.h"
#include "currentstacks.h"
#include "engine-settings.h"
#include "startup.h"
#include "callstack.h"
#include "dispatch.h"
#include "stack.h"
#include "card.h"
#include "field.h"
#include "notify.h"
#include "wakeup.h"
#include "statemnt.h"
#include "funcs.h"
#include "eventqueue.h"
#include "mode.h"
#include "osspec.h"
#include "redraw.h"
#include "region.h"
#include "font.h"

#include "mbldc.h"

#include "mblandroidutil.h"
#include "mblandroidjava.h"

#include "mblnotification.h"

#include "graphics.h"
#include "resolution.h"
#include "exec-interface.h"

#include <jni.h>
#include "oxtmanagedpthread.h"
#include <android/log.h>
#include <android/bitmap.h>
#include <GLES3/gl3.h>
#include <unistd.h>
#include <atomic>

#include "libscript/script.h"

#include "glcontext.h"

////////////////////////////////////////////////////////////////////////////////

// Various globals depended on by other parts of the engine.


typedef void (*co_yield_callback_t)(void *);

////////////////////////////////////////////////////////////////////////////////

// These hold the current state of events and messages. revMobile uses a
// 'single-window' model. There is only ever one window displayed at a time,
// and the display history of open stacks is stored to ensure appropriate ones
// get revealed at the point of the top-most stack closing.

// The android port uses two threads in a co-operative fashion to handle the
// fact we don't have direct access to the run-loop. The Android UI runs on one
// thread, while the engine runs on its own.

static OXTManagedPThread s_android_ui_thread;
static OXTManagedPThread s_android_engine_thread;

static OXTManagedPThread *s_coroutine_thread;
static pthread_mutex_t s_coroutine_mutex;
static pthread_cond_t s_coroutine_condition;

// Resolved method ids
static jmethodID s_schedule_wakeup_method = 0;
// OXT-Beyond: Engine.breakWait, or 0 with Classes that have none
static jmethodID s_break_wait_method = 0;
static jmethodID s_invalidate_method = 0;
static jmethodID s_openglview_start_method = 0;
static jmethodID s_openglview_finish_method = 0;
static jmethodID s_openglview_swap_method = 0;
static jmethodID s_openglview_configure_method = 0;

// OXT-Beyond: the OpenGL ES version of the context this engine draws in
// (glcontext.cpp and tilecachegl3.x.cpp are OpenGL ES 3 code, and
// kernel.gyp links -lGLESv3), which OpenGLView.startGLES(int) makes. Its
// start() makes the OpenGL ES 1 context of LiveCode 9.6.3's engine, which
// the Java layer also serves. tools/ci/android_java.py jni checks this
// against the OpenGL ES library a built engine loads.
static const jint kOXTAndroidOpenGLESVersion = 3;

// The Java VM that we are bound to. This is set in the JNI_OnLoad startup
// function.
static JavaVM *s_java_vm = nullptr;
// The JNIEnv for the android UI thread.
static JNIEnv *s_android_ui_env = nullptr;
// The JNI environment pointer *for our auxiliary thread*. This only has lifetime
// as long as 'mobile_main' is running.
static JNIEnv *s_java_env = nullptr;

// Wakeup vars - used to determine whether to post a wakeup message on yield
// to android.
static bool s_schedule_wakeup = false;
static uint32_t s_schedule_wakeup_timeout = 0;
static bool s_schedule_wakeup_breakable = false;
static bool s_schedule_wakeup_was_broken = false;

static co_yield_callback_t s_yield_callback = nullptr;
static void *s_yield_callback_context = nullptr;

// The bitmap containing the current visible state of the view
static jobject s_android_bitmap = nullptr;
static int s_android_bitmap_loc_x = 0;
static int s_android_bitmap_loc_y = 0;
static int s_android_bitmap_width = 0;
static int s_android_bitmap_height = 0;
static int s_android_bitmap_stride = 0;
static pthread_mutex_t s_android_bitmap_mutex;

// The dirty region of the bitmap
static OXTGRegionRef s_android_bitmap_dirty_region = nil;
static OXTRectangle s_android_bitmap_dirty;

// If non-nil, then we are in opengl mode.
static bool s_android_opengl_enabled = false;
static bool s_android_opengl_visible = false;
static jobject s_android_opengl_view = nullptr;
static OXTGLContextRef s_android_opengl_context = nil;

// This is the JNI reference to our display/view instance.
static jobject s_android_activity = nullptr;
static jobject s_android_container = nullptr;
static jobject s_android_view = nullptr;
static jobject s_android_view_class = nullptr;
static jobject s_android_class_loader = nullptr;

// If this is false, then it means the engine broke somehow.
static bool s_engine_running = false;

// OXT-Beyond: whether the engine thread has finished (co_leave_engine),
// which doDestroy waits for
static bool s_engine_left = false;

////////////////////////////////////////////////////////////////////////////////

// IM-2014-01-31: [[ HiDPI ]] Refactor view_platform_updatewindowwithcallback to use
//   view_platform_updatewindow method
static OXTStackUpdateCallback s_updatewindow_callback = nullptr;
static void *s_updatewindow_context = nullptr;

////////////////////////////////////////////////////////////////////////////////

static void android_process(void);

static OXTRectangle android_view_get_bounds(void);

void OXTAndroidCustomFontsLoad();
float android_font_measure_text(void *p_font, const char *p_text, uint32_t p_text_length, bool p_is_unicode);


static void co_enter_engine(void);
static void co_leave_engine(void);
static void co_yield_to_engine(void);
static void co_yield_to_android(void);
static bool co_yield_to_android_and_wait(double sleep, bool wake_on_event);
void co_yield_to_android_and_call(co_yield_callback_t callback, void *context);

static void revandroid_scheduleWakeUp(JNIEnv *env, jobject object, int32_t timeout, bool breakable);
static void revandroid_invalidate(JNIEnv *env, jobject object, int32_t left, int32_t top, int32_t right, int32_t bottom);
static bool revandroid_getAssetOffsetAndLength(JNIEnv *env, jobject object, const char *p_filename, int32_t& r_offset, int32_t& r_length);

////////////////////////////////////////////////////////////////////////////////

// IM-2014-01-31: [[ HiDPI ]] Return the screen pixel density
OXTGFloat OXTAndroidGetSystemScale(void)
{
	OXTGFloat t_scale;
	OXTAndroidEngineCall("getPixelDensity", "f", &t_scale);
	
	return t_scale;
}

////////////////////////////////////////////////////////////////////////////////

void OXTResPlatformInitPixelScaling(void)
{
}

// IM-2014-01-31: [[ HiDPI ]] Pixel scaling supported on android
bool OXTResPlatformSupportsPixelScaling(void)
{
	return true;
}

// IM-2014-01-31: [[ HiDPI ]] Pixel scaling cannot be disabled on Android
bool OXTResPlatformCanChangePixelScaling(void)
{
	return false;
}

// IM-2014-01-31: [[ HiDPI ]] The pixelScale can be set on Android
bool OXTResPlatformCanSetPixelScale(void)
{
	return true;
}

//////////

// IM-2014-01-31: [[ HiDPI ]] The default pixel scale on android is the display density
OXTGFloat OXTResPlatformGetDefaultPixelScale(void)
{
	return OXTAndroidGetSystemScale();
}

// IM-2014-03-14: [[ HiDPI ]] UI scale is 1.0 on Android
OXTGFloat OXTResPlatformGetUIDeviceScale(void)
{
	return 1.0;
}

// IM-2014-01-31: [[ HiDPI ]] On Android use the configured pixelScale
OXTGFloat OXTScreenDC::logicaltoscreenscale(void)
{
	return OXTResGetPixelScale();
}

//////////

void OXTResPlatformHandleScaleChange(void)
{
	// IM-2014-01-31: [[ HiDPI ]] Update the main stack geometry
	static_cast<OXTScreenDC *>(OXTscreen) -> do_fit_window(false, true);
}

////////////////////////////////////////////////////////////////////////////////

void OXTAndroidInvalidateBitmapRect(const OXTGIntegerRectangle &p_rect)
{
	s_android_ui_env -> CallVoidMethod(s_android_view, s_invalidate_method,
									   p_rect.origin.x, p_rect.origin.y,
									   p_rect.origin.x + p_rect.size.width,
									   p_rect.origin.y + p_rect.size.height);
}

bool OXTAndroidInvalidateBitmapCallback(void *p_context, const OXTGIntegerRectangle &p_rect)
{
	OXTAndroidInvalidateBitmapRect(p_rect);

	return true;
}

// IM-2014-06-11: [[ GraphicsPerformance ]] Call invalidate method on Java bitmap view
void OXTAndroidInvalidateBitmapRegion(OXTGRegionRef p_region)
{
	OXTGRegionIterate(p_region, OXTAndroidInvalidateBitmapCallback, nil);
}

////////////////////////////////////////////////////////////////////////////////

Boolean OXTScreenDC::open(void)
{
	common_open();

	// We don't need to do anything to initialize the view, as that is done
	// by the Java wrapper.

	// IM-2014-01-31: [[ HiDPI ]] Initialise updatewindow callback to nil
	s_updatewindow_callback = nil;
	s_updatewindow_context = nil;
	
	return True;
}

Boolean OXTScreenDC::close(Boolean p_force)
{
	return True;
}

//////////

bool OXTScreenDC::hasfeature(OXTPlatformFeature p_feature)
{
	return false;
}

OXTNameRef OXTScreenDC::getdisplayname(void)
{
	return OXTN_android;
}

OXTNameRef OXTScreenDC::getvendorname(void)
{
	return OXTN_android;
}

uint2 OXTScreenDC::device_getwidth()
{
	return 320;
}

uint2 OXTScreenDC::device_getheight()
{
	return 480;
}

uint2 OXTScreenDC::getwidthmm()
{
	return 32;
}

uint2 OXTScreenDC::getheightmm()
{
	return 48;
}

uint2 OXTScreenDC::getmaxpoints()
{
	return 4096;
}

uint2 OXTScreenDC::getvclass()
{
	return TrueColor;
}

uint2 OXTScreenDC::getdepth()
{
	return 32;
}

uint2 OXTScreenDC::getpad()
{
	return 32;
}

Window OXTScreenDC::getroot()
{
	return NULL;
}

// IM-2014-01-31: [[ HiDPI ]] Refactor to return display rects in logical coords and include pixel scale
bool OXTScreenDC::platform_getdisplays(bool p_effective, OXTDisplayList& x_displays)
{
	OXTRectangle t_viewport, t_workarea;

	OXTAutoStringRef t_rect_string;
	int2 t_left, t_top, t_right, t_bottom;

	// The workarea is the rect of the screen
	// not covered by any OS furniture, the viewport the whole area of the sreen.

	// IM-2013-11-15: [[ Bug 10485 ]] Use appropriate java method to get (effective) working screenrect
	if (p_effective)
		OXTAndroidEngineCall("getEffectiveWorkareaAsString", "x", &(&t_rect_string));
	else
        OXTAndroidEngineCall("getWorkareaAsString", "x", &(&t_rect_string));
	OXTU_stoi2x4(*t_rect_string, t_left, t_top, t_right, t_bottom);

	t_workarea = OXTRectangleMake(t_left, t_top, t_right - t_left, t_bottom - t_top);

    OXTAutoStringRef t_viewport_string;
	OXTAndroidEngineCall("getViewportAsString", "x", &(&t_viewport_string));
	OXTU_stoi2x4(*t_viewport_string, t_left, t_top, t_right, t_bottom);

	t_viewport = OXTRectangleMake(t_left, t_top, t_right - t_left, t_bottom - t_top);

	// IM-2014-01-31: [[ HiDPI ]] Convert screen to logical coords
	t_viewport = OXTScreenDC::screentologicalrect(t_viewport);
	t_workarea = OXTScreenDC::screentologicalrect(t_workarea);

	OXTLog("getdisplays(effective=%s): workarea(%d,%d,%d,%d) viewport(%d,%d,%d,%d)", p_effective?"true":"false",
		  t_workarea.x, t_workarea.y, t_workarea.width, t_workarea.height,
		  t_viewport.x, t_viewport.y, t_viewport.width, t_viewport.height);

	x_displays . add(t_viewport, t_workarea, OXTAndroidGetSystemScale());
	return true;
}

// IM-2014-01-31: [[ HiDPI ]] Display info updating not yet implemented on Android
bool OXTScreenDC::platform_displayinfocacheable(void)
{
	return true;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTScreenDC::platform_getwindowgeometry(Window w, OXTRectangle &r_rect)
{
	OXTRectangle t_rect;
	if (!device_getwindowgeometry(w, t_rect))
		return false;
	
	// IM-2014-01-31: [[ HiDPI ]] Convert screen to logical coords
	r_rect = screentologicalrect(t_rect);
	
	return true;
}

bool OXTScreenDC::device_getwindowgeometry(Window w, OXTRectangle &drect)
{
	drect = android_view_get_bounds();
	return true;
}

void *OXTScreenDC::GetNativeWindowHandle(Window p_window)
{
	if (p_window == nil)
		return nil;
	
	return s_android_container;
}

////////////////////////////////////////////////////////////////////////////////

void OXTScreenDC::beep(void)
{
	OXTAndroidEngineRemoteCall("doBeep", "vi", nil, 1);
}

bool OXTScreenDC::setbeepsound(OXTStringRef p_beep_sound)
{
	return false;
}

bool OXTScreenDC::getbeepsound(OXTStringRef& r_beep_sound)
{
	r_beep_sound = OXTValueRetain(kOXTEmptyString);
	return true;
}

void OXTScreenDC::getbeep(uint4 property, int4& r_value)
{
}

void OXTScreenDC::setbeep(uint4 property, int4 beep)
{
}

////////////////////////////////////////////////////////////////////////////////

OXTImageBitmap *OXTScreenDC::snapshot(OXTRectangle &r, uint4 window, OXTStringRef displayname, OXTPoint *size)
{
	// scale rectangle from logical -> device coords
	OXTRectangle t_rect;
	t_rect = logicaltoscreenrect(r);
	
	// don't scale size - we want the bitmap to be sized to logical coords.
	int16_t t_size_width, t_size_height;
	if (size != nil)
	{
		t_size_width = size->x;
		t_size_height = size->y;
	}
	else
	{
		t_size_width = r.width;
		t_size_height = r.height;
	}
	
	jobject t_bitmap;
	// get snapshot image as java Bitmap object
	OXTAndroidEngineRemoteCall("getSnapshotBitmapAtSize", "oiiiiii", &t_bitmap, t_rect.x, t_rect.y, t_rect.width, t_rect.height, t_size_width, t_size_height);
	if (t_bitmap == nil)
		return nil;
	
	// read Bitmap info & data into OXTImageBitmap struct
	JNIEnv *env;
	env = OXTJavaGetThreadEnv();
	AndroidBitmapInfo t_info;
	AndroidBitmap_getInfo(env, t_bitmap, &t_info);
	
	OXTImageBitmap t_imagebitmap;
	t_imagebitmap.width = t_info.width;
	t_imagebitmap.height = t_info.height;
	t_imagebitmap.stride = t_info.stride;
	
	if (AndroidBitmap_lockPixels(env, t_bitmap, (void**)&t_imagebitmap.data) < 0)
		return nil;
	
	OXTImageBitmapCheckTransparency(&t_imagebitmap);
	
	OXTImageBitmap *t_copy;
	t_copy = nil;
	
	// return a copy of the image bitmap
	OXTImageCopyBitmap(&t_imagebitmap, t_copy);
	
	AndroidBitmap_unlockPixels(env, t_bitmap);
	
	return t_copy;
}

////////////////////////////////////////////////////////////////////////////////

// Whether the wait has been broken since it last looked what there is to do. It
// need not be broken again then, which is a call of Java each time.
static std::atomic<bool> s_woken(false);

bool OXTWakeUpInitialize(void)
{
	return true;
}

void OXTWakeUp(void)
{
	if (!s_woken.exchange(true))
		OXTAndroidBreakWait();
}

Boolean OXTScreenDC::wait(real8 duration, Boolean dispatch, Boolean anyevent)
{
    OXTDeletedObjectsEnterWait(dispatch);
    
	real8 curtime = clocktime();

	if (duration < 0.0)
		duration = 0.0;

	real8 exittime = curtime + duration;

	Boolean abort = False;
	Boolean reset = False;
	Boolean done = False;

	m_wait_depth++;

	do
	{
		s_java_env->PushLocalFrame(0);

		// IM-2014-03-06: [[ revBrowserCEF ]] Call additional runloop callbacks
		DoRunloopActions();

        // MM-2015-06-05: [[ MobileSockets ]] Dispatch any waiting notifications.
        // (What comes from now on breaks the wait again.)
        s_woken.exchange(false);
        if (OXTNotifyDispatch(dispatch == True) && anyevent)
        {
			s_java_env->PopLocalFrame(nullptr);
            break;
        }

		real8 eventtime = exittime;
		if (handlepending(curtime, eventtime, dispatch))
		{
			if (anyevent)
				done = True;

			if (OXTEngineIsQuitting())
			{
			s_java_env->PopLocalFrame(nullptr);
				abort = True;
				break;
			}
		}

		if (dispatch && OXTEventQueueDispatch())
		{
			if (anyevent)
			{
				s_java_env->PopLocalFrame(nullptr);
				done = True;
				break;
			}

			if (OXTEngineIsQuitting())
			{
				s_java_env->PopLocalFrame(nullptr);
				abort = True;
				break;
			}
		}

		// MW-2012-09-19: [[ Bug 10218 ]] Make sure we update the screen in case
		//   any engine event handling methods need us to.
		OXTRedrawUpdateScreen();

		s_java_env->PopLocalFrame(nullptr);

		// Get the time now
		curtime = clocktime();

		// And work out how long to sleep for.
		real8 t_sleep;
		t_sleep = 0.0;
		if (curtime >= exittime)
			done = True;
		else if (!done && eventtime > curtime)
			t_sleep = OXTMin(eventtime - curtime, exittime - curtime);

		// At this point we yield to android, requesting that we get control back
		// within the specified time.
		bool t_broken;
		//OXTLog("Yielding to android for %lf (anyevent = %d)", t_sleep, anyevent);
		t_broken = co_yield_to_android_and_wait(t_sleep, anyevent);
		//OXTLog("Control returned to engine (broken = %d)", t_broken);

		// If the wait was broken before timeout and we are qutting on any
		// event, we are done.
		if (t_broken && anyevent)
			done = True;

		// If 'quit' has been set then we must have got a finalization request
		// OXT-Beyond: and so has the engine once Android has destroyed the
		// activity (doDestroy): a wait ends there, aborted as for quit, and
		// a script's wait raises the wait error ("wait: aborted") where it
		// waited out its time before, while doDestroy held Android's thread,
		// and Android called the app not responding (a density change in the
		// probe's 20 s wait, run 42558963714 of android-engine.yml). In
		// LiveCode 9.6.3 the app hung there for good (doDestroy says why), so
		// no script went on after its wait either
		if (OXTEngineIsQuitting() || !s_engine_running)
		{
			abort = True;
			break;
		}
	}
	while(!done);

	m_wait_depth--;

	// MW-2012-09-19: [[ Bug 10218 ]] Make sure we update the screen in case
	//   any engine event handling methods need us to.
	OXTRedrawUpdateScreen();
    
    OXTDeletedObjectsLeaveWait(dispatch);
    
	return abort;
}

// MW-2011-08-16: [[ Wait ]] This is a no-op on Android at the moment.
void OXTScreenDC::pingwait(void)
{
	OXTAndroidEngineRemoteCall("wakeEngineThread", "v", nil);
}

////////////////////////////////////////////////////////////////////////////////

extern int32_t OXTInterfaceAndroidKeyboardEnumFromOXTExecEnum(OXTInterfaceKeyboardType p_type);
extern int32_t OXTInterfaceAndroidReturnKeyTypeEnumFromOXTExecEnum(OXTInterfaceReturnKeyType p_type);
void OXTScreenDC::activateIME(Boolean activate)
{
    int32_t t_keyboard_type = 0;
    intenum_t t_field_keyboard_type = kOXTInterfaceKeyboardTypeNone;
    
    int32_t t_return_key_type = 0;
    intenum_t t_field_return_key_type = kOXTInterfaceReturnKeyTypeNone;
    
    if (OXTField *t_field = OXTField::getactive())
    {
        t_field_keyboard_type = t_field->getkeyboardtype();
        t_field_return_key_type = t_field->getreturnkeytype();
    }
    
    if (t_field_keyboard_type != kOXTInterfaceKeyboardTypeNone)
    {
        t_keyboard_type = OXTInterfaceAndroidKeyboardEnumFromOXTExecEnum(static_cast<OXTInterfaceKeyboardType>(t_field_keyboard_type));
    }
    
    if (t_field_return_key_type != kOXTInterfaceReturnKeyTypeNone)
    {
        t_return_key_type = OXTInterfaceAndroidReturnKeyTypeEnumFromOXTExecEnum(static_cast<OXTInterfaceReturnKeyType>(t_field_return_key_type));
    }
    
    OXTAndroidEngineRemoteCall("setTextInputVisible", "vbii", nil, activate, t_keyboard_type, t_return_key_type);
}

void OXTScreenDC::closeIME()
{
}

////////////////////////////////////////////////////////////////////////////////

void OXTScreenDC::do_take_focus(void)
{
}

void OXTScreenDC::do_fit_window(bool p_immediate_resize, bool p_post_message)
{
	if (m_current_window == nil)
		return;

	// Make sure view is configured to be the right size...
	OXTRectangle drect;
	drect = android_view_get_bounds();

	// IM-2014-03-03: [[ Bug 11836 ]] Store window topleft in logical coords
	OXTPoint t_topleft;
	t_topleft = OXTPointMake(drect.x, drect.y);

	t_topleft = screentologicalpoint(t_topleft);

	m_window_left = t_topleft . x;
	m_window_top = t_topleft . y;

	if (p_post_message)
	{
		if (p_immediate_resize)
		{
			// IM-2014-01-31: [[ HiDPI ]] Ensure stack view is updated with the current pixel scale
			((OXTStack*)m_current_window)->view_setbackingscale(OXTResGetPixelScale());
			((OXTStack *)m_current_window) -> view_configure(true);
		}
		else
		{
			// IM-2014-02-14: [[ HiDPI ]] Post backing scale changes with window reshape message
			OXTEventQueuePostWindowReshape((OXTStack *)m_current_window, OXTResGetPixelScale());
		}

		// When we get a resize from android, we need to redraw the whole thing
		// as the buffer will have changed!
		((OXTStack *)m_current_window) -> dirtyrect(((OXTStack *)m_current_window) -> getcurcard() -> getrect());
	}
}

void OXTScreenDC::refresh_current_window(void)
{
    if (m_current_window == nil)
        return;
    
    OXTStack *t_stack = (OXTStack *)m_current_window;
    
    t_stack -> dirtyrect(t_stack -> view_getstackvisiblerect());
}

Window OXTScreenDC::get_current_window(void)
{
	return m_current_window;
}

////////////////////////////////////////////////////////////////////////////////

void OXTScreenDC::getsystemappearance(OXTSystemAppearance &r_appearance)
{
	int t_system_appearance;
	OXTAndroidEngineRemoteCall("getSystemAppearance", "i", &t_system_appearance);
	
	r_appearance = static_cast<OXTSystemAppearance>(t_system_appearance);
}

////////////////////////////////////////////////////////////////////////////////

static OXTRectangle android_view_get_bounds(void)
{
	return OXTRectangleMake(s_android_bitmap_loc_x, s_android_bitmap_loc_y, s_android_bitmap_width, s_android_bitmap_height);
}

////////////////////////////////////////////////////////////////////////////////

// MM-2014-07-31: [[ ThreadedRendering ]] Updated to use the new stack surface API.
class OXTAndroidStackSurface: public OXTStackSurface
{
	OXTGRegionRef m_region;
	void *m_pixels;

public:
	OXTAndroidStackSurface(OXTGRegionRef p_region)
	{
		m_region = p_region;
		m_pixels = nil;
    }

	bool Lock(void)
	{
		if (s_android_bitmap == nil)
			return false;

		if (m_pixels != nil)
			return false;

		if (AndroidBitmap_lockPixels(s_java_env, s_android_bitmap, &m_pixels) < 0)
			return false;

		return true;
	}
	
	void Unlock(void)
	{
		if (m_pixels == nil)
			return;
		
		AndroidBitmap_unlockPixels(s_java_env, s_android_bitmap);
		m_pixels = nil;
	}
    
    bool LockGraphics(OXTGIntegerRectangle p_area, OXTGContextRef &r_context, OXTGRaster &r_raster)
	{
		OXTGRaster t_raster;
		OXTGIntegerRectangle t_locked_area;
		if (LockPixels(p_area, t_raster, t_locked_area))
		{
            OXTGContextRef t_context;
            if (OXTGContextCreateWithRaster(t_raster, t_context))
			{
				// Set origin
                OXTGContextTranslateCTM(t_context, -t_locked_area . origin . x, -t_locked_area . origin . y);
                
				// Set clipping rect
                OXTGContextClipToRegion(t_context, m_region);
				OXTGContextClipToRect(t_context, OXTGIntegerRectangleToOXTGRectangle(t_locked_area));
				
				r_context = t_context;
                r_raster = t_raster;
				
				return true;
			}
			
			UnlockPixels(t_locked_area, t_raster, false);
		}
		
		return false;
	}

	void UnlockGraphics(OXTGIntegerRectangle p_area, OXTGContextRef p_context, OXTGRaster &p_raster)
	{
		if (p_context == nil)
			return;
		
		OXTGContextRelease(p_context);
		UnlockPixels(p_area, p_raster, false);
		
		// IM-2014-06-11: [[ Graphics Performance ]] Mark the locked region for redraw
		OXTGRegionAddRegion(s_android_bitmap_dirty_region, m_region);
	}
    
    bool LockPixels(OXTGIntegerRectangle p_area, OXTGRaster& r_raster, OXTGIntegerRectangle &r_locked_area)
    {
        OXTGIntegerRectangle t_actual_area;
        t_actual_area = OXTGIntegerRectangleIntersection(p_area, OXTGRegionGetBounds(m_region));
        
        if (OXTGIntegerRectangleIsEmpty(t_actual_area))
            return false;
        
        r_raster . width = t_actual_area . size . width ;
        r_raster . height = t_actual_area . size . height;
        r_raster . stride = s_android_bitmap_stride;
        r_raster . format = kOXTGRasterFormat_xRGB;
		r_raster.pixels = (uint8_t*)m_pixels + t_actual_area . origin . y * s_android_bitmap_stride + t_actual_area . origin . x * sizeof(uint32_t);

		r_locked_area = t_actual_area;

        return true;
    }

	void UnlockPixels(OXTGIntegerRectangle p_area, OXTGRaster& p_raster)
	{
		UnlockPixels(p_area, p_raster, true);
	}
	
	void UnlockPixels(OXTGIntegerRectangle p_area, OXTGRaster& p_raster, bool p_update)
	{
		if (p_raster . pixels == nil)
			return;
        
		if (p_update)
			OXTGRegionAddRect(s_android_bitmap_dirty_region, p_area);
	}

	bool LockTarget(OXTStackSurfaceTargetType p_type, void*& r_target)
	{
        return false;
	}

	void UnlockTarget(void)
	{
	}

    bool Composite(OXTGRectangle p_dst_rect, OXTGImageRef p_src, OXTGRectangle p_src_rect, OXTGFloat p_alpha, OXTGBlendMode p_blend)
	{
		bool t_success = true;
        
        OXTGIntegerRectangle t_bounds;
        OXTGContextRef t_context = nil;
        OXTGRaster t_raster;
		if (t_success)
        {
            t_bounds = OXTGRectangleGetBounds(p_dst_rect);
            t_success = LockGraphics(t_bounds, t_context, t_raster);
        }
		
		if (t_success)
		{
            OXTGContextSetBlendMode(t_context, p_blend);
			OXTGContextSetOpacity(t_context, p_alpha);

            // MM-2014-01-27: [[ UpdateImageFilters ]] Updated to use new libgraphics image filter types (was nearest).
			OXTGContextDrawRectOfImage(t_context, p_src, p_src_rect, p_dst_rect, kOXTGImageFilterNone);
		}
		
		UnlockGraphics(t_bounds, t_context, t_raster);
		
		return t_success;
	}
};

// MM-2014-07-31: [[ ThreadedRendering ]] Updated to use the new stack surface API.
class OXTOpenGLStackSurface: public OXTStackSurface
{
	void *m_buffer_pixels;
	uint32_t m_buffer_stride;
	
	bool m_locked;
	bool m_update;

public:
	OXTOpenGLStackSurface(void)
	{
		m_buffer_pixels = nil;
		m_locked = false;
		m_update = false;
	}

	bool Lock(void)
	{
		if (m_buffer_pixels != nil)
			return false;

		m_buffer_stride = s_android_bitmap_width * sizeof(uint32_t);
		if (!OXTMemoryAllocate(s_android_bitmap_height * m_buffer_stride, m_buffer_pixels))
			return false;

		return true;
	}

	void Unlock()
	{
		if (m_buffer_pixels == nil)
			return;
		
		if (m_update)
			FlushBits(m_buffer_pixels, m_buffer_stride);
		
		OXTMemoryDeallocate(m_buffer_pixels);
		m_buffer_pixels = nil;
	}
    
    bool LockGraphics(OXTGIntegerRectangle p_area, OXTGContextRef &r_context, OXTGRaster &r_raster)
	{
		OXTGRaster t_raster;
		OXTGIntegerRectangle t_locked_area;
		if (LockPixels(p_area, t_raster, t_locked_area))
		{
            OXTGContextRef t_context;
            if (OXTGContextCreateWithRaster(t_raster, t_context))
            {
                r_context = t_context;
                r_raster = t_raster;
				return true;
			}
			UnlockPixels(t_locked_area, t_raster, false);
		}
		return false;
	}
    
	void UnlockGraphics(OXTGIntegerRectangle p_area, OXTGContextRef p_context, OXTGRaster &p_raster)
	{
		if (p_context == nil)
			return;
		
		OXTGContextRelease(p_context);
		UnlockPixels(p_area, p_raster);
	}

    bool LockPixels(OXTGIntegerRectangle p_area, OXTGRaster &r_raster, OXTGIntegerRectangle &r_locked_area)
	{
		if (m_locked)
			return false;
        
		r_raster.width = s_android_bitmap_width;
		r_raster.height = s_android_bitmap_height;
		r_raster.stride = m_buffer_stride;
		r_raster.pixels = m_buffer_pixels;
		r_raster.format = kOXTGRasterFormat_xRGB;
        
		r_locked_area = p_area;

		m_locked = true;
        
		return true;
	}
    
	void UnlockPixels(OXTGIntegerRectangle p_area, OXTGRaster& p_raster)
	{
		UnlockPixels(p_area, p_raster, true);
	}

	void UnlockPixels(OXTGIntegerRectangle p_area, OXTGRaster& p_raster, bool p_update)
	{
		if (!m_locked)
			return;
		
		if (p_update)
			m_update = true;
		
		m_locked = false;
	}
    
	bool LockTarget(OXTStackSurfaceTargetType p_type, void*& r_context)
	{
		if (p_type != kOXTStackSurfaceTargetEAGLContext)
			return false;

		return true;
	}

	void UnlockTarget(void)
	{
	}
    
    bool Composite(OXTGRectangle p_dst_rect, OXTGImageRef p_src, OXTGRectangle p_src_rect, OXTGFloat p_alpha, OXTGBlendMode p_blend)
	{
		bool t_success = true;
        
        OXTGIntegerRectangle t_bounds;
        OXTGContextRef t_context = nil;
        OXTGRaster t_raster;
		if (t_success)
        {
            t_bounds = OXTGRectangleGetBounds(p_dst_rect);
            t_success = LockGraphics(t_bounds, t_context, t_raster);
        }
		
		if (t_success)
		{
            OXTGContextSetBlendMode(t_context, p_blend);
			OXTGContextSetOpacity(t_context, p_alpha);
            
            // MM-2014-01-27: [[ UpdateImageFilters ]] Updated to use new libgraphics image filter types (was nearest).
			OXTGContextDrawRectOfImage(t_context, p_src, p_src_rect, p_dst_rect, kOXTGImageFilterNone);
		}
		
		UnlockGraphics(t_bounds, t_context, t_raster);
		
		return t_success;
	}

protected:
	void FlushBits(void *p_bits, uint32_t p_stride)
	{
		OXTAssert(s_android_opengl_context != nil);
		GLuint t_texture;
		glGenTextures(1, &t_texture);
		glBindTexture(GL_TEXTURE_2D, t_texture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // MW-2011-10-07: iOS 5 doesn't like an inconsistency in input format between
        //   TexImage2D and TexSubImage2D.
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

		OXTGLContextSelectProgram(s_android_opengl_context, kOXTGLProgramTypeTexture);
		OXTGLContextSetWorldTransform(s_android_opengl_context, OXTGAffineTransformMakeIdentity());
		OXTGLContextSetTextureTransform(s_android_opengl_context, OXTGAffineTransformMakeIdentity());

		glDisable(GL_BLEND);

		OXTGLTextureVertex t_vertices[4];
		t_vertices[0].texture_position[0] = 0.0; t_vertices[0].texture_position[1] = 0.0;
		t_vertices[1].texture_position[0] = 1.0; t_vertices[1].texture_position[1] = 0.0;
		t_vertices[2].texture_position[0] = 0.0; t_vertices[2].texture_position[1] = 1.0;
		t_vertices[3].texture_position[0] = 1.0; t_vertices[3].texture_position[1] = 1.0;

		for(int32_t y = 0; y < (s_android_bitmap_height + 255) / 256; y++)
			for(int32_t x = 0; x < (s_android_bitmap_width + 255) / 256; x++)
			{
				int32_t t_tw, t_th;
				t_tw = OXTMin(256, s_android_bitmap_width - x * 256);
				t_th = OXTMin(256, s_android_bitmap_height - y * 256);

				// Fill the texture scanline by scanline
				for(int32_t s = 0; s < t_th; s++)
					glTexSubImage2D(GL_TEXTURE_2D, 0, 0, s, t_tw, 1, GL_RGBA, GL_UNSIGNED_BYTE, (uint8_t *)p_bits + (y * 256 + s) * p_stride + x * 256 * sizeof(uint32_t));

				int32_t t_px, t_py;
				t_px = x * 256;
				t_py = s_android_bitmap_height - y * 256 - 256;

				// Setup co-ords.
				t_vertices[0].position[0] = t_px; t_vertices[0].position[1] = t_py + 256;
				t_vertices[1].position[0] = t_px + 256; t_vertices[1].position[1] = t_py + 256;
				t_vertices[2].position[0] = t_px; t_vertices[2].position[1] = t_py;
				t_vertices[3].position[0] = t_px + 256; t_vertices[3].position[1] = t_py;

				glBufferData(GL_ARRAY_BUFFER, sizeof(OXTGLTextureVertex) * 4, t_vertices, GL_STREAM_DRAW);
				glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
			}

		glDeleteTextures(1, &t_texture);
	}
};

void OXTStack::view_device_updatewindow(OXTRegionRef p_region)
{
	// Check if stack should be drawn before rendering
	if (getextendedstate(ECS_DONTDRAW))
		return;

	// IM-2014-01-31: [[ HiDPI ]] If using a callback, render to the Android bitmap view
	if (s_updatewindow_callback != nil || !s_android_opengl_enabled)
	{
		// MW-2011-10-01: [[ Bug 9772 ]] At the moment, dirtyrect() calls that
		//   occur prior to 'configure()' being called for the first time will
		//   result in an update region being too big. Thus we must restrict.

		OXTGRegionRef t_region;
		t_region = (OXTGRegionRef)p_region;
		
		OXTGRegionIntersectRect(t_region, OXTGIntegerRectangleMake(0, 0, s_android_bitmap_width, s_android_bitmap_height));

        OXTAndroidStackSurface t_surface(t_region);
        if (t_surface.Lock())
        {
            // IM-2014-01-31: [[ HiDPI ]] If a callback is given then use it to render to the surface
            if (s_updatewindow_callback != nil)
                s_updatewindow_callback(&t_surface, (OXTRegionRef)t_region, s_updatewindow_context);
            else
                view_surface_redrawwindow(&t_surface, t_region);
            
            t_surface.Unlock();
        }
        
		// MW-2012-09-04: [[ Bug 10333 ]] Make sure we cause a screen flush.
		co_yield_to_android_and_wait(0.0, true);
	}
	else
	{
		OXTOpenGLStackSurface t_surface;

		glClear(GL_COLOR_BUFFER_BIT);

		glViewport(0, 0, s_android_bitmap_width, s_android_bitmap_height);
		// create transform from {0, 0, surface_width, surface_height} to GL normaized coords
		OXTGAffineTransform t_projection;
		t_projection = OXTGAffineTransformFromRectangles(OXTGRectangleMake(0, 0, s_android_bitmap_width, s_android_bitmap_height), OXTGRectangleMake(-1,-1,2,2));
		OXTGLContextSetProjectionTransform(s_android_opengl_context, t_projection);
		OXTGLContextSetWorldTransform(s_android_opengl_context, OXTGAffineTransformMakeIdentity());
		OXTGLContextSetTextureTransform(s_android_opengl_context, OXTGAffineTransformMakeIdentity());

		glDisable(GL_DEPTH_TEST);

		OXTGRegionRef t_dirty_rgn;
		OXTGRegionCreate(t_dirty_rgn);
		OXTGRegionSetRect(t_dirty_rgn, OXTGIntegerRectangleMake(0, 0, s_android_bitmap_width, s_android_bitmap_height));
		
		if (t_surface.Lock())
		{
			view_surface_redrawwindow(&t_surface, t_dirty_rgn);
			t_surface.Unlock();
		}
		
		s_java_env -> CallVoidMethod(s_android_opengl_view, s_openglview_swap_method, nil);
		OXTGRegionDestroy(t_dirty_rgn);

		// If the OpenGL view is not visible, then hide the bitmap view
		// to reveal it.
		if (!s_android_opengl_visible)
		{
			s_android_opengl_visible = true;

			// MW-2011-12-12: [[ Bug 9908 ]] Make sure both front and back buffers hold the same image
			//   to prevent a flicker back to an old frame when making the opengl layer visible.
			dirtyall();

            // MW-2015-05-06: [[ Bug 15232 ]] Prevent black flash when enabling setting acceleratedRendering to true
			OXTAndroidEngineRemoteCall("hideBitmapViewInTime", "v", nil);
		}
	}

}

// IM-2014-01-31: [[ HiDPI ]] Refactor view_platform_updatewindowwithcallback to use
//   view_platform_updatewindow method
void OXTStack::view_platform_updatewindowwithcallback(OXTRegionRef p_region, OXTStackUpdateCallback p_callback, void *p_context)
{
	s_updatewindow_callback = p_callback;
	s_updatewindow_context = p_context;

	view_platform_updatewindow(p_region);

	s_updatewindow_callback = nil;
	s_updatewindow_context = nil;

	// If we are in OpenGL mode, then show the bitmap view.
	if (s_android_opengl_enabled)
	{
		s_android_opengl_visible = false;
		OXTAndroidEngineRemoteCall("showBitmapView", "v", nil);
	}
}

void OXTStack::preservescreenforvisualeffect(const OXTRectangle& p_rect)
{
	// If we are not in OpenGL mode, then there's nothing to sync.
	if (!s_android_opengl_enabled || !s_android_opengl_visible)
		return;

	// IM-2013-10-03: [[ FullscreenMode ]] get region in device coords for comparison
	OXTRectangle t_device_rect;
	t_device_rect = OXTRectangleGetTransformedBounds(p_rect, getdevicetransform());
	
	// If we are doing a full screen effect, we don't need to ensure the rest
	// of the bitmap is in sync.
	if (t_device_rect . width == s_android_bitmap_width && t_device_rect . height == s_android_bitmap_height)
		return;

	OXTGIntegerRectangle t_rect;
	t_rect = OXTGIntegerRectangleMake(0, 0, s_android_bitmap_width, s_android_bitmap_height);
	
	OXTGRegionRef t_actual_region;
	OXTGRegionCreate(t_actual_region);
	OXTGRegionSetRect(t_actual_region, t_rect);

	OXTAndroidStackSurface t_surface(t_actual_region);

	if (t_surface . Lock())
	{
		OXTGRaster t_raster;
		OXTGIntegerRectangle t_locked_area;
		// Lock the whole surface of the bitmap.
		if (t_surface . LockPixels(t_rect, t_raster, t_locked_area))
		{
			// We need the contents of the last presented framebuffer. To ensure
			// we get that, force an (OpenGL) update before reading the pixels.
			view_device_updatewindow((OXTRegionRef)t_actual_region);

			// Fetch the contents of the framebuffer.
			glReadPixels(0, 0, s_android_bitmap_width, s_android_bitmap_height, GL_RGBA, GL_UNSIGNED_BYTE, t_raster . pixels);

			// glReadPixels gives us the bitmap the wrong way up, so swap it round.
			void *t_scanline;
			/* UNCHECKED */ t_scanline = malloc(t_raster . stride);
			for(int y = 0; y < s_android_bitmap_height / 2; y++)
			{
				memcpy(t_scanline, (char *)t_raster . pixels + y * t_raster . stride, t_raster . stride);
				memcpy((char *)t_raster . pixels + y * t_raster . stride, (char *)t_raster . pixels + (s_android_bitmap_height - y - 1) * t_raster . stride, t_raster . stride);
				memcpy((char *)t_raster . pixels + (s_android_bitmap_height - y - 1) * t_raster . stride, t_scanline, t_raster . stride);
			}
			free(t_scanline);
		}
		t_surface . Unlock();
	}

	OXTGRegionDestroy(t_actual_region);
}

////////////////////////////////////////////////////////////////////////////////

void send_startup_message(bool p_do_relaunch = true);
extern void OXTQuit(void);

IO_handle android_get_mainstack_stream(void)
{
	// I.M.  01/06/2011
	// open main stack through asset path rather than apk file + offset

	OXTAutoStringRef t_asset_filename;

	if (!OXTStringFormat(&t_asset_filename, "%@/revandroidmain.rev", OXTStartupGetEnginePath()))
		return nil;
    
    return OXTS_open(*t_asset_filename, kOXTOpenFileModeRead, False, False, 0);
}

static void empty_signal_handler(int)
{
}

extern
bool OXTAndroidGetLibraryPath(OXTStringRef &r_path);

static void *mobile_main(void *arg)
{
	co_enter_engine();

	// We are now running on a nice, shiny, native thread. However, Dalvik is
	// completely unaware that we exist. This is not good, since we will want
	// to call into Dalvik via the JNI from this thread. So we need to bind
	// our current thread to the VM.
    
	OXTLog("Attaching thread to VM %p", s_java_vm);

	// Attach ourselves to the JVM - if we fail, we just return.
	if (s_java_vm -> AttachCurrentThread(&s_java_env, nil) < 0)
	{
		co_leave_engine();
		return (void *)1;
	}

    // PM-2015-02-19: [[ Bug 14489 ]] Init statics on restart of an app
    if (!OXTJavaInitialize(s_java_env))
    {
		co_leave_engine();
		return (void *)1;
	}
    
    OXTAutoStringRef t_lib_path;
    if (!OXTSInitialize() ||
        !OXTAndroidGetLibraryPath(&t_lib_path) ||
        !(OXTSLibraryAndroidSetNativeLibPath(*t_lib_path), true) ||
        !OXTScriptInitialize())
    {
        co_leave_engine();
        return (void *)1;
    }
    
	// MW-2011-08-11: [[ Bug 9671 ]] Make sure we say where the stack begins.
	int i;
	OXTCallStackBegin(&i);

	// IM-2014-06-11: [[ GraphicsPerformance ]] Create initially empty redraw region
	s_android_bitmap_dirty_region = nil;
	/* UNCHECKED */ OXTGRegionCreate(s_android_bitmap_dirty_region);
	
	// Make sure when a 'SIGINT' is sent to this thread, it causes any system
	// calls to be interrupted (this thread will spend much of its time in a
	// 'select' loop).
	struct sigaction t_sig_action;
	t_sig_action . sa_handler = empty_signal_handler;
	t_sig_action . sa_flags = 0;
	sigaction(SIGINT, &t_sig_action, nil);

	// We don't care too much about args and env vars at the moment.
	// (The only argument is the name and there are no env vars)
	OXTStringRef t_args[1], t_env[1];
	int argc = 1;
	OXTAndroidEngineCall("getPackagePath", "x", &t_args[0]);
	t_env[0] = nil;

	OXTLog("args[0] = %@", t_args[0]);

	// Make sure that nothing says quit before we start running things
	OXTEngineCancelQuit();
	OXTExitToTop::SetAsked(false);

	// Initialize and the run the main loop

	OXTLog("Calling X_init");

    struct X_init_options t_options;
    t_options.argc = argc;
    t_options.argv = t_args;
    t_options.envp = t_env;
    t_options.app_code_path = nullptr;
	if (!X_init(t_options))
	{
		OXTLog("X_init failed %@", OXTScriptResultGet());

		// IM-2013-05-01: [[ BZ 10586 ]] signal java ui thread to exit
		// finish LiveCodeActivity
		OXTAndroidEngineRemoteCall("finishActivity", "v", nil);
		
		// Yield for now as we don't detect error states correctly.
		co_yield_to_android();

        // Free global refs
        OXTJavaFinalize(s_java_env);
        
		// Now detach (will be called as a result of doDestroy)
		s_java_vm -> DetachCurrentThread();
		co_leave_engine();

		return (void *)1;
	}

	OXTLog("Calling mode initialize");

	// Load device-specific configuration
	OXTAndroidLoadDeviceConfiguration();
    
    // MM-2012-03-05: Load any custom fonts included in the package
    OXTAndroidCustomFontsLoad();

	// MW-2011-10-01: [[ Bug 9772 ]] Switch to the android thread until we get
	//   a bitmap to render into!
	// OXT-Beyond: or until the activity is destroyed first (doDestroy): the
	//   project is not started, and the engine finishes. Before, it waited
	//   here for a bitmap that never came, and Android's thread with it
	while(s_android_bitmap == nil && s_engine_running)
		co_yield_to_android();

	if (s_engine_running)
	{
		OXTLog("Starting up project");
		send_startup_message(false);

		// PM-2015-02-02: [[ Bug 14456 ]] Make sure the billing provider is properly initialized before a preopenstack/openstack message is sent
		OXTAndroidInitEngine();

		if (!OXTEngineIsQuitting())
			OXTdispatcher -> gethome() -> open();

		OXTLog("Hiding splash screen");
		OXTAndroidEngineRemoteCall("hideSplashScreen", "v", nil);
	}

	while(s_engine_running)
	{
		if (!X_main_loop_iteration())
			break;
	}

	OXTLog("Shutting down project");
	
	OXTLog("Calling X_close");
	X_close();

	// IM-2013-05-01: [[ BZ 10586 ]] signal java ui thread
	// and wait for it to exit
	OXTAndroidEngineRemoteCall("finishActivity", "v", nil);
	
	while (s_engine_running)
		co_yield_to_android();
	
	// Free arguments and environment vars
	for (int i = 0; i < argc; i++)
		OXTValueRelease(t_args[i]);
	for (int i = 0; t_env[i] != nullptr; i++)
		OXTValueRelease(t_env[i]);

    // Free global refs
    OXTJavaFinalize(s_java_env);
	// We have finished with the engine now, so detach from the thread
	s_java_vm -> DetachCurrentThread();

	co_leave_engine();

	return (void *)0;
}

////////////////////////////////////////////////////////////////////////////////

static void co_yield(OXTManagedPThread & p_yieldee)
{
	pthread_mutex_lock(&s_coroutine_mutex);
	s_coroutine_thread = &p_yieldee;
	pthread_mutex_unlock(&s_coroutine_mutex);

	pthread_cond_signal(&s_coroutine_condition);

	pthread_mutex_lock(&s_coroutine_mutex);
	while (!s_coroutine_thread->IsCurrent())
		pthread_cond_wait(&s_coroutine_condition, &s_coroutine_mutex);
	pthread_mutex_unlock(&s_coroutine_mutex);
}

static void co_enter_engine(void)
{
	pthread_mutex_lock(&s_coroutine_mutex);
	while (!s_coroutine_thread->IsCurrent())
		pthread_cond_wait(&s_coroutine_condition, &s_coroutine_mutex);
	pthread_mutex_unlock(&s_coroutine_mutex);
}

static void co_leave_engine(void)
{
	pthread_mutex_lock(&s_coroutine_mutex);
	s_engine_left = true;
	s_coroutine_thread = &s_android_ui_thread;
	pthread_mutex_unlock(&s_coroutine_mutex);

	pthread_cond_signal(&s_coroutine_condition);
}

static void co_yield_to_engine(void)
{
	co_yield(s_android_engine_thread);

	// Service callbacks while we have them.
	while(s_yield_callback != nil)
	{
		co_yield_callback_t t_callback;
		void *t_context;

		t_callback = s_yield_callback;
		t_context = s_yield_callback_context;

		s_yield_callback = nil;
		s_yield_callback_context = nil;

		t_callback(t_context);

		co_yield(s_android_engine_thread);
	}

	// If a wakeup should be scheduled, inform the engine view
	if (s_schedule_wakeup)
	{
		s_schedule_wakeup = false;
		s_android_ui_env -> CallVoidMethod(s_android_view, s_schedule_wakeup_method, s_schedule_wakeup_timeout, s_schedule_wakeup_breakable);
	}

	// If the screen needs updating, post an invalidate event.
	if (!OXTGRegionIsEmpty(s_android_bitmap_dirty_region))
	{
		OXTAndroidInvalidateBitmapRegion(s_android_bitmap_dirty_region);
		OXTGRegionSetEmpty(s_android_bitmap_dirty_region);
	}
}

void co_yield_to_engine_and_call(co_yield_callback_t callback, void *context)
{
	void *t_stack;
	s_yield_callback = callback;
	s_yield_callback_context = context;
	co_yield_to_engine();;
}

static void co_yield_to_android(void)
{
	co_yield(s_android_ui_thread);

	// Service callbacks while we have them.
	while(s_yield_callback != nil)
	{
		co_yield_callback_t t_callback;
		void *t_context;

		t_callback = s_yield_callback;
		t_context = s_yield_callback_context;

		s_yield_callback = nil;
		s_yield_callback_context = nil;

		t_callback(t_context);

		co_yield(s_android_ui_thread);
	}
}

static bool co_yield_to_android_and_wait(double p_sleep, bool p_wake_on_event)
{
	s_schedule_wakeup = true;
	s_schedule_wakeup_timeout = (uint32_t)(p_sleep * 1000.0);
	s_schedule_wakeup_breakable = p_wake_on_event;
	co_yield_to_android();
	s_schedule_wakeup = false;
	return s_schedule_wakeup_was_broken;
}

void co_yield_to_android_and_call(co_yield_callback_t callback, void *context)
{
	void *t_stack;
	s_schedule_wakeup = false;
	s_yield_callback = callback;
	s_yield_callback_context = context;
	co_yield_to_android();
}

////////////////////////////////////////////////////////////////////////////////

void OXTAndroidBreakWait(void)
{
    // MM-2015-06-08: [[ MobileSockets ]] Make sure we execute on the UI thread.
    //   Calling scheduleWakeUp indirectly has this effect.
    s_schedule_wakeup_was_broken = true;
    JNIEnv *t_env;
    t_env = OXTJavaGetThreadEnv();
    if (t_env == nil)
        t_env = s_android_ui_env;
    // OXT-Beyond: Engine.breakWait, so that the wake-up the engine's thread
    // asks for as it yields does not take this one away (Engine.java says
    // how a wait stood still for a minute in LiveCode 9.6.3)
    if (s_break_wait_method != 0)
        t_env -> CallVoidMethod(s_android_view, s_break_wait_method, s_schedule_wakeup_breakable);
    else
        t_env -> CallVoidMethod(s_android_view, s_schedule_wakeup_method, 0, s_schedule_wakeup_breakable);
}

struct OXTAndroidEngineCallThreadContext
{
	const char *method;
	void *return_value;

	const char *java_class;
	
    jobject object;
    bool is_static;
    OXTJavaMethodParams *params;
};


static void OXTAndroidEngineCallThreadCallback(void *p_context)
{
	OXTAndroidEngineCallThreadContext *context;
	context = (OXTAndroidEngineCallThreadContext *)p_context;

	bool t_success = true;
	bool t_exception_thrown = false;

	bool t_cleanup_java_refs = true;

    JNIEnv *t_env;
    t_env = OXTJavaGetThreadEnv();

    OXTJavaMethodParams *t_params = nil;

    t_params = context->params;

    jmethodID t_method_id;
	t_method_id = 0;

    jclass t_class = nil;

	if (t_success)
	{
		if (context->is_static)
			t_class = t_env->FindClass(context->java_class);
		else
			t_class = t_env->GetObjectClass(context->object);
		t_success = t_class != nil;
	}
	
    if (t_success)
	{
		if (context->is_static)
			t_method_id = t_env->GetStaticMethodID(t_class, context->method, t_params->signature);
		else
			t_method_id = t_env -> GetMethodID(t_class, context -> method, t_params->signature);
		if (t_method_id == 0)
			t_success = false;
	}

	if (t_success)
	{
		switch(t_params->return_type)
		{
		case kOXTJavaTypeVoid:
			if (context->is_static)
				t_env->CallStaticVoidMethodA(t_class, t_method_id, t_params->params);
			else
				t_env -> CallVoidMethodA(context->object, t_method_id, t_params->params);
			if (t_cleanup_java_refs && t_env -> ExceptionCheck())
			{
				t_exception_thrown = true;
				t_success = false;
			}
			break;
		case kOXTJavaTypeInt:
			if (context->is_static)
				*((int32_t *)(context->return_value)) = t_env->CallStaticIntMethodA(t_class, t_method_id, t_params->params);
			else
				*((int32_t *)(context -> return_value)) = t_env -> CallIntMethodA(context->object, t_method_id, t_params->params);
			if (t_cleanup_java_refs && t_env -> ExceptionCheck())
			{
				t_exception_thrown = true;
				t_success = false;
			}
			break;
        case kOXTJavaTypeLong:
			if (context->is_static)
				*((int64_t *)(context -> return_value)) = t_env -> CallStaticLongMethodA(t_class, t_method_id, t_params->params);
			else
				*((int64_t *)(context -> return_value)) = t_env -> CallLongMethodA(context->object, t_method_id, t_params->params);
            if (t_cleanup_java_refs && t_env -> ExceptionCheck())
            {
                t_exception_thrown = true;
                t_success = false;
            }
            break;
        case kOXTJavaTypeFloat:
			if (context->is_static)
				*((float*)(context -> return_value)) = t_env -> CallStaticFloatMethodA(t_class, t_method_id, t_params->params);
			else
				*((float*)(context -> return_value)) = t_env -> CallFloatMethodA(context->object, t_method_id, t_params->params);
            if (t_cleanup_java_refs && t_env -> ExceptionCheck())
            {
                t_exception_thrown = true;
                t_success = false;
            }
            break;
        case kOXTJavaTypeDouble:
			if (context->is_static)
				*((double *)(context -> return_value)) = t_env -> CallStaticDoubleMethodA(t_class, t_method_id, t_params->params);
			else
				*((double *)(context -> return_value)) = t_env -> CallDoubleMethodA(context->object, t_method_id, t_params->params);
            if (t_cleanup_java_refs && t_env -> ExceptionCheck())
            {
                t_exception_thrown = true;
                t_success = false;
            }
            break;
		case kOXTJavaTypeBoolean:
			if (context->is_static)
				*((bool *)(context -> return_value)) = JNI_TRUE == t_env -> CallStaticBooleanMethodA(t_class, t_method_id, t_params->params);
			else
				*((bool *)(context -> return_value)) = JNI_TRUE == t_env -> CallBooleanMethodA(context->object, t_method_id, t_params->params);
			if (t_cleanup_java_refs && t_env -> ExceptionCheck())
			{
				t_exception_thrown = true;
				t_success = false;
			}
			break;
		case kOXTJavaTypeCString:
		{
			jstring t_java_string;
			if (context->is_static)
				t_java_string = (jstring)t_env -> CallStaticObjectMethodA(t_class, t_method_id, t_params->params);
			else
				t_java_string = (jstring)t_env -> CallObjectMethodA(context->object, t_method_id, t_params->params);
			if (t_cleanup_java_refs && t_env -> ExceptionCheck())
			{
				t_exception_thrown = true;
				t_success = false;
			}

            char *t_cstring = nil;
			if (t_success)
                t_success = OXTJavaStringToNative(t_env, t_java_string, t_cstring);
            if (t_success)
                *(char **)(context -> return_value) = t_cstring;

			t_env -> DeleteLocalRef(t_java_string);
		}
		break;
		case kOXTJavaTypeUtf8CString:
		{
			jstring t_java_string;
			if (context->is_static)
				t_java_string = (jstring)t_env -> CallStaticObjectMethodA(t_class, t_method_id, t_params->params);
			else
				t_java_string = (jstring)t_env -> CallObjectMethodA(context->object, t_method_id, t_params->params);
			if (t_cleanup_java_refs && t_env -> ExceptionCheck())
			{
				t_exception_thrown = true;
				t_success = false;
			}

            char *t_utf8_string = nil;
			if (t_success)
                t_success = OXTJavaStringToUTF8(t_env, t_java_string, t_utf8_string);
            if (t_success)
                *(char **)(context -> return_value) = t_utf8_string;

			t_env -> DeleteLocalRef(t_java_string);
		}
		break;
		case kOXTJavaTypeOXTString:
			{
				jstring t_java_string;
				if (context->is_static)
					t_java_string = (jstring)t_env -> CallStaticObjectMethodA(t_class, t_method_id, t_params->params);
				else
					t_java_string = (jstring)t_env -> CallObjectMethodA(context->object, t_method_id, t_params->params);
				if (t_cleanup_java_refs && t_env -> ExceptionCheck())
				{
					t_exception_thrown = true;
					t_success = false;
				}

                char *t_cstring;
				if (t_success)
                    t_success = OXTJavaStringToNative(t_env, t_java_string, t_cstring);
                if (t_success)
                    ((OXTString*)context -> return_value) -> set(t_cstring, OXTCStringLength(t_cstring));

				t_env -> DeleteLocalRef(t_java_string);
			}
			break;
		case kOXTJavaTypeOXTStringUnicode:
			{
				jstring t_java_string;
				if (context->is_static)
					t_java_string = (jstring)t_env -> CallStaticObjectMethodA(t_class, t_method_id, t_params->params);
				else
					t_java_string = (jstring)t_env -> CallObjectMethodA(context->object, t_method_id, t_params->params);
				if (t_cleanup_java_refs && t_env -> ExceptionCheck())
				{
					t_exception_thrown = true;
					t_success = false;
				}

                unichar_t *t_unicode_string = nil;
                uint32_t t_unicode_length = 0;
				if (t_success)
                    t_success = OXTJavaStringToUnicode(t_env, t_java_string, t_unicode_string, t_unicode_length);
                if (t_success)
                    ((OXTString*)context -> return_value) -> set((char*)t_unicode_string, t_unicode_length * 2);

				t_env -> DeleteLocalRef(t_java_string);
			}
			break;
		case kOXTJavaTypeOXTStringRef:
			{
				jstring t_java_string;
				if (context->is_static)
					t_java_string = (jstring)t_env -> CallStaticObjectMethodA(t_class, t_method_id, t_params->params);
				else
					t_java_string = (jstring)t_env -> CallObjectMethodA(context->object, t_method_id, t_params->params);
				if (t_cleanup_java_refs && t_env -> ExceptionCheck())
				{
					t_exception_thrown = true;
					t_success = false;
				}
            
                OXTStringRef t_string;
                if (t_success)
                    t_success = OXTJavaStringToStringRef(t_env, t_java_string, t_string);
                
                if (t_success)
					*((OXTStringRef *)context -> return_value) = t_string;

				t_env -> DeleteLocalRef(t_java_string);
			}
			break;
		case kOXTJavaTypeByteArray:
			{
				jbyteArray t_byte_array;
				if (context->is_static)
					t_byte_array = (jbyteArray)t_env -> CallStaticObjectMethodA(t_class, t_method_id, t_params->params);
				else
					t_byte_array = (jbyteArray)t_env -> CallObjectMethodA(context->object, t_method_id, t_params->params);
				if (t_cleanup_java_refs && t_env -> ExceptionCheck())
				{
					t_exception_thrown = true;
					t_success = false;
				}

                OXTDataRef t_data;
				if (t_success)
                    t_success = OXTJavaByteArrayToDataRef(t_env, t_byte_array, t_data);
                if (t_success)
					*((OXTDataRef *)context -> return_value) = t_data;

				t_env -> DeleteLocalRef(t_byte_array);
			}
			break;
        case kOXTJavaTypeOXTValueRef:
            {
                jobject t_object;
				if (context->is_static)
					t_object = t_env -> CallStaticObjectMethodA(t_class, t_method_id, t_params->params);
				else
					t_object = t_env -> CallObjectMethodA(context->object, t_method_id, t_params->params);
                if (t_cleanup_java_refs && t_env -> ExceptionCheck())
                {
                    t_exception_thrown = true;
                    t_success = false;
                }
                
                OXTValueRef t_value;
                if (t_success)
                    t_success = OXTJavaObjectToValueRef(t_env, t_object, t_value);
                if (t_success)
                    *((OXTValueRef *)context -> return_value) = t_value;
                
                t_env -> DeleteLocalRef(t_object);
            }
            break;
        case kOXTJavaTypeObject:
		case kOXTJavaTypeMap:
            {
                jobject t_object;
				if (context->is_static)
					t_object = t_env -> CallStaticObjectMethodA(t_class, t_method_id, t_params->params);
				else
					t_object = t_env -> CallObjectMethodA(context->object, t_method_id, t_params->params);
                if (t_cleanup_java_refs && t_env->ExceptionCheck())
                {
                    t_exception_thrown = true;
                    t_success = false;
                }

                // All object return values need to be passed through as global refs as we may be
                // switching threads on return
                if (t_success)
                    *((jobject*)(context->return_value)) = t_env->NewGlobalRef(t_object);

                t_env->DeleteLocalRef(t_object);
            }
		}
	}
	
	if (t_class != nil)
		t_env->DeleteLocalRef(t_class);

	if (t_exception_thrown)
	{
		OXTLog("unhandled exception in %s", context -> method);
#ifdef _DEBUG
		t_env -> ExceptionDescribe();
#endif
		t_env -> ExceptionClear();
	}
}

// If object is nil then call class static method
void OXTAndroidJavaMethodCall(const char *p_class, jobject p_object, const char *p_method, void *p_return_value, OXTJavaMethodParams *p_params, bool p_on_engine_thread)
{
	OXTAndroidEngineCallThreadContext t_context;
	t_context . java_class = p_class;
	t_context . is_static = p_object == nil;
    t_context . object = p_object;
	t_context . method = p_method;
	t_context . return_value = p_return_value;
    t_context . params = p_params;

    if (p_on_engine_thread)
    {
        OXTAndroidEngineCallThreadCallback(&t_context);
    }
    else
    {
        co_yield_to_android_and_call(OXTAndroidEngineCallThreadCallback, &t_context);
    }
}

void OXTAndroidObjectCallWithArgs(jobject p_object, const char *p_method, const char *p_signature, void *p_return_value, bool p_on_engine_thread, va_list p_args)
{
    bool t_success = true;

	JNIEnv *t_env = OXTJavaGetThreadEnv();
	
    OXTJavaMethodParams *t_params = nil;

    t_success = OXTJavaConvertParameters(t_env, p_signature, p_args, t_params, !p_on_engine_thread);

    if (t_success)
        OXTAndroidJavaMethodCall(nil, p_object, p_method, p_return_value, t_params, p_on_engine_thread);

    OXTJavaMethodParamsFree(t_env, t_params, !p_on_engine_thread);
}

void OXTAndroidStaticCallWithArgs(const char *p_class, const char *p_method, const char *p_signature, void *p_return_value, bool p_on_engine_thread, va_list p_args)
{
    bool t_success = true;

	JNIEnv *t_env = OXTJavaGetThreadEnv();
	
    OXTJavaMethodParams *t_params = nil;

	if (t_success)
		t_success = OXTJavaConvertParameters(t_env, p_signature, p_args, t_params, !p_on_engine_thread);

    if (t_success)
        OXTAndroidJavaMethodCall(p_class, nil, p_method, p_return_value, t_params, p_on_engine_thread);

    OXTJavaMethodParamsFree(t_env, t_params, !p_on_engine_thread);
}

void OXTAndroidObjectCall(jobject p_object, const char *p_method, const char *p_signature, void *p_return_value, ...)
{
	va_list args;

	va_start(args, p_return_value);
    OXTAndroidObjectCallWithArgs(p_object, p_method, p_signature, p_return_value, true, args);
	va_end(args);
}

void OXTAndroidObjectRemoteCall(jobject p_object, const char *p_method, const char *p_signature, void *p_return_value, ...)
{
	va_list args;

	va_start(args, p_return_value);
    OXTAndroidObjectCallWithArgs(p_object, p_method, p_signature, p_return_value, false, args);
	va_end(args);
}

void OXTAndroidEngineCall(const char *p_method, const char *p_signature, void *p_return_value, ...)
{
	va_list args;

	va_start(args, p_return_value);
    OXTAndroidObjectCallWithArgs(s_android_view, p_method, p_signature, p_return_value, true, args);
	va_end(args);
}

void OXTAndroidEngineRemoteCall(const char *p_method, const char *p_signature, void *p_return_value, ...)
{
	va_list args;

	va_start(args, p_return_value);
    OXTAndroidObjectCallWithArgs(s_android_view, p_method, p_signature, p_return_value, false, args);
	va_end(args);
}

void OXTAndroidStaticCall(const char *p_class_name, const char *p_method, const char *p_signature, void *p_return_value, ...)
{
	va_list args;
	va_start(args, p_return_value);
	OXTAndroidStaticCallWithArgs(p_class_name, p_method, p_signature, p_return_value, true, args);
	va_end(args);
}

void OXTAndroidStaticRemoteCall(const char *p_class_name, const char *p_method, const char *p_signature, void *p_return_value, ...)
{
	va_list args;
	va_start(args, p_return_value);
	OXTAndroidStaticCallWithArgs(p_class_name, p_method, p_signature, p_return_value, false, args);
	va_end(args);
}

void *OXTAndroidGetActivity(void)
{
	return (void *)s_android_activity;
}

void *OXTAndroidGetContainer(void)
{
	return (void *)s_android_container;
}

void *OXTAndroidGetClassLoader(void)
{
    return (void *)s_android_class_loader;
}

// MW-2013-06-14: [[ ExternalsApiV5 ]] Return the JavaEnv of the Android system
//   thread.
void *OXTAndroidGetSystemJavaEnv(void)
{
	return s_android_ui_env;
}

// MW-2013-06-14: [[ ExternalsApiV5 ]] Return the JavaEnv of the engine's script
//   thread.
void *OXTAndroidGetScriptJavaEnv(void)
{
	return s_java_env;
}

// MW-2013-07-25: [[ ExternalsApiV5 ]] Return the engine object (EngineApi really)
void *OXTAndroidGetEngine(void)
{
	return s_android_view;
}

bool OXTAndroidIsOnSystemThread(void)
{
    return s_android_ui_thread.IsCurrent();
}

bool OXTAndroidIsOnEngineThread(void)
{
    return s_android_engine_thread.IsCurrent();
}

////////////////////////////////////////////////////////////////////////////////

extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doCreate(JNIEnv *env, jobject object, jobject activity, jobject container, jobject view) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doDestroy(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doRestart(JNIEnv *env, jobject object, jobject view) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doStart(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doStop(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doPause(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doResume(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doLowMemory(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doProcess(JNIEnv *env, jobject object, bool timedout) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doWait(JNIEnv *env, jobject object, double time, bool dispatch, bool anyevent) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doReconfigure(JNIEnv *env, jobject object, int x, int y, int w, int h, jobject bitmap) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doTouch(JNIEnv *env, jobject object, int action, int id, int timestamp, int x, int y) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doKeyPress(JNIEnv *env, jobject object, int modifiers, int char_code, int key_code) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doShake(JNIEnv *env, jobject object, int action, jlong timestamp) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doPhotoPickerCanceled(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doPhotoPickerDone(JNIEnv *env, jobject object, jbyteArray data, jint size) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doPhotoPickerError(JNIEnv *env, jobject object, jstring error) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMailDone(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMailCanceled(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doBackPressed(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMenuKey(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doSearchKey(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doOrientationChanged(JNIEnv *env, jobject object, jint orientation) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doSystemAppearanceChanged(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doTextDone(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doTextCanceled(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMediaDone(JNIEnv *env, jobject object, jstring p_media_content) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMediaCanceled(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doKeyboardShown(JNIEnv *env, jobject object, int height) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doKeyboardHidden(JNIEnv *env, jobject object) __attribute__((visibility("default")));
extern "C" JNIEXPORT jobject JNICALL Java_com_runrev_android_Engine_doGetFocusedRect(JNIEnv *env, jobject object) __attribute__((visibility("default")));

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doCreate(JNIEnv *env, jobject object, jobject activity, jobject container, jobject view)
{
    OXTInitialize();
    
	OXTLog("doCreate called");

	// Make sure the engine isn't running
	s_engine_running = false;
	s_engine_left = false;

	// The android ui thread is this one
	OXTMemoryReinit(s_android_ui_thread);
	s_android_ui_thread = pthread_self();

	// Initialize our mutex, condition and initial coroutine
	pthread_mutex_init(&s_coroutine_mutex, NULL);
	pthread_cond_init(&s_coroutine_condition, NULL);
	s_coroutine_thread = &s_android_ui_thread;

	// Now we must create the engine thread, it will immediately yield.
	OXTMemoryReinit(s_android_engine_thread);

	s_android_engine_thread.Create(nil, mobile_main, nil);
	if (!s_android_engine_thread)
	{
		s_engine_running = false;
		return;
	}

	// We now have an engine thread, and are running.
	s_engine_running = true;

	// The android activity - make sure we hold a global ref.
	s_android_activity = env -> NewGlobalRef(activity);
	OXTLog("Got global android activity: %p\n", s_android_activity);
	
    // Cache the class loader
    jclass t_object_class = env->FindClass("java/lang/Object");
    
    jmethodID t_get_class = env->GetMethodID(t_object_class, "getClass",
                                             "()Ljava/lang/Class;");
    
    jobject t_activity_class =
        env->CallObjectMethod(s_android_activity, t_get_class);
    
    jclass t_class_class = env->FindClass("java/lang/Class");
    
    jmethodID t_get_class_loader =
        env->GetMethodID(t_class_class, "getClassLoader",
                                  "()Ljava/lang/ClassLoader;");
    
    jobject t_class_loader =
        env->CallObjectMethod(t_activity_class, t_get_class_loader);
    
    OXTLog("Got class loader: %p\n", t_class_loader);
    
    // The class loader - make sure we hold a global ref.
    s_android_class_loader = env->NewGlobalRef(t_class_loader);
    
	// The android container - make sure we hold a global ref.
	s_android_container = env -> NewGlobalRef(container);
	OXTLog("Got global android activity: %p\n", s_android_container);
	
	// The android view - make sure we hold a global ref.
	s_android_view = env -> NewGlobalRef(view);
	OXTLog("Got global android view: %p\n", s_android_view);

	s_android_view_class = env -> NewGlobalRef( env -> GetObjectClass(view) );
	OXTLog("Got global android view class reference: %p\n", s_android_view_class);

	// Now get the schedule wakeup method ID
	s_schedule_wakeup_method = env -> GetMethodID(env -> GetObjectClass(view), "scheduleWakeUp", "(IZ)V");
	OXTLog("Got scheduleWakeUp method id: %p\n", s_schedule_wakeup_method);
	// OXT-Beyond: Classes built before breakWait have none: the wait is
	// then broken as it was (OXTAndroidBreakWait)
	s_break_wait_method = env -> GetMethodID(env -> GetObjectClass(view), "breakWait", "(Z)V");
	if (s_break_wait_method == 0)
		env -> ExceptionClear();

	// Get the invalidate method ID
	s_invalidate_method = env -> GetMethodID(env -> GetObjectClass(view), "invalidateBitmap", "(IIII)V");
	OXTLog("Got invalidate method id: %p\n", s_invalidate_method);

	// Clear the bitmap properties
	s_android_bitmap = nil;
	s_android_bitmap_width = 0;
	s_android_bitmap_height = 0;

	// Initialize bitmap mutex
	pthread_mutex_init(&s_android_bitmap_mutex, NULL);

	// Next we yield to engine which will run until the creation phase is done.
	OXTLog("Yielding to engine thread to perform initialization phase", 0);
	co_yield_to_engine();
	OXTLog("Engine has initialized");
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doDestroy(JNIEnv *env, jobject object)
{
	OXTLog("doDestroy called");

	if (!s_engine_running)
		return;

	s_engine_running = false;

	// OXT-Beyond: as an event breaks a wait for any event (doProcess), so
	// that the main loop's wait ends at once
	s_schedule_wakeup_was_broken = true;

	// IM-2013-05-01: [[ BZ 10586 ]] we should now only be called when the
	// engine thread is about to exit, so set s_engine_running to false & yield
	// so it can finish terminating
	// OXT-Beyond: yield until it has finished (co_leave_engine), as it can
	// yield to this thread again first: in the middle of drawing (the screen
	// flush of OXTScreenDC::updatewindow), in a script's wait, which then
	// ends at once (OXTScreenDC::wait), or before it had a bitmap. After one yield, as before,
	// this thread went on to join an engine thread that was waiting for its
	// turn, and the app hung there for good (Android 16 relaunching the
	// activity for a density change in run 42416576870)
	OXTLog("Yielding to engine thread to perform finalization phase", 0);
	while (!s_engine_left)
		co_yield_to_engine();

	// Finalize bitmap mutex
	pthread_mutex_destroy(&s_android_bitmap_mutex);

	// Free the global bitmap ref (if any)
	if (s_android_bitmap != nullptr)
	{
		env -> DeleteGlobalRef(s_android_bitmap);
		s_android_bitmap = nullptr;
	}

	// Free the global ref
	env -> DeleteGlobalRef(s_android_view);
	s_android_view = nullptr;
	env -> DeleteGlobalRef(s_android_view_class);
	s_android_view_class = nullptr;
	env -> DeleteGlobalRef(s_android_container);
	s_android_container = nullptr;
    env -> DeleteGlobalRef(s_android_class_loader);
    s_android_class_loader = nullptr;
	env -> DeleteGlobalRef(s_android_activity);
	s_android_activity = nullptr;

	void *t_result;
	OXTLog("Engine has finalized");
	s_android_engine_thread.Join(&t_result);

	pthread_cond_destroy(&s_coroutine_condition);
	pthread_mutex_destroy(&s_coroutine_mutex);
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doRestart(JNIEnv *env, jobject object, jobject view)
{
	OXTLog("doRestart called");
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doStart(JNIEnv *env, jobject object)
{
	OXTLog("doStart called");
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doStop(JNIEnv *env, jobject object)
{
	OXTLog("doStop called");
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doPause(JNIEnv *env, jobject object)
{
	OXTLog("doPause called");
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doResume(JNIEnv *env, jobject object)
{
	OXTLog("doResume called");
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doLowMemory(JNIEnv *env, jobject object)
{
	OXTLog("doLowMemory called");
	static_cast<OXTScreenDC *>(OXTscreen) -> compact_memory();
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doProcess(JNIEnv *env, jobject object, bool timedout)
{
	// MW-2012-10-04: [[ Bug 10439 ]] If the engine thread isn't running, then do nothing.
	if (!s_engine_running)
		return;

	s_schedule_wakeup_was_broken = !timedout || s_schedule_wakeup_was_broken;
	co_yield_to_engine();
}

// MW-2013-08-07: [[ ExternalsApiV5 ]] Native implementation of the Engine 'doWait'
//   method - just calls OXTScreenDC::wait().
JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doWait(JNIEnv *env, jobject object, double time, bool dispatch, bool anyevent)
{
	if (!s_engine_running)
		return;
	
	OXTscreen -> wait(time, dispatch, anyevent);
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doReconfigure(JNIEnv *env, jobject object, int x, int y, int w, int h, jobject bitmap)
{
	OXTLog("doReconfigure(%d, %d, %d, %d, %p)", x, y, w, h, bitmap);

	bool t_resizing_bitmap;
	t_resizing_bitmap = (s_android_bitmap != nil);

	if (s_android_bitmap != nil)
	{
		env -> DeleteGlobalRef(s_android_bitmap);
		s_android_bitmap = nil;
	}

	s_android_bitmap = env -> NewGlobalRef(bitmap);

	AndroidBitmapInfo t_info;
	AndroidBitmap_getInfo(env, bitmap, &t_info);
	s_android_bitmap_width = t_info . width;
	s_android_bitmap_height = t_info . height;
	s_android_bitmap_stride = t_info . stride;
	
	s_android_bitmap_loc_x = x;
	s_android_bitmap_loc_y = y;
    
    bool t_updated;
    static_cast<OXTScreenDC *>(OXTscreen) -> updatedisplayinfo(t_updated);

	// MW-2011-10-01: [[ Bug 9772 ]] If we are resizing, we do a 'fit window', else
	//   we yield to engine.
	if (t_resizing_bitmap)
		static_cast<OXTScreenDC *>(OXTscreen) -> do_fit_window(false, true);
	else
		co_yield_to_engine();
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doTouch(JNIEnv *env, jobject object, int action, int id, int timestamp, int x, int y)
{
	OXTEventTouchPhase t_phase;
	switch(action)
	{
		case 0: // DOWN
		case 5: // NON-PRIMARY DOWN
			t_phase = kOXTEventTouchPhaseBegan;
			break;
		case 1: // UP
		case 6: // NON-PRIMARY UP
			t_phase = kOXTEventTouchPhaseEnded;
			break;
		case 2: // MOVE
			t_phase = kOXTEventTouchPhaseMoved;
			break;
		case 3: // CANCEL
			t_phase = kOXTEventTouchPhaseCancelled;
			break;
		default:
			return;
	}

	OXTPoint t_loc;
	t_loc = OXTPointMake(x, y);
	
	// IM-2014-01-31: [[ HiDPI ]] Convert screen to logical coords
	t_loc = OXTscreen -> screentologicalpoint(t_loc);
	
	// MW-2014-01-06: [[ Bug 11641 ]] Make sure we use 'id + 1' for the id as it needs to be non-zero
	//   (non-nil) for 'getmouse()'. (Android touch ids are 0 based).
	static_cast<OXTScreenDC *>(OXTscreen) -> handle_touch(t_phase, (void *)(id + 1), timestamp, t_loc.x, t_loc.y);
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doKeyPress(JNIEnv *env, jobject object, int modifiers, int char_code, int key_code)
{
	//OXTLog("doTouch(%d, %d, %d, %d, %d)", action, id, timestamp, x, y);
	static_cast<OXTScreenDC *>(OXTscreen) -> handle_key_press(modifiers, char_code, key_code);
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doShake(JNIEnv *env, jobject object, int action, jlong timestamp)
{
	OXTLog("doShake(%d, %d)", action, timestamp);
	static_cast<OXTScreenDC *>(OXTscreen) -> handle_motion((OXTEventMotionType)action, timestamp);
}

void OXTAndroidPhotoPickCanceled();
void OXTAndroidPhotoPickDone(const char *p_data, uint32_t p_size);
void OXTAndroidPhotoPickError(const char *p_error);

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doPhotoPickerCanceled(JNIEnv *env, jobject object)
{
	OXTAndroidPhotoPickCanceled();
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doPhotoPickerDone(JNIEnv *env, jobject object, jbyteArray data, jint size)
{
	jbyte *t_bytes = env->GetByteArrayElements(data, nil);
	OXTAndroidPhotoPickDone((char *)t_bytes, size);
	env->ReleaseByteArrayElements(data, t_bytes, 0);
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doPhotoPickerError(JNIEnv *env, jobject object, jstring error)
{
	const char *t_err_str = nil;
	t_err_str = env->GetStringUTFChars(error, nil);
	OXTAndroidPhotoPickError(t_err_str);
	env->ReleaseStringUTFChars(error, t_err_str);
}

void OXTAndroidMailDone();
void OXTAndroidMailCanceled();

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMailDone(JNIEnv *env, jobject object)
{
	OXTAndroidMailDone();
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMailCanceled(JNIEnv *env, jobject object)
{
	OXTAndroidMailCanceled();
}

void OXTAndroidBackPressed();

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doBackPressed(JNIEnv *env, jobject object)
{
	OXTAndroidBackPressed();
}

void OXTAndroidMenuKey();

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMenuKey(JNIEnv *env, jobject object)
{
	OXTAndroidMenuKey();
}

void OXTAndroidSearchKey();

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doSearchKey(JNIEnv *env, jobject object)
{
	OXTAndroidSearchKey();
}

void OXTAndroidOrientationChanged(int orientation);

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doOrientationChanged(JNIEnv *env, jobject object, jint orientation)
{
	OXTAndroidOrientationChanged(orientation);
}

//////////

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doSystemAppearanceChanged(JNIEnv *env, jobject object)
{
	OXTNotificationPostSystemAppearanceChanged();
}

//////////

struct OXTKeyboardActivatedEvent: public OXTCustomEvent
{
	OXTKeyboardActivatedEvent(float p_height)
	{
		m_height = p_height;
	}

	void Destroy(void)
	{
		delete this;
	}
	
	void Dispatch(void)
	{
        OXTscreen -> cleardisplayinfocache();
        OXTDefaultStackGet() -> getcurcard() -> message(OXTM_keyboard_activated);
	}
	
private:
	float m_height;
};

struct OXTKeyboardDeactivatedEvent: public OXTCustomEvent
{
	void Destroy(void)
	{
		delete this;
	}
	
	void Dispatch(void)
	{
        OXTscreen -> cleardisplayinfocache();
        OXTDefaultStackGet() -> getcurcard() -> message(OXTM_keyboard_deactivated);
	}
};


JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doKeyboardShown(JNIEnv *env, jobject object, int height)
{
	OXTEventQueuePostCustom(new OXTKeyboardActivatedEvent(height));
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doKeyboardHidden(JNIEnv *env, jobject object)
{
	OXTEventQueuePostCustom(new OXTKeyboardDeactivatedEvent);
}

//////////

void OXTAndroidTextDone();
void OXTAndroidTextCanceled();

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doTextDone(JNIEnv *env, jobject object)
{
	OXTAndroidTextDone();
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doTextCanceled(JNIEnv *env, jobject object)
{
	OXTAndroidTextCanceled();
}

void OXTAndroidMediaDone(OXTStringRef s_media_content);
void OXTAndroidMediaCanceled();

static OXTStringRef s_media_content = nil;

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMediaDone(JNIEnv *env, jobject object, jstring p_media_content)
{
	OXTLog("doMediaDone called - passing arg");

    if (s_media_content != nil)
        OXTValueRelease(s_media_content);
    s_media_content = nil;
    
    if (p_media_content != nil)
	{
		OXTJavaStringToStringRef(env, p_media_content, s_media_content);
	}

	OXTAndroidMediaDone(s_media_content);
}

JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doMediaCanceled(JNIEnv *env, jobject object)
{
	OXTAndroidMediaCanceled();
}

extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doLaunchFromUrl(JNIEnv *env, jobject object, jstring url) __attribute__((visibility("default")));
JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doLaunchFromUrl(JNIEnv *env, jobject object, jstring url)
{
	OXTAutoStringRef t_url_str;
    if (OXTJavaStringToStringRef(env, url, &t_url_str))
        OXTNotificationPostUrlWakeUp(*t_url_str);
}

extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doLaunchDataChanged(JNIEnv *env, jobject object) __attribute__((visibility("default")));
JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doLaunchDataChanged(JNIEnv *env, jobject object)
{
	/* UNCHECKED */ OXTNotificationPostLaunchDataChanged();
}

////////////////////////////////////////////////////////////////////////////////

static jmethodID s_get_asset_info_method = 0;

bool revandroid_getAssetOffsetAndLength(JNIEnv *env, jobject object, const char *p_filename, int32_t& r_offset, int32_t& r_length)
{
	if (s_get_asset_info_method == 0)
		s_get_asset_info_method = env -> GetMethodID(env -> GetObjectClass(object), "getAssetInfo", "(Ljava/lang/String;I)I");

	jstring t_filename_string;
	t_filename_string = env -> NewStringUTF(p_filename);

	int32_t t_offset, t_length;
	t_offset = env -> CallIntMethod(object, s_get_asset_info_method, t_filename_string, 0);
	t_length = env -> CallIntMethod(object, s_get_asset_info_method, t_filename_string, 1);

	env -> DeleteLocalRef(t_filename_string);

	if (t_offset == -1 || t_length == -1)
		return false;

	r_offset = t_offset;
	r_length = t_length;

	return true;
}

////////////////////////////////////////////////////////////////////////////////

bool revandroid_loadExternalLibrary(OXTStringRef p_external, OXTStringRef &r_path)
{
	OXTAndroidEngineRemoteCall("loadExternalLibrary", "xx", &r_path, p_external);
	
    return !OXTStringIsEmpty(r_path);
}

////////////////////////////////////////////////////////////////////////////////

bool OXTAndroidGetBuildInfo(OXTStringRef p_key, OXTStringRef& r_value)
{
	OXTAndroidEngineCall("getBuildInfo", "xx", &r_value, p_key);

    return !OXTStringIsEmpty(r_value);
}

////////////////////////////////////////////////////////////////////////////////

typedef enum
{
	kOXTBuildInfoKeyManufacturer,
	kOXTBuildInfoKeyModel,
	kOXTBuildInfoKeyDevice,
	kOXTBuildInfoKeyVersionRelease,
	kOXTBuildInfoKeyVersionIncremental,

	kOXTBuildInfoKeyCount
} OXTAndroidBuildInfoKey;

static const char *s_build_keys[] = {
	"MANUFACTURER",
	"MODEL",
	"DEVICE",
	"VERSION.RELEASE",
	"VERSION.INCREMENTAL",
};

static OXTStringRef *s_build_info = NULL;

// The rotations of the screen for the four orientations, on a device whose own are others
static int s_orientation_map[4] = {0, 0, 0, 0};
static bool s_have_orientation_map = false;

const int *OXTAndroidGetOrientationMap(void)
{
	return s_have_orientation_map ? s_orientation_map : nullptr;
}

bool OXTAndroidInitBuildInfo()
{
	if (s_build_info != NULL)
		return true;

	bool t_success = true;
	OXTStringRef *t_build_info = NULL;

	uint32_t t_key_count;
	t_key_count = kOXTBuildInfoKeyCount;

	if (t_success)
		t_success = OXTMemoryNewArray(t_key_count, t_build_info);

	for (uint32_t i = 0; i < t_key_count && t_success; i++)
	{
		t_success = OXTAndroidGetBuildInfo(OXTSTR(s_build_keys[i]), t_build_info[i]);
	}

	if (t_success)
		s_build_info = t_build_info;
	else
	{
		if (t_build_info != NULL)
		{
			for (uint32_t i = 0; i < t_key_count; i++)
			{
				OXTValueRelease(t_build_info[i]);
			}
			OXTMemoryDeleteArray(t_build_info);
		}
	}

	return t_success;
}

void OXTAndroidFinalizeBuildInfo()
{
    if (s_build_info != NULL)
    {
        uint32_t t_count;
        t_count = kOXTBuildInfoKeyCount;
        for (uint32_t i = 0; i < t_count; i++)
        {
            OXTValueRelease(s_build_info[i]);
        }
        OXTMemoryDeleteArray(s_build_info);
        // AL-2014-10-08: [[ Bug 13626 ]] Set s_build_info back to NULL when finalizing
        s_build_info = NULL;
    }
}

bool OXTAndroidSignatureMatch(const char *p_signature)
{
    OXTAutoStringRef t_signature;
    OXTAutoArrayRef t_signature_array;
    /* UNCHECKED */ OXTStringCreateWithCString(p_signature, &t_signature);
    /* UNCHECKED */ OXTStringSplit(*t_signature, OXTSTR("|"), nil, kOXTCompareExact, &t_signature_array);
    uindex_t t_count;
	t_count = OXTArrayGetCount(*t_signature_array);
	for (uindex_t i = 0; i < t_count; i++)
	{
		OXTValueRef t_val;
        /* UNCHECKED */ OXTArrayFetchValueAtIndex(*t_signature_array, i + 1, t_val);
        OXTStringRef t_val_str = (OXTStringRef)t_val;
        OXTLog("testing component (%@)", t_val_str);
        if (!OXTStringIsEqualTo(t_val_str, s_build_info[i], kOXTCompareCaseless))
            return false;
    }
    return true;
}

bool OXTAndroidSetOrientationMap(int p_map[4], const char *p_mapping)
{
	OXTLog("OXTAndroidSetOrientationMap(%s)", p_mapping);
	bool t_success = true;

	int16_t t_portrait, t_landscape;

	t_success = OXTU_stoi2x2(OXTString(p_mapping), t_portrait, t_landscape);

	if (t_success)
		t_success = (t_portrait == 0) || (t_portrait == 90) || (t_portrait == 180) || (t_portrait == 270);
	if (t_success)
		t_success = (t_landscape == 0) || (t_landscape == 90) || (t_landscape == 180) || (t_landscape == 270);

	if (t_success)
		t_success = (t_landscape % 180) != (t_portrait % 180);

	if (t_success)
	{
		p_map[0] = t_portrait;
		p_map[1] = (t_landscape + 180) % 360;
		p_map[2] = (t_portrait + 180) % 360;
		p_map[3] = t_landscape;
	}
	return t_success;
}

// called on init, check for existance of device configuration file and read in
// device-specific orientation mappings
//
// identify device / android version by:
//    MANUFACTURER|MODEL|DEVICE|VERSION.RELEASE|VERSION.INCREMENTAL


bool OXTAndroidLoadDeviceConfiguration()
{
	bool t_success = true;
	bool t_this_device = false;


	OXTAutoStringRef t_config_file_path;

	uint32_t t_filesize;
	t_filesize = 0;

	IO_handle t_filehandle = NULL;
	char *t_file_buffer = NULL;

	char ** t_lines = NULL;
	uint32_t t_line_count = 0;

	if (t_success)
		t_success = OXTAndroidInitBuildInfo();

	if (t_success)
		t_success = OXTStringFormat(&t_config_file_path, "%@/lc_device_config.txt", OXTStartupGetEnginePath());

	if (t_success)
	{
        t_filehandle = OXTS_open(*t_config_file_path, kOXTOpenFileModeRead, false, false, 0);
		t_success = t_filehandle != NULL;
	}

	if (t_success)
	{
		t_filesize = OXTS_fsize(t_filehandle);
		// +1 for terminating null byte
		t_success = OXTMemoryAllocate(t_filesize + 1, t_file_buffer);
	}

	if (t_success)
        if (OXTS_readfixed(t_file_buffer, t_filesize, t_filehandle) != IO_NORMAL)
            t_success = false;

	if (t_success)
	{
		t_file_buffer[t_filesize] = '\0';
		t_success = OXTCStringSplit(t_file_buffer, '\n', t_lines, t_line_count);
	}

	if (t_success)
	{
		for (uint32_t i = 0; i < t_line_count; i++)
		{
			// check for CRLF line endings
			uint32_t t_line_length = OXTCStringLength(t_lines[i]);
			if (t_line_length > 0 && t_lines[i][t_line_length - 1] == '\r')
				t_lines[i][t_line_length - 1] = '\0';

			if (OXTCStringBeginsWith(t_lines[i], "device="))
			{
				t_this_device = (OXTAndroidSignatureMatch(t_lines[i] + 7));
			}
			else if (t_this_device)
			{
				if (OXTCStringBeginsWith(t_lines[i], "orientation_map="))
				{
					if (OXTAndroidSetOrientationMap(s_orientation_map, t_lines[i] + 16))
						s_have_orientation_map = true;
				}
			}
		}
	}

	if (t_lines != NULL)
	{
		for (uint32_t i = 0; i < t_line_count; i++)
			OXTCStringFree(t_lines[i]);
		OXTMemoryDeallocate(t_lines);
	}
	if (t_filehandle != NULL)
		OXTS_close(t_filehandle);
	if (t_file_buffer != NULL)
		OXTMemoryDeallocate(t_file_buffer);

	return t_success;
}

////////////////////////////////////////////////////////////////////////////////

extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_OpenGLView_doSurfaceCreated(JNIEnv *env, jobject object, jobject view) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_OpenGLView_doSurfaceDestroyed(JNIEnv *env, jobject object, jobject view) __attribute__((visibility("default")));
extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_OpenGLView_doSurfaceChanged(JNIEnv *env, jobject object, jobject view) __attribute__((visibility("default")));

JNIEXPORT void JNICALL Java_com_runrev_android_OpenGLView_doSurfaceCreated(JNIEnv *env, jobject object, jobject p_view)
{
	OXTLog("doSurfaceCreated called");

	// Get the openglview methods
	if (s_openglview_start_method == nil)
	{
		jclass t_view_class;
		t_view_class = env -> GetObjectClass(p_view);
		s_openglview_start_method = env -> GetMethodID(t_view_class, "startGLES", "(I)V");
		s_openglview_finish_method = env -> GetMethodID(t_view_class, "finish", "()V");
		s_openglview_configure_method = env -> GetMethodID(t_view_class, "configure", "()V");
		s_openglview_swap_method = env -> GetMethodID(t_view_class, "swap", "()V");
	}
}

static void doSurfaceDestroyedCallback(void *)
{
	// Make sure we do a full redraw when we get the surface back. We must do this
	// before we finish the OpenGL context as we could make OpenGL calls at this
	// point.
	if (s_android_opengl_enabled)
		OXTRedrawDirtyScreen();

	// Reset OpenGL context
	if (s_android_opengl_context != nil)
		OXTGLContextReset(s_android_opengl_context);

	// Discard all the OpenGL state.
	s_java_env -> CallVoidMethod(s_android_opengl_view, s_openglview_finish_method);

	// We have no surface at the moment, so disable screen updates.
	if (s_android_opengl_visible)
		OXTRedrawDisableScreenUpdates();
}

JNIEXPORT void JNICALL Java_com_runrev_android_OpenGLView_doSurfaceDestroyed(JNIEnv *env, jobject object, jobject p_view)
{
	OXTLog("doSurfaceDestroyed called");

	co_yield_to_engine_and_call(doSurfaceDestroyedCallback, nil);

	env -> DeleteGlobalRef(s_android_opengl_view);
	s_android_opengl_view = nil;
}

static void doSurfaceChangedCallback(void *p_is_init)
{
	bool t_is_init;
	t_is_init = (bool)p_is_init;

	// If the view is nil, then this must be an initializing change.
	if (t_is_init)
		s_java_env -> CallVoidMethod(s_android_opengl_view, s_openglview_start_method, kOXTAndroidOpenGLESVersion);

	// Make sure we have a valid surface.
	s_java_env -> CallVoidMethod(s_android_opengl_view, s_openglview_configure_method);

	// We can now re-enable screen updates.
	OXTRedrawEnableScreenUpdates();

	if (s_android_opengl_context != nil)
	{
		// Reset & re-initialize the OpenGL context
		OXTGLContextReset(s_android_opengl_context);
		/* UNCHECKED */ OXTGLContextInit(s_android_opengl_context);
	}

	// Force a redraw of the current window. If this is an initializing change,
	// re-render the whole screen.
	if (t_is_init)
		OXTRedrawUpdateScreen();
	else
		static_cast<OXTScreenDC *>(OXTscreen) -> refresh_current_window();
}

JNIEXPORT void JNICALL Java_com_runrev_android_OpenGLView_doSurfaceChanged(JNIEnv *env, jobject object, jobject p_view)
{
	OXTLog("doSurfaceChanged called");

	bool t_is_init;
	t_is_init = false;

	if (s_android_opengl_view == nil)
	{
		t_is_init = true;
		s_android_opengl_view = env -> NewGlobalRef(p_view);
	}

	co_yield_to_engine_and_call(doSurfaceChangedCallback, (void *)t_is_init);
}

void OXTPlatformEnableOpenGLMode(void)
{
	if (s_android_opengl_enabled)
		return;

	OXTRedrawDisableScreenUpdates();

	// Create new OpenGL context to manage shader setup, etc.
	/* UNCHECKED */ OXTGLContextCreate(s_android_opengl_context);

	OXTAndroidEngineRemoteCall("enableOpenGLView", "v", nil);

	s_android_opengl_enabled = true;
	s_android_opengl_visible = false;
}

void OXTPlatformDisableOpenGLMode(void)
{
	if (!s_android_opengl_enabled)
		return;

	s_android_opengl_enabled = false;
	s_android_opengl_visible = false;

	OXTAndroidEngineRemoteCall("disableOpenGLView", "v", nil);

	// Release OpenGL context
	OXTGLContextDestroy(s_android_opengl_context);
	s_android_opengl_context = nil;

	OXTRedrawEnableScreenUpdates();
}

OXTGLContextRef OXTPlatformGetOpenGLContext(void)
{
	return s_android_opengl_context;
}

////////////////////////////////////////////////////////////////////////////////

static bool s_in_permission_dialog = false;
static bool s_permission_granted = false;

OXT_DLLEXPORT_DEF
bool OXTAndroidCheckRuntimePermission(OXTStringRef p_permission)
{
    bool t_result;
    s_in_permission_dialog = true;
    OXTAndroidEngineRemoteCall("askPermission", "bx", &t_result, p_permission);
    
    while (s_in_permission_dialog)
        OXTscreen -> wait(60.0, False, True);

    return s_permission_granted;
}

OXT_DLLEXPORT_DEF
bool OXTAndroidCheckPermissionExists(OXTStringRef p_permission)
{
    bool t_result;
    OXTAndroidEngineRemoteCall("checkPermissionExists", "bx", &t_result, p_permission);
    
    return t_result;
}

OXT_DLLEXPORT_DEF
bool OXTAndroidHasPermission(OXTStringRef p_permission)
{
    bool t_result;
    OXTAndroidEngineRemoteCall("checkHasPermissionGranted", "bx", &t_result, p_permission);
    
    return t_result;
}

extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doAskPermissionDone(JNIEnv *env, jobject object, bool granted) __attribute__((visibility("default")));
JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doAskPermissionDone(JNIEnv *env, jobject object, bool granted)
{
    s_in_permission_dialog = false;
    s_permission_granted = granted;
    OXTAndroidBreakWait();
}

/////////////////////////////////////////////////////////////////////////////////

bool android_run_on_main_thread(void *p_callback, void *p_callback_state, int p_options);

typedef void (*OXTExternalThreadOptionalCallback)(void *state);
typedef void (*OXTExternalThreadRequiredCallback)(void *state, int flags);
enum
{
	// Post the callback and wait until the callback is invoked
	kOXTExternalRunOnMainThreadSend = 0 << 0,
	// Post the callback and return immediately
	kOXTExternalRunOnMainThreadPost = 1 << 0,
	// The callback does not have to be executed
	kOXTExternalRunOnMainThreadOptional = 0 << 1,
	// The callback has to be executed (changes signature)
	kOXTExternalRunOnMainThreadRequired = 1 << 1,
	// The callback should be invoked in a script-safe environment
	kOXTExternalRunOnMainThreadSafe = 0 << 2,
	// The callback should can be invoked in a non-script-safe environment
	kOXTExternalRunOnMainThreadUnsafe = 1 << 2,
	// The callback should be invoked as soon as possible
	kOXTExternalRunOnMainThreadImmediate = 0 << 3,
	// The callback should be invoked synchronized to the event queue
	kOXTExternalRunOnMainThreadDeferred = 1 << 3,
	// Call the callback on the UI thread (Android only at the moment).
	kOXTExternalRunOnMainThreadJumpToUI = 1 << 4,
	// Call the callback on the Engine thread (Android only at the moment).
	kOXTExternalRunOnMainThreadJumpToEngine = 2 << 4,
};

class OXTRunOnMainThreadEvent: public OXTCustomEvent
{
public:
	OXTRunOnMainThreadEvent(void *p_callback, void *p_callback_context, int p_options)
	{
		m_callback = p_callback;
		m_callback_context = p_callback_context;
		m_options = p_options;
		m_dispatched = false;
	}
	
	void Destroy(void)
	{
		if (!m_dispatched && (m_options & kOXTExternalRunOnMainThreadRequired) != 0)
			((OXTExternalThreadRequiredCallback)m_callback)(m_callback_context, 1);
		delete this;
	}
	
	void Dispatch(void)
	{
		m_dispatched = true;
		
		if ((m_options & kOXTExternalRunOnMainThreadRequired) != 0)
			((OXTExternalThreadRequiredCallback)m_callback)(m_callback_context, 0);
		else
			((OXTExternalThreadOptionalCallback)m_callback)(m_callback_context);
	}
	
private:
	void *m_callback;
	void *m_callback_context;
	int m_options;
	bool m_dispatched;
};

class OXTRunOnMainThreadHelper
{
public:
	OXTRunOnMainThreadHelper(void *p_callback, void *p_callback_context, int p_options)
	{
		m_callback = p_callback;
		m_callback_context = p_callback_context;
		m_options = p_options;
	}
	
	void Dispatch(void)
	{
		android_run_on_main_thread(m_callback, m_callback_context, m_options);
	}
	
	static void DispatchThunk(void *self)
	{
		((OXTRunOnMainThreadHelper *)self) -> Dispatch();
		delete ((OXTRunOnMainThreadHelper *)self);
	}
	
private:
	void *m_callback;
	void *m_callback_context;
	int m_options;
};

extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doNativeNotify(JNIEnv *env, jobject object, jlong p_callback, jlong p_context) __attribute__((visibility("default")));
JNIEXPORT void JNICALL Java_com_runrev_android_Engine_doNativeNotify(JNIEnv *env, jobject object, jlong p_callback, jlong p_context)
{
	co_yield_to_engine_and_call((co_yield_callback_t)p_callback, (void *)p_context);
}

bool android_run_on_main_thread(void *p_callback, void *p_callback_state, int p_options)
{
	// If this is a jump, then handle things differently.
	if ((p_options & (kOXTExternalRunOnMainThreadJumpToUI | kOXTExternalRunOnMainThreadJumpToEngine)) != 0)
	{
		if ((p_options & ~(kOXTExternalRunOnMainThreadJumpToUI | kOXTExternalRunOnMainThreadJumpToEngine)) != 0)
			return false;
		
		if ((p_options & kOXTExternalRunOnMainThreadJumpToUI) != 0)
		{
			if (s_android_ui_thread.IsCurrent())
				((co_yield_callback_t)p_callback)(p_callback_state);
			else
				co_yield_to_android_and_call((co_yield_callback_t)p_callback, p_callback_state);
		}
		else
		{
			if (s_android_engine_thread.IsCurrent())
				((co_yield_callback_t)p_callback)(p_callback_state);
			else
				co_yield_to_engine_and_call((co_yield_callback_t)p_callback, p_callback_state);
		}
		
		return true;
	}
	
	// If the current thread is not the engine thread, then we must poke
	// the main thread (i.e. we are on a non-main thread).
	if (!s_android_engine_thread.IsCurrent() &&
	    !s_android_ui_thread.IsCurrent())
	{
		if ((p_options & kOXTExternalRunOnMainThreadPost) == 0)
		{
			__android_log_print(ANDROID_LOG_INFO, "LiveCode", "RunOnMainThread send from non-main thread not implemented.");
			abort();
			return false;
		}
		
		OXTRunOnMainThreadHelper *t_helper;
		t_helper = new (nothrow) OXTRunOnMainThreadHelper(p_callback, p_callback_state, p_options);
		OXTAndroidEngineCall("nativeNotify", "vjj", nil, reinterpret_cast<jlong>(OXTRunOnMainThreadHelper::DispatchThunk), reinterpret_cast<jlong>(t_helper));
        return true;
	}
	
	// Unsafe and immediate -> queue and perform
	if ((p_options & (kOXTExternalRunOnMainThreadDeferred | kOXTExternalRunOnMainThreadUnsafe)) == (kOXTExternalRunOnMainThreadUnsafe | kOXTExternalRunOnMainThreadImmediate))
	{
		if ((p_options & kOXTExternalRunOnMainThreadPost) == 0)
		{
			if ((p_options & kOXTExternalRunOnMainThreadRequired) != 0)
				((OXTExternalThreadRequiredCallback)p_callback)(p_callback_state, 0);
			else
				((OXTExternalThreadOptionalCallback)p_callback)(p_callback_state);
			return true;
		}
		
		OXTRunOnMainThreadHelper *t_helper;
		t_helper = new (nothrow) OXTRunOnMainThreadHelper(p_callback, p_callback_state, p_options & ~kOXTExternalRunOnMainThreadPost);
		OXTAndroidEngineCall("nativeNotify", "vjj", nil, reinterpret_cast<jlong>(OXTRunOnMainThreadHelper::DispatchThunk), reinterpret_cast<jlong>(t_helper));
        return true;
	}
	
	// Safe and immediate -> post to front of event queue
	// Unsafe/Safe and deferred -> post to back of event queue
	OXTRunOnMainThreadEvent *t_event;
	t_event = new (nothrow) OXTRunOnMainThreadEvent(p_callback, p_callback_state, p_options);
	if ((p_options & kOXTExternalRunOnMainThreadDeferred) != 0)
		OXTEventQueuePostCustom(t_event);
	else
		OXTEventQueuePostCustomAtFront(t_event);
	
	return true;
}

////////////////////////////////////////////////////////////////////////////////

OXTUIDC *OXTCreateScreenDC(void)
{
	return new OXTScreenDC;
}

////////////////////////////////////////////////////////////////////////////////

extern "C" JNIEXPORT jstring JNICALL Java_com_runrev_android_Engine_doGetCustomPropertyValue(JNIEnv *env, jobject object, jstring set, jstring property) __attribute__((visibility("default")));
JNIEXPORT jstring JNICALL Java_com_runrev_android_Engine_doGetCustomPropertyValue(JNIEnv *env, jobject object, jstring set, jstring property)
{
    bool t_success = true;

    jstring t_js = nil;

    OXTAutoStringRef t_property, t_set;

    t_success = OXTJavaStringToStringRef(env, set, &t_set) && OXTJavaStringToStringRef(env, property, &t_property);

    OXTNewAutoNameRef t_set_name, t_prop_name;
    if (t_success)
    {
        OXTNameCreate(*t_set, &t_set_name);
        OXTNameCreate(*t_property, &t_prop_name);
    }

    OXTExecValue t_value;
    OXTExecContext ctxt(nil, nil, nil);
    
    if (OXTDefaultStackGet() -> getcustomprop(ctxt, *t_set_name, *t_prop_name, nil, t_value))
    {
        OXTAutoStringRef t_string_value;
        OXTExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kOXTExecValueTypeStringRef, &(&t_string_value));

        if (!ctxt . HasError())
            t_success = OXTJavaStringFromStringRef(env, *t_string_value, t_js);
    }

    return t_js;
}

////////////////////////////////////////////////////////////////////////////////

JNIEXPORT jobject JNICALL Java_com_runrev_android_Engine_doGetFocusedRect(JNIEnv *env, jobject object)
{
    OXTObject *t_object = OXTField::getactive();
    if (t_object == nullptr)
    {
        t_object = OXTDefaultStackGet()->getcard()->getkfocused();
    }
    
    if (t_object == nullptr)
    {
        t_object = OXTDefaultStackGet()->getcard();
    }
    
    if (t_object == nullptr)
    {
        return nullptr;
    }
    
    OXTRectangle t_object_rect = t_object -> getrect();
    OXTGAffineTransform t_transform = OXTDefaultStackGet()->getdevicetransform();
    
    OXTRectangle t_transformed_object_rect =
            OXTRectangleGetTransformedBounds(t_object_rect, t_transform);
    
    jclass t_class = env->FindClass("android/graphics/Rect");
    if (t_class == nullptr)
    {
        return nullptr;
    }
    
    jmethodID t_constructor = env->GetMethodID(t_class, "<init>", "(IIII)V");
    if (t_constructor == nullptr)
    {
        return nullptr;
    }
    jobject t_rect = env->NewObject(t_class,
                                    t_constructor,
                                    t_transformed_object_rect.x,
                                    t_transformed_object_rect.y,
                                    t_transformed_object_rect.x + t_transformed_object_rect.width,
                                    t_transformed_object_rect.y + t_transformed_object_rect.height);

    return t_rect;
}

////////////////////////////////////////////////////////////////////////////////

void OXTAndroidInitEngine()
{
    OXTAndroidEngineCall("onAppLaunched", "v", nil);
}

////////////////////////////////////////////////////////////////////////////////

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) __attribute__((visibility("default")));

// This is called when our native bundle is loaded. We use it to cache the JavaVM
// pointer.
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved)
{
	s_java_vm = vm;
	vm -> GetEnv((void **)&s_android_ui_env, JNI_VERSION_1_2);

	return JNI_VERSION_1_2;
}

JNIEnv *OXTJavaGetThreadEnv()
{
    JNIEnv *t_env = nil;
    s_java_vm->GetEnv((void**)&t_env, JNI_VERSION_1_2);
    return t_env;
}

JNIEnv *OXTJavaAttachCurrentThread()
{
    JNIEnv *t_env;
    t_env = nil;
    if (s_java_vm -> AttachCurrentThread(&t_env, nil) < 0)
        return nil;
    return t_env;
}

void OXTJavaDetachCurrentThread()
{
    s_java_vm -> DetachCurrentThread();
}


////////////////////////////////////////////////////////////////////////////////
