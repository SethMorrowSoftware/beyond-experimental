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

#include "handler.h"

#include "mblsyntax.h"
#include "exec.h"

#include <map>

////////////////////////////////////////////////////////////////////////////////

static OXTExecSetTypeElementInfo _kOXTOrientationOrientationsElementInfo[] =
{
	{ "unknown", ORIENTATION_UNKNOWN_BIT },
	{ "portrait", ORIENTATION_PORTRAIT_BIT },
	{ "portrait upside down", ORIENTATION_PORTRAIT_UPSIDE_DOWN_BIT },
	{ "landscape right", ORIENTATION_LANDSCAPE_RIGHT_BIT },
	{ "landscape left", ORIENTATION_LANDSCAPE_LEFT_BIT },
	{ "face up", ORIENTATION_FACE_UP_BIT },
	{ "face down", ORIENTATION_FACE_DOWN_BIT },
};

static OXTExecSetTypeInfo _kOXTOrientationOrientationsTypeInfo =
{
	"Orientation.Orientations",
	sizeof(_kOXTOrientationOrientationsElementInfo) / sizeof(OXTExecSetTypeElementInfo),
	_kOXTOrientationOrientationsElementInfo
};

//////////
// AL-2014-09-22: [[ Bug 13426 ]] Don't use bit-shifted values for orientation state enum
static OXTExecEnumTypeElementInfo _kOXTOrientationOrientationElementInfo[] =
{
	{ "unknown", ORIENTATION_UNKNOWN_BIT, false },
	{ "portrait", ORIENTATION_PORTRAIT_BIT, false },
	{ "portrait upside down", ORIENTATION_PORTRAIT_UPSIDE_DOWN_BIT, false },
	{ "landscape right", ORIENTATION_LANDSCAPE_RIGHT_BIT, false },
	{ "landscape left", ORIENTATION_LANDSCAPE_LEFT_BIT, false },
	{ "face up", ORIENTATION_FACE_UP_BIT, false },
	{ "face down", ORIENTATION_FACE_DOWN_BIT, false },
};

static OXTExecEnumTypeInfo _kOXTOrientationOrientationTypeInfo =
{
	"Orientation.Orientation",
	sizeof(_kOXTOrientationOrientationElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
	_kOXTOrientationOrientationElementInfo
};

////////////////////////////////////////////////////////////////////////////////

OXTExecSetTypeInfo *kOXTOrientationOrientationsTypeInfo = &_kOXTOrientationOrientationsTypeInfo;
OXTExecEnumTypeInfo *kOXTOrientationOrientationTypeInfo = &_kOXTOrientationOrientationTypeInfo;

////////////////////////////////////////////////////////////////////////////////

std::map<intenum_t,OXTRectangle> s_fullscreen_orientation_rects;

////////////////////////////////////////////////////////////////////////////////

void OXTOrientationGetDeviceOrientation(OXTExecContext& ctxt, intenum_t& r_orientation)
{
	OXTOrientation t_orientation;
	OXTSystemGetDeviceOrientation(t_orientation);
	r_orientation = (intenum_t)t_orientation;
}

void OXTOrientationGetOrientation(OXTExecContext& ctxt, intenum_t& r_orientation)
{
	OXTOrientation t_orientation;
	OXTSystemGetOrientation(t_orientation);
	r_orientation = (intenum_t)t_orientation;
}

void OXTOrientationGetAllowedOrientations(OXTExecContext& ctxt, intset_t& r_orientations)
{
	uint32_t t_orientations;
	OXTSystemGetAllowedOrientations(t_orientations);
	r_orientations = (intset_t)t_orientations;
}

void OXTOrientationSetAllowedOrientations(OXTExecContext& ctxt, intset_t p_orientations)
{	
	uint32_t t_orientations;
	t_orientations = (uint32_t)p_orientations;
	OXTSystemSetAllowedOrientations(t_orientations);
}

void OXTOrientationGetOrientationLocked(OXTExecContext& ctxt, bool& r_locked)
{
	OXTSystemGetOrientationLocked(r_locked);
}

void OXTOrientationExecLockOrientation(OXTExecContext& ctxt)
{
	OXTSystemLockOrientation();
}

void OXTOrientationExecUnlockOrientation(OXTExecContext& ctxt)
{
	OXTSystemUnlockOrientation();
}

void OXTOrientationSetRectForOrientations(OXTExecContext& ctxt, intset_t p_orientations, OXTRectangle *p_rect)
{
    for (uindex_t i = 0; i < kOXTOrientationOrientationTypeInfo -> count ; i++)
    {
        intenum_t t_orientation_bit = kOXTOrientationOrientationTypeInfo -> elements[i].value;
        if ((p_orientations & (1 << t_orientation_bit)) != 0)
        {
            if (p_rect != nullptr)
            {
                s_fullscreen_orientation_rects[t_orientation_bit] = *p_rect;
            }
            else
            {
                s_fullscreen_orientation_rects.erase(t_orientation_bit);
            }
        }
    }
}

bool OXTOrientationGetRectForOrientation(intenum_t p_orientation, OXTRectangle& r_rect)
{
    if (s_fullscreen_orientation_rects.find(p_orientation) == s_fullscreen_orientation_rects.end())
    {
        return false;
    }
    
    r_rect = s_fullscreen_orientation_rects[p_orientation];
    return true;
}

////////////////////////////////////////////////////////////////////////////////
