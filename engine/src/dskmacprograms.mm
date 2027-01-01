/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "dskmacprograms.h"

#include <AppKit/AppKit.h>
#include <OSAKit/OSAKit.h>

#include <stdlib.h>
#include <string.h>
#include <sys/attr.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <unistd.h>

////////////////////////////////////////////////////////////////////////////////

bool OXTMacGetFullPath(const char *p_path, char r_path[PATH_MAX])
{
	struct attrlist t_wanted;
	memset(&t_wanted, 0, sizeof(t_wanted));
	t_wanted.bitmapcount = ATTR_BIT_MAP_COUNT;
	t_wanted.commonattr = ATTR_CMN_FULLPATH;

	struct
	{
		uint32_t length;
		attrreference_t path;
		char text[PATH_MAX];
	}
	__attribute__((aligned(4), packed)) t_found;
	if (getattrlist(p_path, &t_wanted, &t_found, sizeof(t_found), 0) != 0)
		return false;

	strlcpy(r_path, (const char *)&t_found.path + t_found.path.attr_dataoffset, PATH_MAX);
	return true;
}

// nullptr when nothing is at the path. What is given is for CFRelease.
static CFURLRef __CreateURL(const char *p_path)
{
	char t_path[PATH_MAX];
	struct stat t_info;
	if (!OXTMacGetFullPath(p_path, t_path) || stat(t_path, &t_info) != 0)
		return nullptr;

	return CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)t_path, strlen(t_path), S_ISDIR(t_info.st_mode));
}

////////////////////////////////////////////////////////////////////////////////

// The number that Carbon had for it. What AppKit gives has the one of the
// system inside, if the system had one.
static OSStatus __GetStatus(NSError *p_error)
{
	if (p_error == nil)
		return noErr;

	for (NSError *t_error = p_error; t_error != nil; t_error = [[t_error userInfo] objectForKey: NSUnderlyingErrorKey])
		if ([[t_error domain] isEqualToString: NSOSStatusErrorDomain])
		{
			OSStatus t_status = (OSStatus)[t_error code];
			// (an app that needs a newer macOS)
			if (t_status == kLSIncompatibleSystemVersionErr)
				return appVersionTooOld;
			return t_status;
		}

	// (the app's program can't be run, or it ended at once)
	return kLSUnknownErr;
}

OSStatus OXTMacOpenApp(const char *p_app, pid_t& r_pid)
{
	r_pid = -1;

	CFURLRef t_url = __CreateURL(p_app);
	if (t_url == nullptr)
		return errFSBadFSRef;

	__block OSStatus t_status = noErr;
	__block pid_t t_pid = -1;
	@autoreleasepool
	{
		// (AppKit opens a folder that is no app in the Finder)
		NSNumber *t_is_folder = nil, *t_is_app = nil;
		[(NSURL *)t_url getResourceValue: &t_is_folder forKey: NSURLIsDirectoryKey error: nil];
		[(NSURL *)t_url getResourceValue: &t_is_app forKey: NSURLIsApplicationKey error: nil];
		if ([t_is_folder boolValue] && ![t_is_app boolValue])
		{
			CFRelease(t_url);
			return kLSNoExecutableErr;
		}

		// The app is opened on threads of the system's, so there is nothing
		// for this one to do meanwhile
		dispatch_semaphore_t t_opened = dispatch_semaphore_create(0);
		[[NSWorkspace sharedWorkspace] openApplicationAtURL: (NSURL *)t_url
											  configuration: [NSWorkspaceOpenConfiguration configuration]
										  completionHandler: ^(NSRunningApplication *p_opened, NSError *p_error)
		{
			t_status = __GetStatus(p_error);
			if (p_opened != nil)
				t_pid = [p_opened processIdentifier];
			dispatch_semaphore_signal(t_opened);
		}];
		dispatch_semaphore_wait(t_opened, DISPATCH_TIME_FOREVER);
		dispatch_release(t_opened);
	}
	CFRelease(t_url);

	r_pid = t_pid;
	return t_status;
}

OSStatus OXTMacOpenWithApp(const char *p_app, const char *p_document)
{
	CFURLRef t_app = __CreateURL(p_app);
	CFURLRef t_document = p_document != nullptr ? __CreateURL(p_document) : nullptr;
	CFArrayRef t_documents = nullptr;
	if (t_document != nullptr)
		t_documents = CFArrayCreate(NULL, (const void **)&t_document, 1, &kCFTypeArrayCallBacks);

	OSStatus t_status = fnfErr;
	if (t_app != nullptr && (p_document == nullptr || t_documents != nullptr))
	{
		LSLaunchURLSpec t_what;
		memset(&t_what, 0, sizeof(t_what));
		t_what.appURL = t_app;
		t_what.itemURLs = t_documents;
		t_what.launchFlags = kLSLaunchDefaults;
		t_status = LSOpenFromURLSpec(&t_what, nullptr);
	}

	if (t_documents != nullptr)
		CFRelease(t_documents);
	if (t_document != nullptr)
		CFRelease(t_document);
	if (t_app != nullptr)
		CFRelease(t_app);
	return t_status;
}

