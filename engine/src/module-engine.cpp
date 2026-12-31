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
#include "mcio.h"

#include "object.h"
#include "stack.h"
#include "exec.h"
#include "scriptcontexts.h"
#include "chunk.h"
#include "scriptpt.h"
#include "param.h"
#include "card.h"
#include "redraw.h"
#include "eventqueue.h"
#include "globals.h"
#include "scriptresult.h"
#include "currentstacks.h"
#include "inputstate.h"
#include "hndlrlst.h"

#include "dispatch.h"
#include "notify.h"

#include "module-engine.h"
#include "widget.h"
#include "libscript/script.h"
#include "widget-ref.h"
#include "filepath.h"
#include "osspec.h"
#include "mcerror.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

static bool s_last_message_was_handled = false;

////////////////////////////////////////////////////////////////////////////////

MCValueRef
MCEngineEvalScriptResult (MCExecContext& ctxt)
{
	if (MCScriptResultIsClear())
	{
		return nil;
	}

	MCAutoValueRef t_result(MCScriptResultGet());
	if (!MCExtensionConvertFromScriptType(ctxt, kMCAnyTypeInfo,
	                                      InOut(t_result)))
	{
		return nil;
	}
	return t_result.Take();
}

////////////////////////////////////////////////////////////////////////////////

extern "C" MC_DLLEXPORT_DEF MCScriptObjectRef MCEngineExecResolveScriptObject(MCStringRef p_object_id)
{
    if (!MCEngineEnsureScriptObjectAccessIsAllowed())
    {
        return nil;
    }
    
    MCExecContext ctxt(MCDefaultStackGet(), nil, nil);
    
	// Create a script point with the value we are taking the id from.
    MCScriptPoint sp(p_object_id);
    
	// Create a new chunk object to parse the reference into.
    MCChunk *t_chunk;
    t_chunk = new (nothrow) MCChunk(False);
    if (t_chunk == nil)
    {
        MCErrorThrowOutOfMemory();
        return nil;
    }
    
	// Attempt to parse a chunk. We also check that there is no 'junk' at
	// the end of the string - if there is, its an error. Note the errorlock
	// here - it stops parse errors being pushed onto MCperror.
	// Then attempt to evaluate the object reference - this will only succeed
	// if the object exists.
    Symbol_type t_next_type;
    MCObject *t_object;
    uint32_t t_part_id;
    {
        MCErrorsLocked t_locked;
        if (t_chunk -> parse(sp, False) != PS_NORMAL ||
            sp.next(t_next_type) != PS_EOF ||
            t_chunk -> getobj(ctxt, t_object, t_part_id, False) != ES_NORMAL)
        {
            t_object = nil;
            t_part_id = 0;
        }
    }
    
    // We can get rid of the chunk now.
    delete t_chunk;
    
    // Now build our script object.
    MCScriptObjectRef t_script_object;
    if (!MCEngineScriptObjectCreate(t_object, t_part_id, t_script_object))
        return nil;
    
    return t_script_object;
}

//////////

extern "C" MC_DLLEXPORT_DEF void MCEngineExecGetPropertyOfScriptObject(MCStringRef p_property, MCScriptObjectRef p_object, MCValueRef& r_value)
{
    if (!MCEngineEnsureScriptObjectAccessIsAllowed())
    {
        return;
    }
    
	MCObject *t_object;
	uint32_t t_part_id;
	if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
    {
        return;
    }
	
    MCExecContext ctxt(MCDefaultStackGet(), nil, nil);

    // AL-2015-07-24: [[ Bug 15630 ]] Syntax binding dictates value returned as out parameter rather than directly
	r_value = MCEngineGetPropertyOfObject(ctxt, p_property, t_object, t_part_id);
}

extern "C" MC_DLLEXPORT_DEF void MCEngineExecSetPropertyOfScriptObject(MCValueRef p_value, MCStringRef p_property, MCScriptObjectRef p_object)
{
    if (!MCEngineEnsureScriptObjectAccessIsAllowed())
    {
        return;
    }
    
	MCObject *t_object;
	uint32_t t_part_id;
	if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
		return;
	
    MCExecContext ctxt(MCDefaultStackGet(), nil, nil);

	MCEngineSetPropertyOfObject(ctxt, p_property, t_object, t_part_id, p_value);
}

