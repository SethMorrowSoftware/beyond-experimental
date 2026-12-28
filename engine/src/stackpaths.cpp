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
   Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
   CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "osspec.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// Which file is meant by a path that starts at the folder of a stack's file, or at the current folder

bool MCStack::resolve_relative_path(MCStringRef p_path, MCStringRef& r_resolved)
{
    if (MCStringIsEmpty(p_path))
    {
        // PM-2015-01-26: [[ Bug 14437 ]] If we clear the player filename in the property inspector or by script, make sure we resolve empty, to prevent a crash
        r_resolved = MCValueRetain(kMCEmptyString);
		return false;
    }

	MCStringRef t_stack_filename;
	t_stack_filename = getfilename();
	if (MCStringIsEmpty(t_stack_filename))
	{
		MCStack *t_parent_stack;
		t_parent_stack = static_cast<MCStack *>(getparent());
		if (t_parent_stack != NULL)
			t_stack_filename = t_parent_stack -> getfilename();
	}

	if (!MCStringIsEmpty(t_stack_filename))
	{
		uindex_t t_slash;
        if (MCStringLastIndexOfChar(t_stack_filename, '/', UINDEX_MAX, kMCCompareExact, t_slash))
        {
            MCAutoStringRef t_new_filename;
            MCStringCreateMutable(0, &t_new_filename);
            /* UNCHECKED */ MCStringAppendSubstring(*t_new_filename, t_stack_filename, MCRangeMake(0, t_slash + 1));
                
            // If the relative path begins with "./" or ".\", we must remove this, otherwise
			// certain system calls will get confused by the path.
			if (MCStringBeginsWith(p_path, MCSTR("./"), kMCCompareExact) || MCStringBeginsWith(p_path, MCSTR(".\\"), kMCCompareExact))
				/* UNCHECKED */ MCStringAppendSubstring(*t_new_filename, p_path, MCRangeMakeMinMax(2, MCStringGetLength(p_path)));
			else
				/* UNCHECKED */ MCStringAppend(*t_new_filename, p_path);
            
			r_resolved = MCValueRetain(*t_new_filename);
			return true;
		}
	}
    
    return false;
}

// PM-2015-01-26: [[ Bug 14435 ]] Make possible to set the filename using a relative path to the default folder
bool MCStack::resolve_relative_path_to_default_folder(MCStringRef p_path, MCStringRef &r_resolved)
{
    if (MCStringIsEmpty(p_path))
		return false;
	
	// If the relative path begins with "./" or ".\", we must remove this, otherwise
    // certain system calls will get confused by the path.
    uindex_t t_start_index;
    MCAutoStringRef t_cur_dir;

    if (MCStringBeginsWith(p_path, MCSTR("./"), kMCCompareExact)
            || MCStringBeginsWith(p_path, MCSTR(".\\"), kMCCompareExact))
        t_start_index = 2;
    else
        t_start_index = 0;
	
    MCS_getcurdir(&t_cur_dir);

    MCRange t_range;
    t_range = MCRangeMakeMinMax(t_start_index, MCStringGetLength(p_path));
    return MCStringFormat(r_resolved, "%@/%*@", *t_cur_dir, &t_range, p_path);
}

// OK-2009-01-09: [[Bug 1161]]
// This function will attempt to resolve the specified filename relative to the stack
// and will either return an absolute path if the filename was found relative to the stack,
// or a copy of the original buffer. The returned buffer should be freed by the caller.
bool MCStack::resolve_filename(MCStringRef p_filename, MCStringRef& r_resolved)
{
    MCAutoStringRef t_filename;
    if (resolve_relative_path(p_filename, &t_filename))
    {
        if (MCS_exists(*t_filename, True))
        {
            r_resolved = MCValueRetain(*t_filename);
            return true;
        }
    }
    
	r_resolved = MCValueRetain(p_filename);
	return true;
}

////////////////////////////////////////////////////////////////////////////////
