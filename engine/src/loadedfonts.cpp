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
struct MCLoadedFont
{
    MCLoadedFont *next;
    MCStringRef path;
    bool is_global;
    void *handle;
};

static MCLoadedFont *s_loaded_fonts = nil;

bool MCFontInitialize(void)
{
	MCFontForgetAll();
	s_loaded_fonts = nil;
	return true;
}

void MCFontFinalize(void)
{
    while(s_loaded_fonts != nullptr)
    {
        MCFontUnload(s_loaded_fonts->path);
    }
}

////////////////////////////////////////////////////////////////////////////////

// TD-2013-07-02: [[ DynamicFonts ]]
// MERG-2013-08-14: [[ DynamicFonts ]] Refactored to use MCLoadedFont
bool MCFontLoad(MCStringRef p_path, bool p_globally)
{
    bool t_success;
    t_success = true;
    
    if (t_success)
    {
        // check if already loaded and unload if globally is not the same as loaded version
        for(MCLoadedFont *t_font = s_loaded_fonts; t_font != nil; t_font = t_font -> next)
            if (MCStringIsEqualTo(t_font -> path, p_path, kMCStringOptionCompareCaseless))
			{
				if (t_font -> is_global != p_globally)
				{
					t_success = MCFontUnload(p_path);
					break;
				}
				else
					return true;
			}
    }
    
    if (t_success)
    {
        void * t_loaded_font_handle;
        
        if (!MCscreen -> loadfont(p_path, p_globally, t_loaded_font_handle))
            return false;
    
        MCLoadedFontRef self;
        if (!MCMemoryNew(self))
            return false;
        
        self -> is_global = p_globally;
        self -> handle = t_loaded_font_handle;
        MCValueAssign(self -> path, p_path);
		self -> next = s_loaded_fonts;
		s_loaded_fonts = self;
		
		// MW-2013-09-11: [[ DynamicFonts ]] Make sure the engine reloads all fonts.
		MCFontRemap();
		MCOpenStacksPurgeFonts();
    }

    return t_success;
}

bool MCFontUnload(MCStringRef p_path)
{
    MCLoadedFont *t_prev_font;
    t_prev_font = nil;
    for(MCLoadedFont *t_font = s_loaded_fonts; t_font != nil; t_font = t_font -> next)
    {
        if (MCStringIsEqualTo(t_font -> path, p_path, kMCStringOptionCompareCaseless))
        {
            if (!MCscreen -> unloadfont(p_path, t_font -> is_global, t_font -> handle))
                return false;
            
            if (t_prev_font != nil)
                t_prev_font -> next = t_font -> next;
            else
                s_loaded_fonts = t_font -> next;
			
			// The path is a string value (MCValueAssign retained it in
			// MCFontLoad), so it is released, not freed: MCMemoryDelete
			// freed its memory whoever else still held it. On a Mac the
			// path resolved from an absolute one is the script's own
			// string, so "stop using font file tPath" could free the string
			// tPath went on holding.
			MCValueRelease(t_font -> path);
            MCMemoryDelete(t_font);
			
			// MW-2013-09-11: [[ DynamicFonts ]] Make sure the engine reloads all fonts.
			MCFontRemap();
			MCOpenStacksPurgeFonts();
			
            break;
        }
		
        t_prev_font = t_font;
    }
    
    return true;
}

bool MCFontListLoaded(uindex_t& r_count, MCStringRef*& r_list)
{
    MCAutoStringRefArray t_list;
    
    bool t_success;
    t_success = true;
 
    // AL-2015-01-22: [[ Bug 14424 ]] 'the fontfilesinuse' can cause a crash, due to overreleasing MCStringRefs.
    //  Property getters always release afterwards, use an MCAutoStringRefArray which increses the refcount.
    for(MCLoadedFont *t_font = s_loaded_fonts; t_success && t_font != nil; t_font = t_font -> next)
        t_success = t_list . Push(t_font -> path);
    
    if (t_success)
        t_list . Take(r_list, r_count);

    return t_success;
}

////////////////////////////////////////////////////////////////////////////////
