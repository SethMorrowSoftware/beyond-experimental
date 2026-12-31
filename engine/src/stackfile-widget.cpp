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

// Widgets in a stack file. The other controls are in stackfile-button.cpp, stackfile-controls.cpp,
// stackfile-field.cpp, stackfile-media.cpp and stackfile-scrollbar.cpp.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtio.h"

#include "widget.h"
#include "objectstream.h"
#include "globals.h"
#include "stackfileformat.h"

////////////////////////////////////////////////////////////////////////////////

uint32_t OXTWidget::getminimumstackfileversion(void)
{
	return kOXTStackFileFormatVersion_8_0;
}

IO_stat OXTWidget::load(IO_handle p_stream, uint32_t p_version)
{
	IO_stat t_stat;
    
	if ((t_stat = OXTObject::load(p_stream, p_version)) != IO_NORMAL)
		return checkloadstat(t_stat);
    
    OXTNewAutoNameRef t_kind;
    if ((t_stat = IO_read_nameref_new(&t_kind, p_stream, true)) != IO_NORMAL)
        return checkloadstat(t_stat);
    
    OXTAutoValueRef t_rep;
    if ((t_stat = IO_read_valueref_new(&t_rep, p_stream)) != IO_NORMAL)
        return checkloadstat(t_stat);
    
    if (t_stat == IO_NORMAL)
    {
        OXTValueRef t_actual_rep;
        if (*t_rep != kOXTNull)
            t_actual_rep = *t_rep;
        else
            t_actual_rep = nil;
        
        bind(*t_kind, t_actual_rep);
    }
    
	if ((t_stat = loadpropsets(p_stream, p_version)) != IO_NORMAL)
		return checkloadstat(t_stat);
    
    return checkloadstat(t_stat);
}

IO_stat OXTWidget::save(IO_handle p_stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	/* If the file format doesn't support widgets, skip the widget */
	if (p_version < kOXTStackFileFormatVersion_8_0)
	{
		return IO_NORMAL;
	}

    // Make the widget generate a rep.
	OXTAutoValueRef t_rep;
	if (m_widget != nil)
    {
		OXTWidgetOnSave(m_widget, &t_rep);
        // A widget might not have an OnSave handler (e.g. colorswatch widget)
        if (*t_rep == nil)
            t_rep = kOXTNull;
    }
	else if (m_rep != nil)
		t_rep = m_rep;
	else
	{
		// If the rep is nil, then an error must have been thrown, so we still
		// save, but without any state for this widget.
		t_rep = kOXTNull;
	}
	
    // The state of the IO.
    IO_stat t_stat;
    
    // First the widget code.
    if ((t_stat = IO_write_uint1(OT_WIDGET, p_stream)) != IO_NORMAL)
        return t_stat;
    
    // Save the object state.
    if ((t_stat = OXTObject::save(p_stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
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
