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

#ifndef __DATETIME__
#define __DATETIME__

#include "dateformat.h"

// The names and forms of English, which dates and times have unless the useSystemDate is true
const OXTDateTimeLocale *OXTDateTimeGetEnglishLocale(void);

extern bool OXTDateTimeInitialize();
extern bool OXTDateTimeFinalize();

extern void OXTD_date(OXTExecContext& ctxt, Properties p_format, OXTStringRef& r_date);
extern void OXTD_time(OXTExecContext& ctxt, Properties p_format, OXTStringRef& r_time);
extern bool OXTD_monthnames(OXTExecContext& ctxt, Properties p_format, OXTListRef& r_list);
extern bool OXTD_weekdaynames(OXTExecContext& ctxt, Properties p_format, OXTListRef& r_list);
extern void OXTD_dateformat(OXTExecContext& ctxt, Properties p_format, OXTStringRef& r_dateformat);

extern bool OXTD_convert(OXTExecContext& ctxt, OXTValueRef p_input,
						Convert_form p_primary_from, Convert_form p_secondary_from,
						Convert_form p_primary_to, Convert_form p_secondary_to,
						OXTStringRef& r_converted);

extern bool OXTD_convert_to_datetime(OXTExecContext& ctxt, OXTValueRef p_input, Convert_form p_primary_from, Convert_form p_secondary_from, OXTDateTime &r_datetime);
extern bool OXTD_convert_from_datetime(OXTExecContext& ctxt, OXTDateTime p_datetime, Convert_form p_primary_from, Convert_form p_secondary_from, OXTValueRef &r_output);

// OXT-Beyond: the engine's seconds p_seconds (from 1970, universal time)
//   as HyperCard's, from 1904 in local time, for "the seconds" in a stack
//   whose hyperTalkCompatible is true (date.cpp)
extern bool OXTD_hypertalk_seconds(double p_seconds, double& r_seconds);

#endif
