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
#include "oxtio.h"

#include "globals.h"
#include "stack.h"
#include "image.h"
#include "param.h"
#include "exec.h"

#include "mblsyntax.h"

#include "mblcontact.h"

////////////////////////////////////////////////////////////////////////////////

bool OXTContactAddProperty(OXTArrayRef p_contact, OXTNameRef p_property, OXTStringRef p_value)
{   
    return OXTArrayStoreValue(p_contact, false, p_property, p_value);
}

bool OXTContactAddPropertyWithLabel(OXTArrayRef p_contact, OXTNameRef p_property, OXTNameRef p_label, OXTValueRef p_value)
{
    // AL-2015-05-14: [[ Bug 15371 ]] mobileGetContactData fails when there are multiple labels of the same property
    bool t_success;
    t_success = true;
    
	OXTValueRef t_element;
	OXTValueRef t_array;
    // SN-2014-11-17: [[ Bug 14016 ]] Creates the properties array, if it does not exist for this contact.
	if (!OXTArrayFetchValue(p_contact, false, p_property, t_array) || !OXTValueIsArray(t_array) || !OXTArrayIsMutable((OXTArrayRef)t_array))
    {
        OXTAutoArrayRef t_property_array;
       
        t_success = OXTArrayCreateMutable(&t_property_array);
        
        if (t_success)
            t_success = OXTArrayStoreValue(p_contact, false, p_property, *t_property_array);
        
        // Fetch the array (no need to release).
        if (t_success)
            t_success = OXTArrayFetchValue(p_contact, false, p_property, t_array);
    }
    
    // SN-2014-11-17:[[ Bug 14016 ]] Create the labels array of this property, if it does not exist already.
    if (t_success && (!OXTArrayFetchValue((OXTArrayRef)t_array, false, p_label, t_element) || !OXTValueIsArray(t_element) || !OXTArrayIsMutable((OXTArrayRef)t_element)))
    {
        OXTAutoArrayRef t_label_array;
        
        if (t_success)
            t_success = OXTArrayCreateMutable(&t_label_array);
        
        if (t_success)
            t_success = OXTArrayStoreValue((OXTArrayRef)t_array, false, p_label, *t_label_array);
        
        // Fetch the array (no need to release).
        if (t_success)
            t_success = OXTArrayFetchValue((OXTArrayRef)t_array, false, p_label, t_element);
    }
	
    // Stop here if we don't have the element where to store the value.
    if (!t_success)
        return false;
    
	uindex_t t_index = 1;
	if (!OXTValueIsArray(t_element))
		t_index = 1;
	else
		t_index = OXTArrayGetCount((OXTArrayRef)t_element) + 1;
	
    
    return OXTArrayStoreValueAtIndex((OXTArrayRef)t_element, t_index, p_value);
}

////////////////////////////////////////////////////////////////////////////////

