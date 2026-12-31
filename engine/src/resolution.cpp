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

#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "globals.h"
#include "dispatch.h"

#include "uidc.h"

#include "exec.h"

#include "graphics.h"
#include "resolution.h"

////////////////////////////////////////////////////////////////////////////////

// IM-2014-01-30: [[ HiDPI ]] Enable / disable pixel scaling
static bool s_res_use_pixel_scaling = true;
static OXTGFloat s_res_pixel_scale = 1.0;

////////////////////////////////////////////////////////////////////////////////

OXTGFloat OXTResGetPixelScale(void)
{
	return s_res_pixel_scale;
}

OXTGFloat OXTResGetUIScale(void)
{
	return OXTResGetPixelScale() / OXTResPlatformGetUIDeviceScale();
}

void OXTResSetPixelScale(OXTGFloat p_scale)
{
	// IM-2014-01-30: [[ HiDPI ]] Return if pixel scaling is not in use
	if (!s_res_use_pixel_scaling)
		return;
	
	if (p_scale == s_res_pixel_scale)
		return;

	s_res_pixel_scale = p_scale;
	
	// IM-2014-01-30: [[ HiDPI ]] Use per-platform change handler
	OXTResPlatformHandleScaleChange();
}

////////////////////////////////////////////////////////////////////////////////

void OXTResInitPixelScaling(void)
{
	// IM-2014-08-14: [[ Bug 12372 ]] Perform platform-specific setup.
	OXTResPlatformInitPixelScaling();

	// If pixel scaling is available then use it by default
	s_res_use_pixel_scaling = OXTResPlatformSupportsPixelScaling();
	
	// IM-2014-01-30: [[ HiDPi ]] Initialise pixel scale to the default for this platform
	if (s_res_use_pixel_scaling)
		s_res_pixel_scale = OXTResPlatformGetDefaultPixelScale();
	else
		s_res_pixel_scale = 1.0;
}

void OXTResSetUsePixelScaling(bool p_use_scaling)
{
	if (p_use_scaling == s_res_use_pixel_scaling || !OXTResPlatformCanChangePixelScaling())
		return;
	
	s_res_use_pixel_scaling = p_use_scaling;
	
	// IM-2014-01-30: [[ HiDPI ]] Reset pixel scale value
	if (s_res_use_pixel_scaling)
		s_res_pixel_scale = OXTResPlatformGetDefaultPixelScale();
	else
		s_res_pixel_scale = 1.0;
	
	OXTResPlatformHandleScaleChange();
}

bool OXTResGetUsePixelScaling(void)
{
	return s_res_use_pixel_scaling;
}

////////////////////////////////////////////////////////////////////////////////

void OXTResListScreenPixelScales(bool p_plural, uindex_t& r_count, double *&r_list)
{
	const OXTDisplayList& t_displays = OXTscreen->getdisplays();
	uindex_t t_limit;
	t_limit = p_plural ? t_displays . get_count() : 1;
	
    OXTAutoArray<double> t_list;
    if (t_list.New(t_limit))
        for (uindex_t i = 0; i < t_limit; i++)
        {
            // OXT-Beyond: with no display (the engine run with -ui where no
            // window system is running) there is no first display to read,
            // and "the screenPixelScale" crashed the engine there (LiveCode
            // Community 9.6.3 too). A scale of 1, as for an unscaled screen.
            if (i < t_displays . get_count())
                t_list[i] = t_displays[i].pixel_scale;
            else
                t_list[i] = 1.0;
        }

    t_list . Take(r_list, r_count);
}

////////////////////////////////////////////////////////////////////////////////
