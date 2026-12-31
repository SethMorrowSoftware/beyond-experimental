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
#include "oxtstring.h"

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
#include "redraw.h"
#include "scrolbar.h"
#include "oxttheme.h"

#include "exec-interface.h"

////////////////////////////////////////////////////////////////////////////////

OXTPropertyInfo OXTScrollbar::kProperties[] =
{
	DEFINE_RW_OBJ_ENUM_PROPERTY(P_STYLE, InterfaceScrollbarStyle, OXTScrollbar, Style)
	DEFINE_RW_OBJ_PROPERTY(P_THUMB_SIZE, Double, OXTScrollbar, ThumbSize)
	DEFINE_RW_OBJ_PROPERTY(P_THUMB_POS, Double, OXTScrollbar, ThumbPos)
	DEFINE_RW_OBJ_PROPERTY(P_LINE_INC, Double, OXTScrollbar, LineInc)
	DEFINE_RW_OBJ_PROPERTY(P_PAGE_INC, Double, OXTScrollbar, PageInc)
	DEFINE_RO_OBJ_ENUM_PROPERTY(P_ORIENTATION, InterfaceScrollbarOrientation, OXTScrollbar, Orientation)
	DEFINE_RW_OBJ_PROPERTY(P_NUMBER_FORMAT, String, OXTScrollbar, NumberFormat)
	DEFINE_RW_OBJ_PROPERTY(P_START_VALUE, String, OXTScrollbar, StartValue)
	DEFINE_RW_OBJ_PROPERTY(P_END_VALUE, String, OXTScrollbar, EndValue)
	DEFINE_RW_OBJ_PROPERTY(P_SHOW_VALUE, Bool, OXTScrollbar, ShowValue)
};

OXTObjectPropertyTable OXTScrollbar::kPropertyTable =
{
	&OXTControl::kPropertyTable,
	sizeof(kProperties) / sizeof(kProperties[0]),
	&kProperties[0],
	nil,
};

////////////////////////////////////////////////////////////////////////////////

enum OXTInterfaceScrollbarStyle
{
	kOXTScrollbarStyleScrollbar,
	kOXTScrollbarStyleScale,
	kOXTScrollbarStyleProgress,
};

static OXTExecEnumTypeElementInfo _kOXTInterfaceScrollbarStyleElementInfo[] =
{	
	{ OXTscrollbarstring, kOXTScrollbarStyleScrollbar, false },
	{ OXTscalestring, kOXTScrollbarStyleScale, false },
	{ OXTprogressstring, kOXTScrollbarStyleProgress, false },
};

