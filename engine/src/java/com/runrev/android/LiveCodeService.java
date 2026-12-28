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

public class LiveCodeService extends Service
{
	public static final String TAG = "revandroid.LiveCodeService";
    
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
        return Engine.getEngine().handleStartService(this, intent, flags, startId);
    }
    
    @Override
    public void onDestroy()
    {
        if (Engine.getEngine() != null)
            Engine.getEngine().handleFinishService(this);
    }
}
