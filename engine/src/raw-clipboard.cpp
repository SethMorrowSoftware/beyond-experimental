/* Copyright (C) 2015 LiveCode Ltd.
 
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


#include "raw-clipboard.h"

#include "foundation-auto.h"


OXTRawClipboard::~OXTRawClipboard()
{
    ;
}


OXTRawClipboardItem::~OXTRawClipboardItem()
{
    ;
}

bool OXTRawClipboardItem::HasRepresentation(OXTStringRef p_type) const
{
    // Check that the representation string is valid
    if (p_type == NULL)
        return false;
    
    // Loop over the representations of this item and test each one
    for (uindex_t i = 0; i < GetRepresentationCount(); i++)
    {
        OXTAutoStringRef t_type;
        t_type.Give(FetchRepresentationAtIndex(i)->CopyTypeString());
        if (t_type.IsSet() &&
            OXTStringIsEqualTo(p_type, *t_type, kOXTStringOptionCompareExact))
            return true;
    }
    
    return false;
}

const OXTRawClipboardItemRep* OXTRawClipboardItem::FetchRepresentationByType(OXTStringRef p_type) const
{
    // Check that the representation string is valid
    if (p_type == NULL)
        return NULL;
    
    // Loop over the representations of this item and test each one
    for (uindex_t i = 0; i < GetRepresentationCount(); i++)
    {
        OXTAutoStringRef t_type;
        t_type.Give(FetchRepresentationAtIndex(i)->CopyTypeString());
        if (t_type.IsSet() &&
            OXTStringIsEqualTo(p_type, *t_type, kOXTStringOptionCompareExact))
            return FetchRepresentationAtIndex(i);
    }
    
    return NULL;
}


OXTRawClipboardItemRep::~OXTRawClipboardItemRep()
{
    ;
}

OXTDataRef OXTRawClipboard::EncodeBMPForTransfer(OXTDataRef p_bmp) const
{
	// Most platforms transfer BMP files without any further transformations
	return OXTValueRetain(p_bmp);
}

OXTDataRef OXTRawClipboard::DecodeTransferredBMP(OXTDataRef p_bmp) const
{
	// Most platforms transfer BMP files without any further transformations
	return OXTValueRetain(p_bmp);
}

