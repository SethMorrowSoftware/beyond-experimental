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
   Seth Morrow (2026), Emily-Elizabeth Howard (2026) and Tom Perry (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "aclip.h"
#include "dispatch.h"
#include "mccontrol.h"
#include "stack.h"
#include "util.h"
#include "vclip.h"

////////////////////////////////////////////////////////////////////////////////

// The objects of a stack, and finding one of them by its id or its name: in the stack, then in its
// main stack and the substacks of that, then in all other stacks that are open.

uint4 MCStack::newid()
{
	return ++obj_id;
}

MCControl *MCStack::getcontrolname(Chunk_term type, MCNameRef p_name)
{
	if (controls == NULL)
		return NULL;
	MCControl *tobj = controls;
	do
	{
		MCControl *foundobj = tobj->findname(type, p_name);
		if (foundobj != NULL)
			return foundobj;
		tobj = (MCControl *)tobj->next();
	}
	while (tobj != controls);
	return NULL;
}

MCObject *MCStack::getAVid(Chunk_term type, uint4 inid)
{
	MCObject *objs;
	if (type == CT_AUDIO_CLIP)
		objs = aclips;
	else
		objs = vclips;
	if (objs == NULL)
		return NULL;
	MCObject *tobj = objs;
	do
	{
		if (tobj->getid() == inid)
			return tobj;
		tobj = tobj->next();
	}
	while (tobj != objs);
	return NULL;
}

bool MCStack::getAVname(Chunk_term type, MCNameRef p_name, MCObject*& r_object)
{
	MCObject *objs;
	if (type == CT_AUDIO_CLIP)
		objs = aclips;
	else
		objs = vclips;
	if (objs == NULL)
		return false;
	MCObject *tobj = objs;

    // AL-2014-05-27: [[ Bug 12530 ]] Expression for audio or video clip can be numerical
    uint2 t_num;
    if (MCU_stoui2(MCNameGetString(p_name), t_num))
    {
        --t_num;
        while (t_num--)
        {
            tobj = tobj->next();
            if (tobj == objs)
                return false;
        }
        r_object = tobj;
        return true;
    }
    
	do
	{
		if (MCU_matchname(p_name, type, tobj->getname()))
        {
			r_object = tobj;
            return true;
        }
		tobj = tobj->next();
	}
	while (tobj != objs);
	return false;
}

MCObject *MCStack::getsubstackobjid(Chunk_term type, uint4 inid)
{
	MCStack *sptr = this;
	MCObject *optr = NULL;
	if (!MCdispatcher->ismainstack(this))
		sptr = parent->getstack();
	if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
		optr = sptr->getAVid(type, inid);
	else
		optr = sptr->getcontrolid(type, inid);
	if (optr != NULL)
		return optr;
	if (sptr->substacks != NULL)
	{
		MCStack *tptr = sptr->substacks;
		do
		{
			if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
				optr = tptr->getAVid(type, inid);
			else
				optr = tptr->getcontrolid(type, inid);
			if (optr != NULL)
				return optr;
			tptr = (MCStack *)tptr->next();
		}
		while (tptr != sptr->substacks);
	}
	return NULL;
}

MCObject *MCStack::getobjid(Chunk_term type, uint4 inid)
{
	if (inid == 0)
		return NULL;
	MCObject *optr = NULL;
	if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
		optr = getAVid(type, inid);
	else
		optr = getcontrolid(type, inid);
	if (optr != NULL)
		return optr;
	if ((optr = getsubstackobjid(type, inid)) != NULL)
		return optr;
	else
		return MCdispatcher->getobjid(type, inid);
}

MCObject *MCStack::getsubstackobjname(Chunk_term type, MCNameRef p_name)
{
	MCStack *sptr = this;
	MCObject *optr = NULL;
	if (!MCdispatcher->ismainstack(this))
		sptr = parent->getstack();
	if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
	{
		/* UNCHECKED */ sptr->getAVname(type, p_name, optr);
	}
	else
		optr = sptr->getcontrolname(type, p_name);
	if (optr != NULL)
		return optr;
	if (sptr->substacks != NULL)
	{
		MCStack *tptr = sptr->substacks;
		do
		{
			if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
			{
				/* UNCHECKED */ tptr->getAVname(type, p_name, optr);
			}
			else
				optr = tptr->getcontrolname(type, p_name);
			if (optr != NULL)
				return optr;
			tptr = (MCStack *)tptr->next();
		}
		while (tptr != sptr->substacks);
	}
	return NULL;
}

MCObject *MCDispatch::getobjid(Chunk_term type, uint4 inid)
{
	if (stacks != NULL)
	{
		MCStack *tstk = stacks;
		do
		{
			MCObject *optr;
			if ((optr = tstk->getsubstackobjid(type, inid)) != NULL)
				return optr;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}
	return NULL;
}

////////////////////////////////////////////////////////////////////////////////
