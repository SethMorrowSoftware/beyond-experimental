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

// Due to licensing issues with the Inneractive SDK, support for mobile ads
// in community is disabled.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"


#include "globals.h"
#include "stack.h"
#include "system.h"
#include "player.h"
#include "eventqueue.h"
#include "osspec.h"

#include "mblandroid.h"
#include "mblandroidutil.h"

#include "mblandroidjava.h"
#include "mblsyntax.h"

#include <jni.h>
#include "mblandroidjava.h"

#include "mblad.h"
#include "resolution.h"

#ifdef FEATURE_INNERACTIVE

////////////////////////////////////////////////////////////////////////////////

static jobject s_admodule = nil;

////////////////////////////////////////////////////////////////////////////////

class OXTAndroidInneractiveAd : public OXTAd
{
public:
    OXTAndroidInneractiveAd(OXTAdType p_type, uint32_t p_top_left_x, uint32_t p_top_left_y, uint32_t p_timeout, jobject p_meta_data);
    
    bool Create(void);
    void Delete(void);
    
    jobject GetView(void);
    
    bool GetVisible(void);
    void SetVisible(bool p_visible);
    OXTAdTopLeft GetTopLeft();
    void SetTopLeft(OXTAdTopLeft p_top_left);
    
    static bool FindByView(jobject p_view, OXTAndroidInneractiveAd *&r_ad);   
    
private:
	jobject m_view;
    OXTAdType m_type;
    OXTAdTopLeft m_top_left;
    uint32_t m_timeout;
    jobject m_meta_data;
};

////////////////////////////////////////////////////////////////////////////////

OXTAndroidInneractiveAd::OXTAndroidInneractiveAd(OXTAdType p_type, uint32_t p_top_left_x, uint32_t p_top_left_y, uint32_t p_timeout, jobject p_meta_data)

{
    m_view = nil;
    m_type = p_type;
    m_top_left.x = p_top_left_x;
    m_top_left.y = p_top_left_y;
    m_timeout = p_timeout;
    m_meta_data = p_meta_data;
}

bool OXTAndroidInneractiveAd::Create(void)
{
	OXTAndroidObjectRemoteCall(s_admodule, "createInneractiveAd", "oxiiiim", &m_view, OXTAdGetInneractiveKey(), m_type, m_top_left.x, m_top_left.y, m_timeout, m_meta_data);
    if (m_meta_data != nil)
    {
        JNIEnv *env;
        env = OXTJavaGetThreadEnv();        
        OXTJavaFreeMap(env, m_meta_data);
        m_meta_data = nil;
    }
    return (m_view != nil);
}

void OXTAndroidInneractiveAd::Delete()
{
    JNIEnv *env;
    env = OXTJavaGetThreadEnv();    

    if (m_view != nil)
    {
		OXTAndroidObjectRemoteCall(s_admodule, "removeAd", "vo", nil, m_view);
        env->DeleteGlobalRef(m_view);        
        m_view = nil;
    }
    
    if (m_meta_data != nil)
    {
        OXTJavaFreeMap(env, m_meta_data);
        m_meta_data = nil;
    }
}

jobject OXTAndroidInneractiveAd::GetView(void)
{
    return m_view;
}

bool OXTAndroidInneractiveAd::GetVisible(void)
{    
    bool t_visible;
    t_visible = false;
    OXTAndroidObjectRemoteCall(m_view, "getVisible", "b", &t_visible);
    return t_visible;
}

void OXTAndroidInneractiveAd::SetVisible(bool p_visible)
{
    OXTAndroidObjectRemoteCall(m_view, "setVisible", "vb", nil, p_visible);
}

OXTAdTopLeft OXTAndroidInneractiveAd::GetTopLeft()
{   
    OXTAdTopLeft t_top_left = {0,0};
    OXTAndroidObjectRemoteCall(m_view, "getLeft", "i", &t_top_left.x);
    OXTAndroidObjectRemoteCall(m_view, "getTop", "i", &t_top_left.y);
    
    // MM-2013-09-30: [[ Bug 11227 ]] Make sure we take into account device scale when positioning ads.
    OXTGFloat t_device_scale;
    t_device_scale = OXTResGetPixelScale();
    t_top_left . x = (uint32_t) t_top_left . x / t_device_scale;
    t_top_left . y = (uint32_t) t_top_left . y / t_device_scale;

    return t_top_left;     
}

void OXTAndroidInneractiveAd::SetTopLeft(OXTAdTopLeft p_top_left)
{
    // MM-2013-09-30: [[ Bug 11227 ]] Make sure we take into account device scale when positioning ads.
    OXTGFloat t_device_scale;
    t_device_scale = OXTResGetPixelScale();
    p_top_left . x = (uint32_t) p_top_left . x * t_device_scale;
    p_top_left . y = (uint32_t) p_top_left . y * t_device_scale;
    
    OXTAndroidObjectRemoteCall(m_view, "setTopLeft", "vii", nil, p_top_left.x, p_top_left.y);
}

////////////////////////////////////////////////////////////////////////////////

// TODO - Should probably improve this to use a similar method to native controls.
bool OXTAndroidInneractiveAd::FindByView(jobject p_view, OXTAndroidInneractiveAd *&r_ad)
{
    JNIEnv *env;
    env = OXTJavaGetThreadEnv();
    
    for(OXTAndroidInneractiveAd *t_ad = (OXTAndroidInneractiveAd*) OXTAd::GetFirst(); t_ad != nil; t_ad = (OXTAndroidInneractiveAd*) t_ad->GetNext())
        if (env->IsSameObject(p_view, t_ad->GetView()) == JNI_TRUE)
        {
            r_ad = t_ad;
            return true;
        }
    
    return false;
}

