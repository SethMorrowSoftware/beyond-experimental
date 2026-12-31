/* Copyright (C) 2016 LiveCode Ltd.
 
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


#include "platform.h"

#include "globdefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "filedefs.h"
#include "oxtstring.h"
#include "globals.h"
#include "oxttheme.h"
#include "util.h"
#include "object.h"
#include "stack.h"
#include "font.h"


// Typographic information for Android: https://www.google.com/design/spec/style/typography.html#typography-styles
// Android design cheatsheet: http://petrnohejl.github.io/Android-Cheatsheet-For-Graphic-Designers/
// Android theming values: https://github.com/android/platform_frameworks_base/tree/master/core/res/res/values

bool OXTPlatformGetControlThemePropBool(OXTPlatformControlType, OXTPlatformControlPart, OXTPlatformControlState, OXTPlatformThemeProperty, bool&)
{
    return false;
}

bool OXTPlatformGetControlThemePropInteger(OXTPlatformControlType p_type, OXTPlatformControlPart, OXTPlatformControlState p_state, OXTPlatformThemeProperty p_prop, int& r_int)
{
    // The only integer property currently implemented for Android is text size
    if (p_prop != kOXTPlatformThemePropertyTextSize)
        return false;
    
    // For legacy theming, the font is always 12-point Arial
    if (p_state & kOXTPlatformControlStateCompatibility)
    {
        r_int = 12;
        return true;
    }
    
    // What type of control are we looking at?
    switch (p_type)
    {
        // Text input areas use 14-point Roboto
        case kOXTPlatformControlTypeInputField:
        case kOXTPlatformControlTypeComboBox:
        case kOXTPlatformControlTypeTooltip:
        case kOXTPlatformControlTypeRichText:
            r_int = 14;
            return true;
            
        // Everything else uses 18-point Roboto
        case kOXTPlatformControlTypeMenu:
        case kOXTPlatformControlTypeMenuItem:
        case kOXTPlatformControlTypePopupMenu:
        case kOXTPlatformControlTypeOptionMenu:
        case kOXTPlatformControlTypePulldownMenu:
        case kOXTPlatformControlTypeButton:
        case kOXTPlatformControlTypeCheckbox:
        case kOXTPlatformControlTypeLabel:
        case kOXTPlatformControlTypeRadioButton:
        case kOXTPlatformControlTypeList:
        case kOXTPlatformControlTypeMessageBox:
        case kOXTPlatformControlTypeTabButton:
        case kOXTPlatformControlTypeTabPane:
        default:
            r_int = 18;
            return true;
    }
    
    return false;
}

bool OXTPlatformGetControlThemePropColor(OXTPlatformControlType, OXTPlatformControlPart, OXTPlatformControlState, OXTPlatformThemeProperty, OXTColor&)
{
    return false;
}

bool OXTPlatformGetControlThemePropFont(OXTPlatformControlType p_type, OXTPlatformControlPart p_part, OXTPlatformControlState p_state, OXTPlatformThemeProperty p_prop, OXTFontRef& r_font)
{
    // The only supported font property is the text font
    if (p_prop != kOXTPlatformThemePropertyTextFont)
        return false;
    
    // For legacy theming, the font is always 12-point Arial
    if (p_state & kOXTPlatformControlStateCompatibility)
        return OXTFontCreate(OXTNAME("Arial"), 0, 12, r_font);
    
    // Get the text size for this control type
    int t_text_size;
    if (!OXTPlatformGetControlThemePropInteger(p_type, p_part, p_state, kOXTPlatformThemePropertyTextSize, t_text_size))
        return false;
    
    // The default font is Roboto of the appropriate size
    return OXTFontCreate(OXTNAME("Roboto"), 0, t_text_size, r_font);
}
