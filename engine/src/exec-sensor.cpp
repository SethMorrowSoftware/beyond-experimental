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
#include "handler.h"
#include "mblsensor.h"

#include "exec.h"

////////////////////////////////////////////////////////////////////////////////

static OXTExecEnumTypeElementInfo _kOXTSensorTypeElementInfo[] =
{
	{ "unknown", kOXTSensorTypeUnknown, true },
    { "location", kOXTSensorTypeLocation, false },
    { "heading", kOXTSensorTypeHeading, false },
    { "acceleration", kOXTSensorTypeAcceleration, false },
    { "rotation rate", kOXTSensorTypeRotationRate, false }
};

static OXTExecEnumTypeInfo _kOXTSensorTypeTypeInfo =
{
	"Sensor.Type",
	sizeof(_kOXTSensorTypeElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
	_kOXTSensorTypeElementInfo
};

//////////

OXTExecEnumTypeInfo *kOXTSensorTypeTypeInfo = &_kOXTSensorTypeTypeInfo;

//////////

void OXTSensorExecStartTrackingSensor(OXTExecContext& ctxt, intenum_t p_sensor, bool p_loosely)
{
    OXTSensorType t_sensor;
    t_sensor = (OXTSensorType)p_sensor;
    
    switch (t_sensor)
    {
        case kOXTSensorTypeLocation:
            OXTSystemStartTrackingLocation(p_loosely);
            break;
        case kOXTSensorTypeHeading:
            OXTSystemStartTrackingHeading(p_loosely);
            break;
        case kOXTSensorTypeAcceleration:
            OXTSystemStartTrackingAcceleration(p_loosely);
            break;
        case kOXTSensorTypeRotationRate:
            OXTSystemStartTrackingRotationRate(p_loosely);
            break;
        default:
            break;
    }
}

void OXTSensorExecStopTrackingSensor(OXTExecContext& ctxt, intenum_t p_sensor)
{
    OXTSensorType t_sensor;
    t_sensor = (OXTSensorType)p_sensor;
    
    switch (t_sensor)
    {
        case kOXTSensorTypeLocation:
            OXTSystemStopTrackingLocation();
            break;
        case kOXTSensorTypeHeading:
            OXTSystemStopTrackingHeading();
            break;
        case kOXTSensorTypeAcceleration:
            OXTSystemStopTrackingAcceleration();
            break;
        case kOXTSensorTypeRotationRate:
            OXTSystemStopTrackingRotationRate();
            break;
        default:
            break;
    }
}

void OXTSensorAllowBackgroundLocationUpdates(OXTExecContext& ctxt, bool p_allow)
{
    OXTSystemAllowBackgroundLocationUpdates(p_allow);
}

void OXTSensorGetSensorAvailable(OXTExecContext& ctxt, intenum_t p_sensor, bool& r_available)
{
    OXTSystemGetSensorAvailable((OXTSensorType)p_sensor, r_available);
}

////////////////////////////////////////////////////////////////////////////////

static bool __OXTSensorGetDetailedLocationArray(const OXTSensorLocationReading& p_reading, OXTArrayRef& r_detailed_location)
{
    OXTAutoArrayRef t_location_array;
    /* UNCHECKED */ OXTArrayCreateMutable(&t_location_array);
    
    OXTAutoNumberRef t_latitude;
    /* UNCHECKED */ OXTNumberCreateWithReal(p_reading.latitude, &t_latitude);
    /* UNCHECKED */ OXTArrayStoreValue(*t_location_array, false, OXTNAME("latitude"), *t_latitude);
    
    OXTAutoNumberRef t_longitude;
    /* UNCHECKED */ OXTNumberCreateWithReal(p_reading.longitude, &t_longitude);
    /* UNCHECKED */ OXTArrayStoreValue(*t_location_array, false, OXTNAME("longitude"), *t_longitude);
    
    OXTAutoNumberRef t_altitude;
    /* UNCHECKED */ OXTNumberCreateWithReal(p_reading.altitude, &t_altitude);
    /* UNCHECKED */ OXTArrayStoreValue(*t_location_array, false, OXTNAME("altitude"), *t_altitude);
    
    // MM-2013-02-21: Add speed and course to detailed location readings.
    if (p_reading.speed >= 0.0f)
    {
        OXTAutoNumberRef t_speed;
        /* UNCHECKED */ OXTNumberCreateWithReal(p_reading.speed, &t_speed);
        /* UNCHECKED */ OXTArrayStoreValue(*t_location_array, false, OXTNAME("speed"), *t_speed);
    }
    if (p_reading.course >= 0.0f)
    {
        OXTAutoNumberRef t_course;
        /* UNCHECKED */ OXTNumberCreateWithReal(p_reading.course, &t_course);
        /* UNCHECKED */ OXTArrayStoreValue(*t_location_array, false, OXTNAME("course"), *t_course);
    }
    
    OXTAutoNumberRef t_timestamp;
    /* UNCHECKED */ OXTNumberCreateWithReal(p_reading.timestamp, &t_timestamp);
    /* UNCHECKED */ OXTArrayStoreValue(*t_location_array, false, OXTNAME("timestamp"), *t_timestamp);
    
    OXTAutoNumberRef t_horizontal_accuracy;
    /* UNCHECKED */ OXTNumberCreateWithReal(p_reading.horizontal_accuracy, &t_horizontal_accuracy);
    /* UNCHECKED */ OXTArrayStoreValue(*t_location_array, false, OXTNAME("horizontal accuracy"), *t_horizontal_accuracy);
    
    OXTAutoNumberRef t_vertical_accuracy;
    /* UNCHECKED */ OXTNumberCreateWithReal(p_reading.vertical_accuracy, &t_vertical_accuracy);
    /* UNCHECKED */ OXTArrayStoreValue(*t_location_array, false, OXTNAME("vertical accuracy"), *t_vertical_accuracy);
    
    r_detailed_location = t_location_array.Take();
    
    return true;
}

void OXTSensorGetDetailedLocationOfDevice(OXTExecContext& ctxt, OXTArrayRef &r_detailed_location)
{
	OXTSensorLocationReading t_reading;
    if (OXTSystemGetLocationReading(t_reading, true))
    {
        __OXTSensorGetDetailedLocationArray(t_reading, r_detailed_location);
    }
}

void OXTSensorGetLocationHistoryOfDevice(OXTExecContext& ctxt, OXTArrayRef& r_location_history)
{
    OXTAutoArrayRef t_history;
    if (!OXTArrayCreateMutable(&t_history))
        return;
    
    uindex_t t_index;
    t_index = 1;
    for(;;)
    {
        OXTSensorLocationReading t_reading;
        if (!OXTSensorPopLocationSample(t_reading))
            break;
        
        OXTAutoArrayRef t_sample;
        if (!__OXTSensorGetDetailedLocationArray(t_reading,
                                                &t_sample))
            return;
        
        if (!OXTArrayStoreValueAtIndex(*t_history,
                                      t_index,
                                      *t_sample))
            return;
        
        t_index += 1;
    }
    
    r_location_history = t_history.Take();
}

void OXTSensorGetLocationOfDevice(OXTExecContext& ctxt, OXTStringRef &r_location)
{
    OXTSensorLocationReading t_reading;
    if (OXTSystemGetLocationReading(t_reading, false))
    {
        bool t_success = true;
        OXTAutoStringRef t_location(kOXTEmptyString);
        t_success = t_location.MakeMutable();
        if (t_success)
        {
            if (isfinite(t_reading.latitude))
                t_success = OXTStringAppendFormat(*t_location, "%lf,", t_reading.latitude);
            else
                t_success = OXTStringAppendChar(*t_location, ',');
        }
        if (t_success)
        {
            if (isfinite(t_reading.longitude))
                t_success = OXTStringAppendFormat(*t_location, "%lf,", t_reading.longitude);
            else
                t_success = OXTStringAppendChar(*t_location, ',');
        }
        if (t_success)
        {
            if (isfinite(t_reading.altitude))
                t_success = OXTStringAppendFormat(*t_location, "%lf", t_reading.altitude);
        }
        
        if (t_success)
            t_success = t_location.MakeImmutable();
        
        if (t_success)
            r_location = OXTValueRetain(*t_location);
        else
            ctxt.Throw();
    }
}

////////////////////////////////////////////////////////////////////////////////

void OXTSensorGetDetailedHeadingOfDevice(OXTExecContext& ctxt, OXTArrayRef &r_detailed_heading)
{
    OXTSensorHeadingReading t_reading;
    if (OXTSystemGetHeadingReading(t_reading, true))
    {
        OXTAutoArrayRef t_heading_array;
		/* UNCHECKED */ OXTArrayCreateMutable(&t_heading_array);

		OXTAutoNumberRef t_heading;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.heading, &t_heading);
		/* UNCHECKED */ OXTArrayStoreValue(*t_heading_array, false, OXTNAME("heading"), *t_heading);
              
		OXTAutoNumberRef t_magnetic_heading;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.magnetic_heading, &t_magnetic_heading);
		/* UNCHECKED */ OXTArrayStoreValue(*t_heading_array, false, OXTNAME("magnetic heading"), *t_magnetic_heading);

		OXTAutoNumberRef t_true_heading;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.true_heading, &t_true_heading);
		/* UNCHECKED */ OXTArrayStoreValue(*t_heading_array, false, OXTNAME("true heading"), *t_true_heading);
        
		OXTAutoNumberRef t_x;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.x, &t_x);
		/* UNCHECKED */ OXTArrayStoreValue(*t_heading_array, false, OXTNAME("x"), *t_x);
   
		OXTAutoNumberRef t_y;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.y, &t_y);
		/* UNCHECKED */ OXTArrayStoreValue(*t_heading_array, false, OXTNAME("y"), *t_y);

		OXTAutoNumberRef t_z;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.z, &t_z);
		/* UNCHECKED */ OXTArrayStoreValue(*t_heading_array, false, OXTNAME("z"), *t_z);
		
		OXTAutoNumberRef t_timestamp;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.timestamp, &t_timestamp);
		/* UNCHECKED */ OXTArrayStoreValue(*t_heading_array, false, OXTNAME("timestamp"), *t_timestamp);
              
		OXTAutoNumberRef t_accuracy;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.accuracy, &t_accuracy);
		/* UNCHECKED */ OXTArrayStoreValue(*t_heading_array, false, OXTNAME("accuracy"), *t_accuracy);
        
        r_detailed_heading = OXTValueRetain(*t_heading_array);
    }
}

