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

////////////////////////////////////////////////////////////////////////////////

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "exec.h"
#include "executionerrors.h"
#include "mcerror.h"
#include "object.h"
#include "parseerrors.h"
#include "scriptpt.h"
#include "util.h"

#include "module-engine.h"

////////////////////////////////////////////////////////////////////////////////

// A property of an object, for xTalk Builder code, which has its name as text ("get property ...
// of ..."), and the error of a script, which such code has as one of its own.

/* Describes the first error in an engine error list, whose lines read
 * "code,line,column,token", using the error's text where the engine has it
 * (the IDE carries the texts, standalones don't). A line that isn't in that
 * form, such as the value of a "throw", is used as it is. The line number is
 * reduced by p_line_offset, for a script run inside a wrapper handler, and
 * left out if p_line_offset is -1. */
static bool MCEngineDescribeFirstScriptError(MCStringRef p_errors, const char *p_texts, int32_t p_line_offset, MCStringRef& r_description)
{
    MCAutoStringRef t_first, t_rest;
    if (!MCStringDivideAtChar(p_errors, '\n', kMCStringOptionCompareExact, &t_first, &t_rest))
        return false;
    
    MCAutoStringRef t_code_string, t_after_code, t_line_string, t_after_line, t_column_string, t_token;
    if (!MCStringDivideAtChar(*t_first, ',', kMCStringOptionCompareExact, &t_code_string, &t_after_code) ||
        !MCStringDivideAtChar(*t_after_code, ',', kMCStringOptionCompareExact, &t_line_string, &t_after_line) ||
        !MCStringDivideAtChar(*t_after_line, ',', kMCStringOptionCompareExact, &t_column_string, &t_token))
        return false;
    
    int4 t_code, t_line, t_column;
    if (!MCU_stoi4(*t_code_string, t_code) || t_code <= 0 ||
        !MCU_stoi4(*t_line_string, t_line) ||
        !MCU_stoi4(*t_column_string, t_column))
        return MCStringCopy(*t_first, r_description);
    
    /* The texts are one line per error code, starting with code 1. */
    const char *t_text = p_texts;
    for (int4 i = 1; i < t_code && t_text != nil; i++)
    {
        t_text = strchr(t_text, '\n');
        if (t_text != nil)
            t_text += 1;
    }
    
    MCAutoStringRef t_description;
    if (t_text != nil && *t_text != '\0' && *t_text != '\n')
    {
        const char *t_text_end = strchr(t_text, '\n');
        size_t t_text_length = t_text_end != nil ? size_t(t_text_end - t_text) : strlen(t_text);
        if (!MCStringCreateWithNativeChars((const char_t *)t_text, uindex_t(t_text_length), &t_description))
            return false;
    }
    else if (!MCStringFormat(&t_description, "error %d", t_code))
        return false;
    
    if (p_line_offset >= 0 && t_line > p_line_offset &&
        !MCStringAppendFormat(*t_description, " at line %d", t_line - p_line_offset))
        return false;
    
    if (!MCStringIsEmpty(*t_token) &&
        !MCStringAppendFormat(*t_description, " near \"%@\"", *t_token))
        return false;
    
    return MCStringCopy(*t_description, r_description);
}

/* Throws "script error", adding the first parse error if there are any
 * (from a script that domess ran as the body of an "on message" handler, so
 * its line 1 is line 2 there), otherwise the first execution error. That
 * one's line may be in any script, so it is left out. The engine's list of
 * execution errors is left as it is. */
bool MCEngineThrowScriptError(MCStringRef p_parse_errors)
{
    MCAutoStringRef t_execution_errors;
    MCStringRef t_errors;
    const char *t_texts;
    int32_t t_line_offset;
    if (p_parse_errors != nil && !MCStringIsEmpty(p_parse_errors))
    {
        t_errors = p_parse_errors;
        t_texts = MCparsingerrors;
        t_line_offset = 1;
    }
    else
    {
        /* UNCHECKED */ MCeerror->copyasstringref(&t_execution_errors);
        t_errors = *t_execution_errors;
        t_texts = MCexecutionerrors;
        t_line_offset = -1;
    }
    
    MCAutoStringRef t_description;
    if (t_errors != nil && !MCStringIsEmpty(t_errors) &&
        MCEngineDescribeFirstScriptError(t_errors, t_texts, t_line_offset, &t_description))
        return MCErrorThrowGenericWithMessage(MCSTR("script error: %{description}"), "description", *t_description, nil);
    
    MCErrorCreateAndThrow(kMCGenericErrorTypeInfo, "reason", MCSTR("script error"), nil);
    return false;
}

