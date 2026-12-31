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

#include "prefix.h"

#include "globdefs.h"

#include "foundation.h"
#include "foundation-auto.h"

#include "files-settings.h"

////////////////////////////////////////////////////////////////////////////////

static OXTFileSettings s_files;
static OXTProcessSettings s_processes;

void OXTFilesInitializeSettings(void)
{
	s_files = OXTFileSettings();
	s_files . file_type = OXTValueRetain(OXTSTR("ttxtTEXT"));
	s_files . serial_control = OXTValueRetain(OXTSTR("baud=9600 parity=N data=8 stop=1"));
	s_processes = OXTProcessSettings();
	s_processes . shell_command = OXTValueRetain(kOXTEmptyString);
}

void OXTFilesFinalizeSettings(void)
{
	OXTValueRelease(s_files . file_type);
	OXTValueRelease(s_files . serial_control);
	s_files = OXTFileSettings();
	OXTValueRelease(s_processes . shell_command);
	s_processes = OXTProcessSettings();
}

////////////////////////////////////////////////////////////////////////////////

const OXTFileSettings& OXTFilesFileSettings(void)
{
	return s_files;
}

void OXTFilesChangeFileType(OXTStringRef p_value)
{
	OXTValueAssign(s_files . file_type, p_value);
}

void OXTFilesChangeSerialControl(OXTStringRef p_value)
{
	OXTValueAssign(s_files . serial_control, p_value);
}

void OXTFilesChangeTextLineEndings(intenum_t p_value)
{
	s_files . text_line_endings = p_value;
}

OXTStringLineEndingStyle OXTFilesTextLineEndingStyle(void)
{
	switch (s_files . text_line_endings)
	{
		case 1:
			return kOXTStringLineEndingStyleLF;
		case 2:
			return kOXTStringLineEndingStyleCR;
		case 3:
			return kOXTStringLineEndingStyleCRLF;
		default:
			return kOXTStringLineEndingStyleLegacyNative;
	}
}

////////////////////////////////////////////////////////////////////////////////

const OXTProcessSettings& OXTFilesProcessSettings(void)
{
	return s_processes;
}

void OXTFilesChangeShellCommand(OXTStringRef p_value)
{
	OXTValueAssign(s_processes . shell_command, p_value);
}

void OXTFilesChangeHideConsoleWindows(bool p_value)
{
	s_processes . hide_console_windows = p_value;
}

void OXTFilesChangeCloseEndedProcesses(bool p_value)
{
	s_processes . close_ended_processes = p_value;
}

////////////////////////////////////////////////////////////////////////////////

OXTFilesFileTypeOverride::OXTFilesFileTypeOverride(OXTStringRef p_type)
	: m_file_type(s_files . file_type)
{
	OXTValueAssign(s_files . file_type, p_type);
}

OXTFilesFileTypeOverride::~OXTFilesFileTypeOverride(void)
{
	Restore();
}

void OXTFilesFileTypeOverride::Restore(void)
{
	if (*m_file_type == nil)
		return;
	OXTValueAssign(s_files . file_type, *m_file_type);
	m_file_type . Reset();
}

////////////////////////////////////////////////////////////////////////////////
