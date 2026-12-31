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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "inputstate.h"
#include "oxttheme.h"
#include "object.h"
#include "platform.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// What the theme has to know of an object: which control of the system it looks like, which part
// of one it is, and what state that is in.

OXTPlatformControlType OXTObject::getcontroltype()
{
    return m_theme_type;
}

OXTPlatformControlPart OXTObject::getcontrolsubpart()
{
    return kOXTPlatformControlPartNone;
}

OXTPlatformControlState OXTObject::getcontrolstate()
{
    int t_state = kOXTPlatformControlStateNormal;
    
    if (flags & F_DISABLED)
        t_state |= kOXTPlatformControlStateDisabled;
    
    if (getstack() && OXTInputGetMouseStack() == getstack() && getstack()->getcurcard() == getcard())
    {
        if (OXTInputGetMouseX() <= rect.x && rect.x+rect.width < OXTInputGetMouseX()
            && OXTInputGetMouseY() <= rect.y && rect.y+rect.height < OXTInputGetMouseY())
            t_state |= kOXTPlatformControlStateMouseOver;
        
        if (getstack()->getcurcard()->getmousecontrol() == this)
            t_state |= kOXTPlatformControlStateMouseFocus;
    }
    
    if (getstack() && getstack()->getcurcard() == getcard() && getstack()->state & CS_KFOCUSED)
        t_state |= kOXTPlatformControlStateWindowActive;
    
    // Remain in backwards-compatible mode if requested
    intenum_t t_theme = gettheme();
    if (t_theme == kOXTInterfaceThemeLegacy)
        t_state |= kOXTPlatformControlStateCompatibility;
    
    return OXTPlatformControlState(t_state);
}

bool OXTObject::getthemeselectorsforprop(Properties which, OXTPlatformControlType& r_type, OXTPlatformControlPart& r_part, OXTPlatformControlState& r_state, OXTPlatformThemeProperty& r_prop, OXTPlatformThemePropertyType& r_proptype)
{
    // Get the theming selectors for this object
    OXTPlatformControlType t_type;
    OXTPlatformControlPart t_part;
    OXTPlatformControlState t_state;
    OXTPlatformThemeProperty t_prop;
    OXTPlatformThemePropertyType t_proptype;
    t_type = getcontroltype();
    t_part = getcontrolsubpart();
    t_state = getcontrolstate();
    
    // Transform the LiveCode property into the corresponding theme property
    switch (which)
    {
        case P_FORE_PIXEL:
        case P_FORE_COLOR:
            t_proptype = kOXTPlatformThemePropertyTypeColor;
            t_prop = kOXTPlatformThemePropertyTextColor;
            break;
            
        case P_BACK_PIXEL:
        case P_BACK_COLOR:
            t_proptype = kOXTPlatformThemePropertyTypeColor;
            t_prop = kOXTPlatformThemePropertyBackgroundColor;
            break;
            
        case P_HILITE_PIXEL:
        case P_HILITE_COLOR:
            t_proptype = kOXTPlatformThemePropertyTypeColor;
            t_prop = kOXTPlatformThemePropertyBackgroundColor;
            t_state = OXTPlatformControlState(t_state | kOXTPlatformControlStateSelected);
            break;
            
        case P_FOCUS_COLOR:
        case P_FOCUS_PIXEL:
            t_proptype = kOXTPlatformThemePropertyTypeColor;
            t_prop = kOXTPlatformThemePropertyFocusColor;
            break;
            
        case P_BORDER_COLOR:
        case P_BORDER_PIXEL:
            t_proptype = kOXTPlatformThemePropertyTypeColor;
            t_prop = kOXTPlatformThemePropertyBorderColor;
            break;
            
        case P_SHADOW_COLOR:
        case P_SHADOW_PIXEL:
            t_proptype = kOXTPlatformThemePropertyTypeColor;
            t_prop = kOXTPlatformThemePropertyShadowColor;
            break;
            
        case P_TOP_COLOR:
            t_proptype = kOXTPlatformThemePropertyTypeColor;
            t_prop = kOXTPlatformThemePropertyTopEdgeColor;
            break;
            
        case P_BOTTOM_COLOR:
            t_proptype = kOXTPlatformThemePropertyTypeColor;
            t_prop = kOXTPlatformThemePropertyBottomEdgeColor;
            break;
            
        case P_TEXT_FONT:
            t_proptype = kOXTPlatformThemePropertyTypeFont;
            t_prop = kOXTPlatformThemePropertyTextFont;
            break;
            
        case P_TEXT_SIZE:
            t_proptype = kOXTPlatformThemePropertyTypeInteger;
            t_prop = kOXTPlatformThemePropertyTextSize;
            break;
            
        default:
            // Unsupported property type
            return false;
    }
    
    r_type = t_type;
    r_part = t_part;
    r_state = t_state;
    r_prop = t_prop;
    r_proptype = t_proptype;
    return true;
}

OXTInterfaceTheme OXTObject::gettheme() const
{
    if (m_theme != kOXTInterfaceThemeEmpty)
        return m_theme;
    else if (parent)
        return parent->gettheme();
    else
        return kOXTInterfaceThemeNative;
}

////////////////////////////////////////////////////////////////////////////////
