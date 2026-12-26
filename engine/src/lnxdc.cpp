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

//
// ScreenDC virtual functions
//

#include "lnxprefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"



#include "dispatch.h"
#include "image.h"
#include "stack.h"
#include "util.h"
#include "variable.h"

#include "globals.h"

#include "printer.h"

#include "lnxdc.h"

#include "lnxpsprinter.h"

#include "mctheme.h"

#include "notify.h"

//#include <X11/extensions/Xinerama.h>

#include <fontconfig/fontconfig.h>
#include <pango/pangofc-fontmap.h>
#include "font.h"

#include <stdlib.h>

////////////////////////////////////////////////////////////////////////////////

static Boolean pserror;
Bool debugtest = False;

////////////////////////////////////////////////////////////////////////////////

MCScreenDC::MCScreenDC()
{
	m_application_has_focus = true ; // The application start's up having focus, one assumes.
}

MCScreenDC::~MCScreenDC()
{
	if (opened)
		close(True);
	if (ncolors != 0)
	{
		int2 i;
		for (i = 0 ; i < ncolors ; i++)
		{
            if (colornames[i] != NULL)
                MCValueRelease(colornames[i]);
		}
		delete colors;
		delete colornames;
		delete allocs;
	}
}


//TS : X11 Context creation
/*

  These functions are needed to create the context's that graphics are drawn with.
 
*/

bool MCScreenDC::hasfeature(MCPlatformFeature p_feature)
{
	switch(p_feature)
	{
	case PLATFORM_FEATURE_WINDOW_TRANSPARENCY:
		return is_composite_wm(0);
	break;
		
	case PLATFORM_FEATURE_OS_COLOR_DIALOGS:
		return m_has_native_color_dialogs;
	break;

		
	case PLATFORM_FEATURE_OS_FILE_DIALOGS:
		return m_has_native_file_dialogs;
	break;

	case PLATFORM_FEATURE_OS_PRINT_DIALOGS:
		return m_has_native_print_dialogs;
	break;
		
	case PLATFORM_FEATURE_NATIVE_THEMES:
		return m_has_native_theme;
	break;

	case PLATFORM_FEATURE_TRANSIENT_SELECTION:
		return true;
	break;

	default:
		assert(false);
	break;
	}

	return false;
}

///////////////////////////////////////////////////////////////////////////////

#define LIST_PRINTER_SCRIPT "put \"\" into tPrinters;" \
 "repeat for each line tLine in shell(\"lpstat -a\");" \
 "put word 1 of tLine & return after tPrinters ;" \
 "end repeat;" \
 "delete the last char of tPrinters;" \
 "get tPrinters; return it" \



bool MCScreenDC::listprinters(MCStringRef& r_printers)
{
	MCdefaultstackptr->domess(MCSTR(LIST_PRINTER_SCRIPT));
    MCresult->copyasvalueref((MCValueRef&)r_printers);
	return true;
}



MCPrinter *MCScreenDC::createprinter(void)
{
	return ( new MCPSPrinter );
	
}

////////////////////////////////////////////////////////////////////////////////

bool MCScreenDC::platform_get_display_handle(void *&r_display)
{
	r_display = x11::gdk_x11_display_get_xdisplay(getDisplay());
	
	return true;
}

void *MCScreenDC::GetNativeWindowHandle(Window p_window)
{
	// x11 window handle - dtouint returns the X11 Window id.
	return (void*)dtouint(p_window);
}

////////////////////////////////////////////////////////////////////////////////

