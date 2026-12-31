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

#ifndef __OXT_SERVER_MULTIPART__
#define __OXT_SERVER_MULTIPART__

#include "filedefs.h"

typedef enum
{
	kOXTMultiPartFormData,
	kOXTMultiPartFile,
} OXTMultiPartType;


typedef enum
{
	kOXTFileStatusOK,
	kOXTFileStatusStopped,
	kOXTFileStatusFailed,
	kOXTFileStatusNoUploadFolder,
	kOXTFileStatusIOError,
} OXTMultiPartFileStatus;

typedef struct
{
	char *name;
	char *value;
	uint32_t param_count;
	char **param_name;
	char **param_value;
} OXTMultiPartHeader;


typedef bool (*OXTMultiPartHeaderCallback)(void *p_context, OXTMultiPartHeader *p_header);
typedef bool (*OXTMultiPartBodyCallback)(void *p_context, const char *p_data, uint32_t p_data_length, bool p_finished, bool p_truncated);

//read multipart message from stream, pass headers & data through callbacks

bool OXTMultiPartReadMessageFromStream(IO_handle p_stream, OXTStringRef p_boundary, uint32_t &r_bytes_read,
									  OXTMultiPartHeaderCallback p_header_callback, OXTMultiPartBodyCallback p_body_callback, void *p_context);

bool OXTMultiPartCreateTempFile(OXTStringRef p_temp_folder, IO_handle &r_file_handle, OXTStringRef &r_temp_name);
void OXTMultiPartRemoveTempFiles();


bool OXTMultiPartGetErrorMessage(OXTMultiPartFileStatus p_status, OXTStringRef &r_message);


#endif // __OXT_SERVER_MULTIPART__