extern "C" MC_DLLEXPORT_DEF void MCEngineEvalOwnerOfScriptObject(MCScriptObjectRef p_object, MCScriptObjectRef &r_owner)
{
    // This method does't require any script interaction so it always allowed.
    
	MCObject *t_object;
	uint32_t t_part_id;
	if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
		return;
	
	MCObject *t_owner;
	if (t_object->gettype() == CT_STACK && MCdispatcher->ismainstack((MCStack*)t_object))
		t_owner = nil;
	else
		t_owner = t_object->getparent();
	
	MCEngineScriptObjectCreate(t_owner, t_part_id, r_owner);
}

struct MCScriptObjectChildControlsVisitor : public MCObjectVisitor
{
	MCScriptObjectChildControlsVisitor(MCProperListRef p_list)
	{
		m_list = p_list;
	}
	
	virtual bool OnObject(MCObject *p_object)
	{
		MCAutoValueRefBase<MCScriptObjectRef> t_object_ref;
		
		return MCEngineScriptObjectCreate(p_object, 0, &t_object_ref) && MCProperListPushElementOntoBack(m_list, *t_object_ref);
	}
	
	virtual bool OnStyledText(MCStyledText *p_text)
	{
		// don't include styled text objects
		return true;
	}
	
	MCProperListRef m_list;
};

extern "C" MC_DLLEXPORT_DEF void MCEngineEvalChildrenOfScriptObject(MCScriptObjectRef p_object, MCProperListRef &r_controls)
{
    // This method does't require any script interaction so it always allowed.
    
	MCObject *t_object;
	uint32_t t_part_id;
	if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
		return;
	
	MCAutoProperListRef t_list;
	if (!MCProperListCreateMutable(&t_list))
		return;
	
	MCScriptObjectChildControlsVisitor t_visitor(*t_list);
	if (!t_object->visit_children(kMCObjectVisitorHeirarchical, t_part_id, &t_visitor))
		return;
	
	MCProperListCopy(*t_list, r_controls);
}

/* TODO[C++11] This should be "static" but MSVC2010 doesn't support
 * using objects with internal linkage as non-type template
 * arguments. */
void MCEngineFreeScriptParameters(MCParameter* p_params)
{
	while(p_params != nil)
	{
		MCParameter *t_param;
		t_param = p_params;
		p_params = p_params -> getnext();
		delete t_param;
	}
}

bool MCEngineConvertToScriptParameters(MCExecContext& ctxt, MCProperListRef p_arguments, MCParameter*& r_script_params)
{
    MCAutoCustomPointer<MCParameter, MCEngineFreeScriptParameters> t_params;
    MCParameter *t_last_param = nullptr;
	for(uint32_t i = 0; i < MCProperListGetLength(p_arguments); i++)
	{
        MCValueRef t_value;
        t_value = MCValueRetain(MCProperListFetchElementAtIndex(p_arguments, i));
        
        if (!MCExtensionConvertToScriptType(ctxt, t_value))
        {
            MCValueRelease(t_value);
            return false;
        }
        
		MCParameter *t_param;
		t_param = new (nothrow) MCParameter;
        
        /* setvalueref_argument retains its argument so set then release the
         * value */
		t_param -> setvalueref_argument(t_value);
        MCValueRelease(t_value);
        
		if (t_last_param == nil)
			&t_params = t_param;
		else
			t_last_param -> setnext(t_param);
        
		t_last_param = t_param;
	}
    
    r_script_params = t_params.Release();
    return true;
}

MCValueRef MCEngineDoSendToObjectWithArguments(bool p_is_function, MCStringRef p_message, MCObject *p_object, MCProperListRef p_arguments)
{
    MCNewAutoNameRef t_message_as_name;
    if (!MCNameCreate(p_message, &t_message_as_name))
        return nil;
    
    MCExecContext ctxt(MCDefaultStackGet(), nil, nil);
    MCAutoCustomPointer<MCParameter, MCEngineFreeScriptParameters> t_params;
    t_params = nil;
    
    if (!MCEngineConvertToScriptParameters(ctxt, p_arguments, &t_params))
        return nullptr;
    
	/* Clear any existing value from the result to enable testing
	 * whether dispatching generated a result. */
	MCScriptResultClear();

    Exec_stat t_stat;
    t_stat = p_object -> dispatch(!p_is_function ? HT_MESSAGE : HT_FUNCTION, *t_message_as_name, *t_params);
    if (t_stat == ES_ERROR)
    {
        MCEngineThrowScriptError();
        return nullptr;
    }
    
    if (t_stat == ES_NORMAL)
        s_last_message_was_handled = true;
    else
        s_last_message_was_handled = false;

    return MCEngineEvalScriptResult(ctxt);
}

