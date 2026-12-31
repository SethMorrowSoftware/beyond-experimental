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

#ifndef __OXT_FOUNDATION_FILTERS__
#define __OXT_FOUNDATION_FILTERS__

#ifndef __OXT_FOUNDATION__
#include <foundation.h>
#endif

////////////////////////////////////////////////////////////////////////////////

bool OXTFiltersBase64Decode(OXTStringRef p_src, OXTDataRef& r_dst);
bool OXTFiltersBase64Encode(OXTDataRef p_src, OXTStringRef& r_dst);
bool OXTFiltersCompress(OXTDataRef p_source, OXTDataRef& r_result);
bool OXTFiltersIsCompressed(OXTDataRef p_source);
bool OXTFiltersDecompress(OXTDataRef p_source, OXTDataRef& r_result);
bool OXTFiltersIsoToMac(OXTDataRef p_source, OXTDataRef &r_result);
bool OXTFiltersMacToIso(OXTDataRef p_source, OXTDataRef &r_result);
bool OXTFiltersUrlEncode(OXTStringRef p_source, OXTStringRef& r_result);
bool OXTFiltersUrlDecode(OXTStringRef p_source, OXTStringRef& r_result);
// OXT-Beyond: quoted-printable, from HyperXTalk (foundation-filters.cpp)
bool OXTFiltersQuotedPrintableEncode(OXTDataRef p_src, OXTStringRef& r_dst);
bool OXTFiltersQuotedPrintableDecode(OXTStringRef p_src, OXTDataRef& r_dst);

////////////////////////////////////////////////////////////////////////////////

#endif
