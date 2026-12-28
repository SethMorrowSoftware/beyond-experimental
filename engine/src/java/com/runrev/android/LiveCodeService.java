/* Copyright (C) 2017 LiveCode Ltd.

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

package com.runrev.android;

import android.os.*;
import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.content.pm.ServiceInfo;
import android.media.AudioManager;
import android.util.Log;

public class LiveCodeService extends Service
{
	public static final String TAG = "revandroid.LiveCodeService";
    
    // OXT-Beyond: Android 17 and newer let an app that is not on the screen play sound
    // only while a service of it is in the foreground, whichever API it targets.
    // Without one the sound ends, and nothing says why
    // (https://developer.android.com/about/versions/17/changes/bg-audio). So the service
    // of an app that plays sound in the background is in the foreground while something
    // sounds, and Android shows a notice with the app's name for as long, which opens
    // the app. It goes there as it starts, when the app is on the screen, as Android asks
    // for. The manifest says of the service that it plays sound (mediaPlayback), which
    // the builder writes for a stack with the Android Background Audio library. The
    // service of any other app, and every service on older Android, runs as before
    protected static final int ANDROID_17 = 37;
    
    // The notice's number, far from those of a script's notifications, which count up
    // from 1, and its channel
    protected static final int NOTICE = 0x4F5854;
    protected static final String NOTICE_CHANNEL = "background_sound";
    
    // How often the service listens whether something sounds, and after how many times
    // of silence it leaves the foreground: a sound that ended may be followed by another
    protected static final int LISTEN_EVERY = 30 * 1000;
    protected static final int SILENT_TIMES = 4;
    
    // The service that listens, and whether the app is on the screen (LiveCodeActivity)
    protected static LiveCodeService s_service;
    protected static boolean s_app_shown = true;
    
    protected final Handler m_handler = new Handler(Looper.getMainLooper());
    protected boolean m_in_foreground;
    protected int m_silent;
    
    protected final Runnable m_listen = new Runnable()
    {
        @Override
        public void run()
        {
            if (somethingSounds())
            {
                m_silent = 0;
                // Android lets a service go to the foreground while the app is shown
                if (s_app_shown)
                    goToForeground();
            }
            else if (m_in_foreground && ++m_silent >= SILENT_TIMES)
                leaveForeground();
            m_handler.postDelayed(this, LISTEN_EVERY);
        }
    };
    
    // The app leaves the screen: a sound that went on since the service last listened
    // is not to end with that
    public static void onAppPause()
    {
        if (s_service != null && s_service.somethingSounds())
            s_service.goToForeground();
        s_app_shown = false;
    }
    
    public static void onAppResume()
    {
        s_app_shown = true;
    }
    
    protected boolean somethingSounds()
    {
        return ((AudioManager)getSystemService(AUDIO_SERVICE)).isMusicActive();
    }
    
    // Whether the service is to be in the foreground while something sounds
    protected boolean playsInForeground()
    {
        if (Build.VERSION.SDK_INT < ANDROID_17)
            return false;
        try
        {
            ServiceInfo t_info;
            t_info = getPackageManager().getServiceInfo(new ComponentName(this, getClass()), 0);
            return (t_info.getForegroundServiceType() & ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK) != 0;
        }
        catch (PackageManager.NameNotFoundException e)
        {
            return false;
        }
    }
    
    protected void goToForeground()
    {
        if (Build.VERSION.SDK_INT < ANDROID_17 || m_in_foreground)
            return;
        try
        {
            startForeground(NOTICE, createNotice(), ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
            m_in_foreground = true;
            m_silent = 0;
        }
        catch (RuntimeException e)
        {
            // what Android throws when the app is not on the screen any more
            Log.w(TAG, "the sound may end when the app is not on the screen: " + e);
        }
    }
    
    protected void leaveForeground()
    {
        m_in_foreground = false;
        if (Build.VERSION.SDK_INT >= ANDROID_17)
            stopForeground(STOP_FOREGROUND_REMOVE);
    }
    
    protected Notification createNotice()
    {
        String t_name;
        t_name = Utils.getLabel(this);
        
        // It is quiet, and the app's icon has no dot for it
        NotificationChannel t_channel;
        t_channel = new NotificationChannel(NOTICE_CHANNEL, t_name, NotificationManager.IMPORTANCE_LOW);
        t_channel.setShowBadge(false);
        ((NotificationManager)getSystemService(NOTIFICATION_SERVICE)).createNotificationChannel(t_channel);
        
        int t_icon;
        t_icon = getResources().getIdentifier("drawable/notify_icon", null, getPackageName());
        
        Notification.Builder t_builder;
        t_builder = new Notification.Builder(this, NOTICE_CHANNEL);
        t_builder.setSmallIcon(t_icon != 0 ? t_icon : android.R.drawable.ic_media_play);
        t_builder.setContentTitle(t_name);
        t_builder.setShowWhen(false);
        
        Intent t_app;
        t_app = getPackageManager().getLaunchIntentForPackage(getPackageName());
        if (t_app != null)
            t_builder.setContentIntent(PendingIntent.getActivity(this, 0, t_app, Utils.immutablePendingIntentFlags(0)));
        return t_builder.build();
    }
    
    @Override
    public IBinder onBind(Intent p_intent)
    {
        return null;
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId)
    {
        // OXT-Beyond: Android starts a service again by itself when the app's process
        // has ended. The app is not there then, and nor is what the service did for it
        if (Engine.getEngine() == null)
        {
            stopSelf();
            return START_NOT_STICKY;
        }
        
        int t_start;
        t_start = Engine.getEngine().handleStartService(this, intent, flags, startId);
        if (t_start == START_STICKY && playsInForeground())
        {
            goToForeground();
            if (s_service != this)
            {
                s_service = this;
                m_handler.postDelayed(m_listen, LISTEN_EVERY);
            }
        }
        return t_start;
    }
    
    @Override
    public void onDestroy()
    {
        m_handler.removeCallbacks(m_listen);
        if (s_service == this)
            s_service = null;
        if (Engine.getEngine() != null)
            Engine.getEngine().handleFinishService(this);
    }
}