void OXTSensorGetHeadingOfDevice(OXTExecContext& ctxt, OXTStringRef &r_heading)
{
    OXTSensorHeadingReading t_reading;
    if (OXTSystemGetHeadingReading(t_reading, true))
        // PM-2014-10-09: [[ Bug 12142 ]] The old %Lf format worked for device but failed on simulator.
        //  Currently, simulator does not support heading, acceleration or rotation, but since this might
        //  change in the future, use %lf instead
        OXTStringFormat(r_heading, "%lf", t_reading.heading);
}

void OXTSensorGetDetailedAccelerationOfDevice(OXTExecContext& ctxt, OXTArrayRef &r_detailed_acceleration)
{
    OXTSensorAccelerationReading t_reading;
    if (OXTSystemGetAccelerationReading(t_reading, true))
    {
		OXTAutoArrayRef t_acceleration_array;
		/* UNCHECKED */ OXTArrayCreateMutable(&t_acceleration_array);

		OXTAutoNumberRef t_x;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.x, &t_x);
		/* UNCHECKED */ OXTArrayStoreValue(*t_acceleration_array, false, OXTNAME("x"), *t_x);
   
		OXTAutoNumberRef t_y;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.y, &t_y);
		/* UNCHECKED */ OXTArrayStoreValue(*t_acceleration_array, false, OXTNAME("y"), *t_y);

		OXTAutoNumberRef t_z;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.z, &t_z);
		/* UNCHECKED */ OXTArrayStoreValue(*t_acceleration_array, false, OXTNAME("z"), *t_z);
		
		OXTAutoNumberRef t_timestamp;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.timestamp, &t_timestamp);
		/* UNCHECKED */ OXTArrayStoreValue(*t_acceleration_array, false, OXTNAME("timestamp"), *t_timestamp);
        
        r_detailed_acceleration = OXTValueRetain(*t_acceleration_array);
	}
}

