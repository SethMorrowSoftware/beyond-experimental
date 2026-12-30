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
#include "mcio.h"


#include "util.h"
#include "date.h"
#include "sellst.h"
#include "stack.h"
#include "vclip.h"
#include "player.h"
#include "mcerror.h"
#include "osspec.h"

#include "globals.h"
#include "currentstacks.h"
#include "exec.h"

////////////////////////////////////////////////////////////////////////////////

MCVideoClip::MCVideoClip()
{
	scale = 1.0;
	framerate = 0;
	size = 0;
	frames = NULL;
}

MCVideoClip::MCVideoClip(const MCVideoClip &mref) : MCObject(mref)
{
	framerate = mref.framerate;
	scale = mref.scale;
	size = mref.size;
	if (mref.frames != NULL)
	{
		frames = new (nothrow) uint1[size];
		memcpy((char *)frames, (char *)mref.frames, size);
	}
	else
		frames = NULL;
}

MCVideoClip::~MCVideoClip()
{
	// OXT-Beyond: frames is made with new[] (the copy, import and load)
	delete[] frames;
}

Chunk_term MCVideoClip::gettype() const
{
	return CT_VIDEO_CLIP;
}

const char *MCVideoClip::gettypestring()
{
	return MCvideostring;
}

bool MCVideoClip::visit_self(MCObjectVisitor* p_visitor)
{
    return p_visitor -> OnVideoClip(this);
}

Boolean MCVideoClip::del(bool p_check_flag)
{
    if (!isdeletable(p_check_flag))
        return False;
    
    // OXT-Beyond: a handler of the message about it may delete it, or its stack
    MCObjectKeeper t_keeper(this);
    MCObjectDeletion t_deletion(this);
    
    getstack()->removevclip(this);
    if (isdeleted())
        return False;
    
    // OXT-Beyond: nothing may lead to it any more (MCAudioClip::del)
    removereferences();
    
    // MCObject now does things on del(), so we must make sure we finish by
    // calling its implementation.
    return MCObject::del(p_check_flag);
}

void MCVideoClip::paste(void)
{
	MCDefaultStackGet() -> appendvclip(this);
}

// A clip belongs to a stack, not to a card

void MCStack::appendvclip(MCVideoClip *vptr)
{
	vptr->appendto(vclips);
	vptr->setid(newid());
	vptr->setparent(this);
    
    // AL-2014-11-27: [[ NewIdeMEssages ]] Send newVideoclip message
    vptr->message(MCM_new_videoclip);
}

void MCStack::removevclip(MCVideoClip *vptr)
{
    // AL-2014-11-27: [[ NewIdeMEssages ]] Send deleteVideoclip message
    if (MCObjectDeletion::sends(vptr, MCM_delete_videoclip))
        vptr->message(MCM_delete_videoclip);
    // OXT-Beyond: (a handler of it may have deleted the clip)
    if (!vptr->isdeleted())
        vptr->remove(vclips);
}

MCVideoClip *MCVideoClip::clone()
{
	return new MCVideoClip(*this);
}

bool MCVideoClip::getfile(MCStringRef& r_file)
{
	if (frames != NULL)
	{
        MCAutoStringRef t_tmpfile;
        MCS_tmpnam(&t_tmpfile);
		//char *tmpfile = strclone(MCS_tmpnam());
		
		IO_handle tstream;
		if ((tstream = MCS_open(*t_tmpfile, kMCOpenFileModeWrite, False, False, 0)) == NULL)
			return false;
		IO_stat stat = IO_write(frames, sizeof(int1), size, tstream);
		MCS_close(tstream);
		if (stat != IO_NORMAL)
		{
			MCS_unlink(*t_tmpfile);
			return false;
		}
		r_file = MCValueRetain(*t_tmpfile);
		return true;
	}
	return false;
}

Boolean MCVideoClip::import(MCStringRef fname, IO_handle fstream)
{
    uindex_t t_last_slash;
    MCStringRef t_path;
    if (MCStringLastIndexOfChar(fname, PATH_SEPARATOR, UINDEX_MAX, kMCCompareExact, t_last_slash))
        /* UNCHECKED */ MCStringCopySubstring(fname, MCRangeMakeMinMax(t_last_slash + 1, MCStringGetLength(fname)), t_path);
    else
        t_path = MCValueRetain(fname);
    
	MCNewAutoNameRef t_path_name;
    /* UNCHECKED */ MCNameCreateAndRelease(t_path, &t_path_name);
	setname(*t_path_name);
	size = (uint4)MCS_fsize(fstream);
	frames = new (nothrow) uint1[size];
	if (MCS_readfixed(frames, size, fstream) != IO_NORMAL)
		return False;
	return True;
}
