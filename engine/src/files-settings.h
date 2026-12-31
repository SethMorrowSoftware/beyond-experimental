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

#ifndef __OXT_FILES_SETTINGS__
#define __OXT_FILES_SETTINGS__

// What scripts set for files, and for the programs that they start. The
// functions of these global properties, in exec-files.cpp, change it: the rest of
// the engine only reads it. All of it is on the thread that scripts run on.
//
// A setting begins as OXTFilesInitializeSettings says, in a new process and in one
// that had an engine before.

void OXTFilesInitializeSettings(void);
void OXTFilesFinalizeSettings(void);

////////////////////////////////////////////////////////////////////////////////

struct OXTFileSettings
{
	// The fileType, for macOS: the creator of the files that the engine makes,
	// and their type, four characters each
	OXTStringRef file_type = nil;
	// The serialControlString: "baud=9600 parity=N ..."
	OXTStringRef serial_control = nil;
	// The textLineEndings: 0 is "default", 1 "lf", 2 "cr" and 3 "crlf" (see
	// OXTFilesGetTextLineEndings)
	intenum_t text_line_endings = 0;
};

const OXTFileSettings& OXTFilesFileSettings(void);

void OXTFilesChangeFileType(OXTStringRef p_value);
void OXTFilesChangeSerialControl(OXTStringRef p_value);
void OXTFilesChangeTextLineEndings(intenum_t p_value);

// The line ending that the textLineEndings give text which is written
OXTStringLineEndingStyle OXTFilesTextLineEndingStyle(void);

struct OXTProcessSettings
{
	// What shell() runs its command with. Linux, macOS and Windows each set theirs
	// as the engine starts (dsklnx.cpp, dskmac.cpp and dskw32.cpp); it is empty where
	// a script can start no program.
	OXTStringRef shell_command = nil;
	// For Windows: whether a program starts without its console window
	bool hide_console_windows = false;
	// Whether a process whose output was read to its end is taken off the
	// openProcesses (see IO_cleanprocesses in processtable.cpp)
	bool close_ended_processes = false;
};

const OXTProcessSettings& OXTFilesProcessSettings(void);

void OXTFilesChangeShellCommand(OXTStringRef p_value);
void OXTFilesChangeHideConsoleWindows(bool p_value);
void OXTFilesChangeCloseEndedProcesses(bool p_value);

////////////////////////////////////////////////////////////////////////////////

// Gives the files that are made while this is there another type than the
// fileType, as a stack's file has the stackFileType. When it goes, or before that
// with Restore(), the fileType is again what it was.
class OXTFilesFileTypeOverride
{
public:
	explicit OXTFilesFileTypeOverride(OXTStringRef p_type);
	~OXTFilesFileTypeOverride(void);

	void Restore(void);

private:
	OXTAutoStringRef m_file_type;
};

////////////////////////////////////////////////////////////////////////////////

#endif
