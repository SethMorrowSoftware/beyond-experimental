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
#include "oxtio.h"
#include "sysdefs.h"

#include "object.h"
#include "stack.h"
#include "cdata.h"
#include "objptr.h"
#include "field.h"
#include "object.h"
#include "button.h"
#include "card.h"
#include "exec.h"
#include "util.h"
#include "group.h"
#include "image.h"
#include "tilecache.h"

#include "dispatch.h"
#include "parentscript.h"
#include "stacklst.h"
#include "cardlst.h"
#include "redraw.h"
#include "external.h"

#include "exec-interface.h"

////////////////////////////////////////////////////////////////////////////////

OXTPropertyInfo OXTCard::kProperties[] =
{
	DEFINE_RW_OBJ_CUSTOM_PROPERTY(P_LAYER, InterfaceLayer, OXTCard, Layer)
	DEFINE_RW_OBJ_CUSTOM_PROPERTY(P_NUMBER, InterfaceLayer, OXTCard, Layer)

	DEFINE_RW_OBJ_PROPERTY(P_CANT_DELETE, Bool, OXTCard, CantDelete)
	DEFINE_RW_OBJ_PROPERTY(P_DONT_SEARCH, Bool, OXTCard, DontSearch)
	DEFINE_RW_OBJ_PROPERTY(P_MARKED, Bool, OXTCard, Marked)
	DEFINE_RW_OBJ_PROPERTY(P_SHOW_PICT, Bool, OXTCard, ShowPict)

	DEFINE_RO_OBJ_PROPERTY(P_FORMATTED_LEFT, Int16, OXTCard, FormattedLeft)
	DEFINE_RO_OBJ_PROPERTY(P_FORMATTED_TOP, Int16, OXTCard, FormattedTop)
	DEFINE_RO_OBJ_PROPERTY(P_FORMATTED_HEIGHT, Int16, OXTCard, FormattedHeight)
	DEFINE_RO_OBJ_PROPERTY(P_FORMATTED_WIDTH, Int16, OXTCard, FormattedWidth)
	DEFINE_RO_OBJ_PROPERTY(P_FORMATTED_RECT, Rectangle, OXTCard, FormattedRect)

	DEFINE_RO_OBJ_PROPERTY(P_BACKGROUND_NAMES, String, OXTCard, BackgroundNames)
	DEFINE_RO_OBJ_PROPERTY(P_BACKGROUND_IDS, String, OXTCard, BackgroundIds)
	DEFINE_RO_OBJ_PROPERTY(P_SHARED_GROUP_NAMES, String, OXTCard, SharedGroupNames)
	DEFINE_RO_OBJ_PROPERTY(P_SHARED_GROUP_IDS, String, OXTCard, SharedGroupIds)
	DEFINE_RO_OBJ_PROPERTY(P_GROUP_IDS, String, OXTCard, GroupIds)
	DEFINE_RO_OBJ_PROPERTY(P_GROUP_NAMES, String, OXTCard, GroupNames)
    // MERG-2015-05-01: [[ ChildControlProps ]] Add ability to list both
    //   immediate and all descendent controls of a card.
    DEFINE_RO_OBJ_PART_PROPERTY(P_CONTROL_IDS, String, OXTCard, ControlIds)
	DEFINE_RO_OBJ_PART_PROPERTY(P_CONTROL_NAMES, String, OXTCard, ControlNames)
    DEFINE_RO_OBJ_PROPERTY(P_CHILD_CONTROL_IDS, String, OXTCard, ChildControlIds)
	DEFINE_RO_OBJ_PROPERTY(P_CHILD_CONTROL_NAMES, String, OXTCard, ChildControlNames)
	DEFINE_RO_OBJ_PROPERTY(P_DEFAULT_BUTTON, OptionalString, OXTCard, DefaultButton)

	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_VISIBLE)
	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_INVISIBLE)
	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_ENABLED)
	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_DISABLED)
	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_TRAVERSAL_ON)
	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_SHADOW)
	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_LOCK_LOCATION)
	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_TOOL_TIP)
	// MW-2012-03-13: [[ UnicodeToolTip ]] Cards don't have tooltips.
	DEFINE_UNAVAILABLE_OBJ_PROPERTY(P_UNICODE_TOOL_TIP)

	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_RECTANGLE, Rectangle, OXTObject, Rectangle)
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_RECTANGLE, Rectangle, OXTObject, Rectangle)

	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_WIDTH, UInt16, OXTObject, Width)
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_WIDTH, UInt16, OXTObject, Width)
	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_HEIGHT, UInt16, OXTObject, Height)
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_HEIGHT, UInt16, OXTObject, Height)

	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_LEFT, Int16, OXTObject, Left)
	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_RIGHT, Int16, OXTObject, Right)
	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_BOTTOM, Int16, OXTObject, Bottom)
	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_TOP, Int16, OXTObject, Top)

	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_TOP_LEFT, Point, OXTObject, TopLeft)
	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_TOP_RIGHT, Point, OXTObject, TopRight)	
	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_BOTTOM_LEFT, Point, OXTObject, BottomLeft)
	DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(P_BOTTOM_RIGHT, Point, OXTObject, BottomRight)

	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_LEFT, Int16, OXTObject, Left)
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_RIGHT, Int16, OXTObject, Right)
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_BOTTOM, Int16, OXTObject, Bottom)
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_TOP, Int16, OXTObject, Top)

	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_TOP_LEFT, Point, OXTObject, TopLeft)
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_TOP_RIGHT, Point, OXTObject, TopRight)	
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_BOTTOM_LEFT, Point, OXTObject, BottomLeft)
	DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(P_BOTTOM_RIGHT, Point, OXTObject, BottomRight)
};

