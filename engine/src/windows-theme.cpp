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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */


#include "prefix.h"
#include "platform.h"

#include "globdefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "filedefs.h"
#include "oxtstring.h"
#include "globals.h"
#include "startup.h"
#include "oxttheme.h"
#include "util.h"
#include "object.h"
#include "stack.h"
#include "font.h"

#ifndef _SERVER
#include "w32dc.h"
#endif

static bool logfont_for_control(OXTPlatformControlType p_type, LOGFONTW& r_lf)
{
#ifndef _SERVER
    // OXT-Beyond: in no-UI mode (-ui) OXTscreen is a plain OXTUIDC (X_open),
    // not an OXTScreenDC, so there are no non-client metrics to read: the
    // cast read past the end of the object, and crashed the 32-bit engine
    // when that was the end of the heap's memory. The callers then use the
    // default UI font and size.
    if (!OXTStartupHasUI())
        return false;

    // Get the font used for the non-client areas of Windows. This font
    // gets used throughout the Windows UI.
    const NONCLIENTMETRICSW& t_ncm = ((OXTScreenDC *)OXTscreen)->getnonclientmetrics();
    if (t_ncm.cbSize != 0)
    {
        // Which LOGFONT structure contains the info for this control?
        const LOGFONTW* lf = NULL;
        switch (p_type)
        {
            case kOXTPlatformControlTypeTooltip:
                lf = &t_ncm.lfStatusFont;
                break;
                
            case kOXTPlatformControlTypeMenu:
            case kOXTPlatformControlTypeMenuItem:
            case kOXTPlatformControlTypeOptionMenu:
            case kOXTPlatformControlTypePulldownMenu:
            case kOXTPlatformControlTypePopupMenu:
                lf = &t_ncm.lfMenuFont;
                break;
                
            default:
                lf = &t_ncm.lfMessageFont;
                break;
        }
        
        if (lf != NULL)
        {
            // Return the LOGFONT structure
            memcpy(&r_lf, lf, sizeof(LOGFONTW));
            return true;
        }
    }
    
    return false;
#else
	return false;
#endif
}

bool OXTPlatformGetControlThemePropBool(OXTPlatformControlType, OXTPlatformControlPart, OXTPlatformControlState, OXTPlatformThemeProperty, bool&)
{
    return false;
}

// Density used by default for the Win32 UI
#define NORMAL_DENSITY  96

bool OXTPlatformGetControlThemePropInteger(OXTPlatformControlType p_type, OXTPlatformControlPart p_part, OXTPlatformControlState p_state, OXTPlatformThemeProperty p_prop, int& r_int)
{
    bool t_found;
    t_found = false;
    
    switch (p_prop)
    {
        case kOXTPlatformThemePropertyTextSize:
        {
            // Find the LOGFONT structure for the requested control type
            t_found = true;
            LOGFONTW lf;
            if (!(p_state & kOXTPlatformControlStateCompatibility) && logfont_for_control(p_type, lf))
            {
                // Scale compared to the "normal" windows scale
				uint32_t t_x_dpi, t_y_dpi;

#ifndef _SERVER
				t_x_dpi = ((OXTScreenDC *)OXTscreen)->getscreenxdpi();
				t_y_dpi = ((OXTScreenDC *)OXTscreen)->getscreenydpi();
#else
				t_x_dpi = t_y_dpi = NORMAL_DENSITY;
#endif

				// Get the size from the LOGFONT structure
                r_int = OXTGFloat(-lf.lfHeight) / (OXTGFloat(OXTMax(t_x_dpi, t_y_dpi)) / NORMAL_DENSITY);
            }
            else
            {
                // The default text size depends on the Windows version
                r_int = OXTOSVersionGetCurrent() >= OXTOSVersionMake(6,0,0) ? 12 : 11;
            }
            break;
        }
    }
    
    return t_found;
}

