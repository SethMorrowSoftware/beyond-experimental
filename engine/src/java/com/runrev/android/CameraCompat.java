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
   Seth Morrow (2027); its Git history and CHANGELOG.md say what changed. */

package com.runrev.android;

import android.hardware.*;

// The phone's cameras, for what a script asks of them. They are asked with the
// Camera that Android has called outdated since version 5: the one in its
// place, Camera2, also lists cameras that this one leaves out (one that only
// measures depth, one on USB), so the answers of some phones would change.
class CameraCompat
{
	static class CameraInfo
	{
		public static final int CAMERA_FACING_BACK = 0x00000000;
		public static final int CAMERA_FACING_FRONT = 0x00000001;
		
		public int facing;
		public int orientation;
	}
	
	public static int getNumberOfCameras()
	{
		try
		{
			return Camera.getNumberOfCameras();
		}
		catch (Exception e)
		{
			return 0;
		}
	}
	
	public static void getCameraInfo(int i, CameraCompat.CameraInfo info)
	{
		try
		{
			Camera.CameraInfo t_info = new Camera.CameraInfo();
			Camera.getCameraInfo(i, t_info);
			info.facing = t_info.facing;
			info.orientation = t_info.orientation;
		}
		catch (Exception e)
		{
			// (info stays as it is)
		}
	}
}
