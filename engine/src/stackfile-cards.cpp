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

// Cards and groups in a stack file: their own properties, and which controls are
// on them.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "card.h"
#include "objptr.h"
#include "group.h"
#include "button.h"
#include "graphic.h"
#include "scrolbar.h"
#include "player.h"
#include "image.h"
#include "field.h"
#include "eps.h"
#include "magnify.h"
#include "cpalette.h"
#include "widget.h"
#include "objectstream.h"
#include "globals.h"
#include "stackfileformat.h"

////////////////////////////////////////////////////////////////////////////////

IO_stat MCCard::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_length)
{
	return defaultextendedload(p_stream, p_version, p_length);
}

IO_stat MCCard::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return defaultextendedsave(p_stream, p_part, p_version);
}

IO_stat MCCard::load(IO_handle stream, uint32_t version)
{
	IO_stat stat;

	if ((stat = MCObject::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);

//---- 2.7+:
//  . F_OPAQUE is now valid - default true
//  . ink is now valid - default GXcopy
	if (version < kMCStackFileFormatVersion_2_7)
	{
		flags |= F_OPAQUE;
		ink = GXcopy;
	}
//---- 2.7+

	rect.y = 0; // in case saved on mac with editMenus false
	if ((stat = loadpropsets(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);
	while (True)
	{
		uint1 type;
		if ((stat = IO_read_uint1(&type, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (type == OT_PTR)
		{
			MCObjptr *newptr = new (nothrow) MCObjptr;
			if ((stat = newptr->load(stream)) != IO_NORMAL)
			{
				delete newptr;
				return checkloadstat(stat);
			}
			newptr->setparent(this);
			newptr->appendto(objptrs);
		}
		else
		{
			MCS_seek_cur(stream, -1);
			break;
		}
	}
	return IO_NORMAL;
}

IO_stat MCCard::loadobjects(IO_handle stream, uint32_t version)
{
	IO_stat stat = IO_NORMAL;
	
	if (objptrs != NULL)
	{
		MCObjptr *t_objptr;
		t_objptr = objptrs;
		do
		{
			uint1 t_object_type;
			if ((stat = IO_read_uint1(&t_object_type, stream)) != IO_NORMAL)
				return checkloadstat(stat);

			MCControl *t_control;
			switch(t_object_type)
			{
			case OT_GROUP:
				t_control = new (nothrow) MCGroup;
			break;
			case OT_BUTTON:
				t_control = new (nothrow) MCButton;
			break;
			case OT_FIELD:
				t_control = new (nothrow) MCField;
			break;
			case OT_IMAGE:
				t_control = new (nothrow) MCImage;
			break;
			case OT_SCROLLBAR:
				t_control = new (nothrow) MCScrollbar;
			break;
			case OT_GRAPHIC:
				t_control = new (nothrow) MCGraphic;
			break;
			case OT_PLAYER:
				t_control = new (nothrow) MCPlayer;
			break;
			case OT_MCEPS:
				t_control = new (nothrow) MCEPS;
			break;
            case OT_WIDGET:
                t_control = new (nothrow) MCWidget;
                break;
			case OT_MAGNIFY:
				t_control = new (nothrow) MCMagnify;
			break;
			case OT_COLORS:
				t_control = new (nothrow) MCColors;
			break;
			default:
				return checkloadstat(IO_ERROR);
			break;
			}

			if ((stat = t_control -> load(stream, version)) != IO_NORMAL)
			{
				delete t_control;
				return checkloadstat(stat);
			}

			t_objptr -> setref(t_control);

			t_objptr = t_objptr -> next();
		}
		while(t_objptr != objptrs);
	}

	return checkloadstat(stat);
}

IO_stat MCCard::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;

	if ((stat = IO_write_uint1(OT_CARD, stream)) != IO_NORMAL)
		return stat;

	uint4 t_old_flags;
//---- 2.7+: 
//  . F_OPAQUE valid - must be true in older versions
//  . ink valid - must be GXcopy in older versions
// OXT-Beyond: the ink is in the file as it is, as it always was. What became
//   GXcopy was the ink of the card itself, after it had been saved.
	if (p_version < kMCStackFileFormatVersion_2_7)
	{
		t_old_flags = flags;
		flags |= F_OPAQUE;
	}
//---- 2.7+

	if ((stat = MCObject::save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return stat;

//---- 2.7+
	if (p_version < kMCStackFileFormatVersion_2_7)
		flags = t_old_flags;
//---- 2.7+

	if ((stat = savepropsets(stream, p_version)) != IO_NORMAL)
		return stat;
	if (objptrs != NULL)
	{
		MCObjptr *tptr = objptrs;
		do
		{
			if ((stat = tptr->save(stream, p_part)) != IO_NORMAL)
				return stat;
			tptr = tptr->next();
		}
		while (tptr != objptrs);
	}
	return IO_NORMAL;
}

IO_stat MCCard::saveobjects(IO_handle p_stream, uint4 p_part, uint32_t p_version)
{
	IO_stat t_stat;

	if (objptrs != NULL)
	{
		MCObjptr *t_objptr;
		t_objptr = objptrs;
		do
		{
			if ((t_stat = t_objptr -> getref() -> save(p_stream, p_part, false, p_version)) != IO_NORMAL)
				return t_stat;
			t_objptr = t_objptr -> next();
		}
		while(t_objptr != objptrs);
	}

	return IO_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCObjptr::load(IO_handle stream)
{
	return checkloadstat(IO_read_uint4(&m_id, stream));
}

IO_stat MCObjptr::save(IO_handle stream, uint4 p_part)
{
	IO_stat stat;
	if ((stat = IO_write_uint1(OT_PTR, stream)) != IO_NORMAL)
		return stat;
	return IO_write_uint4(m_id, stream);
}

////////////////////////////////////////////////////////////////////////////////

#define GROUP_EXTRA_CLIPSTORECT (1 << 0UL)

IO_stat MCGroup::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	uint32_t t_size, t_flags;
	t_size = 0;
	t_flags = 0;
    
    // MW-2014-06-20: [[ ClipsToRect ]] ClipsToRect doesn't require any storage
    //   as if the flag is present its true, otherwise false.
    if (m_clips_to_rect)
        t_flags |= GROUP_EXTRA_CLIPSTORECT;
    
	IO_stat t_stat;
	t_stat = p_stream . WriteTag(t_flags, t_size);
	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedsave(p_stream, p_part, p_version);
    
	return t_stat;
}

IO_stat MCGroup::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_remaining)
{
	IO_stat t_stat;
	t_stat = IO_NORMAL;

	if (p_remaining > 0)
	{
		uint4 t_flags, t_length, t_header_length;
		t_stat = checkloadstat(p_stream . ReadTag(t_flags, t_length, t_header_length));
        
		if (t_stat == IO_NORMAL)
			t_stat = checkloadstat(p_stream . Mark());
        
        // MW-2014-06-20: [[ ClipsToRect ]] ClipsToRect doesn't require any storage
        //   as if the flag is present its true, otherwise false.
		if (t_stat == IO_NORMAL && (t_flags & GROUP_EXTRA_CLIPSTORECT))
            m_clips_to_rect = true;
        
		if (t_stat == IO_NORMAL)
			t_stat = checkloadstat(p_stream . Skip(t_length));
        
		if (t_stat == IO_NORMAL)
			p_remaining -= t_length + t_header_length;
	}
    
	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedload(p_stream, p_version, p_remaining);
    
	return t_stat;
}

MCPoint MCGroupSaveOffset::s_offset = {0, 0};

MCGroupSaveOffset::MCGroupSaveOffset(void)
	: m_before(s_offset)
{
	s_offset . x = 0;
	s_offset . y = 0;
}

MCGroupSaveOffset::MCGroupSaveOffset(int2 p_scroll_x, int2 p_scroll_y)
	: m_before(s_offset)
{
	s_offset . x += p_scroll_x;
	s_offset . y += p_scroll_y;
}

MCGroupSaveOffset::~MCGroupSaveOffset(void)
{
	s_offset = m_before;
}

// OXT-Beyond: Before 7.0 the label of a group is a native one or UTF-16.
//   Nothing marked a group that needs UTF-16, so the letters of its label that
//   are not native became '?'.
bool MCGroup::savesasunicode(uint32_t p_version)
{
	if (hasunicode() || p_version >= kMCStackFileFormatVersion_7_0)
		return hasunicode();

	return IO_needs_unicode_legacy(&label, 1);
}

IO_stat MCGroup::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;
	
	if ((stat = IO_write_uint1(OT_GROUP, stream)) != IO_NORMAL)
		return stat;
    
    // MW-2014-06-20: [[ ClipsToRect ]] If clipsToRect is set, then force extensions so the
    //   flag can be written.
    bool t_has_extensions;
    t_has_extensions = false;
    if (m_clips_to_rect)
        t_has_extensions = true;

    if ((stat = MCObject::save(stream, p_part, t_has_extensions || p_force_ext, p_version)) != IO_NORMAL)
		return stat;
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
    if (flags & F_LABEL)
	{
		if (p_version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_write_stringref_legacy(label, stream, savesasunicode(p_version))) != IO_NORMAL)
				return stat;
		}
		else
		{
			if ((stat = IO_write_stringref_new(label, stream, true)) != IO_NORMAL)
				return stat;
		}
	}

	if (flags & F_MARGINS)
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
	
	// MW-2012-02-22: [[ NoScrollSave ]] Apply the delta required by this group.
	MCGroupSaveOffset t_offset(scrollx, scrolly);
	if (flags & F_BOUNDING_RECT)
	{
		// MW-2012-02-22: [[ NoScrollSave ]] Adjust the minrect by the group offset.
		if ((stat = IO_write_int2(minrect.x + MCGroupSaveOffset::Get() . x, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_int2(minrect.y + MCGroupSaveOffset::Get() . y, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(minrect.width, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(minrect.height, stream)) != IO_NORMAL)
			return stat;
	}
	if ((stat = savepropsets(stream, p_version)) != IO_NORMAL)
		return stat;
	if (vscrollbar != NULL)
	{
		if ((stat = vscrollbar->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
			return stat;
	}
	if (hscrollbar != NULL)
	{
		if ((stat = hscrollbar->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
			return stat;
	}
	if (controls != NULL)
	{
		MCControl *cptr = controls;
		do
		{
			if ((stat = cptr->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
				return stat;
			cptr = cptr->next();
		}
		while (cptr != controls);
	}
	if ((stat = IO_write_uint1(OT_GROUPEND, stream)) != IO_NORMAL)
		return stat;
	return IO_NORMAL;
}

IO_stat MCGroup::load(IO_handle stream, uint32_t version)
{
	IO_stat stat;
	if ((stat = MCObject::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);

	// MW-2011-08-10: [[ Groups ]] Make sure the group has F_GROUP_SHARED set
	//   if it is a background.
	if (isbackground())
		setflag(True, F_GROUP_SHARED);
	
	// MW-2012-02-17: [[ IntrinsicUnicode ]] If the unicode tag is set, then we are unicode.
	if ((m_font_flags & FF_HAS_UNICODE_TAG) != 0)
		m_font_flags |= FF_HAS_UNICODE;
	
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
	
	if (flags & F_MARGINS)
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
			flags &= ~F_MARGINS;
	}
	if (flags & F_BOUNDING_RECT)
	{
		if ((stat = IO_read_int2(&minrect.x, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_int2(&minrect.y, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&minrect.width, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&minrect.height, stream)) != IO_NORMAL)
			return checkloadstat(stat);
	}
	if ((stat = loadpropsets(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);
	while (True)
	{
		uint1 type;
		if ((stat = IO_read_uint1(&type, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		switch (type)
		{
		case OT_GROUP:
			{
				MCGroup *newgroup = new (nothrow) MCGroup;
				newgroup->setparent(this);
				if ((stat = newgroup->load(stream, version)) != IO_NORMAL)
				{
					delete newgroup;
					return checkloadstat(stat);
				}
				MCControl *newcontrol = newgroup;
				
				// MW-2011-08-09: [[ Groups ]] Nested groups are not allowed to be shared.
				newcontrol -> setflag(False, F_GROUP_SHARED);
				// MW-2011-08-09: [[ Groups ]] Nested groups are not allowed to be backgrounds.
				newcontrol -> setflag(True, F_GROUP_ONLY);
				
				newcontrol->appendto(controls);
			}
			break;
		case OT_BUTTON:
			{
				MCButton *newbutton = new (nothrow) MCButton;
				newbutton->setparent(this);
				if ((stat = newbutton->load(stream, version)) != IO_NORMAL)
				{
					delete newbutton;
					return checkloadstat(stat);
				}
				MCControl *cptr = (MCControl *)newbutton;
				cptr->appendto(controls);
			}
			break;
		case OT_FIELD:
			{
				MCField *newfield = new (nothrow) MCField;
				newfield->setparent(this);
				if ((stat = newfield->load(stream, version)) != IO_NORMAL)
				{
					delete newfield;
					return checkloadstat(stat);
				}
				newfield->appendto(controls);
			}
			break;
		case OT_IMAGE:
			{
				MCImage *newimage = new (nothrow) MCImage;
				newimage->setparent(this);
				if ((stat = newimage->load(stream, version)) != IO_NORMAL)
				{
					delete newimage;
					return checkloadstat(stat);
				}
				MCControl *cptr = (MCControl *)newimage;
				cptr->appendto(controls);
			}
			break;
		case OT_SCROLLBAR:
			{
				MCScrollbar *newscrollbar = new (nothrow) MCScrollbar;
				newscrollbar->setparent(this);
				if ((stat = newscrollbar->load(stream, version)) != IO_NORMAL)
				{
					delete newscrollbar;
					return checkloadstat(stat);
				}
				if (flags & F_VSCROLLBAR && vscrollbar == NULL)
				{
					vscrollbar = newscrollbar;
					vscrollbar->allowmessages(False);
					scrollbarwidth = vscrollbar->getrect().width;
					vscrollbar->setflag(flags & F_DISABLED, F_DISABLED);
				}
				else if (flags & F_HSCROLLBAR && hscrollbar == NULL)
				{
					hscrollbar = newscrollbar;
					hscrollbar->allowmessages(False);
					// OXT-Beyond: as MCField::load does. A group with no vertical
					//   scroll bar had the default width, 20, until its card was
					//   opened, and gave the bar that when a script set its rect.
					if (!(flags & F_VSCROLLBAR))
						scrollbarwidth = hscrollbar->getrect().height;
					hscrollbar->setflag(flags & F_DISABLED, F_DISABLED);
				}
				else
					newscrollbar->appendto(controls);
			}
			break;
		case OT_GRAPHIC:
			{
				MCGraphic *newgraphic = new (nothrow) MCGraphic;
				newgraphic->setparent(this);
				if ((stat = newgraphic->load(stream, version)) != IO_NORMAL)
				{
					delete newgraphic;
					return checkloadstat(stat);
				}
				newgraphic->appendto(controls);
			}
			break;
		case OT_MCEPS:
			{
				MCEPS *neweps = new (nothrow) MCEPS;
				neweps->setparent(this);
				if ((stat = neweps->load(stream, version)) != IO_NORMAL)
				{
					delete neweps;
					return checkloadstat(stat);
				}
				neweps->appendto(controls);
			}
        break;
        case OT_WIDGET:
        {
            MCWidget *neweps = new (nothrow) MCWidget;
            neweps->setparent(this);
            if ((stat = neweps->load(stream, version)) != IO_NORMAL)
            {
                delete neweps;
                return checkloadstat(stat);
            }
            neweps->appendto(controls);
        }
        break;
		case OT_MAGNIFY:
			{
				MCMagnify *newmag = new (nothrow) MCMagnify;
				newmag->setparent(this);
				if ((stat = newmag->load(stream, version)) != IO_NORMAL)
				{
					delete newmag;
					return checkloadstat(stat);
				}
				newmag->appendto(controls);
			}
			break;
		case OT_COLORS:
			{
				MCColors *newcolors = new (nothrow) MCColors;
				newcolors->setparent(this);
				if ((stat = newcolors->load(stream, version)) != IO_NORMAL)
				{
					delete newcolors;
					return checkloadstat(stat);
				}
				newcolors->appendto(controls);
			}
			break;
		case OT_PLAYER:
			{
				MCPlayer *newplayer = new (nothrow) MCPlayer;
				newplayer->setparent(this);
				if ((stat = newplayer->load(stream, version)) != IO_NORMAL)
				{
					delete newplayer;
					return checkloadstat(stat);
				}
				newplayer->appendto(controls);
			}
			break;
		case OT_GROUPEND:
			if (version == kMCStackFileFormatVersion_1_0)
			{
				computecrect();
				if (rect.x == minrect.x && rect.y == minrect.y
				        && rect.width == minrect.width && rect.height == minrect.height)
					flags &= ~(F_SHOW_BORDER | F_OPAQUE);
			}
			return IO_NORMAL;
		default:
			MCS_seek_cur(stream, -1);
			return IO_NORMAL;
		}
	}
	return IO_NORMAL;
}

// MW-2009-01-28: [[ Inherited parentScripts ]]
// This method will return 'false' if there is not enough memory to complete
// the resolution.
bool MCGroup::resolveparentscript(void)
{
	// Resolve the parentScript of the group itself
	if (!MCObject::resolveparentscript())
		return false;

	// Now resolve the parentScript of all its children
	if (controls != NULL)
	{
		MCControl *t_control;
		t_control = controls;
		do
		{
			if (!t_control -> resolveparentscript())
				return false;

			t_control = t_control -> next();
		}
		while(t_control != controls);
	}

	return true;
}
