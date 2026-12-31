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

#ifndef __REV_CAPTURE__
#define __REV_CAPTURE__

struct OXTCaptureInputDevice
{
    virtual ~OXTCaptureInputDevice() {}

	virtual bool IsDefaultForAudio(void) = 0;
	virtual bool IsDefaultForVideo(void) = 0;
	
	virtual bool IsAudio(void) = 0;
	virtual bool IsVideo(void) = 0;
	
	virtual const char *GetName(void) = 0;
};

struct OXTCaptureAudioPreviewDevice
{
    virtual ~OXTCaptureAudioPreviewDevice() {}

	virtual bool IsDefault(void) = 0;
	
	virtual const char *GetName(void) = 0;
};

struct OXTCaptureSessionDelegate
{
	// The list of available input devices has changed.
	virtual void InputDevicesChanged(void) = 0;
	
	// The list of available audio preview devices has changed.
	virtual void AudioPreviewDevicesChanged(void) = 0;
	
	// The video preview has changed frame.
	virtual void VideoPreviewChanged(void *pixel_data) = 0;
	
	// An error has occured on the session.
	virtual void ErrorOccured(void) = 0;
};

typedef bool (*OXTCaptureListInputDevicesCallback)(void *context, OXTCaptureInputDevice *device);
typedef bool (*OXTCaptureListAudioPreviewDevicesCallback)(void *context, OXTCaptureAudioPreviewDevice *device);

enum OXTCaptureState
{
	kOXTCaptureStateStopped,
	kOXTCaptureStatePrepared,
	kOXTCaptureStateRunning,
	kOXTCaptureStatePaused,
};

enum OXTCaptureError
{
	kOXTCaptureErrorNone,
	
	kOXTCaptureErrorOutOfMemory,
	
	kOXTCaptureErrorCouldNotSetupSession,
	
	// The given operation cannot be performed while the session is
	// recording or previewing.
	kOXTCaptureErrorNotWhileRunning,
	
	// The device pointer passed to the method is invalid.
	kOXTCaptuerErrorBadDevice,
	// The device could not be opened.
	kOXTCaptureErrorCouldNotOpenDevice,
	// The device could not be wrapped with an input
	kOXTCaptureErrorCouldNotWrapDevice,
	// The device could not be connected to.
	kOXTCaptureErrorCouldNotConnectToDevice,
	
	// The input device passed to the method cannot produce audio.
	kOXTCaptureErrorNotAnAudioDevice,
	// The input device passed to the method cannot produce video.
	kOXTCaptureErrorNotAVideoDevice,
	
	// The volume parameter is out of range.
	kOXTCaptureErrorBadAudioPreviewVolume,
	// The size parameter(s) is out of range.
	kOXTCaptureErrorBadVideoPreviewSize,
	
	// The video preview device could not be configured
	kOXTCaptureErrorCouldNotSetupVideoPreview
};

struct OXTCaptureImageBuffer
{
	int32_t width;
	int32_t height;
	int32_t stride;
	void *pixels;
};

struct OXTCaptureSession
{
    virtual ~OXTCaptureSession() {}

	virtual bool Create(OXTCaptureSessionDelegate *delegate) = 0;
	virtual void Destroy(void) = 0;
	
	virtual OXTCaptureError Error(void) = 0;
	
	virtual bool ListInputDevices(OXTCaptureListInputDevicesCallback callback, void *context) = 0;
	virtual bool GetAudioInputDevice(OXTCaptureInputDevice*& r_device) = 0;
	virtual bool SetAudioInputDevice(OXTCaptureInputDevice* device) = 0;
	virtual bool GetVideoInputDevice(OXTCaptureInputDevice*& r_device) = 0;
	virtual bool SetVideoInputDevice(OXTCaptureInputDevice* device) = 0;
	
	virtual bool ListAudioPreviewDevices(OXTCaptureListAudioPreviewDevicesCallback callback, void *context) = 0;
	virtual bool GetAudioPreviewDevice(OXTCaptureAudioPreviewDevice*& r_device) = 0;
	virtual bool SetAudioPreviewDevice(OXTCaptureAudioPreviewDevice *device) = 0;
	virtual bool GetAudioPreviewVolume(double*& r_volume) = 0;
	virtual bool SetAudioPreviewVolume(double volume) = 0;
	virtual bool SetVideoPreviewBuffer(const OXTCaptureImageBuffer *buffer) = 0;
	virtual bool GetVideoPreviewBuffer(OXTCaptureImageBuffer& r_buffer) = 0;
	
	virtual bool GetPreviewingState(OXTCaptureState& r_status) = 0;
	virtual bool StartPreviewing(void) = 0;
	virtual bool StopPreviewing(void) = 0;
	virtual bool PausePreviewing(void) = 0;
	virtual bool ResumePreviewing(void) = 0;
};

bool OXTQTXCaptureSessionFactory(OXTCaptureSession*& r_session);

#endif