extern "C" MC_DLLEXPORT_DEF MCValueRef MCEngineExecSendToScriptObjectWithArguments(bool p_is_function, MCStringRef p_message, MCScriptObjectRef p_object, MCProperListRef p_arguments)
{
    if (!MCEngineEnsureScriptObjectAccessIsAllowed())
        return nil;
    
	MCObject *t_object;
	uint32_t t_part_id;
	if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
		return nil;
	
    return MCEngineDoSendToObjectWithArguments(p_is_function, p_message, t_object, p_arguments);
}

extern "C" MC_DLLEXPORT_DEF MCValueRef MCEngineExecSendToScriptObject(bool p_is_function, MCStringRef p_message, MCScriptObjectRef p_object)
{
    return MCEngineExecSendToScriptObjectWithArguments(p_is_function, p_message, p_object, kMCEmptyProperList);
}

extern void MCWidgetExecPostToParentWithArguments(MCStringRef p_message, MCProperListRef p_arguments);

extern "C" MC_DLLEXPORT_DEF MCValueRef MCEngineExecSendWithArguments(bool p_is_function, MCStringRef p_message, MCProperListRef p_arguments)
{
    MCObject *t_target = MCEngineCurrentContextObject();
    
    if (t_target == nullptr)
    {
        return nullptr;
    }
    
    return MCEngineDoSendToObjectWithArguments(p_is_function, p_message, t_target, p_arguments);
}

extern "C" MC_DLLEXPORT_DEF MCValueRef MCEngineExecSend(bool p_is_function, MCStringRef p_message)
{
    return MCEngineExecSendWithArguments(p_is_function, p_message, kMCEmptyProperList);
}

void MCEngineDoPostToObjectWithArguments(MCStringRef p_message, MCObject *p_object, MCProperListRef p_arguments)
{
    MCNewAutoNameRef t_message_as_name;
    if (!MCNameCreate(p_message, &t_message_as_name))
        return;
    
    MCExecContext ctxt(MCDefaultStackGet(), nil, nil);
    MCParameter *t_params;
    MCValueRef t_result;
    t_params = nil;
    t_result = nil;
    
    if (!MCEngineConvertToScriptParameters(ctxt, p_arguments, t_params))
        return;
    
    MCscreen -> addmessage(p_object, *t_message_as_name, 0.0f, t_params);
    
    MCEngineRunloopBreakWait();
}

extern "C" MC_DLLEXPORT_DEF void MCEngineExecPostToScriptObjectWithArguments(MCStringRef p_message, MCScriptObjectRef p_object, MCProperListRef p_arguments)
{
    if (!MCEngineEnsureScriptObjectAccessIsAllowed())
        return;
    
	MCObject *t_object;
	uint32_t t_part_id;
	if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
		return;
    
    MCEngineDoPostToObjectWithArguments(p_message, t_object, p_arguments);
}

extern "C" MC_DLLEXPORT_DEF void MCEngineExecPostToScriptObject(MCStringRef p_message, MCScriptObjectRef p_object)
{
    MCEngineExecPostToScriptObjectWithArguments(p_message, p_object, kMCEmptyProperList);
}

extern "C" MC_DLLEXPORT_DEF void MCEngineExecPostWithArguments(MCStringRef p_message, MCProperListRef p_arguments)
{
    if (MCWidgetGetCurrent() && !MCWidgetIsRoot(MCWidgetGetCurrent()))
    {
        MCWidgetExecPostToParentWithArguments(p_message, p_arguments);
        return;
    }
    
    MCObject *t_target = MCEngineCurrentContextObject();
    
    if (t_target != nullptr)
    {
        MCEngineDoPostToObjectWithArguments(p_message, t_target, p_arguments);
    }
}