static OXTExecEnumTypeInfo _kOXTInterfaceScrollbarStyleTypeInfo =
{
	"Interface.ScrollbarStyle",
	sizeof(_kOXTInterfaceScrollbarStyleElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
	_kOXTInterfaceScrollbarStyleElementInfo
};

//////////

static OXTExecEnumTypeElementInfo _kOXTInterfaceScrollbarOrientationElementInfo[] =
{	
	{ "vertical", F_VERTICAL, false },
	{ "horizontal", F_HORIZONTAL, false },
};

static OXTExecEnumTypeInfo _kOXTInterfaceScrollbarOrientationTypeInfo =
{
	"Interface.ScrollbarOrientation",
	sizeof(_kOXTInterfaceScrollbarOrientationElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
	_kOXTInterfaceScrollbarOrientationElementInfo
};

//////////

OXTExecEnumTypeInfo *kOXTInterfaceScrollbarStyleTypeInfo = &_kOXTInterfaceScrollbarStyleTypeInfo;
OXTExecEnumTypeInfo *kOXTInterfaceScrollbarOrientationTypeInfo = &_kOXTInterfaceScrollbarOrientationTypeInfo;

////////////////////////////////////////////////////////////////////////////////

void OXTScrollbar::Redraw(bool dirty)
{
	flags |= F_SAVE_ATTS;

	if (!opened || !dirty)
		return;

	compute_barsize();
	// MW-2011-08-18: [[ Layers ]] Invalidate the whole object.
	redrawall();
}

////////////////////////////////////////////////////////////////////////////////

void OXTScrollbar::GetStyle(OXTExecContext& ctxt, intenum_t& r_style)
{
	if (flags & F_SCALE)
		r_style = kOXTScrollbarStyleScale;
	else if (flags & F_PROGRESS)
		r_style = kOXTScrollbarStyleProgress;
	else
		r_style = kOXTScrollbarStyleScrollbar;
}

void OXTScrollbar::SetStyle(OXTExecContext& ctxt, intenum_t p_style)
{
	flags &= ~F_SB_STYLE;

	if (p_style == kOXTScrollbarStyleScale)
		flags |= F_SCALE;
	else if (p_style == kOXTScrollbarStyleProgress)
			flags |= F_PROGRESS;

	if (!(flags & F_SCALE))
		flags &= ~F_SHOW_VALUE;

	// OXT-Beyond: the number that a scale shows is written in the font of
	//   scales, which can be a smaller one. A scrollbar that had become a scale
	//   wrote it in the font of scrollbars until its card was opened again.
	if (opened)
		recomputefonts(parent ? parent -> getfontref() : nil);

	Redraw();
}

void OXTScrollbar::GetThumbSize(OXTExecContext& ctxt, double& r_size)
{
	r_size = thumbsize;
}

void OXTScrollbar::SetThumbSize(OXTExecContext& ctxt, double p_size)
{
	if (p_size != thumbsize)
	{
		thumbsize = p_size;
		update(thumbpos, OXTM_scrollbar_drag);
		pageinc = thumbsize;
		lineinc = thumbsize / 16.0;
	}

	Redraw();
}

void OXTScrollbar::GetThumbPos(OXTExecContext& ctxt, double& r_pos)
{
    // AL-2014-07-22: [[ Bug 12843 ]] Round thumbpos according to scrollbar number format
    OXTAutoStringRef t_formatted_thumbpos;
    if (OXTU_r8tos(thumbpos, nffw, nftrailing, nfforce, &t_formatted_thumbpos) &&
        OXTTypeConvertStringToReal(*t_formatted_thumbpos, r_pos))
        return;
    
    ctxt . Throw();
}

void OXTScrollbar::SetThumbPos(OXTExecContext& ctxt, double p_pos)
{
	update(p_pos, OXTM_scrollbar_drag);
	Redraw();
}

void OXTScrollbar::GetLineInc(OXTExecContext& ctxt, double& r_inc)
{
	r_inc = lineinc;
}

void OXTScrollbar::SetLineInc(OXTExecContext& ctxt, double p_inc)
{
	lineinc = p_inc;
	if (startvalue < endvalue)
		lineinc = fabs(lineinc);
	else
		lineinc = -fabs(lineinc);
	Redraw();
}

void OXTScrollbar::GetPageInc(OXTExecContext& ctxt, double& r_inc)
{
	r_inc = pageinc;
}

void OXTScrollbar::SetPageInc(OXTExecContext& ctxt, double p_inc)
{
	pageinc = p_inc;
	if (startvalue < endvalue)
		pageinc = fabs(pageinc);
	else
		pageinc = -fabs(pageinc);
	Redraw();
}

void OXTScrollbar::GetOrientation(OXTExecContext& ctxt, intenum_t& r_style)
{
	r_style = getstyleint(flags);
}

void OXTScrollbar::GetNumberFormat(OXTExecContext& ctxt, OXTStringRef& r_format)
{
	if (OXTU_getnumberformat(nffw, nftrailing, nfforce, r_format))
		return;

	ctxt . Throw();
}

void OXTScrollbar::SetNumberFormat(OXTExecContext& ctxt, OXTStringRef p_format)
{
	bool t_dirty = false;
	uint2 fw, trailing, force;
	OXTU_setnumberformat(p_format, fw, trailing, force);
	if (nffw != fw || nftrailing != trailing || nfforce != force)
	{
		flags |= F_HAS_VALUES;
		nffw = fw;
		nftrailing = trailing;
		nfforce = force;
		t_dirty = true;
	}

	Redraw(t_dirty);
}


void OXTScrollbar::GetStartValue(OXTExecContext& ctxt, OXTStringRef& r_value)
{
	// MW-2013-08-27: [[ UnicodifyScrollbar ]] Simply return the instance var.
	r_value = OXTValueRetain(startstring);
}

void OXTScrollbar::SetStartValue(OXTExecContext& ctxt, OXTStringRef p_value)
{
	// MW-2013-08-27: [[ UnicodifyScrollbar ]] Update to use OXTStringRef startstring.
	if (OXTStringIsEmpty(p_value))
	{
		reset();
		return;
	}

	if (!OXTTypeConvertStringToReal(p_value, startvalue))
	{
		ctxt . LegacyThrow(EE_OBJECT_NAN);
		return;
	}
	
	if (startvalue == 0.0 && endvalue == 65535.0)
		reset();
	else
	{
		flags |= F_HAS_VALUES;
		OXTValueAssign(startstring, p_value);
	}
	update(thumbpos, OXTM_scrollbar_drag);
	Redraw();
}

void OXTScrollbar::GetEndValue(OXTExecContext& ctxt, OXTStringRef& r_value)
{
	// MW-2013-08-27: [[ UnicodifyScrollbar ]] Simply return the instance var.
	r_value = OXTValueRetain(endstring);
}

void OXTScrollbar::SetEndValue(OXTExecContext& ctxt, OXTStringRef p_value)
{
	// MW-2013-08-27: [[ UnicodifyScrollbar ]] Update to use OXTStringRef startstring.
	if (OXTStringIsEmpty(p_value))
	{
		reset();
		return;
	}
	
	if (!OXTTypeConvertStringToReal(p_value, endvalue))
	{
		ctxt . LegacyThrow(EE_OBJECT_NAN);
		return;
	}
	
	if (startvalue == 0.0 && endvalue == 65535.0)
		reset();
	else
	{
		flags |= F_HAS_VALUES;
		OXTValueAssign(endstring, p_value);
	}
	update(thumbpos, OXTM_scrollbar_drag);
	Redraw();
}

void OXTScrollbar::GetShowValue(OXTExecContext& ctxt, bool& r_setting)
{
	r_setting = getflag(F_SHOW_VALUE);
}

void OXTScrollbar::SetShowValue(OXTExecContext& ctxt, bool setting)
{
	bool t_dirty;
	t_dirty = changeflag(setting, F_SHOW_VALUE);

	if (!(flags & F_SCALE))
		flags &= ~F_SHOW_VALUE;

	Redraw(t_dirty);
}

OXTPlatformControlType OXTScrollbar::getcontroltype()
{
    OXTPlatformControlType t_type;
    t_type = OXTObject::getcontroltype();
    
    if (t_type != kOXTPlatformControlTypeGeneric)
        return t_type;
    else
        t_type = kOXTPlatformControlTypeScrollBar;
    
    if ((flags & F_SB_STYLE) == F_SCALE)
        t_type = kOXTPlatformControlTypeSlider;
    else if ((flags & F_SB_STYLE) == F_PROGRESS)
        t_type = kOXTPlatformControlTypeProgressBar;
    else if (getwidgetthemetype() == WTHEME_TYPE_SMALLSCROLLBAR)
        t_type = kOXTPlatformControlTypeSpinArrows;
    
    return t_type;
}