void OXTSensorGetAccelerationOfDevice(OXTExecContext& ctxt, OXTStringRef &r_acceleration)
{
    OXTSensorAccelerationReading t_reading;
    if (OXTSystemGetAccelerationReading(t_reading, true))
        // PM-2014-10-09: [[ Bug 12142 ]] The old %Lf format worked for device but failed on simulator.
        //  Currently, simulator does not support heading, acceleration or rotation, but since this might
        //  change in the future, use %lf instead
        OXTStringFormat(r_acceleration, "%lf,%lf,%lf", t_reading.x, t_reading.y, t_reading.z);
}

void OXTSensorGetDetailedRotationRateOfDevice(OXTExecContext& ctxt, OXTArrayRef &r_detailed_rotation_rate)
{
    OXTSensorRotationRateReading t_reading;
    if (OXTSystemGetRotationRateReading(t_reading, true))
    {
		OXTAutoArrayRef t_rotation_array;
		/* UNCHECKED */ OXTArrayCreateMutable(&t_rotation_array);

		OXTAutoNumberRef t_x;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.x, &t_x);
		/* UNCHECKED */ OXTArrayStoreValue(*t_rotation_array, false, OXTNAME("x"), *t_x);
   
		OXTAutoNumberRef t_y;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.y, &t_y);
		/* UNCHECKED */ OXTArrayStoreValue(*t_rotation_array, false, OXTNAME("y"), *t_y);

		OXTAutoNumberRef t_z;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.z, &t_z);
		/* UNCHECKED */ OXTArrayStoreValue(*t_rotation_array, false, OXTNAME("z"), *t_z);
		
		OXTAutoNumberRef t_timestamp;
		/* UNCHECKED */ OXTNumberCreateWithReal(t_reading.timestamp, &t_timestamp);
		/* UNCHECKED */ OXTArrayStoreValue(*t_rotation_array, false, OXTNAME("timestamp"), *t_timestamp);
        
        r_detailed_rotation_rate = OXTValueRetain(*t_rotation_array);
	}
}