extern "C" MC_DLLEXPORT_DEF void MCEngineExecPost(MCStringRef p_message)
{
    MCEngineExecPostWithArguments(p_message, kMCEmptyProperList);
}

extern "C" MC_DLLEXPORT_DEF void MCEngineEvalMessageWasHandled(bool& r_handled)
{
    r_handled = s_last_message_was_handled;
}

extern "C" MC_DLLEXPORT_DEF void MCEngineEvalMessageWasNotHandled(bool& r_not_handled)
{
    bool t_handled;
    MCEngineEvalMessageWasHandled(t_handled);
    r_not_handled = !t_handled;
}

extern "C" MC_DLLEXPORT_DEF void MCEngineEvalCaller(MCScriptObjectRef& r_script_object)
{
    // OXT-Beyond: nobody has called the handler of a widget that draws itself,
    // for example. The engine crashed
    MCExecContext *t_caller = MCScriptCaller::Get();
    if (t_caller == nil || t_caller->GetObject() == nil)
    {
        MCErrorCreateAndThrow(kMCGenericErrorTypeInfo, "reason", MCSTR("no script has called this handler"), nil);
        return;
    }

    if (!MCEngineScriptObjectCreate(t_caller->GetObject(), 0, r_script_object))
        return;
}
////////////////////////////////////////////////////////////////////////////////

static MCValueRef
MCEngineDoExecuteScriptInObjectWithArguments(MCStringRef p_script, MCObject *p_object, MCProperListRef p_arguments)
{
	if (p_object == nil)
	{
        p_object = MCEngineCurrentContextObject();
        
        if (p_object == nullptr)
        {
        	return nullptr;
		}
	}
	
	MCExecContext ctxt(p_object, nil, nil);
	MCAutoCustomPointer<MCParameter, MCEngineFreeScriptParameters> t_params;
	
	if (!MCEngineConvertToScriptParameters(ctxt, p_arguments, &t_params))
        return nullptr;
	
	MCRedrawLockScreen();
	
	/* Keep the script's errors (domess discards them by default), so that
	 * the LCB error can say what went wrong. */
	MCAutoStringRef t_parse_errors;
	Exec_stat t_stat;
	t_stat = p_object -> domess(p_script,
								*t_params,
								false,
								&(&t_parse_errors));
	
	MCRedrawUnlockScreen();
	
	if (t_stat == ES_ERROR)
	{
        /* The LCB error now carries the script's first error, and is
         * located at the LCB statement. The engine's list is cleared, as
         * domess would have done: its lines are about the wrapped script,
         * not about any object's script. */
        MCEngineThrowScriptError(*t_parse_errors);
        MCeerror->clear();
        return nullptr;
	}
	
	return MCEngineEvalScriptResult(ctxt);
}

extern "C" MC_DLLEXPORT_DEF MCValueRef MCEngineExecExecuteScriptInScriptObjectWithArguments(MCStringRef p_script, MCScriptObjectRef p_object, MCProperListRef p_arguments)
{
	if (!MCEngineEnsureScriptObjectAccessIsAllowed())
		return nil;
	
	MCObject *t_object = nil;
	uint32_t t_part_id = 0;
	if (p_object != nil)
	{
		if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
			return nil;
	}

	return MCEngineDoExecuteScriptInObjectWithArguments(p_script, t_object, p_arguments);
}

extern "C" MC_DLLEXPORT_DEF MCValueRef MCEngineExecExecuteScriptInScriptObject(MCStringRef p_script, MCScriptObjectRef p_object)
{
	return MCEngineExecExecuteScriptInScriptObjectWithArguments(p_script, p_object, kMCEmptyProperList);
}

extern "C" MC_DLLEXPORT_DEF MCValueRef MCEngineExecExecuteScriptWithArguments(MCStringRef p_script, MCProperListRef p_arguments)
{
	return MCEngineExecExecuteScriptInScriptObjectWithArguments(p_script,
																nil,
																p_arguments);
}

extern "C" MC_DLLEXPORT_DEF MCValueRef MCEngineExecExecuteScript(MCStringRef p_script)
{
	return MCEngineExecExecuteScriptInScriptObjectWithArguments(p_script,
																nil,
																kMCEmptyProperList);
}

////////////////////////////////////////////////////////////////////////////////

static MCStringRef s_log_buffer = nil;
static bool s_log_update_pending = false;

