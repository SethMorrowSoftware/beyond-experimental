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

#ifndef __MOBILE_SENSOR__
#define __MOBILE_SENSOR__

#include "mblsyntax.h"

struct OXTSensorLocationReading
{
    OXTSensorLocationReading *next;
    
    double latitude;
    double longitude;
    double altitude;
    
    // detailed
    double timestamp;
    double horizontal_accuracy;
    double vertical_accuracy;
    
    // MM-2013-02-21: Add speed and course to detailed location reading.
    double speed;
    double course;
};

typedef struct
{
    double heading;
    
    // detailed
    double magnetic_heading;
    double true_heading;
    double timestamp;
    double x, y, z;
    double accuracy;
} OXTSensorHeadingReading;

typedef struct
{
    double x, y, z;
    
    // detailed
    double timestamp;
} OXTSensorAccelerationReading;

typedef struct
{
    double x, y, z;
    
    // detailed
    double timestamp;
} OXTSensorRotationRateReading;

////////////////////////////////////////////////////////////////////////////////

bool OXTSystemStartTrackingLocation(bool p_loosely);
bool OXTSystemStopTrackingLocation();

bool OXTSystemStartTrackingHeading(bool p_loosely);
bool OXTSystemStopTrackingHeading();

bool OXTSystemStartTrackingAcceleration(bool p_loosely);
bool OXTSystemStopTrackingAcceleration();

bool OXTSystemStartTrackingRotationRate(bool p_loosely);
bool OXTSystemStopTrackingRotationRate();

bool OXTSystemGetSensorAvailable(OXTSensorType p_sensor, bool& r_available);
void OXTSystemAllowBackgroundLocationUpdates(bool p_allow);

bool OXTSystemStartTrackingSensor(OXTSensorType p_sensor, bool p_loosely);
bool OXTSystemStopTrackingSensor(OXTSensorType p_sensor);

double OXTSystemGetSensorDispatchThreshold(OXTSensorType p_sensor);

bool OXTSystemGetLocationReading(OXTSensorLocationReading &r_reading, bool p_detailed);
bool OXTSystemGetHeadingReading(OXTSensorHeadingReading &r_reading, bool p_detailed);
bool OXTSystemGetAccelerationReading(OXTSensorAccelerationReading &r_reading, bool p_detailed);
bool OXTSystemGetRotationRateReading(OXTSensorRotationRateReading &r_reading, bool p_detailed);

// MM-2012-02-11: Added support for iPhoneGet/SetCalibrationTimeout
bool OXTSystemGetLocationCalibrationTimeout(int32_t&);
bool OXTSystemSetLocationCalibrationTimeout(int32_t);

void OXTSystemSensorInitialize(void);
void OXTSystemSensorFinalize(void);

// SN-2014-10-15: [[ Merge-6.7.0-rc-3 ]]
bool OXTSystemGetLocationAuthorizationStatus(OXTStringRef& r_status);

void OXTSensorAddLocationSample(const OXTSensorLocationReading& p_reading);
bool OXTSensorPopLocationSample(OXTSensorLocationReading& r_reading);
size_t OXTSensorGetLocationSampleLimit(void);
void OXTSensorSetLocationSampleLimit(size_t p_limit);

////////////////////////////////////////////////////////////////////////////////

void OXTSensorPostChangeMessage(OXTSensorType p_sensor);
void OXTSensorPostErrorMessage(OXTSensorType p_sensor, OXTStringRef p_error);

// MM-2012-03-13: Added intialize and finalize calls to sensor module.
void OXTSensorInitialize(void);
void OXTSensorFinalize(void);

bool OXTSensorTypeToCString(OXTSensorType p_sensor, char *&r_string);
OXTSensorType OXTSensorTypeFromString(OXTStringRef p_string);

#endif
