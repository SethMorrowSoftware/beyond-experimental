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
   Seth Morrow (2026), Tom Perry (2026) and docmeth02 (2026); its Git
   history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"
#include "exec.h"
#include "globals.h"
#include "image.h"
#include "currentstacks.h"
#include "scriptcontexts.h"
#include "scriptresult.h"
#include "stack.h"
#include "stack-host.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// A stack or an object that a script names, in all the stacks that are in memory. The image of a
// URL is one too: it stays here for as long as something shows it.

MCImage *MCDispatch::imagecache;

MCStack *MCDispatch::findstackname(MCNameRef p_name)
{
	if (p_name == nil || MCNameIsEmpty(p_name))
		return NULL;

	MCStack *tstk = stacks;
	if (tstk != NULL)
	{
		do
		{
			MCStack *foundstk;
			if ((foundstk = (MCStack *)tstk->findsubstackname(p_name)) != NULL)
				return foundstk;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}

	tstk = stacks;
	if (tstk != NULL)
	{
		do
		{
			MCStack *foundstk;
			if ((foundstk = (MCStack *)tstk->findstackfile(p_name)) != NULL)
				return foundstk;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}

	if (!MCStackGetHost() -> LoadStack(MCNameGetString(p_name), tstk))
	{
		MCAutoStringRef t_name;
		/* UNCHECKED */ MCStringMutableCopy(MCNameGetString(p_name), &t_name);
		/* UNCHECKED */ MCStringLowercase(*t_name, kMCLocaleBasic);
		
		// Remove all special characters from the input string
		// TODO: what about other 'special' chars added by unicode?
        //  => the unicode chars shouldn't be changed
		MCStringRef t_replace = MCSTR("\r\n\t *?<>/\\()[]{}|'`\"");
        uindex_t t_offset;
		for (uindex_t i = 0; i < MCStringGetLength(*t_name); i++)
		{
			if (MCStringFirstIndexOfChar(t_replace, MCStringGetCharAtIndex(*t_name, i), 0, kMCStringOptionCompareExact, t_offset))
				/* UNCHECKED */ MCStringReplace(*t_name, MCRangeMake(i, 1), MCSTR("_"));
		}
		
		MCAutoStringRef t_name_mc;
		/* UNCHECKED */ MCStringFormat(&t_name_mc, "%@.mc", *t_name);
		if (!MCStackGetHost() -> LoadStack(*t_name_mc, tstk))
		{
			MCAutoStringRef t_name_rev;
			/* UNCHECKED */ MCStringFormat(&t_name_rev, "%@.rev", *t_name);
			if (!MCStackGetHost() -> LoadStack(*t_name_rev, tstk))
				return NULL;
		}
	}

	return tstk;
}

MCStack *MCDispatch::findstackid(uint4 fid)
{
	if (fid == 0)
		return NULL;
	MCStack *tstk = stacks;
	do
	{
		MCStack *foundstk;
		if ((foundstk = (MCStack *)tstk->findsubstackid(fid)) != NULL)
			return foundstk;
		tstk = (MCStack *)tstk->next();
	}
	while (tstk != stacks);
	return NULL;
}

MCObject *MCDispatch::getobjname(Chunk_term type, MCNameRef p_name)
{
	if (stacks != NULL)
	{
		MCStack *tstk = stacks;
		do
		{
			MCObject *optr;
			if ((optr = tstk->getsubstackobjname(type, p_name)) != NULL)
				return optr;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}

	if (type == CT_IMAGE)
	{
		MCNewAutoNameRef t_image_name;
        uindex_t t_colon;
        t_colon = 0;
        if (MCStringFirstIndexOfChar(MCNameGetString(p_name), ':', 0, kMCCompareExact, t_colon))
			/* UNCHECKED */ t_image_name = MCValueRetain(p_name);
		
		MCImage *iptr = imagecache;
		if (iptr != NULL)
		{
			do
			{
check:
				if (*t_image_name != nil && iptr -> hasname(*t_image_name))
					return iptr;
				if (!iptr->getopened())
				{
					iptr->remove(imagecache);
					delete iptr;
					iptr = imagecache;
					if (iptr == NULL)
						break;
					goto check;
				}
				iptr = (MCImage *)iptr->next();
			}
			while (iptr != imagecache);
		}

        uindex_t t_second_colon;
        if (MCStringFirstIndexOfChar(MCNameGetString(p_name), ':', t_colon, kMCCompareExact, t_second_colon))
		{
            MCExecContext default_ctxt(MCDefaultStackGet(), nil, nil);
            MCExecContext *ctxt = MCScriptCaller::Get();
            if (ctxt == nil)
                ctxt = &default_ctxt;
            default_ctxt . SetTheResultToEmpty();

            MCAutoValueRef t_output;
            MCU_geturl(*ctxt, MCNameGetString(p_name), &t_output);
            // SN-2014-05-09 [[ Bug 12409 ]] Fields in LC 7 fail to display binfile url imagesource
            // isempty is not what we want to use, since it returns false for a cleared result
			if (MCScriptResultIsClear() || MCScriptResultIsEmpty())
            {
                MCAutoDataRef t_data;

                if (MCValueGetTypeCode(*t_output) == kMCValueTypeCodeData)
                {
                    t_data = (MCDataRef)*t_output;
                }
                else
                {
                    MCAutoStringRef t_output_str;
                    /* UNCHECKED */ ctxt -> ConvertToString(*t_output, &t_output_str);
                    
                    if (MCStringIsNative(*t_output_str))
                    {
                        const char_t *t_bytes = MCStringGetNativeCharPtr(*t_output_str);
                        MCDataCreateWithBytes((byte_t*)t_bytes, MCStringGetLength(*t_output_str), &t_data);
                    }
                    else
                    {
                        const unichar_t *t_bytes = MCStringGetCharPtr(*t_output_str);
                        MCDataCreateWithBytes((byte_t*)t_bytes, MCStringGetLength(*t_output_str) * 2, &t_data);
                    }
                }
                
				iptr = new (nothrow) MCImage;
                iptr->appendto(imagecache);
                iptr->SetText(*ctxt, *t_data);
				iptr->setname(*t_image_name);
				return iptr;
			}
		}
	}
	return NULL;
}

////////////////////////////////////////////////////////////////////////////////
