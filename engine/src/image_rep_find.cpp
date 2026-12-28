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

#include "filepath.h"
#include "image.h"
#include "image_rep.h"
#include "module-resources.h"
#include "osspec.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// The picture that a filename, an address or the name of a resource means

bool MCImageGetRepForReferenceWithStackContext(MCStringRef p_reference, MCStack *p_stack, MCImageRep *&r_rep)
{
	bool t_success = true;
	
	MCImageRep *t_rep;
	t_rep = nil;
	
    MCAutoStringRef t_prefixless;
	// skip over any file: / binfile: url prefix
	if (MCStringBeginsWith(p_reference, MCSTR("file:"), kMCStringOptionCompareCaseless))
    {
		MCStringCopySubstring(p_reference, MCRangeMake(5, UINDEX_MAX), &t_prefixless);
        p_reference = *t_prefixless;
    }
	else if (MCStringBeginsWith(p_reference, MCSTR("binfile:"), kMCStringOptionCompareCaseless))
    {
		MCStringCopySubstring(p_reference, MCRangeMake(8, UINDEX_MAX), &t_prefixless);
        p_reference = *t_prefixless;
    }

	if (MCPathIsRemoteURL(p_reference))
		t_success = MCImageRepGetReferenced(p_reference, t_rep);
	else
		t_success = MCImageGetRepForFileWithStackContext(p_reference, p_stack, t_rep);
	
	if (t_success)
		r_rep = t_rep;
	
	return t_success;
}

bool MCImageGetRepForFileWithStackContext(MCStringRef p_filename, MCStack *p_stack, MCImageRep *&r_rep)
{
	bool t_success;
	t_success = true;
	
	MCImageRep *t_rep;
	t_rep = nil;
	
	// with local filenames, first check if absolute path
	if (MCPathIsAbsolute(p_filename))
		t_success = MCImageRepGetDensityMapped(p_filename, t_rep);
	else
	{
		// else try to resolve from stack file location
		MCAutoStringRef t_path;
		t_success = p_stack->resolve_relative_path(p_filename, &t_path);
		if (t_success && MCS_exists(*t_path, True))
			t_success = MCImageRepGetDensityMapped(*t_path, t_rep);
		
		// else try to resolve from current folder
		if (t_success && t_rep == nil)
		{
			MCAutoStringRef t_resolved;
			t_success = MCS_resolvepath(p_filename, &t_resolved);
			if (t_success)
				t_success = MCImageRepGetDensityMapped(*t_resolved, t_rep);
		}
	}
	
	if (t_success)
		r_rep = t_rep;
	
	return t_success;
}

bool MCImageGetRepForResource(MCStringRef p_resource_file, MCImageRep *&r_rep)
{
	MCAutoStringRef t_path;
	if (!MCResourceResolvePath(p_resource_file, &t_path))
		return false;
	
	return MCImageRepGetDensityMapped(*t_path, r_rep);
}

////////////////////////////////////////////////////////////////////////////////
