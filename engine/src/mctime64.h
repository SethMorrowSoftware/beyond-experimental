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

#ifndef __MC_TIME64__
#define __MC_TIME64__

// OXT-Beyond: dates in 64 bits where the C library's time_t has 32.
//
// 32-bit x86 Linux (glibc 2.31, the i386 build's floor) has a 32-bit time_t,
// so its mktime, timegm, gmtime and localtime reach only from 13 December
// 1901 to 19 January 2038, and from 2038 time() and gettimeofday() overflow.
// These functions give the 64-bit builds' answers there:
//
// - universal time is pure arithmetic (Howard Hinnant's days_from_civil and
//   civil_from_days, the proleptic Gregorian calendar, as glibc's own), so
//   it holds for every year an int holds;
// - local time inside the native range is the C library's, byte for byte as
//   before; outside it the time zone's offset is the one of a "proxy" year
//   inside the range with the same calendar (the same weekday on 1 January
//   and the same leap day), so a rule such as "the second Sunday of March"
//   falls on the same date. After 2037 that is what a 64-bit glibc does (it
//   carries the zone's last rule on); before 1902 the proxy is a year from
//   1902 on, where a 64-bit glibc still has the zone's first entry (local
//   mean time in most zones until the 1880s to 1920s), so local times there
//   can differ by that zone's LMT offset. Universal time never differs.
//
// The functions are compiled on every platform, so that engine/test/
// test_time64.cpp can hold them to the host's 64-bit C library; only an
// engine whose time_t has 32 bits (sysunxdate.cpp, dsklnx.cpp) uses them.

#include <stdint.h>
#include <time.h>
#include <limits.h>

namespace MCTime64
{
	// The days from 1 January 1970 to y-m-d (m from 1 to 12).
	inline int64_t DaysFromCivil(int64_t y, int64_t m, int64_t d)
	{
		y -= m <= 2 ? 1 : 0;
		int64_t era = (y >= 0 ? y : y - 399) / 400;
		int64_t yoe = y - era * 400;
		int64_t doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
		int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
		return era * 146097 + doe - 719468;
	}

	inline void CivilFromDays(int64_t z, int64_t& r_y, int& r_m, int& r_d)
	{
		z += 719468;
		int64_t era = (z >= 0 ? z : z - 146096) / 146097;
		int64_t doe = z - era * 146097;
		int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
		int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
		int64_t mp = (5 * doy + 2) / 153;
		r_d = (int)(doy - (153 * mp + 2) / 5 + 1);
		r_m = (int)(mp < 10 ? mp + 3 : mp - 9);
		r_y = yoe + era * 400 + (r_m <= 2 ? 1 : 0);
	}

	inline int64_t FloorDiv(int64_t a, int64_t b)
	{
		int64_t q = a / b;
		if ((a % b != 0) && ((a < 0) != (b < 0)))
			q -= 1;
		return q;
	}

	inline bool IsLeap(int64_t y)
	{
		return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
	}

	// 0 = Sunday, as tm_wday
	inline int WeekdayFromDays(int64_t z)
	{
		return (int)(z >= -4 ? (z + 4) % 7 : (z + 5) % 7 + 6);
	}

	// gmtime: the universal time of t, into r_tm (tm_gmtoff 0, tm_isdst 0,
	// tm_zone "GMT", as glibc's). False where the year does not fit an int.
	inline bool GmTime(int64_t t, struct tm& r_tm)
	{
		int64_t t_days = FloorDiv(t, 86400);
		int64_t t_secs = t - t_days * 86400;
		int64_t t_year;
		int t_month, t_day;
		CivilFromDays(t_days, t_year, t_month, t_day);
		if (t_year - 1900 < INT_MIN || t_year - 1900 > INT_MAX)
			return false;
		r_tm.tm_year = (int)(t_year - 1900);
		r_tm.tm_mon = t_month - 1;
		r_tm.tm_mday = t_day;
		r_tm.tm_hour = (int)(t_secs / 3600);
		r_tm.tm_min = (int)(t_secs / 60 % 60);
		r_tm.tm_sec = (int)(t_secs % 60);
		r_tm.tm_wday = WeekdayFromDays(t_days);
		r_tm.tm_yday = (int)(t_days - DaysFromCivil(t_year, 1, 1));
		r_tm.tm_isdst = 0;
#if defined(__GLIBC__) || defined(__APPLE__) || defined(__ANDROID__)
		r_tm.tm_gmtoff = 0;
		r_tm.tm_zone = "GMT";
#endif
		return true;
	}