// OXT-Beyond: the fonts a script loads ("start using font file") reach
// fontconfig as application fonts of a new configuration, made current. Two
// things kept them from the text a stack lists and draws:
//
//  - loading a font made a fresh configuration with only that one file in
//    it, so each font loaded dropped the ones loaded before it (the IDE loads
//    its code font, its icon fonts and then the user's; only the last stayed);
//  - Pango's font maps (the one the engine lists and measures fonts with,
//    pango_cairo_font_map_get_default, and the one libgraphics draws with)
//    take the configuration that is current when they are first used and
//    keep it (Pango 1.48 and later), so a configuration made current later
//    was never seen: the font was neither in "the fontNames" nor drawn.
//
// Each load or unload now makes the configuration from every font still
// loaded, plus the one being loaded or minus the one being unloaded, and
// hands it to the engine's font map here; libgraphics follows the current
// configuration itself before it draws (lnxtext.cpp).

// pango_fc_font_map_set_config is Pango 1.38's (2015): it is weak linked as
// optional (linux.stubs), so an older Pango keeps the behaviour it had.
typedef void (*pango_fc_font_map_set_configPTR)(PangoFcFontMap *fcfontmap, FcConfig *fcconfig);
extern "C" pango_fc_font_map_set_configPTR pango_fc_font_map_set_config_ptr;

// Issue #639: a loaded font whose family differs only in case from a font
// already there (the IDE's "fontawesome" beside a system "FontAwesome", as
// fonts-font-awesome installs it) crashed the engine with Pango 1.57
// (Ubuntu 26.04) as soon as text in that family was measured. Pango lists
// the families of the fonts with fontconfig, which treats the two names as
// one family and keeps the spelling of the font it met first (the system
// font); then it looks the matched font's own spelling up in that list with
// strcmp, finds nothing, and uses the NULL family it gets
// (pango_fc_font_map_get_face, ensure_faces). Older Pangos let the NULL
// through to a function that refuses it, so nothing crashed there.
//
// So a loaded font takes the spelling the family already has: the spelling
// of the first system font of that family, or of an application font loaded
// before it. fontconfig compares family names without case, so which font a
// name matches is as it was; only the spelling Pango sees changes, and with
// it the family Pango finds.

// The spelling the fonts of p_set before p_limit give the family p_name, or
// nil when none of them has it.
static const FcChar8 *MCLinuxFontFamilySpelling(FcFontSet *p_set, int p_limit, const FcChar8 *p_name)
{
    if (p_set == nil)
        return nil;
    for (int i = 0; i < p_limit && i < p_set -> nfont; i++)
    {
        FcChar8 *t_family;
        for (int j = 0; FcPatternGetString(p_set -> fonts[i], FC_FAMILY, j, &t_family) == FcResultMatch; j++)
            if (FcStrCmpIgnoreCase(t_family, p_name) == 0)
                return t_family;
    }
    return nil;
}

static void MCLinuxFontConfigMatchFamilySpellings(FcConfig *p_config)
{
    FcFontSet *t_system, *t_application;
    t_system = FcConfigGetFonts(p_config, FcSetSystem);
    t_application = FcConfigGetFonts(p_config, FcSetApplication);
    if (t_application == nil)
        return;

    for (int i = 0; i < t_application -> nfont; i++)
    {
        FcPattern *t_font;
        t_font = t_application -> fonts[i];

        // Every family name of the font, in its order, each in the spelling
        // it is to have
        FcChar8 *t_names[32];
        int t_count = 0;
        bool t_changed = false;
        FcChar8 *t_family;
        for (int j = 0; t_count < 32 && FcPatternGetString(t_font, FC_FAMILY, j, &t_family) == FcResultMatch; j++)
        {
            const FcChar8 *t_spelling;
            t_spelling = MCLinuxFontFamilySpelling(t_system, t_system != nil ? t_system -> nfont : 0, t_family);
            if (t_spelling == nil)
                t_spelling = MCLinuxFontFamilySpelling(t_application, i, t_family);
            if (t_spelling == nil || strcmp((const char *)t_spelling, (const char *)t_family) == 0)
                t_spelling = t_family;
            else
                t_changed = true;
            t_names[t_count] = FcStrCopy(t_spelling);
            if (t_names[t_count] == nil)
            {
                t_changed = false;
                break;
            }
            t_count += 1;
        }

        // A font with more names than fit is left as it is
        if (t_changed && FcPatternGetString(t_font, FC_FAMILY, t_count, &t_family) != FcResultMatch)
        {
            FcPatternDel(t_font, FC_FAMILY);
            for (int j = 0; j < t_count; j++)
                FcPatternAddString(t_font, FC_FAMILY, t_names[j]);
        }

        for (int j = 0; j < t_count; j++)
            FcStrFree(t_names[j]);
    }
}

