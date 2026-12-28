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

#ifndef __MC_FILES_SETTINGS__
#define __MC_FILES_SETTINGS__

// What scripts set for files, and for the programs that they start. The
// functions of these global properties, in exec-files.cpp, change it: the rest of
// the engine only reads it. All of it is on the thread that scripts run on.
//
// A setting begins as MCFilesInitializeSettings says, in a new process and in one
// that had an engine before.

void MCFilesInitializeSettings(void);
void MCFilesFinalizeSettings(void);

////////////////////////////////////////////////////////////////////////////////

struct MCFileSettings
{
	// The fileType, for macOS: the creator of the files that the engine makes,
	// and their type, four characters each
	MCStringRef file_type = nil;
	// The serialControlString: "baud=9600 parity=N ..."
	MCStringRef serial_control = nil;
	// The textLineEndings: 0 is "default", 1 "lf", 2 "cr" and 3 "crlf" (see
	// MCFilesGetTextLineEndings)
	intenum_t text_line_endings = 0;
};

const MCFileSettings& MCFilesFileSettings(void);

void MCFilesChangeFileType(MCStringRef p_value);
void MCFilesChangeSerialControl(MCStringRef p_value);
void MCFilesChangeTextLineEndings(intenum_t p_value);

// The line ending that the textLineEndings give text which is written
MCStringLineEndingStyle MCFilesTextLineEndingStyle(void);

struct MCProcessSettings
{
	// What shell() runs its command with. Linux, macOS and Windows each set theirs
	// as the engine starts (dsklnx.cpp, dskmac.cpp and dskw32.cpp); it is empty where
	// a script can start no program.
	MCStringRef shell_command = nil;
	// For Windows: whether a program starts without its console window
	bool hide_console_windows = false;
	// Whether a process whose output was read to its end is taken off the
	// openProcesses (see IO_cleanprocesses in processtable.cpp)
	bool close_ended_processes = false;
};

const MCProcessSettings& MCFilesProcessSettings(void);

void MCFilesChangeShellCommand(MCStringRef p_value);
void MCFilesChangeHideConsoleWindows(bool p_value);
void MCFilesChangeCloseEndedProcesses(bool p_value);

////////////////////////////////////////////////////////////////////////////////

// Gives the files that are made while this is there another type than the
// fileType, as a stack's file has the stackFileType. When it goes, or before that
// with Restore(), the fileType is again what it was.
class MCFilesFileTypeOverride
{
public:
	explicit MCFilesFileTypeOverride(MCStringRef p_type);
	~MCFilesFileTypeOverride(void);

	void Restore(void);

private:
	MCAutoStringRef m_file_type;
};

////////////////////////////////////////////////////////////////////////////////

#endif