OXTObjectPropertyTable OXTCard::kPropertyTable =
{
	&OXTObject::kPropertyTable,
	sizeof(kProperties) / sizeof(kProperties[0]),
	&kProperties[0],
	nil,
};

////////////////////////////////////////////////////////////////////////////////

void OXTCard::GetLayer(OXTExecContext &ctxt, OXTInterfaceLayer &r_layer)
{
	uint16_t t_num;
	getstack()->count(CT_CARD, CT_UNDEFINED, this, t_num);
	
	r_layer.layer = t_num;
}

void OXTCard::SetLayer(OXTExecContext &ctxt, const OXTInterfaceLayer &p_layer)
{
	if (parent)
		getstack()->renumber(this, p_layer.layer);
}

void OXTCard::GetCantDelete(OXTExecContext& ctxt, bool& r_setting)
{
	r_setting = getflag(F_C_CANT_DELETE);
}

void OXTCard::SetCantDelete(OXTExecContext& ctxt, bool setting)
{
	changeflag(setting, F_C_CANT_DELETE);
}

void OXTCard::GetDontSearch(OXTExecContext& ctxt, bool& r_setting)
{
	r_setting = getflag(F_C_DONT_SEARCH);
}

void OXTCard::SetDontSearch(OXTExecContext& ctxt, bool setting)
{
	changeflag(setting, F_C_DONT_SEARCH);
}

void OXTCard::GetMarked(OXTExecContext& ctxt, bool& r_setting)
{
	r_setting = getflag(F_MARKED);
}

void OXTCard::SetMarked(OXTExecContext& ctxt, bool setting)
{
	changeflag(setting, F_MARKED);
}

void OXTCard::GetShowPict(OXTExecContext& ctxt, bool& r_value)
{
	r_value = true;
}

void OXTCard::SetShowPict(OXTExecContext& ctxt, bool value)
{
	// NO OP
}

