/* Copyright (C) 2003-2016 LiveCode Ltd.
 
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

#include <libscript/script.h>

#include "script-private.h"

class OXTScriptForeignInvocation;

class OXTScriptExecuteContext
{
public:
	// Constructor.
	OXTScriptExecuteContext(void);
	
	// Destructor.
	~OXTScriptExecuteContext(void);
	
	// Returns true if an error has occurred
	bool IsError(void) const;
	
	// Return the current operation
	OXTScriptBytecodeOp GetOperation(void) const;
	
	// Return the address of the current opcode
	uindex_t GetAddress(void) const;
	
	// Return the address of the next opcode
	uindex_t GetNextAddress(void) const;
	
	// Return the number of arguments to the current opcode
	uindex_t GetArgumentCount(void) const;
	
	// Return the argument at the given index as unsigned
	uindex_t GetArgument(uindex_t index) const;
	
	// Return the argument at the given index as signed
	index_t GetSignedArgument(uindex_t index) const;
	
	// Return the list of arguments to the current opcode
	const uindex_t *GetArgumentList(void) const;

	// Return the list of arguments to the current opcode
	OXTSpan<const uindex_t> GetArguments() const;
	
	// Fetch the type of the given register. The type of the register might
	// be nil, if it has no assigned type.
	OXTTypeInfoRef GetTypeOfRegister(uindex_t index) const;
    
    // Fetch the signature of the specified handler in the given instance.
    OXTTypeInfoRef GetSignatureOfHandler(OXTScriptInstanceRef instance,
                                        OXTScriptCommonHandlerDefinition *definition) const;
	
	// Fetch the value with the given index from the module's value
	// pool.
	OXTValueRef FetchValue(uindex_t index) const;
	
	// Fetch from the given register, the result could be nil if the register is
	// unassigned.
	OXTValueRef FetchRegister(uindex_t index) const;
	
	// Store into the given register, the value can be nil to unassign the
	// register.
	void StoreRegister(uindex_t index, OXTValueRef value);
	
	// Fetch the value from the given constant in the specified instance.
	OXTValueRef FetchConstant(OXTScriptInstanceRef instance,
							 OXTScriptConstantDefinition *definition) const;
	
	// Fetch the handler value from the given definition in the specified
	// instance.
	OXTValueRef FetchHandler(OXTScriptInstanceRef instance,
							OXTScriptHandlerDefinition *definition);
	
	// Fetch the foreign handler value from the given definition in the
	// specified instance.
	OXTValueRef FetchForeignHandler(OXTScriptInstanceRef instance,
								   OXTScriptForeignHandlerDefinition *definition);
	
	// Fetch the value from the given variable in the specified instance.
	OXTValueRef FetchVariable(OXTScriptInstanceRef instance,
							 OXTScriptVariableDefinition *definition) const;
	
	// Store the value into the given variable in the specified instance, the
	// value can be nil to unassign the variable.
	void StoreVariable(OXTScriptInstanceRef instance,
					   OXTScriptVariableDefinition *definition,
                       OXTValueRef value);
	
	// Fetch from the given register, checking that it is assigned. If it is
	// unassigned a runtime error is reported, in this case 'nil' is returned.
	OXTValueRef CheckedFetchRegister(uindex_t index);
	
	// Store into the given register, the value must convert to the register's
	// type. If it does not, a runtime error is reported.
	bool CheckedStoreRegister(uindex_t index,
							  OXTValueRef value);
	
	// Fetch the given register's value as a bool. If the register is unassigned
	// or does not have a 'bool' or 'Boolean' type, a runtime error is reported.
	// In this case, 'false' is returned.
	bool CheckedFetchRegisterAsBool(uindex_t index);
	
	// Fetch the given variable in the given instance, checking that it is
	// assigned. If it is unassigned a runtime error is reporte and 'nil' is
	// returned.
	OXTValueRef CheckedFetchVariable(OXTScriptInstanceRef instance,
									OXTScriptVariableDefinition *definition);
	
	// Store into the given variable in the given instance, the value must convert
	// to the register's type. If it does not, a runtime error is reported.
	void CheckedStoreVariable(OXTScriptInstanceRef instance,
							  OXTScriptVariableDefinition *definition,
							  OXTValueRef value);
	
	// Change the instruction pointer to:
	//   GetAddress() + offset;
	void Jump(index_t offset);
	
	// Create a new activation frame for the given handler in the specified
	// instance, using the list of argument registers as parameters.
	void PushFrame(OXTScriptInstanceRef instance,
				   OXTScriptHandlerDefinition *handler,
				   uindex_t result_reg,
	               OXTSpan<const uindex_t> argument_regs);
	
	// Pop the current activation frame and set the return value to the contents
	// of the given register. If result_reg is UINDEX_MAX, then it means there is
	// no return value.
	void PopFrame(uindex_t result_reg);
	
    // Accumulate a non-fixed var-arg arg into the invocation.
    bool InvokeForeignVarArgument(OXTScriptForeignInvocation& invocation,
                                  OXTScriptInstanceRef instance,
                                  OXTScriptForeignHandlerDefinition *handler_def,
                                  uindex_t arg_index,
                                  uindex_t arg_reg);
    
    // Accumulate a fixed arg into the invocation.
    bool InvokeForeignArgument(OXTScriptForeignInvocation& p_invocation,
                               OXTScriptInstanceRef p_instance,
                               OXTScriptForeignHandlerDefinition *p_handler_def,
                               uindex_t arg_index,
                               OXTHandlerTypeFieldMode mode,
                               OXTTypeInfoRef type,
                               uindex_t arg_reg);
    
	// Invoke a foreign function with the given arguments, taken from registers
	// returning the value into the result register.
	void InvokeForeign(OXTScriptInstanceRef instance,
					   OXTScriptForeignHandlerDefinition *handler,
					   uindex_t result_reg,
	                   OXTSpan<const uindex_t> argument_regs);
	
	// Enter the LCB VM to execute the specified handler in the given instance.
	void Enter(OXTScriptInstanceRef instance,
			   OXTScriptHandlerDefinition *handler,
	           OXTSpan<OXTValueRef> arguments,
			   OXTValueRef *r_result);
	
	// Decode the next bytecode to execute. If there is more execution to do,
	// then true is returned. If execution has finished or an error occurred,
	// false is returned.
	bool Step(void);
	
	// Leave the LCB VM. If a execution completed successfully then true is
	// returned, otherwise false is returned.
	bool Leave(void);
    
    // Attempt to bridge the input value. If the input value is foreign and
    // the foreign type is bridgeable, doimport is used to create the output
    // value. Otherwise, the input value is retained and returned as the output
    // value.
    // Note: This is a specialization of Convert where the to_type is 'optional
    // any'.
    bool Bridge(OXTValueRef value,
                OXTValueRef& r_bridged_value);
    
	// Attempt to convert the input value to the specified type. If the conversion
	// cannot be performed because the type does not conform, then 'true' will
	// be returned, but r_new_value will be nil; allowing the context to throw
	// a more appropriate error.
	bool Convert(OXTValueRef value,
				 OXTTypeInfoRef to_type,
				 OXTValueRef& r_new_value);
	bool ConvertToResolvedType(OXTValueRef value,
							   const OXTResolvedTypeInfo& t_to_type,
							   OXTValueRef& r_new_value);
	
	// Attempt to unbox the given valueref. Unboxing will only succeed for types
	// which represent native types (e.g. foreign values, foreign handler types).
	// If value is nil, then it will initialize the slot appropriately to work
	// correctly with the slot type's drop. If a typecheck error occurs, then
	// slot_ptr is set to nil.
	bool UnboxingConvert(OXTValueRef value,
						 const OXTResolvedTypeInfo& slot_type,
						 void*& x_slot_ptr);
	
	// Attempt to box the given slot as a valueref.
	bool BoxingConvert(const OXTResolvedTypeInfo& slot_type,
					   void *slot_ptr,
					   OXTValueRef& r_value);
	
	// Resolve the typeinfo, throws an error if that fails.
	bool ResolveTypeInfo(OXTTypeInfoRef typeinfo,
						 OXTResolvedTypeInfo& r_resolved_typeinfo);
	
	// Resolve the given definition index to the instance and actual definition
	// it references (i.e. resolve the import-def chain).
	void ResolveDefinition(uindex_t index,
						   OXTScriptInstanceRef& r_instance,
						   OXTScriptDefinition*& r_definition) const;
	
	// Adopt the current thread's pending error as the context's error.
	void Rethrow(bool error = true);
	
	// Raise an 'unable to resolve multi-invoke' error.
	void ThrowUnableToResolveMultiInvoke(OXTScriptDefinitionGroupDefinition *group,
	                                     OXTSpan<const uindex_t> arguments);
	
	// Raise a 'value is not a handler' error.
	void ThrowNotAHandlerValue(OXTValueRef actual_value);
	
	// Raise a 'value is not a string' error.
	void ThrowNotAStringValue(OXTValueRef actual_value);
    
    // Raise a 'value is not a boolean or a bool' error.
    void ThrowNotABooleanOrBoolValue(OXTValueRef actual_value);
    
    // Raise a 'local variable used before assigned' error.
    void ThrowLocalVariableUsedBeforeAssigned(uindex_t index);
    
    // Raise a 'invalid value for local variable' error.
    void ThrowInvalidValueForLocalVariable(uindex_t index,
                                           OXTValueRef value);
    
    // Raise a 'local variable used before assigned' error.
    void ThrowGlobalVariableUsedBeforeAssigned(OXTScriptInstanceRef instance,
                                               OXTScriptVariableDefinition *definition);
    
    // Raise a 'invalid value for local variable' error.
    void ThrowInvalidValueForGlobalVariable(OXTScriptInstanceRef instance,
                                            OXTScriptVariableDefinition *definition,
                                            OXTValueRef value);
    
    // Raise a 'wrong number of arguments' error.
    void ThrowWrongNumberOfArguments(OXTScriptInstanceRef instance,
                                     OXTScriptCommonHandlerDefinition *handler_def,
                                     uindex_t argument_count);
    
    // Raise an 'invalid value for argument' error
    void ThrowInvalidValueForArgument(OXTScriptInstanceRef instance,
                                      OXTScriptCommonHandlerDefinition *handler_def,
                                      uindex_t argument,
                                      OXTValueRef value);
    
    // Raise an 'invalid value for return value' error
    void ThrowInvalidValueForReturnValue(OXTScriptInstanceRef instance,
                                         OXTScriptCommonHandlerDefinition *handler_def,
                                         OXTValueRef value);
    
private:
	struct Frame
	{
		Frame *caller;
		
		OXTScriptInstanceRef instance;
		
		OXTScriptHandlerDefinition *handler;
		
		uindex_t return_address;
		
		OXTValueRef *slots;
		
		uindex_t result;
		uindex_t *mapping;
        
        ~Frame(void);
	};
	
	// Create a frame for the given handler, with all of its slots unassigned.
	// Throws an error, and returns nil, if there is no memory for it, or if
	// handlers have called each other so often that it would be the frame of
	// a handler that calls itself without end.
	Frame *CreateFrame(OXTScriptInstanceRef instance,
					   OXTScriptHandlerDefinition *handler);
	
	// The memory that all frames take, and the most that they may. (That is
	// enough for some millions of them: a handler may be very deep, if it ends)
	static size_t s_frames_size;
	static const size_t kMaxFramesSize =
			size_t(sizeof(void *) == 8 ? 256 : 128) * 1024 * 1024;
	
	// The number of frames that are in the error of handlers that were too deep.
	static const uindex_t kMaxFramesInTooDeepError = 100;
	
	/////////
	
	bool m_error;
	// (handlers were too deep, so not all of the frames are in the error)
	bool m_too_deep;
	Frame *m_frame;
    const byte_t *m_bytecode_ptr;
	const byte_t *m_next_bytecode_ptr;
	bool m_operation_ready;
	OXTScriptBytecodeOp m_operation;
	uindex_t m_arguments[kOXTScriptBytecodeMaxArguments];
	uindex_t m_argument_count;

	// Owned by parent context
	OXTSpan<OXTValueRef> m_root_arguments;
	OXTValueRef *m_root_result;
};

inline
OXTScriptExecuteContext::OXTScriptExecuteContext(void)
	: m_error(false),
	  m_too_deep(false),
	  m_frame(nil),
	  m_bytecode_ptr(nil),
	  m_next_bytecode_ptr(nil),
	  m_operation_ready(false),
	  m_operation(kOXTScriptBytecodeOp__First),
	  m_argument_count(0),
	  m_root_arguments(nil),
      m_root_result(nil)
{
}

inline
OXTScriptExecuteContext::~OXTScriptExecuteContext(void)
{
	if (m_frame != nil)
	{
		while(m_frame != nil)
		{
			Frame *t_frame_to_delete = m_frame;
			m_frame = m_frame -> caller;
			delete t_frame_to_delete;
		}
	}
}

inline OXTScriptBytecodeOp
OXTScriptExecuteContext::GetOperation(void) const
{
	OXTAssert(m_operation_ready);
	return m_operation;
}

inline uindex_t
OXTScriptExecuteContext::GetAddress(void) const
{
    return uindex_t(m_bytecode_ptr - m_frame->instance->module->bytecode);
}

inline uindex_t
OXTScriptExecuteContext::GetNextAddress(void) const
{
	return uindex_t(m_next_bytecode_ptr - m_frame->instance->module->bytecode);
}

inline uindex_t
OXTScriptExecuteContext::GetArgumentCount(void) const
{
	return GetArguments().size();
}

inline uindex_t
OXTScriptExecuteContext::GetArgument(uindex_t p_index) const
{
	return GetArguments()[p_index];
}

inline OXTSpan<const uindex_t>
OXTScriptExecuteContext::GetArguments() const
{
	OXTAssert(m_operation_ready);
	return OXTMakeSpan(m_arguments, m_argument_count);
}

inline index_t
OXTScriptExecuteContext::GetSignedArgument(uindex_t p_index) const
{
	return OXTScriptBytecodeDecodeSignedArgument(GetArgument(p_index));
}

inline OXTTypeInfoRef
OXTScriptExecuteContext::GetTypeOfRegister(uindex_t p_index) const
{
	OXTScriptType **t_module_types;
	t_module_types = m_frame->instance->module->types;
	
	OXTTypeInfoRef t_handler_signature;
	t_handler_signature = t_module_types[m_frame->handler->type]->typeinfo;
	
	uindex_t t_parameter_count;
	t_parameter_count = OXTHandlerTypeInfoGetParameterCount(t_handler_signature);
	
	if (p_index < t_parameter_count)
	{
		return OXTHandlerTypeInfoGetParameterType(t_handler_signature,
												 p_index);
	}
	else if (p_index < t_parameter_count + m_frame->handler->local_type_count)
	{
		uindex_t t_local_index;
		t_local_index = p_index - t_parameter_count;
		
		uindex_t t_local_type_index;
		t_local_type_index = m_frame->handler->local_types[t_local_index];
		
		return t_module_types[t_local_type_index]->typeinfo;
	}
	
	return nil;
}

inline OXTTypeInfoRef
OXTScriptExecuteContext::GetSignatureOfHandler(OXTScriptInstanceRef p_instance,
											  OXTScriptCommonHandlerDefinition *p_handler_def) const
{
	return p_instance->module->types[p_handler_def->type]->typeinfo;
}

inline OXTValueRef
OXTScriptExecuteContext::FetchValue(uindex_t p_index) const
{
	return m_frame->instance->module->values[p_index];
}

inline OXTValueRef
OXTScriptExecuteContext::FetchRegister(uindex_t p_index) const
{
	return m_frame->slots[p_index];
}

inline void
OXTScriptExecuteContext::StoreRegister(uindex_t p_index,
									  OXTValueRef p_value)
{
	if (m_error)
	{
		return;
	}
	
#ifdef OXTSCRIPT_DEBUG_EXECUTE
	OXTLog("Store %p into register %u", p_value, p_index);
#endif
	
    OXTValueRef& t_slot_ref = m_frame->slots[p_index];
	if (t_slot_ref == p_value)
        return;
    
    OXTValueRelease(t_slot_ref);
    if (p_value != nil)
        OXTValueRetain(p_value);
    t_slot_ref = p_value;
}

inline OXTValueRef
OXTScriptExecuteContext::FetchConstant(OXTScriptInstanceRef p_instance,
									  OXTScriptConstantDefinition *p_constant_def) const
{
	return p_instance->module->values[p_constant_def->value];
}

inline OXTValueRef
OXTScriptExecuteContext::FetchHandler(OXTScriptInstanceRef p_instance,
									 OXTScriptHandlerDefinition *p_handler_def)
{
	if (m_error)
	{
		return nil;
	}
	
	OXTHandlerRef t_handler;
	if (!OXTScriptEvaluateHandlerInInstanceInternal(p_instance,
												   p_handler_def,
												   t_handler))
	{
		Rethrow();
		return nil;
	}
	
	return t_handler;
}

inline OXTValueRef
OXTScriptExecuteContext::FetchForeignHandler(OXTScriptInstanceRef p_instance,
											OXTScriptForeignHandlerDefinition *p_handler_def)
{
	if (m_error)
	{
		return nil;
	}
	
	bool t_bound;
	if (!OXTScriptTryToBindForeignHandlerInInstanceInternal(p_instance,
														   p_handler_def,
														   t_bound))
	{
		Rethrow();
		return nil;
	}

	if (!t_bound)
	{
		return kOXTNull;
	}
	
	OXTHandlerRef t_handler;
	if (!OXTScriptEvaluateHandlerInInstanceInternal(p_instance,
												   p_handler_def,
												   t_handler))
	{
		Rethrow();
		return nil;
	}
	
	return t_handler;
}

inline OXTValueRef
OXTScriptExecuteContext::FetchVariable(OXTScriptInstanceRef p_instance,
									  OXTScriptVariableDefinition *p_variable_def) const
{
    return p_instance->slots[p_variable_def->slot_index];
}

inline void
OXTScriptExecuteContext::StoreVariable(OXTScriptInstanceRef p_instance,
                                      OXTScriptVariableDefinition *p_variable_def,
                                      OXTValueRef p_value)
{
	if (m_error)
	{
		return;
	}
	
#ifdef OXTSCRIPT_DEBUG_EXECUTE
	OXTLog("Store %p into variable %u", p_value, p_variable_def->slot_index);
#endif
	
    OXTValueRef& t_slot_ref = p_instance->slots[p_variable_def->slot_index];
    if (t_slot_ref == p_value)
        return;
    
    OXTValueRelease(t_slot_ref);
    if (p_value != nil)
        OXTValueRetain(p_value);
    t_slot_ref = p_value;
}

inline OXTValueRef
OXTScriptExecuteContext::CheckedFetchRegister(uindex_t p_index)
{
	if (m_error)
	{
		return nil;
	}
	
    OXTValueRef t_value;
    t_value = FetchRegister(p_index);
    
    if (t_value == nil)
    {
        ThrowLocalVariableUsedBeforeAssigned(p_index);
        return nil;
    }
    
    return t_value;
}

inline bool
OXTScriptExecuteContext::CheckedStoreRegister(uindex_t p_index,
                                             OXTValueRef p_value)
{
	if (m_error)
	{
		return false;
	}
	
    OXTTypeInfoRef t_type;
    t_type = GetTypeOfRegister(p_index);
	
	OXTAutoValueRef t_converted_value;
    if (!Convert(p_value,
				 t_type,
				 &t_converted_value))
    {
		return false;
	}
	
	if (*t_converted_value == nil)
	{
        ThrowInvalidValueForLocalVariable(p_index,
										  p_value);
        return false;
    }
    
    StoreRegister(p_index,
                  *t_converted_value);
	
	return true;
}

inline bool
OXTScriptExecuteContext::CheckedFetchRegisterAsBool(uindex_t p_index)
{
    OXTValueRef t_value;
    t_value = CheckedFetchRegister(p_index);
    if (t_value == nil)
        return false;
    
    bool t_value_as_bool;
    if (OXTValueGetTypeCode(t_value) == kOXTValueTypeCodeBoolean)
    {
        t_value_as_bool = (t_value == kOXTTrue);
    }
    else if (OXTValueGetTypeInfo(t_value) == kOXTBoolTypeInfo ||
             OXTValueGetTypeInfo(t_value) == kOXTCBoolTypeInfo)
    {
        t_value_as_bool = *(bool *)OXTForeignValueGetContentsPtr(t_value);
    }
    else
    {
        ThrowNotABooleanOrBoolValue(t_value);
        return false;
    }
    
    return t_value_as_bool;
}

inline OXTValueRef
OXTScriptExecuteContext::CheckedFetchVariable(OXTScriptInstanceRef p_instance,
                                             OXTScriptVariableDefinition *p_definition)
{
	if (m_error)
	{
		return nil;
	}
	
    OXTValueRef t_value;
    t_value = FetchVariable(p_instance,
                            p_definition);
    
    if (t_value == nil)
    {
        ThrowGlobalVariableUsedBeforeAssigned(p_instance,
                                              p_definition);
        return nil;
    }
    
    return t_value;
}

inline void
OXTScriptExecuteContext::CheckedStoreVariable(OXTScriptInstanceRef p_instance,
                                             OXTScriptVariableDefinition *p_definition,
                                             OXTValueRef p_value)
{
	if (m_error)
	{
		return;
	}
	
    OXTTypeInfoRef t_type;
    t_type = p_instance->module->types[p_definition->type]->typeinfo;
	
	OXTAutoValueRef t_converted_value;
	if (!Convert(p_value,
				 t_type,
				 &t_converted_value))
	{
		return;
	}
	
	if (*t_converted_value == nil)
	{

        ThrowInvalidValueForGlobalVariable(p_instance,
                                           p_definition,
                                           p_value);
        return;
    }
    
    StoreVariable(p_instance,
                  p_definition,
                  *t_converted_value);
}

inline void
OXTScriptExecuteContext::Jump(index_t p_offset)
{
    if (m_error)
	{
        return;
	}
	
#ifdef OXTSCRIPT_DEBUG_EXECUTE
	OXTLog("Jump from %u to %u", GetAddress(), GetAddress() + p_offset);
#endif
	
    m_next_bytecode_ptr = m_bytecode_ptr + p_offset;
}

inline void
OXTScriptExecuteContext::PushFrame(OXTScriptInstanceRef p_instance,
                                  OXTScriptHandlerDefinition *p_handler_def,
                                  uindex_t p_result_reg,
                                  OXTSpan<const uindex_t> p_argument_regs)
{
    if (m_error)
	{
        return;
	}
	
#ifdef OXTSCRIPT_DEBUG_EXECUTE
	OXTLog("Push frame for handler %u", p_handler_def->index);
#endif
	
    OXTAutoPointer<Frame> t_new_frame(CreateFrame(p_instance,
                                                 p_handler_def));
    if (*t_new_frame == nil)
    {
        return;
    }
	
    // Set up the new frame.
    t_new_frame->caller = m_frame;
    t_new_frame->return_address = GetNextAddress();
    t_new_frame->result = p_result_reg;
    
    // Fetch the handler signature.
    OXTTypeInfoRef t_signature =
        GetSignatureOfHandler(p_instance,
                              p_handler_def);
    
    // Check the parameter count.
    if (OXTHandlerTypeInfoGetParameterCount(t_signature) != (uindex_t)p_argument_regs.size())
    {
        ThrowWrongNumberOfArguments(p_instance,
                                    p_handler_def,
                                    p_argument_regs.size());
        return;
    }
    
    // Now initialize the parameter slots, taking note of whether we need
    // a mapping array.
    bool t_needs_mapping = false;
    for(uindex_t i = 0; i < OXTHandlerTypeInfoGetParameterCount(t_signature); ++i)
    {
        OXTHandlerTypeFieldMode t_param_mode =
            OXTHandlerTypeInfoGetParameterMode(t_signature,
                                              i);
        
        OXTTypeInfoRef t_param_type =
            OXTHandlerTypeInfoGetParameterType(t_signature,
                                              i);
        
        // If we have an out or inout argument we need a mapping array.
        if (t_param_mode != kOXTHandlerTypeFieldModeIn)
        {
            t_needs_mapping = true;
        }
		
		// If we have an out parameter, then there is no initial value to
		// assign - default init is done in bytecode directly.
		if (t_param_mode == kOXTHandlerTypeFieldModeOut)
		{
			continue;
		}
		
		// Ensure the value we pass into the new frame is of the correct
		// type.
		OXTValueRef t_incoming_value =
				CheckedFetchRegister(p_argument_regs[i]);
		
		// If nil, then the value is unassigned and thus an error has already
		// occurred.
		if (t_incoming_value == nil)
		{
			return;
		}
		
		// Attempt to convert the value to the required slot type.
		OXTAutoValueRef t_initial_value;
		if (!Convert(t_incoming_value,
					 t_param_type,
					 &t_initial_value))
		{
			return;
		}
		
		// If the converted value is nil, then it is an invalid conversion.
		if (*t_initial_value == nil)
		{
			ThrowInvalidValueForArgument(p_instance,
										 p_handler_def,
										 i,
										 t_incoming_value);
			return;
        }
        
        // We now have the initial value, in the type required for the target
		// parameter slot.
		t_new_frame->slots[i] = t_initial_value.Take();
    }
    
    //
    
    // If there are any out or inout parameters, we need to store the
    // caller registers that were passed so we can copy back at the end.
    if (t_needs_mapping)
    {
	    if (!OXTMemoryNewArray(p_argument_regs.size(),
                              t_new_frame->mapping))
        {
            Rethrow();
            return;
        }
        
        OXTMemoryCopy(t_new_frame->mapping,
                     p_argument_regs.data(),
                     p_argument_regs.sizeBytes());
    }
    
    // Finally, make the new frame the current frame and set the
    // new bytecode ptr.
    t_new_frame.Take(m_frame);
    m_next_bytecode_ptr = p_instance->module->bytecode + p_handler_def->start_address;
}

inline void
OXTScriptExecuteContext::PopFrame(uindex_t p_result_reg)
{
	if (m_error)
	{
		return;
	}
	
#ifdef OXTSCRIPT_DEBUG_EXECUTE
	OXTLog("Pop frame");
#endif
	
	///// Process callee side of the frame.
	
	// Get the signature of the frame.
	OXTTypeInfoRef t_signature =
		GetSignatureOfHandler(m_frame->instance,
							  m_frame->handler);
	
	// Get the parameter count.
	uindex_t t_parameter_count =
		OXTHandlerTypeInfoGetParameterCount(t_signature);
	
	// First fetch the return value, if any. This will throw an error if
	// the slot is unassigned - type checking should occur in the caller
	// frame (after the pop).
	OXTValueRef t_return_value;
	if (p_result_reg != UINDEX_MAX)
	{
		t_return_value = CheckedFetchRegister(p_result_reg);
		if (t_return_value == nil)
			return;
	}
	else
	{
		t_return_value = kOXTNull;
	}
	
	// Now double check that all the out parameters are assigned - if any.
	if (m_frame->mapping != nil)
	{
		for(uindex_t i = 0; i < t_parameter_count; i++)
		{
			OXTHandlerTypeFieldMode t_mode =
				OXTHandlerTypeInfoGetParameterMode(t_signature,
												  i);
			
			// Ignore any in mode parameters.
			if (t_mode == kOXTHandlerTypeFieldModeIn)
			{
				continue;
			}
			
			// Now try to fetch the value.
			OXTValueRef t_out_value =
				CheckedFetchRegister(i);
			if (t_out_value == nil)
			{
				return;
			}
		}
	}
	
	// Convert the return value to the required type.
	OXTAutoValueRef t_converted_return_value;
	if (!Convert(t_return_value,
				 OXTHandlerTypeInfoGetReturnType(t_signature),
				 &t_converted_return_value))
	{
		return;
	}
	
	if (*t_converted_return_value == nil)
	{
		ThrowInvalidValueForReturnValue(m_frame->instance,
										m_frame->handler,
										t_return_value);
		return;
	}
	
	///// Process caller side of the frame.
	
    // Unlink the frame - this means subsequent errors will be reported against
	// the caller.
    OXTAutoPointer<Frame> t_popped_frame(m_frame);
    m_frame = m_frame->caller;
	
	// What we do now depends on whether this is the root frame or not.
	if (m_frame != nil)
	{
		// Copy back the return value.
		if (!CheckedStoreRegister(t_popped_frame->result,
								  *t_converted_return_value))
		{
			return;
		}
		
		// Now copy back the out parameters - if any.
		if (t_popped_frame->mapping != nil)
		{
			for(uindex_t i = 0; i < t_parameter_count; i++)
			{
				OXTHandlerTypeFieldMode t_mode =
				OXTHandlerTypeInfoGetParameterMode(t_signature,
												  i);
				
				// Ignore any in mode parameters.
				if (t_mode == kOXTHandlerTypeFieldModeIn)
				{
					continue;
				}
				
				if (!CheckedStoreRegister(t_popped_frame->mapping[i],
										   t_popped_frame->slots[i]))
				{
					return;
				}
			}
		}
		
		m_next_bytecode_ptr = m_frame->instance->module->bytecode + t_popped_frame->return_address;
	}
	else
	{
		if (m_root_result != nil)
			*m_root_result = OXTValueRetain(t_return_value);
		
		if (!m_root_arguments.empty())
		{
			for(uindex_t i = 0; i < t_parameter_count; i++)
			{
				OXTHandlerTypeFieldMode t_mode =
				OXTHandlerTypeInfoGetParameterMode(t_signature,
												  i);
				
				// Ignore any in mode parameters.
				if (t_mode == kOXTHandlerTypeFieldModeIn)
				{
					continue;
				}
				
				OXTValueAssign(m_root_arguments[i],
							  t_popped_frame->slots[i]);
			}
		}
		
		m_next_bytecode_ptr = nil;
	}
}

inline void
OXTScriptExecuteContext::Enter(OXTScriptInstanceRef p_instance,
							  OXTScriptHandlerDefinition *p_handler_def,
                              OXTSpan<OXTValueRef> p_arguments,
							  OXTValueRef *r_value)
{
	if (m_error)
	{
		return;
	}
	
#ifdef OXTSCRIPT_DEBUG_EXECUTE
	OXTLog("Enter frame for handler %u", p_handler_def->index);
#endif
	
	// A C function that calls a handler again, after that has gone too deep, would
	// have it go as deep once more. (A sort does: it goes on with its next pair)
	if (OXTScriptIsTooDeepErrorPending())
	{
		Rethrow();
		return;
	}
	
	if (OXTScriptIsCallStackNearlyFull())
	{
		m_too_deep = true;
		Rethrow(OXTScriptThrowTooDeepError());
		return;
	}
	
	OXTAutoPointer<Frame> t_new_frame(CreateFrame(p_instance,
												 p_handler_def));
	if (*t_new_frame == nil)
	{
		return;
	}
	
	// Set up the root frame.
	t_new_frame->caller = nil;
	t_new_frame->return_address = UINDEX_MAX;
	t_new_frame->result = 0;
	
	// Fetch the handler signature.
	OXTTypeInfoRef t_signature =
			GetSignatureOfHandler(p_instance,
								  p_handler_def);
	
	// Check the parameter count.
	if (OXTHandlerTypeInfoGetParameterCount(t_signature) != (uindex_t)p_arguments.size())
	{
		ThrowWrongNumberOfArguments(p_instance,
									p_handler_def,
		                            p_arguments.size());
		return;
	}

	// Copy the arguments into the parameter slots.
	for(uindex_t i = 0; i < OXTHandlerTypeInfoGetParameterCount(t_signature); ++i)
	{
		OXTHandlerTypeFieldMode t_param_mode =
				OXTHandlerTypeInfoGetParameterMode(t_signature,
												  i);
	
		if (t_param_mode == kOXTHandlerTypeFieldModeOut)
		{
			continue;
		}
		
		OXTTypeInfoRef t_param_type =
				OXTHandlerTypeInfoGetParameterType(t_signature,
												  i);
		
		// Attempt to convert the value to the required slot type.
		OXTAutoValueRef t_initial_value;
		if (!Convert(p_arguments[i],
					 t_param_type,
					 &t_initial_value))
		{
			return;
		}
		
		// If the converted value is nil, then it is an invalid conversion.
		if (*t_initial_value == nil)
		{
			ThrowInvalidValueForArgument(p_instance,
										 p_handler_def,
										 i,
										 p_arguments[i]);
			return;
		}
		
		// We now have the initial value, in the type required for the target
		// parameter slot.
		t_new_frame->slots[i] = t_initial_value.Take();
	}
	
	// Setup the execution state.
	t_new_frame.Take(m_frame);
	m_bytecode_ptr = nil;
	m_next_bytecode_ptr = p_instance->module->bytecode + p_handler_def->start_address;

	m_root_arguments = p_arguments;
	m_root_result = r_value;
	
	return;
}

inline bool
OXTScriptExecuteContext::Leave(void)
{
	// If an error occurred, we must unwind the LCB stack.
	if (m_error)
	{
		// Catch the pending error on the thread. If there is no pending error
		// it means that something has failed to actually throw an error when
		// the error state arose.
		OXTAutoErrorRef t_error;
		if (!OXTErrorCatch(&t_error))
		{
			// If this call fails then it will be due to oom, there is nothing
			// more we can do so we just return.
			if (!OXTScriptCreateErrorExpectedError(&t_error))
			{
				return false;
			}
		}
		
		// Now we loop back through the frames, adding the backtrace
		// information as we go.
		
		// Position information is stored in modules as a list of triples
		// (address, file, line) sorted by address. The address is that
		// of the first instruction generated for a given source line. Each
		// frame stores the return_address which is the address of the
		// instruction after the invoke which caused the new frame. Therefore
		// to find the position corresponding to each frame, we look
		// for the last position whose address is strictly less than the
		// return_address.
		
		// As the address of the current frame is stored in the context,
		// we fetch it here, and replace by the return_address as we step
		// back up the frames.
		uindex_t t_address;
		t_address = m_frame != nil ? GetNextAddress() : 0;
		
		// (When there are too many frames, the first ones say it all)
		uindex_t t_frames_left = m_too_deep ? kMaxFramesInTooDeepError : UINDEX_MAX;
		while(m_frame != nil)
		{
			const OXTScriptModuleRef t_module =
			m_frame->instance->module;
			
			// If the module of the frame has debug info then we add the
			// source info, otherwise we just skip the frame.
			if (t_module->position_count > 0 &&
				t_frames_left > 0)
			{
				t_frames_left -= 1;
				
				uindex_t t_index;
				for(t_index = 0; t_index < t_module->position_count - 1; t_index++)
				{
					if (t_module->positions[t_index + 1].address >= t_address)
					{
						break;
					}
				}
				
				const OXTScriptPosition *t_position =
				&t_module->positions[t_index];
				
				// If unwinding fails (due to oom), then we cease processing
				// and drop the error, allowing the new error to be propagate.
				// (What comes before the first statement has no file)
				if (!OXTErrorUnwind(*t_error,
								   t_position->file < t_module->source_file_count ?
									t_module->source_files[t_position->file] :
									kOXTEmptyName,
								   t_position->line,
								   1))
				{
					t_error.Reset();
					break;
				}
			}
			
			// Move to the calling frame.
			Frame *t_current_frame = m_frame;
			m_frame = m_frame->caller;
			t_address = t_current_frame->return_address;
			delete t_current_frame;
		}
		
		// If an error occurred whilst unwinding, another error will have been
		// thrown, so we just return.
		if (*t_error == nil)
		{
			return false;
		}
		
		// Rethrow the error that we have unwound.
		OXTErrorThrow(*t_error);
		
		return false;
	}
	
#ifdef OXTSCRIPT_DEBUG_EXECUTE
	OXTLog("Leave frame for handler %u", p_handler_def->index);
#endif
	
	return true;
}

inline bool
OXTScriptExecuteContext::Step(void)
{
	if (m_error)
	{
		return false;
	}
	
	if (m_frame == nil)
	{
		return false;
	}
	
	m_bytecode_ptr = m_next_bytecode_ptr;
	
	OXTScriptBytecodeDecode(m_next_bytecode_ptr,
						   m_operation,
						   m_arguments,
						   m_argument_count);

	m_operation_ready = !m_error;
	return m_operation_ready;
}

inline bool
OXTScriptExecuteContext::ResolveTypeInfo(OXTTypeInfoRef p_typeinfo,
										OXTResolvedTypeInfo& r_resolved_typeinfo)
{
	if (!OXTTypeInfoResolve(p_typeinfo, r_resolved_typeinfo))
	{
		Rethrow(OXTErrorThrowUnboundType(p_typeinfo));
		return false;
	}
	
	return true;
}

inline void
OXTScriptExecuteContext::ResolveDefinition(uindex_t p_index,
										  OXTScriptInstanceRef& r_instance,
										  OXTScriptDefinition*& r_definition) const
{
	OXTScriptDefinition *t_definition;
	t_definition = m_frame->instance->module->definitions[p_index];
	
	OXTScriptInstanceRef t_instance;
	if (t_definition->kind != kOXTScriptDefinitionKindExternal)
	{
		t_instance = m_frame->instance;
	}
	else
	{
		OXTScriptExternalDefinition *t_ext_def;
		t_ext_def = static_cast<OXTScriptExternalDefinition *>(t_definition);
		
		OXTScriptImportedDefinition *t_import_def;
		t_import_def = &m_frame->instance->module->imported_definitions[t_ext_def->index];
		
		t_instance = t_import_def->resolved_module->shared_instance;
		t_definition = t_import_def->resolved_definition;
	}
	
	r_instance = t_instance;
	r_definition = t_definition;
}

inline void
OXTScriptExecuteContext::Rethrow(bool /*ignored*/)
{
	m_error = true;
}

