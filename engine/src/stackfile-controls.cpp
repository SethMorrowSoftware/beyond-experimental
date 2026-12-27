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

// The controls in a stack file, but for fields (stackfile-field.cpp) and images
// and players (stackfile-media.cpp).

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "util.h"
#include "cdata.h"
#include "mccontrol.h"
#include "button.h"
#include "graphic.h"
#include "scrolbar.h"
#include "eps.h"
#include "cpalette.h"
#include "magnify.h"
#include "widget.h"
#include "image.h"
#include "gradient.h"
#include "objectstream.h"
#include "globals.h"
#include "stackfileformat.h"

////////////////////////////////////////////////////////////////////////////////

IO_stat MCControl::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	return MCObject::save(stream, p_part, p_force_ext, p_version);
}

////////////////////////////////////////////////////////////////////////////////

#define BUTTON_EXTRA_ICONGRAVITY (1 << 0)

IO_stat MCButton::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	// Extended data area for a button consists of:
	//   uint4 hover_icon;
	//   tag extension_block (null for now)
	//   MCObject::extensions

	IO_stat t_stat;
	t_stat = p_stream . WriteU32(icons == NULL ? 0 : icons -> iconids[CI_HOVER]);
    
    uint4 t_flags;
    t_flags = 0;
    
    uint4 t_length;
    t_length = 0;
    
    // MW-2014-06-20: [[ IconGravity ]] If we have a gravity then we need a gravity block.
    //   Note: we save as a uint32_t even though it only needs 4-bits; this will allow
    //         us to use the same field to save similar properties for label and such, the
    //         defaults being 0 meaning 'legacy behavior'.
    if (m_icon_gravity != kMCGravityNone)
    {
        t_flags |= BUTTON_EXTRA_ICONGRAVITY;
        t_length += sizeof(uint32_t);
    }
    
    if (t_stat == IO_NORMAL)
        t_stat = p_stream . WriteTag(t_flags, t_length);
    
    if (t_stat == IO_NORMAL && (t_flags & BUTTON_EXTRA_ICONGRAVITY))
        t_stat = p_stream . WriteU32(m_icon_gravity);
    
	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedsave(p_stream, p_part, p_version);

	return t_stat;
}

IO_stat MCButton::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_remaining)
{
	IO_stat t_stat;
	t_stat = IO_NORMAL;

	if (p_remaining >= 4)
	{
		uint4 t_hover_icon_id;
		t_stat = checkloadstat(p_stream . ReadU32(t_hover_icon_id));
		if (t_stat == IO_NORMAL)
		{
			icons = new (nothrow) iconlist;
			memset(icons, 0, sizeof(iconlist));
			icons -> iconids[CI_HOVER] = t_hover_icon_id;
		}

        if (t_stat == IO_NORMAL)
            p_remaining -= 4;
	}

    if (p_remaining > 0)
    {
		uint4 t_flags, t_length, t_header_length;
		t_stat = checkloadstat(p_stream . ReadTag(t_flags, t_length, t_header_length));
        
		if (t_stat == IO_NORMAL)
			t_stat = checkloadstat(p_stream . Mark());
        
        // MW-2014-06-20: [[ IconGravity ]] Read in the iconGravity property.
        if (t_stat == IO_NORMAL && (t_flags & BUTTON_EXTRA_ICONGRAVITY) != 0)
        {
            uint32_t t_value;
            t_stat = checkloadstat(p_stream . ReadU32(t_value));
            if (t_stat == IO_NORMAL)
                m_icon_gravity = (MCGravity)t_value;
        }
        
        if (t_stat == IO_NORMAL)
            t_stat = checkloadstat(p_stream . Skip(t_length));
        
        if (t_stat == IO_NORMAL)
            p_remaining -= t_length + t_header_length;
    }
    
	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedload(p_stream, p_version, p_remaining);

	return t_stat;
}

// OXT-Beyond: Before 7.0 the label, the text and the accelerator's text of a
//   button are native ones or UTF-16, all three together. Nothing marked a
//   button that needs UTF-16, so its letters that are not native became '?'.
bool MCButton::savesasunicode(uint32_t p_version)
{
	if (hasunicode() || p_version >= kMCStackFileFormatVersion_7_0)
		return hasunicode();

	// What is typed into a combo box becomes its label when it is saved.
	if (entry != NULL)
		getentrytext();

	const MCStringRef t_texts[] = { label, menustring, acceltext };
	return IO_needs_unicode_legacy(t_texts, sizeof(t_texts) / sizeof(t_texts[0]));
}

