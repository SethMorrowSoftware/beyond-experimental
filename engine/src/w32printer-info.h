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

// What Windows and a printer's driver say of the printer: its name, its settings (a
// DEVMODE), its paper, what it can do, and where it can print.

#ifndef __WINDOWS_PRINTER_INFO_H__
#define __WINDOWS_PRINTER_INFO_H__

#include "printer.h"

inline int32_t TenthMillimetresToPoints(int32_t p_value)
{
	return (p_value * 72 + 127) / 254;
}

inline int32_t PointsToTenthMillimetres(int32_t p_value)
{
	return (p_value * 254 + 36) / 72;
}

inline int32_t ThousandthsInchToPoints(int32_t p_value)
{
	return (p_value * 72 + 500) / 1000;
}

inline int32_t PointsToThousandthsInch(int32_t p_value)
{
	return (p_value * 1000 + 36) / 72;
}

///////////////////////////////////////////////////////////////////////////////

// (empty if there is none)
void WindowsGetDefaultPrinter(OXTStringRef &r_printer);

// The settings of a printer, to be freed with free: its own, or those of p_indevmode
// as its driver can take them. NULL if there is no such printer.
DEVMODEW *WindowsGetPrinterInfo(OXTStringRef p_printer_name, DEVMODEW *p_indevmode = NULL);

// The size of the paper that is set, in tenths of a millimeter
bool WindowsGetPrinterPaperSize(OXTStringRef p_name, DEVMODEW *p_devmode, POINT& r_point);

// The number that the driver has for paper of a size in points
bool WindowsGetPrinterPaperIndex(OXTStringRef p_name, DEVMODEW *p_devmode, uint32_t p_width_pts, uint32_t p_height_pts, uint32_t& r_index);

OXTPrinterFeatureSet WindowsGetPrinterFeatures(OXTStringRef p_name, DEVMODEW *p_devmode);

// Where on the paper the printer can print, in points
OXTRectangle WindowsGetPrinterRectangle(OXTStringRef p_name, DEVMODEW *p_devmode);

#endif
