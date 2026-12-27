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

// A stack in a stack file: its own properties, its substacks, and its cards,
// controls and clips. After it is read, the behaviors of its objects are looked
// up, and groups that are on more than one card get the flag for that.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "dispatch.h"
#include "stack.h"
#include "aclip.h"
#include "vclip.h"
#include "card.h"
#include "objptr.h"
#include "mccontrol.h"
#include "image.h"
#include "field.h"
#include "button.h"
#include "group.h"
#include "graphic.h"
#include "player.h"
#include "eps.h"
#include "scrolbar.h"
#include "magnify.h"
#include "cpalette.h"
#include "widget.h"
#include "templateobjects.h"
#include "objectstream.h"
#include "font.h"
#include "variable.h"
#include "globals.h"
#include "stacksecurity.h"
#include "exec.h"
#include "scriptresult.h"
#include "stackfileformat.h"

////////////////////////////////////////////////////////////////////////////////

#define STACK_EXTRA_ORIGININFO (1U << 0)

IO_stat MCStack::load_substacks(IO_handle stream, uint32_t version)
{
	IO_stat stat;

	while (True)
	{
		uint1 type;
		if ((stat = IO_read_uint1(&type, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		switch (type)
		{
		case OT_STACK:
		case OT_ENCRYPT_STACK:
			{
				MCStack *newstk = nil;
				/* UNCHECKED */ MCStackSecurityCreateStack(newstk);
				newstk->setparent(this);
				if ((stat = newstk->load(stream, version, type)) != IO_NORMAL)
				{
					delete newstk;
					return checkloadstat(stat);
				}
				newstk->appendto(substacks);
				
				// MW-2011-08-09: [[ Groups ]] Make sure F_GROUP_SHARED is set
				//   appropriately.
				newstk -> checksharedgroups();
			}
			break;
		default:
			MCS_seek_cur(stream, -1);
			return IO_NORMAL;
		}
	}
	return IO_NORMAL;
}

IO_stat MCStack::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_remaining)
{
	IO_stat t_stat;
	t_stat = IO_NORMAL;

	// MW-2013-03-28: Read the legacy origininfo section - this isn't generated in
	//   6.0+ stackfiles.
	if (p_remaining > 0)
	{
		uint4 t_flags, t_length, t_header_length;
		t_stat = checkloadstat(p_stream . ReadTag(t_flags, t_length, t_header_length));

		if (t_stat == IO_NORMAL)
			t_stat = checkloadstat(p_stream . Mark());

		uint32_t t_origin_info;
		if (t_stat == IO_NORMAL && (t_flags & STACK_EXTRA_ORIGININFO))
			t_stat = checkloadstat(p_stream . ReadU32(t_origin_info));

		if (t_stat == IO_NORMAL)
			t_stat = checkloadstat(p_stream . Skip(t_length));

		if (t_stat == IO_NORMAL)
			p_remaining -= t_length + t_header_length;
	}

	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedload(p_stream, p_version, p_remaining);

	return t_stat;
}

IO_stat MCStack::load(IO_handle stream, uint32_t version)
{
	MCUnreachableReturn(IO_ERROR);
}

IO_stat MCStack::load(IO_handle stream, uint32_t version, uint1 type)
{
	IO_stat stat;
	
	// FG-2013-09-20 [[ Bugfix 10846 ]]
	// Community edition cannot read encrypted stacks
	if (type != OT_STACK)
	{
		if (MCScriptResultIsClear() && type == OT_ENCRYPT_STACK)
			MCScriptResultSet("Encrypted stacks cannot be opened in Community Edition");
		return IO_ERROR;
	}
	
	uint32_t t_reserved = 0;
	
	if ((stat = MCObject::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_uint4(&t_reserved, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	
	stat = load_stack(stream, version);
	
	return checkloadstat(stat);
}

IO_stat MCStack::load_stack(IO_handle stream, uint32_t version)
{
	IO_stat stat;
	
//---- 2.7+:
//  . F_OPAQUE now valid - default true
	if (version < kMCStackFileFormatVersion_2_7)
	{
		flags |= F_OPAQUE;
	}
//----

	if (IO_is_other_charset())
		state |= CS_TRANSLATED;
	if ((stat = IO_read_uint4(&iconid, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if (version > kMCStackFileFormatVersion_1_0)
	{
		if (flags & F_TITLE)
		{
			// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
			if (version >= kMCStackFileFormatVersion_7_0)
			{
				if ((stat = IO_read_stringref_new(title, stream, true)) != IO_NORMAL)
					return checkloadstat(stat);
			}
			else if (version >= kMCStackFileFormatVersion_5_5)
			{
				// MW-2012-03-04: [[ StackFile5500 ]] If the version is 5.5 or above, then the
				//   stack title will be UTF-8 already.
				if ((stat = IO_read_stringref_legacy_utf8(title, stream)) != IO_NORMAL)
					return checkloadstat(stat);
			}
			else
			{
				// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv < 5500, then legacy string
				if ((stat = IO_read_stringref_legacy(title, stream, false)) != IO_NORMAL)
					return checkloadstat(stat);
			}
		}
		if (flags & F_DECORATIONS)
		{
			if ((stat = IO_read_uint2(&decorations, stream)) != IO_NORMAL)
				return checkloadstat(stat);
			if (!(decorations & WD_WDEF) && decorations & WD_SHAPE)
				if ((stat = IO_read_uint4(&windowshapeid, stream)) != IO_NORMAL)
					return checkloadstat(stat);
		}
	}
	else
		flags &= ~(F_TITLE | F_DECORATIONS);
	if (version < kMCStackFileFormatVersion_2_3)
		flags &= ~(F_SHOW_BORDER | F_3D | F_OPAQUE | F_FORMAT_FOR_PRINTING);
	if (flags & F_RESIZABLE)
	{
		if ((stat = IO_read_uint2(&minwidth, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&minheight, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&maxwidth, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&maxheight, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (maxwidth == 1280 && maxheight == 1024)
			maxwidth = maxheight = MAXUINT2;
	}
	
	// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
	if ((stat = IO_read_stringref_new(externalfiles, stream, version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
		return checkloadstat(stat);
	
	if (version > kMCStackFileFormatVersion_1_3)
	{
		if ((stat = MCLogicalFontTableLoad(stream, version)) != IO_NORMAL)
			return checkloadstat(stat);

		// MW-2012-02-17: [[ LogFonts ]] Now we have a fonttable, we can resolve the
		//   stack's font attrs.
		if (getflag(F_FONT))
		{
			// MW-2012-02-19: [[ SplitTextAttrs ]] Clearout the font flag now that we've
			//   used it to determine whether to resolve font attrs or not.
			flags &= ~F_FONT;
			loadfontattrs(s_last_font_index);
		}
	}
	
	// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
	if (flags & F_STACK_FILES)
	{
		MCAutoStringRef sf;
		if ((stat = IO_read_stringref_new(&sf, stream, version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
			return checkloadstat(stat);
		setstackfiles(*sf);
		
	}
	
	// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
	if (flags & F_MENU_BAR)
	{
		MCNameRef t_menubar;
		if ((stat = IO_read_nameref_new(t_menubar, stream, version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
			return checkloadstat(stat);
		MCValueRelease(_menubar);
		_menubar = t_menubar;
	}
	
	if (flags & F_LINK_ATTS)
	{
		linkatts = new (nothrow) Linkatts;
		memset(linkatts, 0, sizeof(Linkatts));
		
		// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
		if ((stat = IO_read_mccolor(linkatts->color, stream)) != IO_NORMAL
		        || (stat = IO_read_stringref_new(linkatts->colorname, stream, version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
			return checkloadstat(stat);
		
		// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
		if ((stat = IO_read_mccolor(linkatts->hilitecolor, stream)) != IO_NORMAL
		        || (stat=IO_read_stringref_new(linkatts->hilitecolorname, stream, version >= kMCStackFileFormatVersion_7_0))!=IO_NORMAL)
			return checkloadstat(stat);
		
		// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
		if ((stat = IO_read_mccolor(linkatts->visitedcolor, stream)) != IO_NORMAL
		        || (stat=IO_read_stringref_new(linkatts->visitedcolorname, stream, version >= kMCStackFileFormatVersion_7_0))!=IO_NORMAL)
			return checkloadstat(stat);

        uint1 t_underline = 0;
		if ((stat = IO_read_uint1(&t_underline, stream)) != IO_NORMAL)
			return checkloadstat(stat);
        linkatts->underline = (t_underline != 0);
        
        // for interface colors, empty name means unset whereas nil name means
        // defer to rgb values. Therefore set values to nil if they are empty.
        if (MCStringIsEmpty(linkatts -> colorname))
        {
            MCValueRelease(linkatts -> colorname);
            linkatts -> colorname = nil;
        }
        
        if (MCStringIsEmpty(linkatts -> hilitecolorname))
        {
            MCValueRelease(linkatts -> hilitecolorname);
            linkatts -> hilitecolorname = nil;
        }
        
        if (MCStringIsEmpty(linkatts -> visitedcolorname))
        {
            MCValueRelease(linkatts -> visitedcolorname);
            linkatts -> visitedcolorname = nil;
        }
	}

	if ((stat = loadpropsets(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);

	mode_load();

	// OXT-Beyond: before any of the stack's scripts can compile
	loadhypertalkcompatible();

	while (True)
	{
		uint1 type;
		if ((stat = IO_read_uint1(&type, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		switch (type)
		{
		case OT_CARD:
			{
				MCCard *newcard = new (nothrow) MCCard;
				newcard->setparent(this);
				if ((stat = newcard->load(stream, version)) != IO_NORMAL)
				{
					delete newcard;
					return checkloadstat(stat);
				}
				newcard->appendto(cards);
				if (curcard == NULL)
					curcard = cards;
			}
			break;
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
				MCControl *cptr = (MCControl *)newfield;
				cptr->appendto(controls);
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
		case OT_PLAYER:
			{
				MCPlayer *newplayer = new (nothrow) MCPlayer;
				newplayer->setparent(this);
				if ((stat = newplayer->load(stream, version)) != IO_NORMAL)
				{
					delete newplayer;
					return checkloadstat(stat);
				}
				MCControl *cptr = (MCControl *)newplayer;
				cptr->appendto(controls);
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
                MCWidget *newwidget = new (nothrow) MCWidget;
                newwidget->setparent(this);
                if ((stat = newwidget->load(stream, version)) != IO_NORMAL)
                {
                    delete newwidget;
                    return checkloadstat(stat);
                }
                newwidget->appendto(controls);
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
		case OT_AUDIO_CLIP:
			{
				MCAudioClip *newaclip = new (nothrow) MCAudioClip;
				newaclip->setparent(this);
				if ((stat = newaclip->load(stream, version)) != IO_NORMAL)
				{
					delete newaclip;
					return checkloadstat(stat);
				}
				newaclip->appendto(aclips);
			}
			break;
		case OT_VIDEO_CLIP:
			{
				MCVideoClip *newvclip = new (nothrow) MCVideoClip;
				newvclip->setparent(this);
				if ((stat = newvclip->load(stream, version)) != IO_NORMAL)
				{
					delete newvclip;
					return checkloadstat(stat);
				}
				newvclip->appendto(vclips);
			}
			break;
		default:
            MCS_seek_cur(stream, -1);

            // IM-2013-09-30: [[ FullscreenMode ]] ensure old_rect is initialized for fullscreen stacks
            old_rect = rect;

            // OXT-Beyond: a stack with no card gets one from the template
            //   card, as the engine gives one where it first needs a card
            //   (getchild, open). The engine always writes a card, so only
            //   a damaged file has none, and its controls then had no card
            //   to be on: anything that went through the current card
            //   before that (the number of controls of the stack, this
            //   background, saving it) went through none, and the engine
            //   crashed (a fuzzed stack file, December 2026:
            //   tests/lcs-input-files/damaged-stacks/no-card.livecode).
            if (cards == nil)
            {
                curcard = cards = MCTemplatesGetCard()->clone(False, False);
                cards->setparent(this);
            }

            return IO_NORMAL;
		}
	}
}

IO_stat MCStack::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	uint32_t t_size, t_flags;
	t_size = 0;
	t_flags = 0;

	// The extended data area for a stack is:
	//    taginfo tag
	//    if origininfo then
	//      uint32_t origin_info

	// MW-2013-03-28: The origininfo is no longer emitted into the stackfile as it
	//   serves no purpose. (There used to be code emitting it here!)

	IO_stat t_stat;
	t_stat = p_stream . WriteTag(t_flags, t_size);
	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedsave(p_stream, p_part, p_version);

	return t_stat;
}

IO_stat MCStack::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;
	
	// MW-2012-02-17: [[ LogFonts ]] Build the logical font table for the stack and
	//   its children.
	MCLogicalFontTableBuild(this, 0, p_version);

	if (editing != NULL)
		stopedit();
	
	if (linkatts != NULL)
		flags |= F_LINK_ATTS;
	else
		flags &= ~F_LINK_ATTS;
	
	if (!MCStringIsEmpty(title))
		flags |= F_TITLE;
	else
		flags &= ~F_TITLE;

	// MW-2013-03-28: Make sure we never save a stack with F_CANT_STANDALONE set.
	flags &= ~F_CANT_STANDALONE;
	
//---- 2.7+:
//  . F_OPAQUE now valid -  previous versions must be true
	uint4 t_old_flags;
	if (p_version < kMCStackFileFormatVersion_2_7)
	{
		t_old_flags = flags;
		flags |= F_OPAQUE;
	}
//----
	
	// Store the current rect, fetching the old_rect if fullscreen.
	MCRectangle t_rect_to_restore;
	t_rect_to_restore = rect;
	if (is_fullscreen())
		rect = old_rect;

	if ((stat = IO_write_uint1(OT_STACK, stream)) != IO_NORMAL)
		return stat;

	// MW-2009-06-30: We always write out an extended data block for the
	//   stack as we always want to store the full origin info.
	// MW-2011-09-12: [[ MacScroll ]] As the scroll is a transient thing,
	//   we don't want to apply it to the rect that we save, so temporarily
	//   adjust around object save. 
	rect . height += getscroll();
	stat = MCObject::save(stream, p_part, true, p_version);
	rect = t_rect_to_restore;
	if (stat != IO_NORMAL)
		return stat;
	
	// MW-2013-11-20: [[ UnicodeFileFormat ]] These are for backwards compatibility
	//   so legacy.
	if ((stat = IO_write_cstring_legacy(NULL, stream, 2)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_cstring_legacy(NULL, stream, 2)) != IO_NORMAL)
		return stat;

//---- 2.7+:
	if (p_version < kMCStackFileFormatVersion_2_7)
	{
		flags = t_old_flags;
	}
//
	
	stat = save_stack(stream, p_part, p_force_ext, p_version);
	
	return stat;
}

IO_stat MCStack::save_stack(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;
	
	if ((stat = IO_write_uint4(iconid, stream)) != IO_NORMAL)
		return stat;
	if (flags & F_TITLE)
	{
		// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
		if (p_version >= kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_write_stringref_new(title, stream, true)) != IO_NORMAL)
				return stat;
		}
		else if (p_version >= kMCStackFileFormatVersion_5_5)
		{
			// MW-2012-03-04: [[ StackFile5500 ]] If the stackfile version is 5.5, then
			//   write out UTF-8 directly.
			if ((stat = IO_write_stringref_legacy_utf8(title, stream)) != IO_NORMAL)
				return stat;
		}
		else
        {
            if ((stat = IO_write_stringref_legacy(title, stream, false)) != IO_NORMAL)
				return stat;
		}
	}
	if (flags & F_DECORATIONS)
	{
		if ((stat = IO_write_uint2(decorations, stream)) != IO_NORMAL)
			return stat;
		if (!(decorations & WD_WDEF) && decorations & WD_SHAPE)
			if ((stat = IO_write_uint4(windowshapeid, stream)) != IO_NORMAL)
				return stat;
	}
	if (flags & F_RESIZABLE)
	{
		if ((stat = IO_write_uint2(minwidth, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(minheight, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(maxwidth, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(maxheight, stream)) != IO_NORMAL)
			return stat;
    }
	
	// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
    if ((stat = IO_write_stringref_new(externalfiles, stream, p_version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
		return stat;

	// MW-2012-02-17: [[ LogFonts ]] Save the stack's logical font table.
	if ((stat = MCLogicalFontTableSave(stream, p_version)) != IO_NORMAL)
		return stat;
	
	// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
	if (flags & F_STACK_FILES)
	{
		MCAutoStringRef t_sf;
		if (!getstackfiles(&t_sf))
			return IO_ERROR;
		if ((stat = IO_write_stringref_new(*t_sf, stream, p_version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
			return stat;
	}
	
	// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
	if (flags & F_MENU_BAR)
		if ((stat = IO_write_nameref_new(_menubar, stream, p_version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
			return stat;
	
	if (flags & F_LINK_ATTS)
	{
        // linkatts color names may be nil.
        
		// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
        if ((stat = IO_write_mccolor(linkatts->color, stream)) != IO_NORMAL
            || (stat = IO_write_stringref_new(linkatts->colorname != nil ? linkatts->colorname : kMCEmptyString, stream, p_version >= kMCStackFileFormatVersion_7_0)) != IO_NORMAL)
			return stat;
		
		// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
        if ((stat = IO_write_mccolor(linkatts->hilitecolor, stream)) != IO_NORMAL
                || (stat=IO_write_stringref_new(linkatts->hilitecolorname != nil ? linkatts->hilitecolorname : kMCEmptyString, stream, p_version >= kMCStackFileFormatVersion_7_0))!=IO_NORMAL)
			return stat;
		
		// MW-2013-11-20: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode.
        if ((stat = IO_write_mccolor(linkatts->visitedcolor, stream)) != IO_NORMAL
                || (stat=IO_write_stringref_new(linkatts->visitedcolorname != nil ? linkatts->visitedcolorname : kMCEmptyString, stream, p_version >= kMCStackFileFormatVersion_7_0))!=IO_NORMAL)
			return stat;
		
		if ((stat = IO_write_uint1(linkatts->underline, stream)) != IO_NORMAL)
			return stat;
	}
	if ((stat = savepropsets(stream, p_version)) != IO_NORMAL)
		return stat;
	if (cards != NULL)
	{
		MCCard *cptr = cards;
		do
		{
			if ((stat = cptr->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
				return stat;
			cptr = (MCCard *)cptr->next();
		}
		while (cptr != cards);
	}
	if (controls != NULL)
	{
		MCControl *cptr = controls;
		do
		{
			if ((stat = cptr->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
				return stat;
			cptr = (MCControl *)cptr->next();
		}
		while (cptr != controls);
	}
	if (aclips != NULL)
	{
		MCAudioClip *acptr = aclips;
		do
		{
			if ((stat = acptr->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
				return stat;
			acptr = (MCAudioClip *)acptr->next();
		}
		while (acptr != aclips);
	}
	if (vclips != NULL)
	{
		MCVideoClip *vptr = vclips;
		do
		{
			if ((stat = vptr->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
				return stat;
			vptr = (MCVideoClip *)vptr->next();
		}
		while (vptr != vclips);
	}
	if (substacks != NULL)
	{
		MCStack *sptr = substacks;
		do
		{
			if ((stat = sptr->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
				return stat;
			sptr = (MCStack *)sptr->nptr;
		}
		while (sptr != substacks);
	}

	return IO_NORMAL;
}

// MW-2009-01-28: [[ Inherited parentScripts ]]
// This method returns false if there was not enough memory to complete the
// resolution.
bool MCStack::resolveparentscripts(void)
{
	// MW-2010-01-08: [[ Bug 8280 ]] Make sure the stack resolves its own behavior!
	resolveparentscript();

	if (cards != NULL)
	{
		MCCard *t_card;
		t_card = cards;
		do
		{
			if (!t_card -> resolveparentscript())
				return false;
			t_card = t_card -> next();
		}
		while(t_card != cards);
	}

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

	if (substacks != NULL)
	{
		MCStack *t_substack;
		t_substack = substacks;
		do
		{
			if (!t_substack -> resolveparentscripts())
				return false;
			t_substack = t_substack -> next();
		}
		while(t_substack != substacks);
	}

	return true;
}

////////////////////////////////////////////////////////////////////////////////

struct MCGroupPlacementCount
{
	uint4 id;
	uint4 count;
	MCControl *group;
};

static int32_t MCGroupPlacementCountCompare(const void *a, const void *b)
{
	return ((MCGroupPlacementCount *)a) -> id - ((MCGroupPlacementCount *)b) -> id;
}

// MW-2011-08-09: [[ Groups ]] This method ensures that F_GROUP_SHARED is set
//   appropriately on all shared groups. This process is run on every stack
//   after load - note that it only ever *sets* F_GROUP_SHARED, it doesn't
//   ever unset it.
void MCStack::checksharedgroups(void)
{
	// No cards means nothing to do.
	if (cards == nil || controls == nil)
		return;

	MCGroupPlacementCount *t_groups;
	uint32_t t_group_count;
	t_groups = nil;
	t_group_count = 0;
	
	// First make a list of all the non-shared groups on the stack (we don't need
	// to consider shared groups as we might be turning groups into sg's as a result
	// of this method!).
	MCControl *t_control;
	t_control = controls;
	do
	{
		if (t_control -> gettype() == CT_GROUP && !static_cast<MCGroup *>(t_control) -> isshared())
        {
			if (MCMemoryResizeArray(t_group_count + 1, t_groups, t_group_count))
			{
				t_groups[t_group_count - 1] . id = t_control -> getid();
				t_groups[t_group_count - 1] . group = t_control;
			}
			else
			{
				// If resizing the array failed, then we must use a quadratic
				// algorithm for checking.
				MCMemoryDeleteArray(t_groups);
				checksharedgroups_slow();
				return;
			}
        }
		t_control = t_control -> next();
	}
	while(t_control != controls);
	
	// Sort the list of groups by id
	qsort(t_groups, t_group_count, sizeof(MCGroupPlacementCount), MCGroupPlacementCountCompare);
	
	// Next loop through all cards, and their objptrs
	MCCard *t_card;
	t_card = cards;
	do
	{
		MCObjptr *t_refs;
		t_refs = t_card -> getobjptrs();
		if (t_refs != nil)
		{
			MCObjptr *t_ref;
			t_ref = t_refs;
			do
			{
				uint4 t_id;
				t_id = t_ref -> getid();
				
				MCGroupPlacementCount t_key;
				t_key . id = t_id;
				t_key . count = 0;
				t_key . group = nil;
				
				MCGroupPlacementCount *t_group;
				t_group = (MCGroupPlacementCount *)bsearch(&t_key, t_groups, t_group_count, sizeof(MCGroupPlacementCount), MCGroupPlacementCountCompare);
				if (t_group != nil)
					t_group -> count += 1;
				
				t_ref = t_ref -> next();
			}
			while(t_ref != t_refs);
		}
		
		t_card = t_card -> next();
	}
	while(t_card != cards);

	// Loop through all the unshared groups we listed before, applying the shared
	// flag for any that do not have a count of 1.
	for(uint32_t i = 0; i < t_group_count; i++)
		if (t_groups[i] . count != 1)
			t_groups[i] . group -> setflag(True, F_GROUP_SHARED);
	
	MCMemoryDeleteArray(t_groups);
}

// This method performs the same task as 'checksharedgroups' except that it uses
// no extra memory to do so.
void MCStack::checksharedgroups_slow(void)
{
	// Loop over all controls in the stack.
	MCControl *t_control;
	t_control = controls;
	do
	{
		// Check to see if the current control is a group.
		MCGroup *t_group;
		t_group = nil;
		if (t_control -> gettype() == CT_GROUP)
			t_group = static_cast<MCGroup *>(t_control);

		// Advance 't_control' (so we can use continue for fall through).
		t_control = t_control -> next();

		// If this wasn't a group, continue.
		if (t_group == nil)
			continue;

		// If the group is already shared, continue.
		if (t_group -> isshared())
			continue;

		// The number of finds of the group we've had.
		int t_found;
		t_found = 0;

		// Loop through all cards.
		MCCard *t_card;
		t_card = cards;
		do
		{
			// Look to see if the group is on the card.
			if (t_card -> getchildid(t_group -> getid()))
			{
				t_found += 1;

				// If we've found the group more than once, we need search no
				// more.
				if (t_found > 1)
					break;
			}

			// Advance to the next card
			t_card = t_card -> next();
		}
		while(t_card != cards);

		// If the group was not found, or it was found more than once it must
		// be shared.
		if (t_found != 1)
			t_group -> setflag(True, F_GROUP_SHARED);
	}
	while(t_control != controls);
}

////////////////////////////////////////////////////////////////////////////////

/* OXT-Beyond: the stack keeps its hyperTalkCompatible as a custom
 * property of that name in its unnamed set, so the file format does not
 * change and an engine without the property keeps the stack's other
 * behaviour. Read with messages locked, as no script of the stack may run
 * while it loads. */
void MCStack::loadhypertalkcompatible(void)
{
	m_hypertalk_compatible = false;
	if (props == nil)
		return;

	bool t_old_lock = MClockmessages;
	MClockmessages = true;
	MCExecValue t_value;
	MCExecContext ctxt(nil, nil, nil);
	bool t_got = getcustomprop(ctxt, kMCEmptyName, MCNAME("hyperTalkCompatible"), nil, t_value);
	MClockmessages = t_old_lock;
	if (!t_got)
		return;

	bool t_compatible = false;
	MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value, kMCExecValueTypeBool, &t_compatible);
	if (!ctxt . HasError())
		m_hypertalk_compatible = t_compatible;
}

////////////////////////////////////////////////////////////////////////////////

void MCDispatch::resolveparentscripts()
{
    if (stacks != NULL)
    {
        MCStack* t_stack = stacks;
        do
        {
            if (t_stack -> getextendedstate(ECS_USES_PARENTSCRIPTS))
                t_stack -> resolveparentscripts();
            
            t_stack = t_stack->next();
        }
        while(t_stack != stacks);
    }
}