void OXTSensorGetRotationRateOfDevice(OXTExecContext& ctxt, OXTStringRef &r_rotation_rate)
{
    OXTSensorRotationRateReading t_reading;
    if (OXTSystemGetRotationRateReading(t_reading, true))
    {
        r_rotation_rate = nil;
        // PM-2014-10-09: [[ Bug 12142 ]] The old %Lf format worked for device but failed on simulator.
        //  Currently, simulator does not support heading, acceleration or rotation, but since this might
        //  change in the future, use %lf instead
        OXTStringFormat(r_rotation_rate, "%lf,%lf,%lf", t_reading.x, t_reading.y, t_reading.z);
    }
}

// MM-2012-02-11: Added support for iPhoneGet/SetCalibrationTimeout
void OXTSensorSetLocationCalibrationTimeout(OXTExecContext& ctxt, int32_t p_timeout)
{
    OXTSystemSetLocationCalibrationTimeout(p_timeout);
}

void OXTSensorGetLocationCalibrationTimeout(OXTExecContext& ctxt, int32_t& r_timeout)
{
    OXTSystemGetLocationCalibrationTimeout(r_timeout);
}

// SN-2014-10-15: [[ Merge-6.7.0-rc-3 ]]
void OXTSensorGetLocationAuthorizationStatus(OXTExecContext& ctxt, OXTStringRef &r_status)
{
    if (OXTSystemGetLocationAuthorizationStatus(r_status))
        return;

    ctxt . Throw();
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