void OXTCard::GetPropList(OXTExecContext& ctxt, Properties which, uint32_t part_id, OXTStringRef& r_props)
{
	clean();

	OXTAutoListRef t_prop_list;

	bool t_success;
	t_success = true;

	if (t_success)
		t_success = OXTListCreateMutable('\n', &t_prop_list);

	if (t_success && objptrs != nil)
	{
		bool t_want_background;
		t_want_background = which == P_BACKGROUND_NAMES || which == P_BACKGROUND_IDS;
		
		bool t_want_shared;
		t_want_shared = which == P_SHARED_GROUP_NAMES || which == P_SHARED_GROUP_IDS;

        bool t_controls;
        t_controls = which == P_CHILD_CONTROL_NAMES ||  which == P_CHILD_CONTROL_IDS || which == P_CONTROL_NAMES || which == P_CONTROL_IDS;
        
		OXTObjptr *optr = objptrs;
		
        do
		{
            OXTObject *t_object;
            t_object = optr -> getref();
            
            optr = optr -> next();
            
            if (t_object->gettype() == CT_GROUP)
            {
                if (t_want_background && !static_cast<OXTGroup *>(t_object)  -> isbackground())
                    continue;
                
                if (t_want_shared && !static_cast<OXTGroup *>(t_object) -> isshared())
                    continue;
            }
            else if (!t_controls)
                continue;
            

			OXTAutoStringRef t_property;

			if (which == P_BACKGROUND_NAMES || which == P_SHARED_GROUP_NAMES || which == P_GROUP_NAMES ||
                which == P_CONTROL_NAMES || which == P_CHILD_CONTROL_NAMES)
			{
				t_object -> GetShortName(ctxt, &t_property);
				t_success = !ctxt . HasError();
			}
			else
			{
				uint32_t t_id;
				t_object -> GetId(ctxt, t_id);
				t_success = OXTStringFormat(&t_property, "%d", t_id);
			}

			if (t_success)
				t_success = OXTListAppend(*t_prop_list, *t_property);
            
            if (t_success && t_object->gettype() == CT_GROUP && (which == P_CONTROL_IDS || which == P_CONTROL_NAMES))
            {
                OXTAutoStringRef t_group_props;
                if (which ==  P_CONTROL_IDS)
                    static_cast<OXTGroup *>(t_object) -> GetControlIds(ctxt, part_id, &t_group_props);
                else
                    static_cast<OXTGroup *>(t_object) -> GetControlNames(ctxt, part_id, &t_group_props);
                
                // MERG-2013-11-03: [[ ChildControlProps ]] Handle empty groups
                if (!OXTStringIsEmpty(*t_group_props))
                    t_success = OXTListAppend(*t_prop_list , *t_group_props);
            }

		}
		while (t_success && optr != objptrs);

		if (!opened)
			clear();
	}

	if (t_success)
		t_success = OXTListCopyAsString(*t_prop_list, r_props);

	if (t_success)
		return;

	ctxt . Throw();
}

void OXTCard::GetBackgroundNames(OXTExecContext& ctxt, OXTStringRef& r_names)
{
	GetPropList(ctxt, P_BACKGROUND_NAMES, 0, r_names);
}

void OXTCard::GetBackgroundIds(OXTExecContext& ctxt, OXTStringRef& r_ids)
{
	GetPropList(ctxt, P_BACKGROUND_IDS, 0, r_ids);
}

void OXTCard::GetSharedGroupNames(OXTExecContext& ctxt, OXTStringRef& r_names)
{
	GetPropList(ctxt, P_SHARED_GROUP_NAMES, 0, r_names);
}

void OXTCard::GetSharedGroupIds(OXTExecContext& ctxt, OXTStringRef& r_ids)
{
	GetPropList(ctxt, P_SHARED_GROUP_IDS, 0, r_ids);
}

void OXTCard::GetGroupNames(OXTExecContext& ctxt, OXTStringRef& r_names)
{
	GetPropList(ctxt, P_GROUP_NAMES, 0, r_names);
}

void OXTCard::GetGroupIds(OXTExecContext& ctxt, OXTStringRef& r_ids)
{
	GetPropList(ctxt, P_GROUP_IDS, 0, r_ids);
}

void OXTCard::GetControlNames(OXTExecContext& ctxt, uint32_t part_id, OXTStringRef& r_names)
{
    GetPropList(ctxt, P_CONTROL_NAMES, part_id, r_names);
}

void OXTCard::GetControlIds(OXTExecContext& ctxt, uint32_t part_id, OXTStringRef& r_ids)
{
    GetPropList(ctxt, P_CONTROL_IDS, part_id, r_ids);
}

void OXTCard::GetChildControlNames(OXTExecContext& ctxt, OXTStringRef& r_names)
{
    GetPropList(ctxt, P_CHILD_CONTROL_NAMES, 0, r_names);
}

void OXTCard::GetChildControlIds(OXTExecContext& ctxt, OXTStringRef& r_ids)
{
    GetPropList(ctxt, P_CHILD_CONTROL_IDS, 0, r_ids);
}

void OXTCard::GetFormattedLeft(OXTExecContext& ctxt, integer_t& r_value)
{
	OXTRectangle minrect = computecrect();
	r_value = minrect . x;
}

void OXTCard::GetFormattedTop(OXTExecContext& ctxt, integer_t& r_value)
{
	OXTRectangle minrect = computecrect();
	r_value = minrect . y;
}

void OXTCard::GetFormattedHeight(OXTExecContext& ctxt, integer_t& r_value)
{
	OXTRectangle minrect = computecrect();
	r_value = minrect . height;
}

void OXTCard::GetFormattedWidth(OXTExecContext& ctxt, integer_t& r_value)
{
	OXTRectangle minrect = computecrect();
	r_value = minrect . width;
}

void OXTCard::GetFormattedRect(OXTExecContext& ctxt, OXTRectangle& r_rect)
{
	r_rect = computecrect();
}