static bool MCLinuxFontConfigLoad(MCStringRef p_adding, MCStringRef p_removing)
{
    if (!FcInit())
        return false;
    
    // fontconfig has no function to remove one application font, so every
    // change starts again from the system fonts.
    FcConfig *t_config;
    t_config = FcInitLoadConfigAndFonts();
    if (t_config == nil)
        return false;
    
    MCStringRef *t_loaded = nil;
    uindex_t t_count = 0;
    if (!MCFontListLoaded(t_count, t_loaded))
        return false;
    MCAutoStringRefArray t_files;
    t_files . Give(t_loaded, t_count);
    
    for (uindex_t i = 0; i < t_files . Count(); i++)
    {
        if (p_removing != nil &&
            MCStringIsEqualTo(t_files[i], p_removing, kMCStringOptionCompareCaseless))
            continue;
        
        // A file that loaded once is taken as it loaded then: one that has
        // gone since cannot stop the others loading.
        MCAutoStringRefAsSysString t_file;
        if (t_file . Lock(t_files[i]))
            FcConfigAppFontAddFile(t_config, (FcChar8*)*t_file);
    }
    
    // The file being loaded must load, or the load fails and the fonts stay
    // as they were.
    if (p_adding != nil)
    {
        MCAutoStringRefAsSysString t_file;
        if (!t_file . Lock(p_adding))
            return false;
        if (FcFalse == FcConfigAppFontAddFile(t_config, (FcChar8*)*t_file))
            return false;
    }

    // Issue #639: no two families that differ only in case
    MCLinuxFontConfigMatchFamilySpellings(t_config);

    if (FcFalse == FcConfigSetCurrent(t_config))
        return false;
    
    if (FcFalse == FcConfigBuildFonts(t_config))
        return false;
    
    // The engine's font map: "the fontNames", and the fonts it measures with.
    // On Linux Pango's cairo font map is always a fontconfig one;
    // pango_fc_font_map_set_config checks it is and clears what it cached.
    if (pango_fc_font_map_set_config_ptr != nil)
    {
        PangoFontMap *t_font_map;
        t_font_map = pango_cairo_font_map_get_default();
        if (t_font_map != nil)
            pango_fc_font_map_set_config_ptr((PangoFcFontMap *)t_font_map, t_config);
    }
    
    return true;
}

// AL-2015-01-20 [[ DynamicFonts ]] Implement font loading on Linux
bool MCScreenDC::loadfont(MCStringRef p_path, bool p_globally, void*& r_loaded_font_handle)
{
    // We can't load fonts globally with fontconfig
    if (p_globally)
        return false;
    
    // MCFontLoad adds the file to the loaded fonts after this succeeds, so it
    // is not among them yet.
    if (!MCLinuxFontConfigLoad(p_path, nil))
        return false;
    
    // We don't actually do anything with the loaded font handle at the moment.
    // It is slightly awkward to create one, so we just set it to nil for now.
    r_loaded_font_handle = nil;
    return true;
}

bool MCScreenDC::unloadfont(MCStringRef p_path, bool p_globally, void *r_loaded_font_handle)
{
    // We can't unload fonts globally with fontconfig
    if (p_globally)
        return false;
    
    // MCFontUnload removes the file from the loaded fonts after this
    // succeeds, so it is still among them: leave it out.
    return MCLinuxFontConfigLoad(nil, p_path);
}
