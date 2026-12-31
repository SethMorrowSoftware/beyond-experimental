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

#ifndef __OXT_FOUNDATION_BIDI__
#define __OXT_FOUNDATION_BIDI__

#include "foundation.h"

// The values assigned to these constants are significant: they represent the
// starting values in the Unicode BiDi algorithm and should not be changed.
enum OXTTextDirection
{
    kOXTTextDirectionAuto = -1,     // Detect based on contents
    kOXTTextDirectionLTR = 0,       // Force left-to-right direction
    kOXTTextDirectionRTL = 1,       // Force right-to-left direction
};

// Significant characters for BiDi processing
#define kOXTBidiLRE      0x202A      // Left-to-right embedding
#define kOXTBidiRLE      0x202B      // Right-to-left embedding
#define kOXTBidiLRO      0x202D      // Left-to-right override
#define kOXTBidiRLO      0x202E      // Right-to-left override
#define kOXTBidiPDF      0x202C      // Pop directional formatting
#define kOXTBidiLRI      0x2066      // Left-to-right isolate
#define kOXTBidiRLI      0x2067      // Right-to-left isolate
#define kOXTBidiFSI      0x2068      // First strong isolate
#define kOXTBidiPDI      0x2069      // Pop directional isolate
#define kOXTBidiLRM      0x200E      // Left-to-right mark
#define kOXTBidiRLM      0x200F      // Right-to-left mark
#define kOXTBidiALM      0x061C      // Arabic letter mark


bool OXTBidiResolveTextDirection(OXTStringRef p_string, intenum_t p_base_level, uint8_t *&r_levels, uindex_t& r_level_size);
uint8_t OXTBidiFirstStrongIsolate(OXTStringRef p_string, uindex_t p_offset);

// A part of a text whose characters are all at one level of the Unicode BiDi
// Algorithm: they go from right to left where the level is odd.
struct OXTBidiRun
{
    OXTRange range;
    uint8_t level;
};

// The parts of a line of text in the order in which they are seen, from the
// left, for whoever can only draw text that goes one way.
bool OXTBidiGetVisualRuns(OXTStringRef p_string, intenum_t p_base_level, OXTBidiRun *&r_runs, uindex_t& r_run_count);

#endif // __OXT_FOUNDATION_BIDI__
