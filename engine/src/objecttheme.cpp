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
#include "mctheme.h"
#include "object.h"
#include "platform.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// What the theme has to know of an object: which control of the system it looks like, which part
// of one it is, and what state that is in.

MCPlatformControlType MCObject::getcontroltype()
{
    return m_theme_type;
}

MCPlatformControlPart MCObject::getcontrolsubpart()
{
    return kMCPlatformControlPartNone;
}

MCPlatformControlState MCObject::getcontrolstate()
{
    int t_state = kMCPlatformControlStateNormal;
    
    if (flags & F_DISABLED)
        t_state |= kMCPlatformControlStateDisabled;
    
    if (getstack() && MCInputGetMouseStack() == getstack() && getstack()->getcurcard() == getcard())
    {
        if (MCInputGetMouseX() <= rect.x && rect.x+rect.width < MCInputGetMouseX()
            && MCInputGetMouseY() <= rect.y && rect.y+rect.height < MCInputGetMouseY())
            t_state |= kMCPlatformControlStateMouseOver;
        
        if (getstack()->getcurcard()->getmousecontrol() == this)
            t_state |= kMCPlatformControlStateMouseFocus;
    }
    
    if (getstack() && getstack()->getcurcard() == getcard() && getstack()->state & CS_KFOCUSED)
        t_state |= kMCPlatformControlStateWindowActive;
    
    // Remain in backwards-compatible mode if requested
    intenum_t t_theme = gettheme();
    if (t_theme == kMCInterfaceThemeLegacy)
        t_state |= kMCPlatformControlStateCompatibility;
    
    return MCPlatformControlState(t_state);
}

bool MCObject::getthemeselectorsforprop(Properties which, MCPlatformControlType& r_type, MCPlatformControlPart& r_part, MCPlatformControlState& r_state, MCPlatformThemeProperty& r_prop, MCPlatformThemePropertyType& r_proptype)
{
    // Get the theming selectors for this object
    MCPlatformControlType t_type;
    MCPlatformControlPart t_part;
    MCPlatformControlState t_state;
    MCPlatformThemeProperty t_prop;
    MCPlatformThemePropertyType t_proptype;
    t_type = getcontroltype();
    t_part = getcontrolsubpart();
    t_state = getcontrolstate();
    
    // Transform the LiveCode property into the corresponding theme property
    switch (which)
    {
        case P_FORE_PIXEL:
        case P_FORE_COLOR:
            t_proptype = kMCPlatformThemePropertyTypeColor;
            t_prop = kMCPlatformThemePropertyTextColor;
            break;
            
        case P_BACK_PIXEL:
        case P_BACK_COLOR:
            t_proptype = kMCPlatformThemePropertyTypeColor;
            t_prop = kMCPlatformThemePropertyBackgroundColor;
            break;
            
        case P_HILITE_PIXEL:
        case P_HILITE_COLOR:
            t_proptype = kMCPlatformThemePropertyTypeColor;
            t_prop = kMCPlatformThemePropertyBackgroundColor;
            t_state = MCPlatformControlState(t_state | kMCPlatformControlStateSelected);
            break;
            
        case P_FOCUS_COLOR:
        case P_FOCUS_PIXEL:
            t_proptype = kMCPlatformThemePropertyTypeColor;
            t_prop = kMCPlatformThemePropertyFocusColor;
            break;
            
        case P_BORDER_COLOR:
        case P_BORDER_PIXEL:
            t_proptype = kMCPlatformThemePropertyTypeColor;
            t_prop = kMCPlatformThemePropertyBorderColor;
            break;
            
        case P_SHADOW_COLOR:
        case P_SHADOW_PIXEL:
            t_proptype = kMCPlatformThemePropertyTypeColor;
            t_prop = kMCPlatformThemePropertyShadowColor;
            break;
            
        case P_TOP_COLOR:
            t_proptype = kMCPlatformThemePropertyTypeColor;
            t_prop = kMCPlatformThemePropertyTopEdgeColor;
            break;
            
        case P_BOTTOM_COLOR:
            t_proptype = kMCPlatformThemePropertyTypeColor;
            t_prop = kMCPlatformThemePropertyBottomEdgeColor;
            break;
            
        case P_TEXT_FONT:
            t_proptype = kMCPlatformThemePropertyTypeFont;
            t_prop = kMCPlatformThemePropertyTextFont;
            break;
            
        case P_TEXT_SIZE:
            t_proptype = kMCPlatformThemePropertyTypeInteger;
            t_prop = kMCPlatformThemePropertyTextSize;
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

MCInterfaceTheme MCObject::gettheme() const
{
    if (m_theme != kMCInterfaceThemeEmpty)
        return m_theme;
    else if (parent)
        return parent->gettheme();
    else
        return kMCInterfaceThemeNative;
}

////////////////////////////////////////////////////////////////////////////////
