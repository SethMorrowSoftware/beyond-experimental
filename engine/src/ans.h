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

#ifndef __OXT_ANS__
#define __OXT_ANS__

// MW-2005-05-15: Have expanded these to take extra parameters
#define OXTA_OPTION_SHEET (1 << 0)
#define OXTA_OPTION_PLURAL (1 << 1)
#define OXTA_OPTION_RETURN_FILTER (1 << 2)
#define OXTA_OPTION_SAVE_DIALOG (1 << 3)
#define OXTA_OPTION_FOLDER_DIALOG (1 << 4)

// Display a system file open dialog.
//   p_title - this string should appear in the titlebar
//   p_prompt - this string should appear as a description of what the user should do
//     (if there is no suitable place for this, p_prompt override p_title in the titlebar)
//   p_filter - this string is the filter that should be applied to the files this
//     string is platform specific:
//       UNIX - single wildcard expression
//       Mac OS - list of filetype codes
//       Windows - list of file extensions and names
//   p_initial - the path to start with
//   p_options - options controlling display
//     OXTA_OPTION_SHEET - (Mac OS X only) display the dialog as a sheet
//     OXTA_OPTION_PLURAL - allow multiple files to be selected (not ASK)
//
// On exit:
//   ep should be a return-delimited list of LiveCode paths to the selected files
//   or empty if the dialog was cancelled
//
// The LiveCode syntax that uses this call is deprecated.
//
extern int OXTA_file(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_filter, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result);
extern int OXTA_ask_file(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_filter, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result); //const char *prompt, char *fn, OXTExecPoint& ep, Boolean sheet);

// Display a system file open dialog with a list of file types.
//   p_title - this string should appear in the titlebar
//   p_prompt - this string should appear as a description of what the user should do
//     (if there is no suitable place for this, p_prompt override p_title in the titlebar)
//   p_types - this is an array of file type strings. Each string has the format:
//     <label>|<comma delimited list of extension>|<comma delimited list of Mac OS filetypes>
//     e.g. "All Images|jpg,gif,png|JPEG,GIFf,PNGf"
//   p_type_count - the number of types in the p_types array
//   p_initial - the path to start with
//   p_options - options controlling display
//     OXTA_OPTION_SHEET - (Mac OS X only) display the dialog as a sheet
//     OXTA_OPTION_PLURAL - allow multiple files to be selected (not ASK)
//     OXTA_OPTION_RETURN_FILTER - return the label of the type selected in the result
//
// On exit:
//   ep should be a return-delimited list of LiveCode paths to the selected files
//   or empty if the dialog was cancelled
//   If OXTA_OPTION_RETURN_FILTER is specified the result should contain the label of the
//   filetype in effect when the dialog was closed (but not cancelled).
//
extern int OXTA_file_with_types(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef *p_types, uint4 p_type_count, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result);
extern int OXTA_ask_file_with_types(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef *p_types, uint4 p_type_count, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result);

// Display a system folder selection dialog.
//   p_title - this string should appear in the titlebar
//   p_prompt - this string should appear as a description of what the user should do
//     (if there is no suitable place for this, p_prompt override p_title in the titlebar)
//   p_initial - the path to start with
//   p_options - options controlling display
//     OXTA_OPTION_SHEET (Mac OS X only) - display the dialog as a sheet
//
// On exit:
//   ep should contain the LiveCode path of the folder selected, or empty if the
//   dialog was cancelled.
//
extern int OXTA_folder(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result);

// Display a system color selection dialog.
//   p_title - this string should appear in the titlebar
//   p_initial - the color to start with
//   sheet (OS X only) - display the dialog as a sheet
//
// On exit:
//   ep should contain the selected color as "red,green,blue" or empty if the dialog
//   was cancelled
//
// Note:
//   if p_initial is empty, take the value of OXTpencolor.
//   otherwise parse p_initial using OXTscreen -> parsecolor
//
extern bool OXTA_color(OXTStringRef title, OXTColor initial_color, bool as_sheet, bool& r_chosen, OXTColor& r_chosen_color);

extern void OXTA_getcolordialogcolors(OXTColor*& r_list, uindex_t& r_count);

extern void OXTA_setcolordialogcolors(OXTColor* p_list, uindex_t p_count);

extern void OXTA_record(OXTExecPoint &ep);

#endif