bool OXTPlatformGetControlThemePropColor(OXTPlatformControlType p_type, OXTPlatformControlPart p_part, OXTPlatformControlState p_state, OXTPlatformThemeProperty p_prop, OXTColor& r_color)
{
    bool t_found;
    t_found = false;
    
    int t_color;
    
    //-- tperry 8th November 2025: Check if we're in dark mode
    bool t_is_dark = false;
#ifndef _SERVER
    OXTSystemAppearance t_appearance;
    OXTscreen->getsystemappearance(t_appearance);
    t_is_dark = (t_appearance == kOXTSystemAppearanceDark);
#endif
    
    switch (p_prop)
    {
        case kOXTPlatformThemePropertyTextColor:
        {
            t_found = true;
            if (p_state & kOXTPlatformControlStateDisabled)
            {
                t_color = COLOR_GRAYTEXT;
            }
            else if (p_state & kOXTPlatformControlStateSelected)
            {
                t_color = COLOR_HIGHLIGHTTEXT;
            }
            else
            {
                switch (p_type)
                {
                    case kOXTPlatformControlTypeMenu:
                    case kOXTPlatformControlTypeMenuItem:
                    case kOXTPlatformControlTypeOptionMenu:
                    case kOXTPlatformControlTypePulldownMenu:
                    case kOXTPlatformControlTypePopupMenu:
                    case kOXTPlatformControlTypeComboBox:
                        //-- tperry 8th November 2025: White text for menus in dark mode
                        if (t_is_dark)
                        {
                            r_color.red = r_color.green = r_color.blue = 0xFFFF;
                            return true;
                        }
                        t_color = COLOR_MENUTEXT;
                        break;
                        
                    case kOXTPlatformControlTypeButton:
                        //-- tperry 11th November 2025: White text for buttons in dark mode
                        if (t_is_dark)
                        {
                            r_color.red = r_color.green = r_color.blue = 0xFFFF;
                            return true;
                        }
                        t_color = COLOR_BTNTEXT;
                        break;
                        
                    default:
                        //-- tperry 8th November 2025: Return white text in dark mode
                        if (t_is_dark)
                        {
                            // Dark mode: white text
                            r_color.red = r_color.green = r_color.blue = 0xFFFF;
                            return true;
                        }
                        t_color = COLOR_WINDOWTEXT;
                        break;
                }
            }
            
            break;
        }
            
        case kOXTPlatformThemePropertyBackgroundColor:
        {
            t_found = true;
            if (p_state & kOXTPlatformControlStateSelected)
            {
                switch (p_type)
                {
                    case kOXTPlatformControlTypeMenu:
                    case kOXTPlatformControlTypeMenuItem:
                    case kOXTPlatformControlTypeOptionMenu:
                    case kOXTPlatformControlTypePulldownMenu:
                    case kOXTPlatformControlTypeComboBox:
                        t_color = COLOR_MENUHILIGHT;
                        break;
                        
                    default:
                        t_color = COLOR_HIGHLIGHT;
                        break;
                }
            }
            else
            {
                switch (p_type)
                {
                    case kOXTPlatformControlTypeInputField:
                    case kOXTPlatformControlTypeList:
                    case kOXTPlatformControlTypeComboBox:
                    case kOXTPlatformControlTypeOptionMenu:
                    case kOXTPlatformControlTypePulldownMenu:
                    case kOXTPlatformControlTypePopupMenu:
                        //-- tperry 8th November 2025: Respect dark mode for opaque fields and menus
                        if (t_is_dark)
                        {
                            // Dark mode: dark background for opaque fields
                            r_color.red = r_color.green = r_color.blue = 0x2020;
                            return true;
                        }
                        else
                        {
                            // Light mode: white background
                            r_color.red = r_color.green = r_color.blue = 65535;
                            return true;
                        }
                        
                    case kOXTPlatformControlTypeMenuItem:
                        t_color = COLOR_MENU;
                        break;
                        
                    case kOXTPlatformControlTypeButton:
                        //-- tperry 11th November 2025: Button background for dark mode
                        if (t_is_dark)
                        {
                            // Dark mode: RGB(32,32,32)
                            r_color.red = r_color.green = r_color.blue = 0x2020;
                            return true;
                        }
                        else
                        {
                            // Light mode: RGB(240,240,240)
                            r_color.red = r_color.green = r_color.blue = 0xF0F0;
                            return true;
                        }
                        
                    case kOXTPlatformControlTypeWindow:
                        // Use the control colour instead of the window colour
                        //t_color = COLOR_WINDOW;
                        //break;
                        
                    default:
                        //-- tperry 8th November 2025: Return dark/light mode colors
                        if (t_is_dark)
                        {
                            // Dark mode: RGB(32,32,32)
                            r_color.red = r_color.green = r_color.blue = 0x2020;
                            return true;
                        }
                        else
                        {
                            // Light mode: RGB(240,240,240)
                            r_color.red = r_color.green = r_color.blue = 0xF0F0;
                            return true;
                        }
                        break;
                }
            }
            
            break;
        }
            
        case kOXTPlatformThemePropertyShadowColor:
            break;
            
        case kOXTPlatformThemePropertyBorderColor:
            break;
            
        case kOXTPlatformThemePropertyFocusColor:
            break;
            
        case kOXTPlatformThemePropertyTopEdgeColor:
        case kOXTPlatformThemePropertyLeftEdgeColor:
            t_found = true;
            t_color = COLOR_3DHILIGHT;
            break;
            
        case kOXTPlatformThemePropertyBottomEdgeColor:
        case kOXTPlatformThemePropertyRightEdgeColor:
            t_found = true;
            t_color = COLOR_3DSHADOW;
            break;
    }
    
    if (t_found)
    {
        // Colour << 8 + Colour == Colour*257
        DWORD t_colorref;
        t_colorref = GetSysColor(t_color);
        r_color.red = 257*GetRValue(t_colorref);
        r_color.green = 257*GetGValue(t_colorref);
        r_color.blue = 257*GetBValue(t_colorref);
    }
    
    return t_found;
}