IO_stat MCButton::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;
	
	if ((stat = IO_write_uint1(OT_BUTTON, stream)) != IO_NORMAL)
		return stat;
	if (entry != NULL)
		getentrytext();
	bool t_unicode;
	t_unicode = savesasunicode(p_version);
	if (leftmargin != defaultmargin
	        || leftmargin != rightmargin
	        || leftmargin != topmargin
	        || leftmargin != bottommargin)
		flags &= ~F_NO_MARGINS;
	if (icons == NULL)
		flags &= ~F_HAS_ICONS;
	else
		flags |= F_HAS_ICONS;

	bool t_has_extension;
	t_has_extension = icons != NULL && icons -> iconids[CI_HOVER] != 0;
    
    // MW-2014-06-20: [[ IconGravity ]] Force an extension if non-legacy gravity.
    if (m_icon_gravity != kMCGravityNone)
        t_has_extension = true;
    
	if ((stat = MCObject::save(stream, p_part, t_has_extension || p_force_ext,
	                           p_version)) != IO_NORMAL)
		return stat;

	if (flags & F_HAS_ICONS)
	{
		uint2 i;
		for (i = CI_ARMED ; i < CI_FILE_NICONS ; i++)
			if ((stat = IO_write_uint4(icons->iconids[i], stream)) != IO_NORMAL)
				return stat;
	}
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
    // SN-2014-08-05: [[ Bug 13100 ]] An empty label is not an issue,
    //  we need to rely on the F_LABEL flag
    if (flags & F_LABEL)
	{
		if (p_version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_write_stringref_legacy(label, stream, t_unicode)) != IO_NORMAL)
				return stat;
		}
		else
		{
			if ((stat = IO_write_stringref_new(label, stream, true)) != IO_NORMAL)
				return stat;
		}
    }
	if (flags & F_LABEL_WIDTH)
		if ((stat = IO_write_uint2(labelwidth, stream)) != IO_NORMAL)
			return stat;
	if (!(flags & F_NO_MARGINS))
	{
		if ((stat = IO_write_int2(leftmargin, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_int2(rightmargin, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_int2(topmargin, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_int2(bottommargin, stream)) != IO_NORMAL)
			return stat;
	}
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
	if ((stat = IO_write_nameref_new(menuname, stream, p_version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
		return stat;
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
    if (flags & F_MENU_STRING)
	{
		if (p_version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_write_stringref_legacy(menustring, stream, t_unicode)) != IO_NORMAL)
				return stat;
		}
		else
		{
			if ((stat = IO_write_stringref_new(menustring, stream, true)) != IO_NORMAL)
				return stat;
		}
    }
	menubutton |= family << 4;
	if ((stat = IO_write_uint1(menubutton, stream)) != IO_NORMAL)
		return stat;
	menubutton &= 0x0F;
	
	// WM_SHEET was added after the fileformat menumode enum was fixed
	// since it wasn't added to the end, we must adjust.
	if ((stat = IO_write_uint1(menumode > WM_MODAL ? menumode - 1 : menumode, stream)) != IO_NORMAL)
		return stat;
	if ((menumode == WM_OPTION || menumode == WM_TOP_LEVEL) && (!MCNameIsEmpty(menuname) || flags & F_MENU_STRING))
		if ((stat = IO_write_uint2(menuhistory, stream)) != IO_NORMAL)
			return stat;
	if (flags & F_MENU_LINES)
		if ((stat = IO_write_uint2(menulines, stream)) != IO_NORMAL)
            return stat;
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
	if (p_version < kMCStackFileFormatVersion_7_0)
	{
		if ((stat = IO_write_stringref_legacy(acceltext, stream, t_unicode)) != IO_NORMAL)
			return stat;
	}
	else
	{
		if ((stat = IO_write_stringref_new(acceltext, stream, true)) != IO_NORMAL)
			return stat;
	}

	if ((stat = IO_write_uint2(accelkey, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint1(accelmods, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint1(mnemonic, stream)) != IO_NORMAL)
		return stat;

	if ((stat = savepropsets(stream, p_version)) != IO_NORMAL)
		return stat;

	MCCdata *tptr = bdata;
	if (tptr != NULL && (p_part == 0 || !getflag(F_SHARED_HILITE)))
	{
		do
		{
			if ((stat = tptr->save(stream, OT_BDATA, p_part, nil, p_version)) != IO_NORMAL)
				return stat;
			tptr = (MCCdata *)tptr->next();
		}
		while (tptr != bdata);
	}
	return IO_NORMAL;
}

IO_stat MCButton::load(IO_handle stream, uint32_t version)
{
	IO_stat stat;

	if ((stat = MCControl::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);

	// MW-2012-02-17: [[ IntrinsicUnicode ]] If the unicode tag is set, then we are unicode.
	if ((m_font_flags & FF_HAS_UNICODE_TAG) != 0)
		m_font_flags |= FF_HAS_UNICODE;

	if (version <= kMCStackFileFormatVersion_2_3)
	{
		uint4 iconid;
		uint4 hiliteiconid = 0;
		if ((stat = IO_read_uint4(&iconid, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (flags & F_HAS_ICONS)
			if ((stat = IO_read_uint4(&hiliteiconid, stream)) != IO_NORMAL)
				return checkloadstat(stat);
		if (iconid != 0 || hiliteiconid != 0)
		{
			flags |= F_HAS_ICONS;
			icons = new (nothrow) iconlist;
			memset(icons, 0, sizeof(iconlist));
			icons->iconids[CI_DEFAULT] = iconid;
			icons->iconids[CI_HILITED] = hiliteiconid;
		}
		else
			flags &= ~F_HAS_ICONS;
	}
	else
		if (flags & F_HAS_ICONS)
		{
			// MW-2008-08-05: If the icon list hasn't been initialized, do so.
			//   It will have been initialized if the object has an extended data
			//   area.
			if (icons == NULL)
			{
				icons = new (nothrow) iconlist;
				memset(icons, 0, sizeof(iconlist));
			}

			icons->curicon = NULL;
			uint2 i;
			for (i = CI_ARMED ; i < CI_FILE_NICONS ; i++)
				if ((stat = IO_read_uint4(&icons->iconids[i], stream)) != IO_NORMAL)
					return checkloadstat(stat);
		}
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
	if (flags & F_LABEL)
	{
		if (version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_read_stringref_legacy(label, stream, hasunicode())) != IO_NORMAL)
				return checkloadstat(stat);
		}
		else
		{
			if ((stat = IO_read_stringref_new(label, stream, true)) != IO_NORMAL)
				return checkloadstat(stat);
		}
	}

	if (flags & F_LABEL_WIDTH)
		if ((stat = IO_read_uint2(&labelwidth, stream)) != IO_NORMAL)
			return checkloadstat(stat);

	if (!(flags & F_NO_MARGINS))
	{
		if ((stat = IO_read_int2(&leftmargin, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_int2(&rightmargin, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_int2(&topmargin, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_int2(&bottommargin, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (leftmargin == defaultmargin
		        && leftmargin == rightmargin
		        && leftmargin == topmargin
		        && leftmargin == bottommargin)
			flags |= F_NO_MARGINS;
	}
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
	if ((stat = IO_read_nameref_new(menuname, stream, version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
		return checkloadstat(stat);
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
	if (flags &  F_MENU_STRING)
	{
		if (version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_read_stringref_legacy(menustring, stream, hasunicode())) != IO_NORMAL)
				return checkloadstat(stat);
		}
		else
		{
			if ((stat = IO_read_stringref_new(menustring, stream, true)) != IO_NORMAL)
				return checkloadstat(stat);
		}
	}

	if ((stat = IO_read_uint1(&menubutton, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	family = menubutton >> 4;
	menubutton &= 0x0F;

	if ((stat = IO_read_uint1(&menumode, stream)) != IO_NORMAL)
		return checkloadstat(stat);

	if (menumode > WM_MODAL)
		menumode++;
	if ((menumode == WM_OPTION || menumode == WM_TOP_LEVEL)
	        && (!MCNameIsEmpty(menuname) || flags & F_MENU_STRING))
		if ((stat = IO_read_uint2(&menuhistory, stream)) != IO_NORMAL)
			return checkloadstat(stat);

	if (flags & F_MENU_LINES)
		if ((stat = IO_read_uint2(&menulines, stream)) != IO_NORMAL)
			return checkloadstat(stat);
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
	if (version < kMCStackFileFormatVersion_7_0)
	{
		if ((stat = IO_read_stringref_legacy(acceltext, stream, hasunicode())) != IO_NORMAL)
			return checkloadstat(stat);
	}
	else
	{
		if ((stat = IO_read_stringref_new(acceltext, stream, true)) != IO_NORMAL)
			return checkloadstat(stat);
	}

	if ((stat = IO_read_uint2(&accelkey, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if (accelkey < 256)
#ifdef __MACROMAN__
		accelkey = MCisotranslations[accelkey];
#else
		accelkey = MCmactranslations[accelkey];
#endif

	if ((stat = IO_read_uint1(&accelmods, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_uint1(&mnemonic, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if (version <= kMCStackFileFormatVersion_2_0)
	{
		if (flags & F_DEFAULT)
			rect = MCU_reduce_rect(rect, MOTIF_DEFAULT_WIDTH);
		else
			if (flags & F_TRAVERSAL_ON && !(flags & F_AUTO_ARM))
				rect = MCU_reduce_rect(rect, MCfocuswidth);
		if (!MCNameIsEmpty(menuname))
		{
			if (menumode != WM_CASCADE)
				flags &= ~F_AUTO_ARM;
			flags = (flags & ~F_STYLE) | F_MENU | F_OPAQUE;
		}
		if (flags & F_AUTO_ARM)
			flags |= F_OPAQUE | F_TRAVERSAL_ON;
	}

	if ((stat = loadpropsets(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);

	while (True)
	{
		uint1 type;
		if ((stat = IO_read_uint1(&type, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (type == OT_BDATA)
		{
			MCCdata *newbdata = new (nothrow) MCCdata;
			if ((stat = newbdata->load(stream, this, version)) != IO_NORMAL)
			{
				delete newbdata;
				return checkloadstat(stat);
			}
			newbdata->appendto(bdata);
		}
		else
		{
			MCS_seek_cur(stream, -1);
			break;
		}
	}
	return IO_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

#define GRAPHIC_EXTRA_MITERLIMIT		(1UL << 0)
#define GRAPHIC_EXTRA_FILLGRADIENT		(1UL << 1)
#define GRAPHIC_EXTRA_STROKEGRADIENT	(1UL << 2)
#define GRAPHIC_EXTRA_MARGINS			(1UL << 3)

IO_stat MCGraphic::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	// Extended data area for a graphic consists of:
	//   tag graphic_extensions
	//   if (tag & GRAPHIC_EXTRA_MITERLIMIT)
	//	   float miter_limit	
	//   if (tag & GRAPHIC_EXTRA_STROKEGRADIENT)
	//     gradient stroke_gradient
	//   if (tag & GRAPHIC_EXTRA_FILLGRADIENT)
	//     gradient fill_gradient
	//	 if (tag & GRAPHIC_EXTRA_MARGINS)
	//	   int16 leftmargin
	//     int16 topmargin
	//     int16 rightmargin
	//     int16 bottommargin
	//
	//   MCObject::extensions

	uint4 t_flags;
	t_flags = 0;

	uint4 t_length;
	t_length = 0;

	if (m_stroke_miter_limit != 10.0)
	{
		t_flags |= GRAPHIC_EXTRA_MITERLIMIT;
		t_length += sizeof(float);
	}

	if (m_fill_gradient != NULL)
	{
		t_flags |= GRAPHIC_EXTRA_FILLGRADIENT;
		t_length += MCGradientFillMeasure(m_fill_gradient);
	}

	if (m_stroke_gradient != NULL)
	{
		t_flags |= GRAPHIC_EXTRA_STROKEGRADIENT;
		t_length += MCGradientFillMeasure(m_stroke_gradient);
	}
	
	// MW-2008-08-12: [[ Bug 2849 ]] Margins should be saved in the stackfile
	if (leftmargin != defaultmargin || topmargin != defaultmargin ||
		rightmargin != defaultmargin || bottommargin != defaultmargin)
	{
		t_flags |= GRAPHIC_EXTRA_MARGINS;
		t_length += 8;
	}

	IO_stat t_stat;
	t_stat = p_stream . WriteTag(t_flags, t_length);
	
	if (t_stat == IO_NORMAL && m_stroke_miter_limit != 10.0)
		t_stat = p_stream . WriteFloat32(m_stroke_miter_limit);
		
	if (t_stat == IO_NORMAL && m_fill_gradient != NULL)
		t_stat = MCGradientFillSerialize(m_fill_gradient, p_stream);
		
	if (t_stat == IO_NORMAL && m_stroke_gradient != NULL)
		t_stat = MCGradientFillSerialize(m_stroke_gradient, p_stream);
		
	// MW-2008-08-12: [[ Bug 2849 ]] Margins should be saved in the stackfile
	if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_MARGINS) != 0)
	{
		t_stat = p_stream . WriteS16(leftmargin);
		if (t_stat == IO_NORMAL)
			t_stat = p_stream . WriteS16(topmargin);
		if (t_stat == IO_NORMAL)
			t_stat = p_stream . WriteS16(rightmargin);
		if (t_stat == IO_NORMAL)
			t_stat = p_stream . WriteS16(bottommargin);
	}

	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedsave(p_stream, p_part, p_version);

	return t_stat;
}

IO_stat MCGraphic::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_remaining)
{
	IO_stat t_stat;
	t_stat = IO_NORMAL;

	if (p_remaining > 0)
	{
		uint4 t_flags, t_length, t_header_size;
		t_stat = checkloadstat(p_stream . ReadTag(t_flags, t_length, t_header_size));
		if (t_stat == IO_NORMAL)
			t_stat = checkloadstat(p_stream . Mark());

		uint4 t_corrected_length;
		t_corrected_length = 0;

		if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_MITERLIMIT) != 0)
		{
			t_stat = checkloadstat(p_stream . ReadFloat32(m_stroke_miter_limit));
			if (t_length == 0)
				t_corrected_length += 4;
		}

		if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_FILLGRADIENT) != 0)
		{
			MCGradientFillInit(m_fill_gradient, rect);
			t_stat = checkloadstat(MCGradientFillUnserialize(m_fill_gradient, p_stream));
			if (t_length == 0)
				t_corrected_length += MCGradientFillMeasure(m_fill_gradient);
		}

		if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_STROKEGRADIENT) != 0)
		{
			MCGradientFillInit(m_stroke_gradient, rect);
			t_stat = checkloadstat(MCGradientFillUnserialize(m_stroke_gradient, p_stream));
			if (t_length == 0)
				t_corrected_length += MCGradientFillMeasure(m_stroke_gradient);
		}

		// MW-2008-08-12: [[ Bug 2849 ]] Make sure margins are saved with the graphic object
		if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_MARGINS) != 0)
		{
			t_stat = checkloadstat(p_stream . ReadS16(leftmargin));
			if (t_stat == IO_NORMAL)
				t_stat = checkloadstat(p_stream . ReadS16(topmargin));
			if (t_stat == IO_NORMAL)
				t_stat = checkloadstat(p_stream . ReadS16(rightmargin));
			if (t_stat == IO_NORMAL)
				t_stat = checkloadstat(p_stream . ReadS16(bottommargin));
		}

		// During the 3.0.0 development cycle, the graphic extended data area was different since it
		// was done before extendedload/save was added. This means that it is possible for flags to
		// be non-zero, and length to be zero. In this case, we rely on the file pointer not needing
		// updating so we only do the following for non-zero length.
		if (t_stat == IO_NORMAL && t_length != 0)
			t_stat = checkloadstat(p_stream . Skip(t_length));

		if (t_stat == IO_NORMAL)
		{
			if (t_length != 0)
				p_remaining -= t_length;
			else
				p_remaining -= t_corrected_length;

			p_remaining -= t_header_size;
		}
	}

	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedload(p_stream, p_version, p_remaining);

	return t_stat;
}

// OXT-Beyond: What the flag becomes when the graphic is written. The table of
//   fonts is made before that. With the flag as it was before, the font of a
//   graphic whose label is new was not in the table, and the graphic got the
//   last one there: the font of another object.
//   A graphic without a label has the empty text that all that is empty shares,
//   which is Unicode in memory for good once its characters were asked for so
//   (sorting lines "international" does it when one is empty). It was then saved
//   with a font record and its extended part in the formats before 7.0.
bool MCGraphic::savesasunicode(uint32_t p_version)
{
	return !MCStringIsEmpty(label) && !MCStringIsNative(label);
}

IO_stat MCGraphic::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	uint2 i;
	IO_stat stat;

	// Ensure that the F_G_LABEL and FF_HAS_UNICODE flags is set correctly
	if (MCStringIsEmpty(label))
		flags &= ~F_G_LABEL;
	else 
		flags |= F_G_LABEL;
		
	if (savesasunicode(p_version))
		m_font_flags |= FF_HAS_UNICODE;
	else
		m_font_flags &= ~FF_HAS_UNICODE;

	
	if ((stat = IO_write_uint1(OT_GRAPHIC, stream)) != IO_NORMAL)
		return stat;

//---- 2.7+:
//  . F_G_ANTI_ALIASED now defined, default false
	uint4 t_old_flags;
	if (p_version < kMCStackFileFormatVersion_2_7)
	{
		t_old_flags = flags;
		flags &= ~F_G_ANTI_ALIASED;
	}
//----

	bool t_has_extensions;
	t_has_extensions = m_stroke_gradient != NULL || m_fill_gradient != NULL || m_stroke_miter_limit != 10.0 ||
		leftmargin != defaultmargin || topmargin != defaultmargin || rightmargin != defaultmargin || bottommargin != defaultmargin;
	if ((stat = MCControl::save(stream, p_part, t_has_extensions || p_force_ext, p_version)) != IO_NORMAL)
		return stat;

//---- 2.7+:
	if (p_version < kMCStackFileFormatVersion_2_7)
		flags = t_old_flags;
//----

	if ((stat = IO_write_uint2(angle, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint2(linesize, stream)) != IO_NORMAL)
		return stat;
	switch (flags & F_STYLE)
	{
	case F_G_RECTANGLE:
		break;
	case F_ROUNDRECT:
		if ((stat = IO_write_uint2(roundradius, stream)) != IO_NORMAL)
			return stat;
		break;
	case F_REGULAR:
		if ((stat = IO_write_uint2(nsides, stream)) != IO_NORMAL)
			return stat;
		break;
	case F_OVAL:
		if ((stat = IO_write_uint2(startangle, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(arcangle, stream)) != IO_NORMAL)
			return stat;
		break;
	case F_POLYGON:
		if ((stat = IO_write_uint2(markerlsize, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(nmarkerpoints, stream)) != IO_NORMAL)
			return stat;
		for (i = 0 ; i < nmarkerpoints ; i++)
		{
			if ((stat = IO_write_int2(markerpoints[i].x, stream)) != IO_NORMAL)
				return stat;
			if ((stat = IO_write_int2(markerpoints[i].y, stream)) != IO_NORMAL)
				return stat;
		}
	case F_LINE:
	case F_CURVE:
		if ((stat = IO_write_uint2(arrowsize, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(nrealpoints, stream)) != IO_NORMAL)
			return stat;
		// MW-2012-02-22: [[ NoScrollSave ]] Adjust the real points by the current group offset.
		for (i = 0 ; i < nrealpoints ; i++)
		{
			if ((stat = IO_write_int2(realpoints[i].x + MCGroupSaveOffset::Get() . x, stream)) != IO_NORMAL)
				return stat;
			if ((stat = IO_write_int2(realpoints[i].y + MCGroupSaveOffset::Get() . y, stream)) != IO_NORMAL)
				return stat;
		}
	}
	if (flags & F_DASHES)
	{
		if ((stat = IO_write_uint2(ndashes, stream)) != IO_NORMAL)
			return stat;
		for (i = 0 ; i < ndashes ; i++)
			if ((stat = IO_write_int1(dashes[i], stream)) != IO_NORMAL)
				return stat;
	}
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
    if (flags & F_G_LABEL)
	{
		if (p_version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_write_stringref_legacy(label, stream, hasunicode())) != IO_NORMAL)
				return stat;
		}
		else
		{
			if ((stat = IO_write_stringref_new(label, stream, true)) != IO_NORMAL)
				return stat;
		}
	}

    return savepropsets(stream, p_version);
}

IO_stat MCGraphic::load(IO_handle stream, uint32_t version)
{
	uint2 i;
	IO_stat stat;
	Boolean loaddashes = False;

	if ((stat = MCControl::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);

//---- 2.7+:
//  . F_G_ANTI_ALIASED now defined
	if (version < kMCStackFileFormatVersion_2_7)
		flags &= ~F_G_ANTI_ALIASED;
//----

	// MW-2012-02-17: [[ IntrinsicUnicode ]] If the unicode tag is set, then we are unicode.
	if ((m_font_flags & FF_HAS_UNICODE_TAG) != 0)
		m_font_flags |= FF_HAS_UNICODE;

	if ((stat = IO_read_uint2(&angle, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_uint2(&linesize, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	switch (flags & F_STYLE)
	{
	case F_G_RECTANGLE:
		break;
	case F_ROUNDRECT:
		if ((stat = IO_read_uint2(&roundradius, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		break;
	case F_REGULAR:
		if ((stat = IO_read_uint2(&nsides, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		break;
	case F_OVAL:
		if ((stat = IO_read_uint2(&startangle, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&arcangle, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		break;
	case F_POLYGON:
		if ((stat = IO_read_uint2(&markerlsize, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&nmarkerpoints, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (nmarkerpoints != 0)
		{
			// OXT-Beyond: C heap memory, as the copy constructor says.
			if (!MCMemoryNewArray(nmarkerpoints, markerpoints))
			{
				nmarkerpoints = 0;
				return checkloadstat(IO_ERROR);
			}
			for (i = 0 ; i < nmarkerpoints ; i++)
			{
				if ((stat = IO_read_int2(&markerpoints[i].x, stream)) != IO_NORMAL)
					return checkloadstat(stat);
				if ((stat = IO_read_int2(&markerpoints[i].y, stream)) != IO_NORMAL)
					return checkloadstat(stat);
			}
		}
	case F_LINE:
	case F_CURVE:
		if ((stat = IO_read_uint2(&arrowsize, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&nrealpoints, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (nrealpoints != 0)
		{
			// OXT-Beyond: C heap memory, as the copy constructor says.
			if (!MCMemoryNewArray(nrealpoints, realpoints))
			{
				nrealpoints = 0;
				return checkloadstat(IO_ERROR);
			}
			for (i = 0 ; i < nrealpoints ; i++)
			{
				if ((stat = IO_read_int2(&realpoints[i].x, stream)) != IO_NORMAL)
					return checkloadstat(stat);
				if ((stat = IO_read_int2(&realpoints[i].y, stream)) != IO_NORMAL)
					return checkloadstat(stat);
			}
		}
		if (version < kMCStackFileFormatVersion_1_4)
			loaddashes = True;
		if (version <= kMCStackFileFormatVersion_1_4)
			arrowsize = DEFAULT_ARROW_SIZE;
		break;
	}
	if (loaddashes || flags & F_DASHES)
	{
		if ((stat = IO_read_uint2(&ndashes, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (ndashes != 0)
		{
			flags |= F_DASHES;
			// OXT-Beyond: C heap memory, as the copy constructor says.
			if (!MCMemoryNewArray(ndashes, dashes))
			{
				ndashes = 0;
				return checkloadstat(IO_ERROR);
			}
			for (i = 0 ; i < ndashes ; i++)
				if ((stat = IO_read_uint1(&dashes[i], stream)) != IO_NORMAL)
					return checkloadstat(stat);
			// sanity check: ensure dashes are not all 0
			bool t_allzero = true;
			for (i=0; i<ndashes && t_allzero; i++)
				if (dashes[i] > 0)
					t_allzero = false;
			if (t_allzero)
			{
				MCMemoryDeleteArray(dashes);
				dashes = NULL;
				ndashes = 0;
			}
		}
	}
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
	if (flags & F_G_LABEL)
	{
		if (version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_read_stringref_legacy(label, stream, hasunicode())) != IO_NORMAL)
				return checkloadstat(stat);
		}
		else
		{
			if ((stat = IO_read_stringref_new(label, stream, true)) != IO_NORMAL)
				return checkloadstat(stat);
		}
    }
	
    return loadpropsets(stream, version);
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCScrollbar::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return defaultextendedsave(p_stream, p_part, p_version);
}

IO_stat MCScrollbar::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_length)
{
	return defaultextendedload(p_stream, p_version, p_length);
}

// A stack's file has the thumb's place and size and the two increments as whole
// parts of the range, which is 65,535 parts wide. P_PARTS of them are 1. What is
// left over is cut off, but a number that was read from a file is a whole part
// again, and only what a real8 is rounded by can make it a little less. That is
// put back here: with that cut off as well, the number was one part lower each
// time that the stack was opened and saved.
static uint2 MCScrollbarGetFilePart(real8 p_number, real8 p_parts, real8 p_rounding)
{
	real8 t_part = p_number * p_parts;
	return (uint2)(t_part < 0.0 ? t_part - p_rounding : t_part + p_rounding);
}

IO_stat MCScrollbar::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;

	if ((stat = IO_write_uint1(OT_SCROLLBAR, stream)) != IO_NORMAL)
		return stat;
	if ((stat = MCControl::save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return stat;
	if (flags & F_SAVE_ATTS)
	{
		real8 range = endvalue - startvalue;
		if (range != 0.0)
			range = 65535.0 / range;
		// (the start and the end are part of it: next to a large number a real8
		// has less room for what comes after the point)
		real8 t_rounding = 4 * DBL_EPSILON * (65535.0 + (fabs(startvalue) + fabs(endvalue)) * fabs(range));
		uint2 i2 = MCScrollbarGetFilePart(thumbpos - startvalue, range, t_rounding);
		if ((stat = IO_write_uint2(i2, stream)) != IO_NORMAL)
			return stat;
		i2 = MCScrollbarGetFilePart(thumbsize, range, t_rounding);
		if ((stat = IO_write_uint2(i2, stream)) != IO_NORMAL)
			return stat;
		i2 = MCScrollbarGetFilePart(lineinc, range, t_rounding);
		if ((stat = IO_write_uint2(i2, stream)) != IO_NORMAL)
			return stat;
		i2 = MCScrollbarGetFilePart(pageinc, range, t_rounding);
		if ((stat = IO_write_uint2(i2, stream)) != IO_NORMAL)
			return stat;
		if (flags & F_HAS_VALUES)
		{
            // MW-2013-08-27: [[ UnicodifyScrollbar ]] Update to use stringref primitives.
			// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
			if ((stat = IO_write_stringref_new(startstring, stream, p_version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
				return stat;
			// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
            if ((stat = IO_write_stringref_new(endstring, stream, p_version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
				return stat;
			if ((stat = IO_write_uint2(nffw, stream)) != IO_NORMAL)
				return stat;
			if ((stat = IO_write_uint2(nftrailing, stream)) != IO_NORMAL)
				return stat;
			if ((stat = IO_write_uint2(nfforce, stream)) != IO_NORMAL)
				return stat;
		}
	}
	return savepropsets(stream, p_version);
}

IO_stat MCScrollbar::load(IO_handle stream, uint32_t version)
{
	IO_stat stat;

	if ((stat = MCObject::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);
	if (flags & F_SAVE_ATTS)
	{
		uint2 i2;
		if ((stat = IO_read_uint2(&i2, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		thumbpos = (real8)i2;
		if ((stat = IO_read_uint2(&i2, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		thumbsize = (real8)i2;
		if ((stat = IO_read_uint2(&i2, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		lineinc = (real8)i2;
		if ((stat = IO_read_uint2(&i2, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		pageinc = (real8)i2;
		if (flags & F_HAS_VALUES)
		{
			// MW-2013-08-27: [[ UnicodifyScrollbar ]] Update to use stringref primitives.
			// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
			if ((stat = IO_read_stringref_new(startstring, stream, version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
				return checkloadstat(stat);
			if (!MCStringToDouble(startstring, startvalue))
				startvalue = 0.0;
			
			// MW-2013-08-27: [[ UnicodifyScrollbar ]] Update to use stringref primitives.
			// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
			if ((stat = IO_read_stringref_new(endstring, stream, version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
				return checkloadstat(stat);
			if (!MCStringToDouble(endstring, endvalue))
				endvalue = 0.0;
			
			real8 range = (endvalue - startvalue) / 65535.0;
			thumbpos = thumbpos * range + startvalue;
			thumbsize *= range;
			lineinc *= range;
			pageinc *= range;
			if ((stat = IO_read_uint2(&nffw, stream)) != IO_NORMAL)
				return checkloadstat(stat);
			if ((stat = IO_read_uint2(&nftrailing, stream)) != IO_NORMAL)
				return checkloadstat(stat);
			if ((stat = IO_read_uint2(&nfforce, stream)) != IO_NORMAL)
				return checkloadstat(stat);
		}
	}
	if (version <= kMCStackFileFormatVersion_2_0)
	{
		if (flags & F_TRAVERSAL_ON)
			rect = MCU_reduce_rect(rect, MCfocuswidth);
		if (flags & F_SHOW_VALUE && getstyleint(flags) == F_HORIZONTAL)
			rect = MCU_reduce_rect(rect, 4);
    }
	return loadpropsets(stream, version);
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCEPS::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return defaultextendedsave(p_stream, p_part, p_version);
}

IO_stat MCEPS::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_length)
{
	return defaultextendedload(p_stream, p_version, p_length);
}

IO_stat MCEPS::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;

	if ((stat = IO_write_uint1(OT_MCEPS, stream)) != IO_NORMAL)
		return stat;
	if ((stat = MCObject::save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint4(size, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write(postscript, sizeof(char), size, stream)) != IO_NORMAL)
		return stat;
	// MW-2013-11-19: [[ UnicodeFileFormat ]] EPS is always ASCII so legacy.
	if ((stat = IO_write_cstring_legacy(prolog, stream, 2)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_int4(MCU_r8toi4(xscale), stream)) != IO_NORMAL)
		return stat;
	if (flags & F_SCALE_INDEPENDENTLY)
		if ((stat = IO_write_int4(MCU_r8toi4(yscale), stream)) != IO_NORMAL)
			return stat;
	if ((stat = IO_write_int2(angle, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_int2(tx, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_int2(ty, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint2(ex, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint2(ey, stream)) != IO_NORMAL)
		return stat;
	if (flags & F_RETAIN_IMAGE)
		if ((stat = image->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
			return stat;
	if ((stat = IO_write_uint2(curpage, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint2(pagecount, stream)) != IO_NORMAL)
		return stat;
	uint2 i;
	for (i = 0 ; i < pagecount ; i++)
		if ((stat = IO_write_uint4(pageIndex[i], stream)) != IO_NORMAL)
			return stat;
	return savepropsets(stream, p_version);
}

IO_stat MCEPS::load(IO_handle stream, uint32_t version)
{
	IO_stat stat;

	if ((stat = MCObject::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);
	// OXT-Beyond: both are made with new[], and were freed with delete;
	//   and left as they were, so that a read that failed below left them
	//   to be freed again when the object was deleted
	delete[] postscript;
	postscript = nil;
	delete[] prolog;
	prolog = nil;
	if ((stat = IO_read_uint4(&size, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	// OXT-Beyond: Damage, if it is longer than what is left of the file
	//   (IO_too_long_to_read): refused before it is made. The greatest
	//   length made size + 1 nothing, and the rest of the file was then
	//   read past the end of an empty block.
	if (size == MAXUINT4 || IO_too_long_to_read(size, stream))
	{
		size = 0;
		return checkloadstat(IO_ERROR);
	}
	postscript = new (nothrow) char[size + 1];
	if ((stat = IO_read(postscript, size, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	postscript[size] = '\0';
	// MW-2013-11-19: [[ UnicodeFileFormat ]] EPS is always ASCII so legacy.
	// OXT-Beyond: IO_read_cstring_legacy's string is from malloc, and the
	//   prolog is made with new[] everywhere else and freed with delete[]
	char *t_prolog = nil;
	if ((stat = IO_read_cstring_legacy(t_prolog, stream, 2)) != IO_NORMAL)
		return checkloadstat(stat);
	prolog = strclone(t_prolog);
	MCMemoryDeallocate(t_prolog);
	int4 i;
	if ((stat = IO_read_int4(&i, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	xscale = MCU_i4tor8(i);
	if (flags & F_SCALE_INDEPENDENTLY)
	{
		if ((stat = IO_read_int4(&i, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		yscale = MCU_i4tor8(i);
	}
	else
		yscale = xscale;
	if ((stat = IO_read_int2(&angle, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_int2(&tx, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_int2(&ty, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_uint2(&ex, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_uint2(&ey, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if (flags & F_RETAIN_IMAGE)
	{
		image = new (nothrow) MCImage;
		image->setparent(this);
		if ((stat = image->load(stream, version)) != IO_NORMAL)
			return checkloadstat(stat);
	}
	if (version > kMCStackFileFormatVersion_1_3)
	{
		if ((stat = IO_read_uint2(&curpage, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&pagecount, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (pagecount > 0)
		{
			pageIndex = new (nothrow) uint4[pagecount];
			for (i = 0 ; i < pagecount ; i++)
				if ((stat = IO_read_uint4(&pageIndex[i], stream)) != IO_NORMAL)
					return checkloadstat(stat);
		}
	}
	return loadpropsets(stream, version);
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCColors::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return MCObject::defaultextendedsave(p_stream, p_part, p_version);
}

IO_stat MCColors::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_length)
{
	return MCObject::defaultextendedload(p_stream, p_version, p_length);
}

IO_stat MCColors::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;

	if ((stat = IO_write_uint1(OT_COLORS, stream)) != IO_NORMAL)
		return stat;
	if ((stat = MCObject::save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return stat;
	return savepropsets(stream, p_version);
}

IO_stat MCColors::load(IO_handle stream, uint32_t version)
{
	IO_stat stat;
	if ((stat = MCObject::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);
	return loadpropsets(stream, version);
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCMagnify::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;

	if ((stat = IO_write_uint1(OT_MAGNIFY, stream)) != IO_NORMAL)
		return stat;
	if ((stat = MCObject::save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return stat;

	return IO_NORMAL;
}

IO_stat MCMagnify::load(IO_handle stream, uint32_t version)
{
	return MCObject::load(stream, version);
}

IO_stat MCMagnify::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_length)
{
	return defaultextendedload(p_stream, p_version, p_length);
}

IO_stat MCMagnify::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return defaultextendedsave(p_stream, p_part, p_version);
}

////////////////////////////////////////////////////////////////////////////////

uint32_t MCWidget::getminimumstackfileversion(void)
{
	return kMCStackFileFormatVersion_8_0;
}

IO_stat MCWidget::load(IO_handle p_stream, uint32_t p_version)
{
	IO_stat t_stat;
    
	if ((t_stat = MCObject::load(p_stream, p_version)) != IO_NORMAL)
		return checkloadstat(t_stat);
    
    MCNewAutoNameRef t_kind;
    if ((t_stat = IO_read_nameref_new(&t_kind, p_stream, true)) != IO_NORMAL)
        return checkloadstat(t_stat);
    
    MCAutoValueRef t_rep;
    if ((t_stat = IO_read_valueref_new(&t_rep, p_stream)) != IO_NORMAL)
        return checkloadstat(t_stat);
    
    if (t_stat == IO_NORMAL)
    {
        MCValueRef t_actual_rep;
        if (*t_rep != kMCNull)
            t_actual_rep = *t_rep;
        else
            t_actual_rep = nil;
        
        bind(*t_kind, t_actual_rep);
    }
    
	if ((t_stat = loadpropsets(p_stream, p_version)) != IO_NORMAL)
		return checkloadstat(t_stat);
    
    return checkloadstat(t_stat);
}

IO_stat MCWidget::save(IO_handle p_stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	/* If the file format doesn't support widgets, skip the widget */
	if (p_version < kMCStackFileFormatVersion_8_0)
	{
		return IO_NORMAL;
	}

    // Make the widget generate a rep.
	MCAutoValueRef t_rep;
	if (m_widget != nil)
    {
		MCWidgetOnSave(m_widget, &t_rep);
        // A widget might not have an OnSave handler (e.g. colorswatch widget)
        if (*t_rep == nil)
            t_rep = kMCNull;
    }
	else if (m_rep != nil)
		t_rep = m_rep;
	else
	{
		// If the rep is nil, then an error must have been thrown, so we still
		// save, but without any state for this widget.
		t_rep = kMCNull;
	}
	
    // The state of the IO.
    IO_stat t_stat;
    
    // First the widget code.
    if ((t_stat = IO_write_uint1(OT_WIDGET, p_stream)) != IO_NORMAL)
        return t_stat;
    
    // Save the object state.
    if ((t_stat = MCObject::save(p_stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return t_stat;
    
    // Now the widget kind.
    if ((t_stat = IO_write_nameref_new(m_kind, p_stream, true)) != IO_NORMAL)
        return t_stat;
    
    // Now the widget's rep.
    if ((t_stat = IO_write_valueref_new(*t_rep, p_stream)) != IO_NORMAL)
        return t_stat;
    
    if ((t_stat = savepropsets(p_stream, p_version)) != IO_NORMAL)
        return t_stat;
    
    // We are done.
    return t_stat;
}
