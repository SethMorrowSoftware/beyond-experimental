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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtio.h"

#include "globals.h"
#include "stack.h"
#include "image.h"
#include "param.h"
#include "exec.h"

#include "mblsyntax.h"

#include "mblcalendar.h"

////////////////////////////////////////////////////////////////////////////////

bool OXTArrayDataToCalendar (OXTArrayRef p_array, OXTCalendar& r_calendar)
{
    bool t_success;
    
    OXTValueRelease(r_calendar.mcnote);
    OXTValueRelease(r_calendar.mctitle);
    OXTValueRelease(r_calendar.mclocation);
    OXTValueRelease(r_calendar.mccalendar);
    OXTValueRelease(r_calendar.mcfrequency);    
    
    t_success = OXTArrayGetCount(p_array) > 0;
    
    if (t_success)
    {
        OXTValueRef t_str_allday;
    
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("allday"), t_str_allday);
        
        if (t_success)
        {
            if (OXTStringIsEqualTo((OXTStringRef)t_str_allday, kOXTTrueString, kOXTCompareCaseless))
                r_calendar.mcallday = true;
            else
                r_calendar.mcallday = false;
        }
    }
    
    if (t_success)
    {
        OXTValueRef t_str_note;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("note"), t_str_note);
        
        if (t_success)
            t_success = OXTStringCopy((OXTStringRef)t_str_note, r_calendar.mcnote);
    }
    
    if (t_success)
    {
        OXTValueRef t_str_title;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("title"), t_str_title);
        
        if (t_success)
            t_success = OXTStringCopy((OXTStringRef)t_str_title, r_calendar.mctitle);
    }
    
    if (t_success)
    {
        OXTValueRef t_str_location;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("location"), t_str_location);
        
        if (t_success)
            t_success = OXTStringCopy((OXTStringRef)t_str_location, r_calendar.mclocation);
    }
    
    if (t_success)
    {
        OXTValueRef t_str_calendar;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("calendar"), t_str_calendar);
        
        if (t_success)
            t_success = OXTStringCopy((OXTStringRef)t_str_calendar, r_calendar.mccalendar);
    }
    
    if (t_success)
    {
        OXTValueRef t_str_frequency;
        OXTValueRef t_int_frequency_count;
        OXTValueRef t_int_frequency_interval;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("frequency"), t_str_frequency);
        
        if (t_success)
            t_success = OXTStringCopy((OXTStringRef)t_str_frequency, r_calendar.mcfrequency);
        
        if (t_success)
            t_success = OXTArrayFetchValue(p_array, false, OXTNAME("frequencycount"), t_int_frequency_count);
            
        if (t_success)
            r_calendar.mcfrequencycount = OXTNumberFetchAsInteger((OXTNumberRef)t_int_frequency_count);
        
        if (t_success)
            t_success = OXTArrayFetchValue(p_array, false, OXTNAME("frequencyinterval"), t_int_frequency_interval);
        
        if (t_success)
            r_calendar.mcfrequencyinterval = OXTNumberFetchAsInteger((OXTNumberRef)t_int_frequency_interval);
    }
    
    if (t_success)
    {
        OXTValueRef t_int_alert1;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("alert1"), t_int_alert1);
        
        if (t_success)
            r_calendar.mcalert1 = OXTNumberFetchAsInteger((OXTNumberRef)t_int_alert1);
    }
    
    if (t_success)
    {
        OXTValueRef t_int_alert2;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("alert2"), t_int_alert2);
        
        if (t_success)
            r_calendar.mcalert2 = OXTNumberFetchAsInteger((OXTNumberRef)t_int_alert2);
    }
    
    if (t_success)
    {
        OXTValueRef t_int_startdate;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("startdate"), t_int_startdate);
        
        if (t_success)
        {
            OXTExecContext ctxt(nil, nil, nil);
			
            t_success = OXTD_convert_to_datetime(ctxt, (OXTNumberRef)t_int_startdate, CF_SECONDS, CF_SECONDS, r_calendar.mcstartdate);
        }
    }
    
    if (t_success)
    {
        OXTValueRef t_int_enddate;
        
        t_success = OXTArrayFetchValue(p_array, false, OXTNAME("enddate"), t_int_enddate);
        
        if (t_success)
        {
            OXTExecContext ctxt(nil, nil, nil);
			
            t_success = OXTD_convert_to_datetime(ctxt, t_int_enddate, CF_SECONDS, CF_SECONDS, r_calendar.mcenddate);
        }
    }
    
    return t_success;
}