bool OXTPlatformGetControlThemePropFont(OXTPlatformControlType p_type, OXTPlatformControlPart p_part, OXTPlatformControlState p_state, OXTPlatformThemeProperty p_prop, OXTFontRef& r_font)
{
    switch (p_prop)
    {
        case kOXTPlatformThemePropertyTextFont:
        {
            // Note that we only look up the font outside of compatibility mode
            LOGFONTW lf;
            if (!(p_state & kOXTPlatformControlStateCompatibility) && logfont_for_control(p_type, lf))
            {
                // Get the size of the font we should be using
				int t_fontsize;
				OXTPlatformGetControlThemePropInteger(p_type, p_part, p_state, kOXTPlatformThemePropertyTextSize, t_fontsize);
				
				// Get the font name and size from the LOGFONT structure and
                // create a font from it.
                OXTAutoStringRef t_font_name_string;
                OXTNewAutoNameRef t_font_name;
                if (OXTStringCreateWithWString(lf.lfFaceName, &t_font_name_string)
                    && OXTNameCreate(*t_font_name_string, &t_font_name))
                    return OXTFontCreate(*t_font_name, 0, t_fontsize, r_font);
            }
            else
            {
                int t_fontsize;
                OXTPlatformGetControlThemePropInteger(p_type, p_part, p_state, kOXTPlatformThemePropertyTextSize, t_fontsize);
                if (OXTOSVersionGetCurrent() >= OXTOSVersionMake(6,0,0))
                {
                    // Return the Vista+ UI font
                    return OXTFontCreate(OXTNAME("Segoe UI"), 0, t_fontsize, r_font);
                }
                else
                {
                    // Return the Windows XP UI font
                    return OXTFontCreate(OXTNAME("Tahoma"), 0, t_fontsize, r_font);
                }
                
            }
            break;
        }
    }
    
    return false;
}