//////////

inline void
OXTScriptExecuteContext::ThrowUnableToResolveMultiInvoke(OXTScriptDefinitionGroupDefinition *p_group,
                                                        OXTSpan<const uindex_t> p_arguments)
{
	OXTAutoProperListRef t_args;
	if (!OXTProperListCreateMutable(&t_args))
		return;

    for (const uindex_t t_argument : p_arguments)
    {
		OXTValueRef t_value;
		t_value = FetchRegister(t_argument);
		
		if (t_value == nil)
		{
			t_value = kOXTNull;
		}
		
		if (!OXTProperListPushElementOntoBack(*t_args,
											 t_value))
			return;
	}
	
	Rethrow(OXTScriptThrowUnableToResolveMultiInvokeError(m_frame->instance,
														 p_group,
														 *t_args));
}

inline void
OXTScriptExecuteContext::ThrowNotAHandlerValue(OXTValueRef p_actual_value)
{
	Rethrow(OXTScriptThrowNotAHandlerValueError(p_actual_value));
}

inline void
OXTScriptExecuteContext::ThrowNotAStringValue(OXTValueRef p_actual_value)
{
	Rethrow(OXTScriptThrowNotAStringValueError(p_actual_value));
}

inline void
OXTScriptExecuteContext::ThrowNotABooleanOrBoolValue(OXTValueRef p_actual_value)
{
	Rethrow(OXTScriptThrowNotABooleanOrBoolValueError(p_actual_value));
}