class MCEngineLogChangedEvent: public MCCustomEvent
{
public:
    void Destroy(void)
    {
        delete this;
    }
    
    void Dispatch(void)
    {
        MCDefaultStackGet() -> getcard() -> message_with_valueref_args(MCNAME("logChanged"), s_log_buffer);
        MCStringRemove(s_log_buffer, MCRangeMake(0, MCStringGetLength(s_log_buffer)));
        s_log_update_pending = false;
    }
};

extern "C" MC_DLLEXPORT_DEF void MCEngineExecLog(MCValueRef p_message)
{
	if (p_message == nil)
		p_message = kMCNull;

    MCAutoStringRef t_message_desc;
    if (!MCValueCopyDescription(p_message, &t_message_desc))
        return;

#ifdef _SERVER
	MCAutoStringRefAsSysString t_sys_string;
	t_sys_string . Lock(*t_message_desc);

	MCS_write(*t_sys_string, 1, t_sys_string . Size(), IO_stderr);
	MCS_write("\n", 1, 1, IO_stderr);

	MCS_flush(IO_stderr);

#else
    if (!MCStringIsEmpty(s_log_buffer))
    {
        if (!MCStringAppendChar(s_log_buffer, '\n'))
            return;
    }


    if (!MCStringAppend(s_log_buffer, *t_message_desc))
        return;
    
    if (s_log_update_pending)
        return;
    
    s_log_update_pending = true;
    MCEventQueuePostCustom(new MCEngineLogChangedEvent);
#endif
}

extern "C" MC_DLLEXPORT_DEF void MCEngineExecLogWithValues(MCStringRef p_message, MCProperListRef p_values)
{
    MCAutoStringRef t_formatted_message;
    if (!MCStringCreateMutable(0, &t_formatted_message))
        return;
    
    uindex_t t_value_index;
    t_value_index = 0;
    for(uindex_t i = 0; i < MCStringGetLength(p_message); i++)
    {
        if (MCStringGetCharAtIndex(p_message, i) == '%')
        {
            if (i + 1 < MCStringGetLength(p_message) &&
                MCStringGetCharAtIndex(p_message, i + 1) == '@')
            {
                i += 1;
                if (t_value_index < MCProperListGetLength(p_values))
                {
                    MCAutoStringRef t_value_as_string;
                    if (!MCValueCopyDescription(MCProperListFetchElementAtIndex(p_values, t_value_index), &t_value_as_string))
                    {
                        if (!MCStringAppendNativeChars(*t_formatted_message, (const char_t *)"<unknown>", strlen("<unknown>")))
                            return;
                    }
                    else
                    {
                        if (!MCStringAppend(*t_formatted_message, *t_value_as_string))
                            return;
                    }
                    
                    t_value_index += 1;
                }
                else
                {
                    if (!MCStringAppendNativeChars(*t_formatted_message, (const char_t *)"<overflow>", strlen("<overflow>")))
                        return;
                }
                
                continue;
            }
        }
        
        if (!MCStringAppendChar(*t_formatted_message, MCStringGetCharAtIndex(p_message, i)))
            return;
    }
    
    MCEngineExecLog(*t_formatted_message);
}

////////////////////////////////////////////////////////////////////////////////

extern "C" MC_DLLEXPORT_DEF void
MCEngineEvalTheColumnDelimiter(MCStringRef& r_del)
{
    MCExecContext *t_caller = MCScriptCaller::Get();
    MCStringRef t_del =
        t_caller != nil ? t_caller->GetColumnDelimiter() : MCSTR("\t");

    r_del = MCValueRetain(t_del);
}

extern "C" MC_DLLEXPORT_DEF void
MCEngineEvalTheRowDelimiter(MCStringRef& r_del)
{
    MCExecContext *t_caller = MCScriptCaller::Get();
    MCStringRef t_del =
        t_caller != nil ? t_caller->GetRowDelimiter() : MCSTR("\n");
    
    r_del = MCValueRetain(t_del);
}

extern "C" MC_DLLEXPORT_DEF void
MCEngineEvalTheLineDelimiter(MCStringRef& r_del)
{
    MCExecContext *t_caller = MCScriptCaller::Get();
    MCStringRef t_del =
            t_caller != nil ? t_caller->GetLineDelimiter() : MCSTR("\n");

    r_del = MCValueRetain(t_del);
}