OSStatus OXTMacOpenDocument(const char *p_document)
{
	CFURLRef t_document = __CreateURL(p_document);
	if (t_document == nullptr)
		return fnfErr;

	OSStatus t_status = LSOpenCFURLRef(t_document, nullptr);
	CFRelease(t_document);
	return t_status;
}

uint64_t OXTMacGetProcessStart(pid_t p_pid)
{
	if (p_pid <= 0)
		return 0;

	int t_name[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, p_pid };
	struct kinfo_proc t_info;
	size_t t_size = sizeof(t_info);
	if (sysctl(t_name, 4, &t_info, &t_size, nullptr, 0) != 0 || t_size < sizeof(t_info))
		return 0;

	struct timeval t_start = t_info.kp_proc.p_starttime;
	return (uint64_t)t_start.tv_sec * 1000000 + t_start.tv_usec;
}

bool OXTMacIsBackgroundProcess(void)
{
	@autoreleasepool
	{
		return [[NSRunningApplication currentApplication] activationPolicy] == NSApplicationActivationPolicyProhibited;
	}
}

////////////////////////////////////////////////////////////////////////////////

void OXTMacListScriptLanguages(OXTMacScriptLanguageCallback p_callback, void *p_context)
{
	@autoreleasepool
	{
		for (OSALanguage *t_language in [OSALanguage availableLanguages])
			if (([t_language features] & OSASupportsCompiling) != 0 &&
				[t_language subType] != kOSAGenericScriptingComponentSubtype)
				p_callback(p_context, (CFStringRef)[t_language name], [t_language subType]);
	}
}

ComponentInstance OXTMacGetScriptLanguage(OSType p_type)
{
	static NSMutableDictionary *s_instances = nil;

	@autoreleasepool
	{
		NSNumber *t_type = [NSNumber numberWithUnsignedInt: p_type];
		OSALanguageInstance *t_instance = [s_instances objectForKey: t_type];
		if (t_instance == nil)
		{
			for (OSALanguage *t_language in [OSALanguage availableLanguages])
				if ([t_language subType] == p_type)
				{
					t_instance = [OSALanguageInstance languageInstanceWithLanguage: t_language];
					break;
				}
			if (t_instance == nil)
				return nullptr;

			if (s_instances == nil)
				s_instances = [[NSMutableDictionary alloc] init];
			[s_instances setObject: t_instance forKey: t_type];
		}
		return [t_instance componentInstance];
	}
}

////////////////////////////////////////////////////////////////////////////////

static OSErr __GetEventFile(const AEDesc *p_file, char r_path[PATH_MAX])
{
	// The system makes the address of the file ("file://...") of each way there
	// is to name one
	AEDesc t_address = { typeNull, NULL };
	OSErr t_error = AECoerceDesc(p_file, typeFileURL, &t_address);
	if (t_error != noErr)
		return t_error;

	t_error = errAECoercionFail;
	Size t_size = AEGetDescDataSize(&t_address);
	UInt8 *t_bytes = t_size > 0 ? (UInt8 *)malloc(t_size) : nullptr;
	if (t_bytes != nullptr && AEGetDescData(&t_address, t_bytes, t_size) == noErr)
	{
		CFURLRef t_url = CFURLCreateWithBytes(NULL, t_bytes, t_size, kCFStringEncodingUTF8, NULL);
		char t_path[PATH_MAX];
		if (t_url != nullptr &&
			CFURLGetFileSystemRepresentation(t_url, true, (UInt8 *)t_path, sizeof(t_path)) &&
			OXTMacGetFullPath(t_path, r_path))
			t_error = noErr;
		if (t_url != nullptr)
			CFRelease(t_url);
	}
	free(t_bytes);
	AEDisposeDesc(&t_address);
	return t_error;
}

OSErr OXTMacGetEventFile(const AEDesc *p_file, char r_path[PATH_MAX])
{
	OSErr t_error = __GetEventFile(p_file, r_path);
	if (t_error != noErr && p_file->descriptorType == typeFSRef)
	{
		r_path[0] = '\0';
		return noErr;
	}
	return t_error;
}

OSErr OXTMacCreateEventFile(const char *p_path, AEDesc& r_file)
{
	r_file.descriptorType = typeNull;
	r_file.dataHandle = NULL;

	CFURLRef t_url = __CreateURL(p_path);
	if (t_url == nullptr)
		return fnfErr;

	OSErr t_error = memFullErr;
	CFDataRef t_address = CFURLCreateData(NULL, t_url, kCFStringEncodingUTF8, true);
	if (t_address != nullptr)
	{
		t_error = AECoercePtr(typeFileURL, CFDataGetBytePtr(t_address), CFDataGetLength(t_address), typeAlias, &r_file);
		CFRelease(t_address);
	}
	CFRelease(t_url);
	return t_error;
}

////////////////////////////////////////////////////////////////////////////////
