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
#include "parsedef.h"
#include "filedefs.h"
#include "objdefs.h"
#include "mcio.h"

#include "object.h"
#include "cdata.h"
#include "field.h"
#include "paragraf.h"

MCCdata::MCCdata() :
  id(0),
  data(nil)
{
}

MCCdata::MCCdata(const MCCdata &cref) :
  MCDLlist(cref)
{
	// Ensure that the paragraphs of the cloned data have their parent field
	// set to nil - this will catch attempts to use them without properly
	// setting the parent first.
	CloneData(cref, nil);
}

MCCdata::MCCdata(const MCCdata& cref, MCField* p_new_owner) :
  MCDLlist(cref)
{
	CloneData(cref, p_new_owner);
}

void MCCdata::CloneData(const MCCdata& cref, MCField* p_new_owner)
{
	id = cref.id;
	if (cref.data != NULL && cref.data != (void *)1)
	{
		if (id & COMPACT_PARAGRAPHS)
		{
			// OXT-Beyond: the compact text is a C string from the C heap
			//   (IO_read_cstring_legacy), as is this copy of it; it was a
			//   strclone (new[]) and freed with delete
			char *t_copy = nil;
			/* UNCHECKED */ MCCStringClone((const char *)cref.data, t_copy);
			data = t_copy;
		}
		else
		{
			MCParagraph *paragraphs = NULL;
			MCParagraph *tptr = (MCParagraph *)cref.data;
			do
			{
				// Clone the paragraph
				MCParagraph *newparagraph = new (nothrow) MCParagraph(*tptr);
				newparagraph->setparent(p_new_owner);
				
				newparagraph->appendto(paragraphs);
				tptr = (MCParagraph *)tptr->next();
			}
			while (tptr != cref.data);
			data = paragraphs;
		}
	}
	else
		data = cref.data;
}

MCCdata::MCCdata(uint4 newid)
{
	id = newid;
	data = NULL;
}

MCCdata::~MCCdata()
{
	if (data != NULL && data != (void *)1)
	{
		if (id & COMPACT_PARAGRAPHS)
			MCMemoryDeallocate(data);
		else
		{
			MCParagraph *paragraphs = (MCParagraph *)data;
			while (paragraphs != NULL)
			{
				MCParagraph *pptr = (MCParagraph *)paragraphs->remove
				                    (paragraphs);
				delete pptr;
			}
		}
	}
}

uint4 MCCdata::getid()
{
	return (id & ~COMPACT_PARAGRAPHS);
}

void MCCdata::setid(uint4 newid)
{
	id = newid | (id & COMPACT_PARAGRAPHS);
}

MCParagraph *MCCdata::getparagraphs()
{
	MCParagraph *paragraphs;
	if (id & COMPACT_PARAGRAPHS)
	{
		paragraphs = NULL;
		char *eptr = (char *)data;
		// OXT-Beyond: An empty string is read as nil, and strtok(nil) goes on
		//   from whatever string strtok last had, or from nil (a crash). With
		//   no string there is no paragraph: the field is empty, as below.
		//   (data, not eptr: eptr is nil from the second line on, which is
		//   how strtok is asked for the next line of the same string.)
		while (data != NULL && (eptr = strtok(eptr, "\n")) != NULL)
		{
			MCParagraph *tpgptr = new (nothrow) MCParagraph;
			tpgptr->appendto(paragraphs);
			uint2 l = strlen(eptr) + 1;
			/* UNCHECKED */ MCAutoPointer<char_t[]> sptr =
				new (nothrow) char_t[l];
			memcpy(sptr.Get(), eptr, l);
			MCAutoStringRef t_string;
			/* UNCHECKED */ MCStringCreateWithNativeChars(sptr.Get(), l,
			                                              &t_string);
			tpgptr->settext(*t_string);
			eptr = NULL;
		}
		MCMemoryDeallocate(data);
		data = paragraphs;
		id &= ~COMPACT_PARAGRAPHS;
	}
	if (data == NULL)
		data = paragraphs = new (nothrow) MCParagraph;
	else
		paragraphs = (MCParagraph *)data;
	return paragraphs;
}

void MCCdata::setparagraphs(MCParagraph *&newpar)
{
	id &= ~COMPACT_PARAGRAPHS;
	data = newpar;
}

Boolean MCCdata::getset()
{
	return data != NULL;
}

void MCCdata::setset(Boolean newset)
{
	data = (void *)(newset != 0);
}