	// timegm: the seconds of the universal time x_tm holds, whose fields may
	// be out of their ranges (month 13, day 0, second 60) as timegm allows;
	// x_tm is then normalised, as timegm does. False where the result's year
	// does not fit an int.
	inline bool TimeGm(struct tm& x_tm, int64_t& r_t)
	{
		int64_t t_year = (int64_t)x_tm.tm_year + 1900;
		int64_t t_month = x_tm.tm_mon;
		t_year += FloorDiv(t_month, 12);
		t_month -= FloorDiv(t_month, 12) * 12;
		int64_t t_days = DaysFromCivil(t_year, t_month + 1, 1) + (int64_t)x_tm.tm_mday - 1;
		int64_t t = t_days * 86400 + (int64_t)x_tm.tm_hour * 3600 + (int64_t)x_tm.tm_min * 60 + (int64_t)x_tm.tm_sec;
		struct tm t_tm;
		if (!GmTime(t, t_tm))
			return false;
		x_tm = t_tm;
		r_t = t;
		return true;
	}

	// The year in [p_first, p_last] nearest p_from (p_first when p_from is
	// before them, p_last when after) with the calendar of p_year: the same
	// weekday on 1 January and the same leap day. Every 28 years from 1901 to
	// 2099 hold each of the 14 calendars, so a span of 28 years or more has
	// one.
	inline bool ProxyYear(int64_t p_year, int64_t p_first, int64_t p_last, int64_t& r_proxy)
	{
		int t_weekday = WeekdayFromDays(DaysFromCivil(p_year, 1, 1));
		bool t_leap = IsLeap(p_year);
		bool t_forward = p_year < p_first;
		for (int64_t i = 0; i <= p_last - p_first; i++)
		{
			int64_t t_candidate = t_forward ? p_first + i : p_last - i;
			if (IsLeap(t_candidate) == t_leap &&
				WeekdayFromDays(DaysFromCivil(t_candidate, 1, 1)) == t_weekday)
			{
				r_proxy = t_candidate;
				return true;
			}
		}
		return false;
	}

	// The whole years whose every second is in [p_min, p_max], with a day to
	// spare for any zone's offset.
	inline void NativeYears(int64_t p_min, int64_t p_max, int64_t& r_first, int64_t& r_last)
	{
		struct tm t_tm;
		GmTime(p_min + 86400, t_tm);
		r_first = (int64_t)t_tm.tm_year + 1900 + 1;
		GmTime(p_max - 86400, t_tm);
		r_last = (int64_t)t_tm.tm_year + 1900 - 1;
	}

	// localtime: the local time of t, into r_tm. The C library's
	// localtime_r answers for every t in [p_min, p_max] (the range its time_t
	// holds); outside it, the offset of the proxy year's same moment.
	inline bool LocalTime(int64_t t, struct tm& r_tm, int64_t p_min, int64_t p_max)
	{
		if (t >= p_min && t <= p_max)
		{
			time_t t_native = (time_t)t;
			return localtime_r(&t_native, &r_tm) != NULL;
		}

		struct tm t_utc;
		if (!GmTime(t, t_utc))
			return false;
		int64_t t_year = (int64_t)t_utc.tm_year + 1900;
		int64_t t_first, t_last, t_proxy;
		NativeYears(p_min, p_max, t_first, t_last);
		if (!ProxyYear(t_year, t_first, t_last, t_proxy))
			return false;
		int64_t t_shift = (DaysFromCivil(t_proxy, 1, 1) - DaysFromCivil(t_year, 1, 1)) * 86400;

		time_t t_native = (time_t)(t + t_shift);
		struct tm t_proxy_tm;
		if (localtime_r(&t_native, &t_proxy_tm) == NULL)
			return false;

#if defined(__GLIBC__) || defined(__APPLE__) || defined(__ANDROID__)
		long t_offset = t_proxy_tm.tm_gmtoff;
		if (!GmTime(t + t_offset, r_tm))
			return false;
		r_tm.tm_gmtoff = t_offset;
		r_tm.tm_zone = t_proxy_tm.tm_zone;
#else
		if (!GmTime(t, r_tm))
			return false;
#endif
		r_tm.tm_isdst = t_proxy_tm.tm_isdst;
		return true;
	}