inline void
OXTScriptExecuteContext::ThrowLocalVariableUsedBeforeAssigned(uindex_t p_index)
{
	Rethrow(OXTScriptThrowLocalVariableUsedBeforeAssignedError(m_frame->instance,
															  m_frame->handler,
															  p_index));
}

inline void
OXTScriptExecuteContext::ThrowInvalidValueForLocalVariable(uindex_t p_index,
														  OXTValueRef p_value)
{
	Rethrow(OXTScriptThrowInvalidValueForLocalVariableError(m_frame->instance,
														   m_frame->handler,
														   p_index,
														   p_value));
}


inline void
OXTScriptExecuteContext::ThrowGlobalVariableUsedBeforeAssigned(OXTScriptInstanceRef p_instance,
															  OXTScriptVariableDefinition *p_variable_def)
{
	Rethrow(OXTScriptThrowGlobalVariableUsedBeforeAssignedError(p_instance,
															   p_variable_def));
}

inline void
OXTScriptExecuteContext::ThrowInvalidValueForGlobalVariable(OXTScriptInstanceRef p_instance,
														   OXTScriptVariableDefinition *p_variable_def,
														   OXTValueRef p_value)
{
	Rethrow(OXTScriptThrowInvalidValueForGlobalVariableError(p_instance,
															p_variable_def,
															p_value));
}

