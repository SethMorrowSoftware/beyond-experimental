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

#include <foundation.h>
#include <foundation-auto.h>

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationExecRoundRealToNearest(double& x_target)
{
	if (x_target < 0.0)
        x_target = ceil(x_target - 0.5);
	else
        x_target = floor(x_target + 0.5);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationExecRoundNumberToNearest(OXTNumberRef& x_target)
{
    double t_target = OXTNumberFetchAsReal(x_target);
    OXTMathFoundationExecRoundRealToNearest(t_target);
    
    OXTAutoNumberRef t_new_number;
    if (!OXTNumberCreateWithReal(t_target, &t_new_number))
        return;
    
    OXTValueAssign(x_target, *t_new_number);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationEvalRoundedRealToNearest(double p_target, double& r_output)
{
    OXTMathFoundationExecRoundRealToNearest(p_target);
    r_output = p_target;
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationEvalRoundedNumberToNearest(OXTNumberRef p_target, OXTNumberRef& r_output)
{
    double t_target = OXTNumberFetchAsReal(p_target);
    OXTMathFoundationExecRoundRealToNearest(t_target);
    
    if (!OXTNumberCreateWithReal(t_target, r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationEvalFloorReal(double p_target, double& r_output)
{
    r_output = floor(p_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationEvalCeilingReal(double p_target, double& r_output)
{
    r_output = ceil(p_target);
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationEvalFloorNumber(OXTNumberRef p_target, OXTNumberRef& r_output)
{
    double t_target = OXTNumberFetchAsReal(p_target);
    OXTMathFoundationEvalFloorReal(t_target, t_target);
    
    if (!OXTNumberCreateWithReal(t_target, r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationEvalCeilingNumber(OXTNumberRef p_target, OXTNumberRef& r_output)
{
    double t_target = OXTNumberFetchAsReal(p_target);
    OXTMathFoundationEvalCeilingReal(t_target, t_target);
    
    if (!OXTNumberCreateWithReal(t_target, r_output))
        return;
}

extern "C" OXT_DLLEXPORT_DEF void OXTMathFoundationEvalPi(double& r_output)
{
    r_output = 3.141592653589793238462643;
}

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_mathfoundation_Initialize(void)
{
    return true;
}

extern "C" void com_livecode_mathfoundation_Finalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////