void OXTCard::GetDefaultButton(OXTExecContext& ctxt, OXTStringRef& r_button)
{
	if (defbutton == nil && odefbutton == nil)
		return;
	else
		if (defbutton != nil)
			defbutton -> GetLongId(ctxt, 0, r_button);
		else
			odefbutton -> GetLongId(ctxt, 0, r_button);
}

void OXTCard::SetForePixel(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetForePixel(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetBackPixel(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetBackPixel(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetHilitePixel(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetHilitePixel(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetBorderPixel(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetBorderPixel(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetTopPixel(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetTopPixel(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetBottomPixel(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetBottomPixel(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetShadowPixel(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetShadowPixel(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetFocusPixel(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetFocusPixel(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetForeColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& r_color)
{
    OXTObject::SetForeColor(ctxt, r_color);
    getstack() -> dirtyall();
}

void OXTCard::SetBackColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& r_color)
{
    OXTObject::SetBackColor(ctxt, r_color);
    getstack() -> dirtyall();
}

void OXTCard::SetHiliteColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& r_color)
{
    OXTObject::SetHiliteColor(ctxt, r_color);
    getstack() -> dirtyall();
}

void OXTCard::SetBorderColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& r_color)
{
    OXTObject::SetBorderColor(ctxt, r_color);
    getstack() -> dirtyall();
}

void OXTCard::SetTopColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& r_color)
{
    OXTObject::SetTopColor(ctxt, r_color);
    getstack() -> dirtyall();
}

void OXTCard::SetBottomColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& r_color)
{
    OXTObject::SetBottomColor(ctxt, r_color);
    getstack() -> dirtyall();
}

void OXTCard::SetShadowColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& r_color)
{
    OXTObject::SetShadowColor(ctxt, r_color);
    getstack() -> dirtyall();
}

void OXTCard::SetFocusColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& r_color)
{
    OXTObject::SetFocusColor(ctxt, r_color);
    getstack() -> dirtyall();
}

void OXTCard::SetForePattern(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetForePattern(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetBackPattern(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetBackPattern(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetHilitePattern(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetHilitePattern(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetBorderPattern(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetBorderPattern(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetTopPattern(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetTopPattern(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetBottomPattern(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetBottomPattern(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetShadowPattern(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetShadowPattern(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetFocusPattern(OXTExecContext& ctxt, uinteger_t* pixel)
{
    OXTObject::SetFocusPattern(ctxt, pixel);
    getstack() -> dirtyall();
}

void OXTCard::SetTextHeight(OXTExecContext& ctxt, uinteger_t* height)
{
    OXTObject::SetTextHeight(ctxt, height);
    getstack() -> dirtyall();
}

void OXTCard::SetTextFont(OXTExecContext& ctxt, OXTStringRef font)
{
    OXTObject::SetTextFont(ctxt, font);
    if (!ctxt . HasError())
       getstack() -> dirtyall();     
}

void OXTCard::SetTextSize(OXTExecContext& ctxt, uinteger_t* size)
{
    OXTObject::SetTextSize(ctxt, size);
    getstack() -> dirtyall();
}

void OXTCard::SetTextStyle(OXTExecContext& ctxt, const OXTInterfaceTextStyle& p_style)
{
    OXTObject::SetTextStyle(ctxt, p_style);
    getstack() -> dirtyall();
}

void OXTCard::SetTheme(OXTExecContext& ctxt, intenum_t p_theme)
{
    OXTObject::SetTheme(ctxt, p_theme);
    getstack() -> dirtyall();
}

// OXT-Beyond: the card's border is drawn with the card, and OXTObject's
// setters redraw controls only, so a card whose showBorder, borderWidth or
// threeD changed kept its old border on the screen until something else
// redrew it (rc.6.4: a border of 20 that did not show, and a 3D
// border that stayed after threeD was turned off). The card redraws, as
// for its colours above.
void OXTCard::SetShowBorder(OXTExecContext& ctxt, bool setting)
{
    OXTObject::SetShowBorder(ctxt, setting);
    getstack() -> dirtyall();
}

void OXTCard::SetBorderWidth(OXTExecContext& ctxt, uinteger_t width)
{
    OXTObject::SetBorderWidth(ctxt, width);
    getstack() -> dirtyall();
}

void OXTCard::Set3D(OXTExecContext& ctxt, bool setting)
{
    OXTObject::Set3D(ctxt, setting);
    getstack() -> dirtyall();
}