inline void
OXTScriptExecuteContext::ThrowWrongNumberOfArguments(OXTScriptInstanceRef p_instance,
													OXTScriptCommonHandlerDefinition *p_handler_def,
													uindex_t p_argument_count)
{
	Rethrow(OXTScriptThrowWrongNumberOfArgumentsError(p_instance,
													 p_handler_def,
													 p_argument_count));
}

inline void
OXTScriptExecuteContext::ThrowInvalidValueForArgument(OXTScriptInstanceRef p_instance,
													 OXTScriptCommonHandlerDefinition *p_handler_def,
													 uindex_t p_argument,
													 OXTValueRef p_value)
{
	Rethrow(OXTScriptThrowInvalidValueForArgumentError(p_instance,
													  p_handler_def,
													  p_argument,
													  p_value));
}

inline void
OXTScriptExecuteContext::ThrowInvalidValueForReturnValue(OXTScriptInstanceRef p_instance,
														OXTScriptCommonHandlerDefinition *p_handler_def,
														OXTValueRef p_value)
{
	Rethrow(OXTScriptThrowInvalidValueForReturnValueError(p_instance,
														 p_handler_def,
														 p_value));
}

//////////

inline OXTScriptExecuteContext::Frame *
OXTScriptExecuteContext::CreateFrame(OXTScriptInstanceRef p_instance,
									OXTScriptHandlerDefinition *p_handler_def)
{
	size_t t_size = sizeof(Frame) + p_handler_def->slot_count * sizeof(OXTValueRef);
	if (s_frames_size + t_size > kMaxFramesSize)
	{
		m_too_deep = true;
		Rethrow(OXTScriptThrowTooDeepError());
		return nil;
	}
	
	Frame *t_frame = new (nothrow) Frame();
	if (t_frame == nil)
	{
		Rethrow(OXTErrorThrowOutOfMemory());
		return nil;
	}
	
	if (!OXTMemoryNewArray(p_handler_def->slot_count,
						  t_frame->slots))
	{
		delete t_frame;
		Rethrow();
		return nil;
	}
	
	// The instance is held for as long as one of its handlers runs. What runs
	// may unload the extension, or delete the widget whose handler it is.
	t_frame->instance = OXTScriptRetainInstance(p_instance);
	t_frame->handler = p_handler_def;
	
	s_frames_size += t_size;
	
	return t_frame;
}

inline
OXTScriptExecuteContext::Frame::~Frame(void)
{
	if (slots != nil)
	{
		for(uindex_t i = 0; i < handler->slot_count; i++)
		{
			OXTValueRelease(slots[i]);
		}
		OXTMemoryDeleteArray(slots);
	}
	
	if (mapping != nil)
	{
		OXTMemoryDeleteArray(mapping);
	}
	
	// (Last, as the handler's definition goes with it)
	if (instance != nil)
	{
		s_frames_size -= sizeof(Frame) + handler->slot_count * sizeof(OXTValueRef);
		OXTScriptReleaseInstance(instance);
	}
}

//////////
