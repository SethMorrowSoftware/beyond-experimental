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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_DATETIME__
#define __OXT_EXEC_DATETIME__

// The date and the time.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTDateTimeEvalMilliseconds(OXTExecContext& ctxt, real64_t& r_real);
// OXT-Beyond: "the microseconds" (from HyperXTalk)
void OXTDateTimeEvalMicroseconds(OXTExecContext& ctxt, real64_t& r_real);
void OXTDateTimeEvalSeconds(OXTExecContext& ctxt, real64_t& r_seconds);
void OXTDateTimeEvalTicks(OXTExecContext& ctxt, real64_t& r_ticks);

void OXTDateTimeEvalDate(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTDateTimeEvalTime(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTDateTimeEvalDateFormat(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTDateTimeEvalMonthNames(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTDateTimeEvalWeekDayNames(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTDateTimeEvalIsADate(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);
void OXTDateTimeEvalIsNotADate(OXTExecContext& ctxt, OXTValueRef p_value, bool& r_result);

void OXTDateTimeExecConvert(OXTExecContext &ctxt, OXTStringRef p_input, int p_from_first, int p_from_second, int p_to_first, int p_to_second, OXTStringRef &r_output);
void OXTDateTimeExecConvertIntoIt(OXTExecContext &ctxt, OXTStringRef p_input, int p_from_first, int p_from_second, int p_to_first, int p_to_second);

void OXTDateTimeInitializeSettings(void);
// The twelveHourTime
bool OXTDateTimeUsesTwelveHourTime(void);

void OXTDateTimeGetTwelveTime(OXTExecContext &ctxt, bool& r_value);
void OXTDateTimeSetTwelveTime(OXTExecContext &ctxt, bool p_value);

void OXTDateTimeGetDate(OXTExecContext &ctxt, Properties p_type, OXTStringRef& r_value);
void OXTDateTimeGetTime(OXTExecContext &ctxt, Properties p_type, OXTStringRef& r_value);
void OXTDateTimeGetMilliseconds(OXTExecContext &ctxt, double& r_value);
void OXTDateTimeGetLongMilliseconds(OXTExecContext &ctxt, double& r_value);
void OXTDateTimeGetMicroseconds(OXTExecContext &ctxt, double& r_value);
void OXTDateTimeGetLongMicroseconds(OXTExecContext &ctxt, double& r_value);
void OXTDateTimeGetSeconds(OXTExecContext &ctxt, double& r_value);
void OXTDateTimeGetLongSeconds(OXTExecContext &ctxt, double& r_value);
void OXTDateTimeGetTicks(OXTExecContext &ctxt, double& r_value);
void OXTDateTimeGetLongTicks(OXTExecContext &ctxt, double& r_value);

void OXTDateTimeGetMonthNames(OXTExecContext &ctxt, Properties p_type, OXTStringRef& r_value);
void OXTDateTimeGetWeekDayNames(OXTExecContext &ctxt, Properties p_type, OXTStringRef& r_value);
void OXTDateTimeGetDateFormat(OXTExecContext &ctxt, Properties p_type, OXTStringRef& r_value);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_DATETIME__
