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

#ifndef _XANSWER_H
#define _XANSWER_H

extern int OXTA_file(OXTExecContext& ctxt, OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_filter, OXTStringRef p_initial, unsigned int p_options);
extern int OXTA_ask_file(OXTExecContext& ctxt, OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_filter, OXTStringRef p_initial, unsigned int p_options); //const char *prompt, char *fn, OXTExecPoint& ep, Boolean sheet);

extern int OXTA_file_with_types(OXTExecContext& ctxt, OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef *p_types, uint4 p_type_count, OXTStringRef p_initial, unsigned int p_options);
extern int OXTA_ask_file_with_types(OXTExecContext& ctxt, OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef *p_types, uint4 p_type_count, OXTStringRef p_initial, unsigned int p_options);

extern int OXTA_folder(OXTExecContext& ctxt, OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_initial, unsigned int p_options);

extern OXTPrinterDialogResult OXTA_gtk_page_setup (PSPrinterSettings &p_settings) ;
extern OXTPrinterDialogResult OXTA_gtk_printer_setup ( PSPrinterSettings &p_settings ) ;

#endif