extern "C" MC_DLLEXPORT_DEF void
MCEngineEvalTheItemDelimiter(MCStringRef& r_del)
{
    MCExecContext *t_caller = MCScriptCaller::Get();
    MCStringRef t_del =
            t_caller != nil ? t_caller->GetItemDelimiter() : MCSTR(",");
    
    r_del = MCValueRetain(t_del);
}

////////////////////////////////////////////////////////////////////////////////

extern bool MCEngineLookupResourcePathForModule(MCScriptModuleRef p_module, MCStringRef &r_resource_path);

extern "C" MC_DLLEXPORT_DEF void
MCEngineEvalMyResourcesFolder(MCStringRef& r_folder)
{
    MCScriptModuleRef t_module = MCScriptGetCurrentModule();
    if (t_module == nullptr)
    {
        r_folder = nullptr;
        return;
    }
    
    if (!MCEngineLookupResourcePathForModule(t_module,
                                             r_folder))
    {
        r_folder = nullptr;
        return;
    }
}

////////////////////////////////////////////////////////////////////////////////

extern "C" MC_DLLEXPORT_DEF void
MCEngineEvalKeyIsDown(uint8_t p_key, bool p_event, bool& r_down)
{
    uint8_t t_modifier = 0;
    switch (p_key)
    {
        case 0:
            t_modifier = MS_SHIFT;
            break;
        case 1:
            t_modifier = MS_CONTROL;
            break;
        case 2:
            t_modifier = MS_MAC_CONTROL;
            break;
        case 3:
            t_modifier = MS_MOD1;
            break;
        case 4:
            t_modifier = MS_CAPS_LOCK;
            break;
        default:
            r_down = false;
            MCUnreachable();
            break;
    }
    
    if (p_event)
    {
        r_down = (MCInputGetModifiers() & t_modifier) != 0;
    }
    else
    {
        r_down = (MCscreen->querymods() & t_modifier) != 0;
    }
}

////////////////////////////////////////////////////////////////////////////////


static MCStringRef
MCEngineDoResolveFilePathRelativeToStack(MCStringRef p_filepath, MCStack *p_stack)
{
    if (!MCPathIsAbsolute(p_filepath))
    {
        if (p_stack == nullptr)
        {
            MCObject *t_target = MCEngineCurrentContextObject();
            
            if (t_target == nullptr)
            {
                return nullptr;
            }
            
            p_stack = t_target->getstack();
        }
        
        // else try to resolve from stack file location
        MCAutoStringRef t_resolved;
        if (p_stack->resolve_relative_path(p_filepath, &t_resolved))
        {
            return t_resolved.Take();
        }
        
        // else try to resolve from current folder
        if (MCS_resolvepath(p_filepath, &t_resolved))
        {
            return t_resolved.Take();
        }
    }
            
    return MCValueRetain(p_filepath);;
}

extern "C" MC_DLLEXPORT_DEF MCStringRef MCEngineExecResolveFilePathRelativeToObject(MCStringRef p_filepath, MCScriptObjectRef p_object)
{
    if (!MCEngineEnsureScriptObjectAccessIsAllowed())
        return nullptr;
    
    MCStack *t_stack = nullptr;
    if (p_object != nullptr)
    {
        MCObject *t_object = nullptr;
        uint32_t t_part_id = 0;
        if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
            return nullptr;
        
        t_stack = t_object->getstack();
    }
    
    return MCEngineDoResolveFilePathRelativeToStack(p_filepath, t_stack);
}

extern "C" MC_DLLEXPORT_DEF MCStringRef MCEngineExecResolveFilePath(MCStringRef p_filepath)
{
    if (!MCEngineEnsureScriptObjectAccessIsAllowed())
        return nullptr;
    
    return MCEngineDoResolveFilePathRelativeToStack(p_filepath, nullptr);
}

////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_engine_Initialize(void)
{
	if (!MCEngineScriptObjectInitialize())
		return false;
	
	if (!MCStringCreateMutable(0, s_log_buffer))
		return false;
    
    return true;
}

extern "C" void com_livecode_engine_Finalize(void)
{
    MCValueRelease(s_log_buffer);
    MCEngineScriptObjectFinalize();
}

////////////////////////////////////////////////////////////////////////////////