bool OXTCalendarToArrayData (OXTExecContext &ctxt, OXTCalendar p_calendar, OXTArrayRef &r_result)
{
    bool t_success = false;
    
    if (!OXTArrayIsMutable(r_result))
        t_success = OXTArrayCreateMutable(r_result);
    
    if (t_success)
    {
        OXTAutoStringRef t_str_allday;
        
        if (p_calendar.mcallday == true)
            t_success = OXTStringCopy(kOXTTrueString, &t_str_allday);
        else
            t_success = OXTStringCopy(kOXTFalseString, &t_str_allday);
        
        t_success = OXTArrayStoreValue(r_result, false, OXTNAME("allday"), *t_str_allday);
    }
    if (t_success)
    {
        if (OXTStringGetLength(p_calendar.mcnote) > 0)
        {
            t_success = OXTArrayStoreValue(r_result, false, OXTNAME("note"), p_calendar.mcnote);
        }
    }
    if (t_success)
    {
        if (OXTStringGetLength(p_calendar.mctitle) > 0)
        {
            t_success = OXTArrayStoreValue(r_result, false, OXTNAME("title"), p_calendar.mctitle);
        }
    }
    if (t_success)
    {
        if (OXTStringGetLength(p_calendar.mclocation) > 0)
        {
            OXTArrayStoreValue(r_result, false, OXTNAME("location"), p_calendar.mclocation);
        }
    }
    if (t_success)
    {
        OXTAutoStringRef t_str_calendar;
        
        if (OXTStringGetLength(p_calendar.mccalendar) > 0)
        {
            t_success = OXTArrayStoreValue(r_result, false, OXTNAME("calendar"), p_calendar.mccalendar);
        }
    }
    
    if (t_success)
    {
        OXTAutoNumberRef t_int_frequency_count;
        OXTAutoNumberRef t_int_frequency_interval;
        
        if (OXTStringGetLength(p_calendar.mcfrequency) > 0)
        {
            t_success = OXTArrayStoreValue(r_result, false, OXTNAME("frequency"), p_calendar.mcfrequency);
            
            if (t_success)
                t_success = OXTNumberCreateWithInteger(p_calendar.mcfrequencycount, &t_int_frequency_count);
            
            if (t_success)
                t_success = OXTArrayStoreValue(r_result, false, OXTNAME("frequencycount"), *t_int_frequency_count);
            
            if (t_success)
                t_success = OXTNumberCreateWithInteger(p_calendar.mcfrequencyinterval, &t_int_frequency_interval);
            
            if (t_success)
                t_success = OXTArrayStoreValue(r_result, false, OXTNAME("frequencyinterval"), *t_int_frequency_interval);
        }
    }
    if (t_success)
    {
        OXTAutoNumberRef t_int_alert1;
        
        if (p_calendar.mcalert1 >= 0)
        {
            t_success = OXTNumberCreateWithInteger(p_calendar.mcalert1, &t_int_alert1);
            
            if (t_success)
                t_success = OXTArrayStoreValue(r_result, false, OXTNAME("alert1"), *t_int_alert1);
        }
    }
    
    if (t_success)
    {
        OXTAutoNumberRef t_int_alert2;
        
        if (p_calendar.mcalert2 >= 0)
        {
            t_success = OXTNumberCreateWithInteger(p_calendar.mcalert2, &t_int_alert2);
            
            if (t_success)
                t_success = OXTArrayStoreValue(r_result, false, OXTNAME("alert2"), *t_int_alert2);
        }
    }
    
    if (t_success)
    {
        // Convert the start date to seconds
		OXTAutoValueRef t_time;
        if (OXTD_convert_from_datetime(ctxt, p_calendar.mcstartdate, CF_SECONDS, CF_SECONDS, &t_time))
        {
            OXTAutoNumberRef t_int_startdate;
            
            t_success = ctxt.ConvertToNumber(*t_time, &t_int_startdate);
            
            if (t_success)
                t_success = OXTArrayStoreValue(r_result, false, OXTNAME("startdate"), *t_int_startdate);
        }
    }
    
    if (t_success)
    {
        // Convert the start date to seconds
		OXTAutoValueRef t_time;
        if (OXTD_convert_from_datetime(ctxt, p_calendar.mcenddate, CF_SECONDS, CF_SECONDS, &t_time))
        {
            OXTAutoNumberRef t_int_enddate;
            
            t_success = ctxt.ConvertToNumber(*t_time, &t_int_enddate);
            
            if (t_success)
                t_success = OXTArrayStoreValue(r_result, false, OXTNAME("enddate"), *t_int_enddate);
        }
    }
    
    return t_success;
}

////////////////////////////////////////////////////////////////////////////////
