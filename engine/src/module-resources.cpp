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

#include "module-resources.h"
#include "libscript/script.h"

#include "filepath.h"
#include "foundation-auto.h"

extern bool OXTEngineLookupResourcePathForModule(OXTScriptModuleRef p_module, OXTStringRef &r_resource_path);

bool OXTResourceResolvePath(OXTStringRef p_name, OXTStringRef &r_path)
{
	OXTScriptModuleRef t_module;
	t_module = OXTScriptGetCurrentModule();
	if (t_module == nil)
		return false;
	
	OXTAutoStringRef t_path;
	if (!OXTEngineLookupResourcePathForModule(t_module, &t_path))
		return false;
	
	return OXTPathAppend(*t_path, p_name, r_path);
}