////////////////////////////////////////////////////////////////////////////////

void OXTSystemInneractiveAdInit()
{
	s_admodule = nil;
}

//////////

// IM-2013-04-17: [[ AdModule ]] call out to Engine method to load AdModule class
bool OXTAndroidInneractiveAdInitModule()
{
	if (s_admodule != nil)
		return true;
	
	OXTAndroidEngineCall("loadAdModule", "o", &s_admodule);
	
	return s_admodule != nil;
}

//////////

bool OXTSystemInneractiveAdCreate(OXTExecContext &ctxt, OXTAd *&r_ad, OXTAdType p_type, uint32_t p_top_left_x, uint32_t p_top_left_y, uint32_t p_timeout, OXTArrayRef p_meta_data)
{
	if (!OXTAndroidInneractiveAdInitModule())
		return false;
	
    bool t_success;
    t_success = true;
        
    JNIEnv *t_env;
    t_env = OXTJavaGetThreadEnv();
    jobject t_meta_data;
    t_meta_data = nil;
    if (t_success)
        t_success = OXTJavaInitMap(t_env, t_meta_data);
    
    if (p_meta_data != nil)
    {
        OXTValueRef t_value;
        OXTAutoStringRef t_value_string;
        if (t_success)
        {
            OXTNewAutoNameRef t_age_key;
            OXTNameCreateWithCString("age", &t_age_key);
            
            if (OXTArrayFetchValue(p_meta_data, false, *t_age_key, t_value))
            {
                /* UNCHECKED */ ctxt . ConvertToString(t_value, &t_value_string);
                t_success = OXTJavaMapPutStringToString(t_env, t_meta_data, OXTSTR("age"), *t_value_string);
            }
        }
        if (t_success)
        {            
            OXTNewAutoNameRef t_distrib_key;
            OXTNameCreateWithCString("distribution id", &t_distrib_key);
            
            if (OXTArrayFetchValue(p_meta_data, false, *t_distrib_key, t_value))
            {
                /* UNCHECKED */ ctxt . ConvertToString(t_value, &t_value_string);
                t_success = OXTJavaMapPutStringToString(t_env, t_meta_data, OXTSTR("distribution id"), *t_value_string);
            }
        }
		
        if (t_success)
        {
            OXTNewAutoNameRef t_gender_key;
            OXTNameCreateWithCString("gender", &t_gender_key);
            
            if (OXTArrayFetchValue(p_meta_data, false, *t_gender_key, t_value))
            {
                /* UNCHECKED */ ctxt . ConvertToString(t_value, &t_value_string);
                t_success = OXTJavaMapPutStringToString(t_env, t_meta_data, OXTSTR("gender"), *t_value_string);
            }
        }
        if (t_success)
        {
            OXTNewAutoNameRef t_keywords_key;
            OXTNameCreateWithCString("keywords", &t_keywords_key);
            
            if (OXTArrayFetchValue(p_meta_data, false, *t_keywords_key, t_value))
            {
                /* UNCHECKED */ ctxt . ConvertToString(t_value, &t_value_string);
                t_success = OXTJavaMapPutStringToString(t_env, t_meta_data, OXTSTR("keywords"), *t_value_string);
            }
        }
        if (t_success)
        {
            OXTNewAutoNameRef t_phone_key;
            OXTNameCreateWithCString("phone number", &t_phone_key);
            
            if (OXTArrayFetchValue(p_meta_data, false, *t_phone_key, t_value))
            {
                /* UNCHECKED */ ctxt . ConvertToString(t_value, &t_value_string);
                t_success = OXTJavaMapPutStringToString(t_env, t_meta_data, OXTSTR("phone number"), *t_value_string);
            }
        }
    }
    
    OXTAd *t_ad;
    t_ad = nil;
    if (t_success)
    {
        t_ad = new OXTAndroidInneractiveAd(p_type, p_top_left_x, p_top_left_y, p_timeout, t_meta_data);
        t_success = t_ad != nil;
    }
    
    if (t_success)
        r_ad = t_ad;
    
    if (!t_success)
        if (t_meta_data != nil)
            OXTJavaFreeMap(t_env, t_meta_data);
	
    return t_success;
}

////////////////////////////////////////////////////////////////////////////////

extern "C" JNIEXPORT void JNICALL Java_com_runrev_android_InneractiveAdWrapper_doAdUpdate(JNIEnv *env, jobject object, jint event) __attribute__((visibility("default")));

JNIEXPORT void JNICALL Java_com_runrev_android_InneractiveAdWrapper_doAdUpdate(JNIEnv *env, jobject object, jint event)
{
    OXTAndroidInneractiveAd *t_ad;
    t_ad = nil;
	OXTAdPostMessage(t_ad, (OXTAdEventType) event);
}

////////////////////////////////////////////////////////////////////////////////

#else

void OXTSystemInneractiveAdInit()
{
}

bool OXTSystemInneractiveAdCreate(OXTExecContext &ctxt, OXTAd *&r_ad, OXTAdType p_type, uint32_t p_top_left_x, uint32_t p_top_left_y, uint32_t p_timeout, OXTArrayRef p_meta_data)
{
	return false;
}

#endif

