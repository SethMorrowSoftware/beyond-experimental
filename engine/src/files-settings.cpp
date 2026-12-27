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

static MCFileSettings s_files;
static MCProcessSettings s_processes;

void MCFilesInitializeSettings(void)
{
	s_files = MCFileSettings();
	s_files . file_type = MCValueRetain(MCSTR("ttxtTEXT"));
	s_files . serial_control = MCValueRetain(MCSTR("baud=9600 parity=N data=8 stop=1"));
	s_processes = MCProcessSettings();
	s_processes . shell_command = MCValueRetain(kMCEmptyString);
}

void MCFilesFinalizeSettings(void)
{
	MCValueRelease(s_files . file_type);
	MCValueRelease(s_files . serial_control);
	s_files = MCFileSettings();
	MCValueRelease(s_processes . shell_command);
	s_processes = MCProcessSettings();
}

////////////////////////////////////////////////////////////////////////////////

const MCFileSettings& MCFilesFileSettings(void)
{
	return s_files;
}

void MCFilesChangeFileType(MCStringRef p_value)
{
	MCValueAssign(s_files . file_type, p_value);
}

void MCFilesChangeSerialControl(MCStringRef p_value)
{
	MCValueAssign(s_files . serial_control, p_value);
}

void MCFilesChangeTextLineEndings(intenum_t p_value)
{
	s_files . text_line_endings = p_value;
}

MCStringLineEndingStyle MCFilesTextLineEndingStyle(void)
{
	switch (s_files . text_line_endings)
	{
		case 1:
			return kMCStringLineEndingStyleLF;
		case 2:
			return kMCStringLineEndingStyleCR;
		case 3:
			return kMCStringLineEndingStyleCRLF;
		default:
			return kMCStringLineEndingStyleLegacyNative;
	}
}

////////////////////////////////////////////////////////////////////////////////

const MCProcessSettings& MCFilesProcessSettings(void)
{
	return s_processes;
}

void MCFilesChangeShellCommand(MCStringRef p_value)
{
	MCValueAssign(s_processes . shell_command, p_value);
}

void MCFilesChangeHideConsoleWindows(bool p_value)
{
	s_processes . hide_console_windows = p_value;
}

void MCFilesChangeCloseEndedProcesses(bool p_value)
{
	s_processes . close_ended_processes = p_value;
}

////////////////////////////////////////////////////////////////////////////////

MCFilesFileTypeOverride::MCFilesFileTypeOverride(MCStringRef p_type)
	: m_file_type(s_files . file_type)
{
	MCValueAssign(s_files . file_type, p_type);
}

MCFilesFileTypeOverride::~MCFilesFileTypeOverride(void)
{
	Restore();
}

void MCFilesFileTypeOverride::Restore(void)
{
	if (*m_file_type == nil)
		return;
	MCValueAssign(s_files . file_type, *m_file_type);
	m_file_type . Reset();
}

////////////////////////////////////////////////////////////////////////////////