	// The seconds of the wall clock p_wall_seconds (as if universal) under the
	// proxy of p_base_year: moved by whole days into that proxy year, given
	// to the C library's mktime, and moved back.
	inline bool MkTimeFromYear(int64_t p_wall_seconds, int p_isdst, int64_t p_base_year, int64_t p_min, int64_t p_max, int64_t& r_t)
	{
		int64_t t_first, t_last, t_proxy;
		NativeYears(p_min, p_max, t_first, t_last);
		if (!ProxyYear(p_base_year, t_first, t_last, t_proxy))
			return false;
		int64_t t_shift = (DaysFromCivil(t_proxy, 1, 1) - DaysFromCivil(p_base_year, 1, 1)) * 86400;
		struct tm t_proxy_tm;
		if (!GmTime(p_wall_seconds + t_shift, t_proxy_tm))
			return false;
		t_proxy_tm.tm_isdst = p_isdst;
		t_proxy_tm.tm_wday = -1;
		time_t t_native = mktime(&t_proxy_tm);
		if (t_native == (time_t)-1 && t_proxy_tm.tm_wday == -1)
			return false;
		r_t = (int64_t)t_native - t_shift;
		return true;
	}

	// mktime: the seconds of the local time x_tm holds (fields may be out of
	// range, tm_isdst -1 to let the zone decide), with x_tm normalised, as
	// mktime does. A time whose wall clock is well inside the native years
	// goes to the C library's mktime unchanged, so it gives what it always
	// gave, failure included; outside them, the proxy year's mktime moved
	// back by whole days.
	inline bool MkTime(struct tm& x_tm, int64_t& r_t, int64_t p_min, int64_t p_max)
	{
		struct tm t_wall = x_tm;
		int64_t t_wall_seconds;
		if (!TimeGm(t_wall, t_wall_seconds))
			return false;

		if (t_wall_seconds >= p_min + 2 * 86400 && t_wall_seconds <= p_max - 2 * 86400)
		{
			x_tm.tm_wday = -1;
			time_t t_native = mktime(&x_tm);
			if (t_native == (time_t)-1 && x_tm.tm_wday == -1)
				return false;
			r_t = (int64_t)t_native;
			return true;
		}

		// LocalTime takes the proxy of the universal time's year; near New
		// Year that can be the year before or after the wall clock's, so
		// when the first answer falls in another year it is asked again
		// with that year's proxy, and mktime and localtime agree.
		int64_t t_year = (int64_t)t_wall.tm_year + 1900;
		int64_t t;
		if (!MkTimeFromYear(t_wall_seconds, x_tm.tm_isdst, t_year, p_min, p_max, t))
			return false;
		struct tm t_utc;
		if (!GmTime(t, t_utc))
			return false;
		if ((int64_t)t_utc.tm_year + 1900 != t_year)
		{
			int64_t t_again;
			if (MkTimeFromYear(t_wall_seconds, x_tm.tm_isdst, (int64_t)t_utc.tm_year + 1900, p_min, p_max, t_again))
				t = t_again;
		}

		struct tm t_result;
		if (!LocalTime(t, t_result, p_min, p_max))
			return false;
		x_tm = t_result;
		r_t = t;
		return true;
	}
}

#endif