////////////////////////////////////////////////////////////////////////////////

static Properties parse_property_name(MCStringRef p_name)
{
	MCScriptPoint t_sp(p_name);
	Symbol_type t_type;
	const LT *t_literal;
	if (t_sp . next(t_type) &&
		t_sp . lookup(SP_FACTOR, t_literal) == PS_NORMAL &&
		t_literal -> type == TT_PROPERTY)
    {
        Properties t_which = (Properties)t_literal -> which;
        
        // check for object property modifiers
        if (t_which == P_SHORT || t_which == P_LONG || t_which == P_ABBREVIATE)
        {
            if (t_sp . next(t_type) &&
                t_sp . lookup(SP_FACTOR, t_literal) == PS_NORMAL &&
                t_literal -> type == TT_PROPERTY)
            {
                if (t_literal->which == P_ID || t_literal->which == P_NAME || t_literal->which == P_OWNER)
                {
                    t_which = (Properties)(t_literal->which + t_which - P_SHORT + 1);
                }
            }
        }
        
        if (t_sp . next(t_type) == PS_EOF)
            return t_which;
    }
    
	return P_CUSTOM;
}

MCValueRef MCEngineGetPropertyOfObject(MCExecContext &ctxt, MCStringRef p_property, MCObject *p_object, uint32_t p_part_id)
{
	Properties t_prop;
	t_prop = parse_property_name(p_property);
	
	MCExecValue t_value;
	
	if (t_prop == P_CUSTOM)
	{
		MCNewAutoNameRef t_propset_name, t_propset_key;
		t_propset_name = p_object -> getdefaultpropsetname();
		if (!MCNameCreate(p_property, &t_propset_key))
			return nil;
		p_object -> getcustomprop(ctxt, *t_propset_name, *t_propset_key, nil, t_value);
	}
	else
		p_object -> getprop(ctxt, p_part_id, t_prop, nil, False, t_value);
	
	if (ctxt . HasError())
	{
		MCEngineThrowScriptError();
		return nil;
	}
	
	// This function only relies on throws from libfoundation, so we don't have to do any higher-level
	// error prodding.
	MCValueRef t_value_ref;
	MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value, kMCExecValueTypeValueRef, &t_value_ref);
	if (ctxt . HasError())
		return nil;
	
	return t_value_ref;
}

// IM-2015-02-23: [[ WidgetPopup ]] Factored-out function for setting the named property of an object to a value.
void MCEngineSetPropertyOfObject(MCExecContext &ctxt, MCStringRef p_property, MCObject *p_object, uint32_t p_part_id, MCValueRef p_value)
{
    MCValueRef t_value_copy;
    t_value_copy = MCValueRetain(p_value);
    
    if (!MCExtensionConvertToScriptType(ctxt, t_value_copy))
    {
        MCValueRelease(t_value_copy);
        return;
    }
    
	Properties t_prop;
	t_prop = parse_property_name(p_property);
    
    // It seems using 'setproperty' takes the value in the execvalue :S
	MCExecValue t_value;
    t_value . type = kMCExecValueTypeValueRef;
    t_value . valueref_value = t_value_copy;
    
    if (t_prop == P_CUSTOM)
    {
        MCNewAutoNameRef t_propset_name, t_propset_key;
		t_propset_name = p_object -> getdefaultpropsetname();
        if (!MCNameCreate(p_property, &t_propset_key))
        {
            MCValueRelease(t_value_copy);
            return;
        }
		// OXT-Beyond: the names first, as in MCChunk::getsetcustomprop: a
		// setProp handler may run from here
		MCNameRef t_set_name, t_set_key;
		t_set_name = *t_propset_name;
		t_set_key = *t_propset_key;
		p_object -> setcustomprop(ctxt, t_set_name, t_set_key, nil, t_value);
    }
    else
		p_object -> setprop(ctxt, p_part_id, t_prop, nil, False, t_value);
    
    if (ctxt . HasError())
    {
        MCEngineThrowScriptError();
        return;
    }
}

////////////////////////////////////////////////////////////////////////////////
