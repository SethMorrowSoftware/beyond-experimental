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
   Seth Morrow (2026), Mark Wieder (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

// How the user's language writes dates and times. (This was in sysunxdate.cpp.)

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"


#include "date.h"

////////////////////////////////////////////////////////////////////////////////

#if defined(_LINUX_DESKTOP) || defined(_LINUX_SERVER) || defined(__EMSCRIPTEN__)

#include <locale.h>
#include <langinfo.h>
#include <nl_types.h>

static MCDateTimeLocale *s_datetime_locale = nil;

static MCStringRef string_prepend(MCStringRef t_string, unichar_t t_char)
{
	MCStringRef t_result;
	MCStringFormat(t_result, "%lc%@", t_char, t_string);
	MCValueRelease(t_string);
	return t_result;
}


// PM-2015-09-07: [[ Bug 9942 ]] On Linux, the short/abbr system time should
//  not return the seconds
static MCStringRef remove_seconds(MCStringRef p_input)
{
    MCStringRef t_new_string;
    t_new_string = NULL;
    MCRange t_range;

    if (MCStringFind(p_input, MCRangeMake(0, UINDEX_MAX), MCSTR(":%S"), kMCStringOptionCompareExact, &t_range))
    {
        // If :%S is found, then we remove it
        MCStringRef t_mutable_copy;
        if (MCStringMutableCopy(p_input, t_mutable_copy))
        {
        	if (!MCStringRemove(t_mutable_copy, t_range)
        			|| !MCStringCopyAndRelease(t_mutable_copy, t_new_string))
        		MCValueRelease(t_mutable_copy);
        }
    }
    
    if (t_new_string == NULL)
    {
        // If removing ':%S' failed, or wasn't necessary, we copy the whole string
        t_new_string = MCValueRetain(p_input);
    }
	
	return t_new_string;
}


static MCStringRef query_locale(uint4 t_index)
{
	char *t_buffer;
	MCStringRef t_result;
	t_buffer = nl_langinfo(t_index);
    // SN-2015-04-07: [[ Bug 15161 ]] We get a system string, not a C-string.
    MCStringCreateWithSysString(t_buffer, t_result);
	return t_result;
}

static MCStringRef swap_time_tokens(MCStringRef p_instr)
{
	MCStringRef t_new;
	MCStringMutableCopy(p_instr, t_new);
	MCStringFindAndReplaceChar(t_new, 'l', 'I', kMCStringOptionCompareExact);
	MCStringFindAndReplaceChar(t_new, 'p', 'P', kMCStringOptionCompareExact);
	return t_new;
}

static void cache_locale(void)
{
	if (s_datetime_locale != NULL)
		return;

	s_datetime_locale = new (nothrow) MCDateTimeLocale;

	// OK-2007-05-23: Fix for bug 5035. Adjusted to ensure that first element of weekday names is always Sunday.

	s_datetime_locale -> weekday_names[0] = query_locale(DAY_1);
	s_datetime_locale -> abbrev_weekday_names[0] = query_locale(ABDAY_1);

	for (uint4 t_index = 0; t_index < 6; ++t_index)
	{
		s_datetime_locale -> weekday_names[t_index + 1] = query_locale(DAY_2 + t_index);
		s_datetime_locale -> abbrev_weekday_names[t_index + 1] = query_locale(ABDAY_2 + t_index);
	}

	for(uint4 t_index = 0; t_index < 12; ++t_index)
	{
		s_datetime_locale -> month_names[t_index] = query_locale(MON_1 + t_index);
		s_datetime_locale -> abbrev_month_names[t_index] = query_locale(ABMON_1 + t_index);
	}

	
	s_datetime_locale -> date_formats[0] = string_prepend(query_locale(D_FMT), '^');
	s_datetime_locale -> date_formats[1] = MCSTR("%a, %b %#d, %#Y");
	s_datetime_locale -> date_formats[2] = MCSTR("%A, %B %#d, %#Y");

    MCAutoStringRef t_time_ampm;
    t_time_ampm = query_locale(T_FMT_AMPM);
    
    // AL-2014-01-16: [[ Bug 11672 ]] If the locale doesn't use AM/PM, then always use 24-hour time.
    if (MCStringIsEmpty(*t_time_ampm))
    {
        s_datetime_locale -> time24_formats[0] = MCSTR("!%H:%M");
        s_datetime_locale -> time24_formats[1] = MCSTR("!%H:%M:%S");
    }
    else
    {
        // PM-2015-09-07: [[ Bug 9942 ]] On Linux, the short/abbr system time
        //  should not return the seconds
        MCStringRef t_short_time;
        t_short_time = string_prepend(swap_time_tokens(*t_time_ampm), '!');

        s_datetime_locale -> time_formats[0] = remove_seconds(t_short_time);
        s_datetime_locale -> time_formats[1] = swap_time_tokens(*t_time_ampm);

        // string_prepend() returns a new StringRef, which we must release
        MCValueRelease(t_short_time);
    }
    
	s_datetime_locale -> time24_formats[0] = MCSTR("!%H:%M");
	s_datetime_locale -> time24_formats[1] = MCSTR("!%H:%M:%S");

	s_datetime_locale -> time_morning_suffix = MCSTR("AM");
	s_datetime_locale -> time_evening_suffix = MCSTR("PM");
	

}

const MCDateTimeLocale *MCS_getdatetimelocale(void)
{
	if (s_datetime_locale == NULL)
	{
		char *old_locale, *stored_locale;
		old_locale = setlocale(LC_TIME, NULL);		// Query the current locale
		stored_locale = strdup(old_locale);
	
		setlocale(LC_TIME, "");						// Set the locale using the LANG environment
		cache_locale();
		setlocale(LC_TIME, stored_locale);			// Restore the locale
		free(stored_locale);
	}
	
	return s_datetime_locale;
}

#elif defined(_ANDROID_MOBILE) || defined(_DARWIN_SERVER)

const MCDateTimeLocale *MCS_getdatetimelocale(void)
{
	extern MCDateTimeLocale *g_basic_locale;
	return g_basic_locale;
}

#endif

////////////////////////////////////////////////////////////////////////////////
