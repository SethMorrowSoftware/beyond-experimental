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
   Tom Perry (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "font.h"
#include "globals.h"
#include "stacklst.h"
#include "uidc.h"

////////////////////////////////////////////////////////////////////////////////

// The font files that scripts have loaded (start using font). The system knows a font of such a
// file from then on, so every font is looked for again (font.cpp), and the stacks draw anew.

// TD-2013-07-01: [[ DynamicFonts ]]
struct OXTLoadedFont
{
    OXTLoadedFont *next;
    OXTStringRef path;
    bool is_global;
    void *handle;
};

static OXTLoadedFont *s_loaded_fonts = nil;

bool OXTFontInitialize(void)
{
	OXTFontForgetAll();
	s_loaded_fonts = nil;
	return true;
}

void OXTFontFinalize(void)
{
    while(s_loaded_fonts != nullptr)
    {
        OXTFontUnload(s_loaded_fonts->path);
    }
}

////////////////////////////////////////////////////////////////////////////////

// TD-2013-07-02: [[ DynamicFonts ]]
// MERG-2013-08-14: [[ DynamicFonts ]] Refactored to use OXTLoadedFont
bool OXTFontLoad(OXTStringRef p_path, bool p_globally)
{
    bool t_success;
    t_success = true;
    
    if (t_success)
    {
        // check if already loaded and unload if globally is not the same as loaded version
        for(OXTLoadedFont *t_font = s_loaded_fonts; t_font != nil; t_font = t_font -> next)
            if (OXTStringIsEqualTo(t_font -> path, p_path, kOXTStringOptionCompareCaseless))
			{
				if (t_font -> is_global != p_globally)
				{
					t_success = OXTFontUnload(p_path);
					break;
				}
				else
					return true;
			}
    }
    
    if (t_success)
    {
        void * t_loaded_font_handle;
        
        if (!OXTscreen -> loadfont(p_path, p_globally, t_loaded_font_handle))
            return false;
    
        OXTLoadedFontRef self;
        if (!OXTMemoryNew(self))
            return false;
        
        self -> is_global = p_globally;
        self -> handle = t_loaded_font_handle;
        OXTValueAssign(self -> path, p_path);
		self -> next = s_loaded_fonts;
		s_loaded_fonts = self;
		
		// MW-2013-09-11: [[ DynamicFonts ]] Make sure the engine reloads all fonts.
		OXTFontRemap();
		OXTOpenStacksPurgeFonts();
    }

    return t_success;
}

bool OXTFontUnload(OXTStringRef p_path)
{
    OXTLoadedFont *t_prev_font;
    t_prev_font = nil;
    for(OXTLoadedFont *t_font = s_loaded_fonts; t_font != nil; t_font = t_font -> next)
    {
        if (OXTStringIsEqualTo(t_font -> path, p_path, kOXTStringOptionCompareCaseless))
        {
            if (!OXTscreen -> unloadfont(p_path, t_font -> is_global, t_font -> handle))
                return false;
            
            if (t_prev_font != nil)
                t_prev_font -> next = t_font -> next;
            else
                s_loaded_fonts = t_font -> next;
			
			// The path is a string value (OXTValueAssign retained it in
			// OXTFontLoad), so it is released, not freed: OXTMemoryDelete
			// freed its memory whoever else still held it. On a Mac the
			// path resolved from an absolute one is the script's own
			// string, so "stop using font file tPath" could free the string
			// tPath went on holding.
			OXTValueRelease(t_font -> path);
            OXTMemoryDelete(t_font);
			
			// MW-2013-09-11: [[ DynamicFonts ]] Make sure the engine reloads all fonts.
			OXTFontRemap();
			OXTOpenStacksPurgeFonts();
			
            break;
        }
		
        t_prev_font = t_font;
    }
    
    return true;
}

void OXTFontFollowSystem(void)
{
	if (OXTscreen == nil || !OXTscreen -> takechangedfonts())
		return;

	// As after a font file is loaded: text may name a font that is there now
	OXTFontRemap();
	OXTOpenStacksPurgeFonts();
}

bool OXTFontListLoaded(uindex_t& r_count, OXTStringRef*& r_list)
{
    OXTAutoStringRefArray t_list;
    
    bool t_success;
    t_success = true;
 
    // AL-2015-01-22: [[ Bug 14424 ]] 'the fontfilesinuse' can cause a crash, due to overreleasing OXTStringRefs.
    //  Property getters always release afterwards, use an OXTAutoStringRefArray which increses the refcount.
    for(OXTLoadedFont *t_font = s_loaded_fonts; t_success && t_font != nil; t_font = t_font -> next)
        t_success = t_list . Push(t_font -> path);
    
    if (t_success)
        t_list . Take(r_list, r_count);

    return t_success;
}

////////////////////////////////////////////////////////////////////////////////
