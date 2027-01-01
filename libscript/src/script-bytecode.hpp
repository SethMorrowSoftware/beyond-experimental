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

#include "script-validate.hpp"
#include "script-execute.hpp"

#undef DEBUG_EXECUTION

/*
struct OXTScriptBytecodeOp_Noop
{
	// The code used to specify the operation
	static const OXTScriptBytecodeOpcode kCode = kOXTScriptBytecodeOpcodeNoop;
 
	// The name of the operation, as used in bytecode blocks
	static const char *kName = "noop";
 
	// The parameter description of the operation:
	//   l - label
	//   r - register (param, local or temp)
	//   c - constant pool index
	//   d - fetchable definition (variable, constant, handler)
	//   h - handler definition
	//   v - variable definition
	// The final char of the description string can be one of:
	//   ? - the final parameter is optional
	//   * - the final parameter type is expected 0-n times
	//   % - the final parameter type is expected 0-2n times
	//
	static const char *kFormat = "";
	
	// Validate is performed when a module is loaded to ensure that the
	// operation is well-formed in terms of its argument.
	static bool Validate(OXTScriptValidateContext& ctxt)
	{
		return true;
	}
	
	// Execute is performed during execution to actually run the given
	// operation.
	static bool Execute(OXTScriptExecuteContext& ctxt)
	{
		return true;
	}
};
*/

struct OXTScriptBytecodeOpInfo
{
	OXTScriptBytecodeOp code;
	const char *name;
	const char *format;
};

#define OXT_SCRIPT_DEFINE_BYTECODE(NameM, LabelM, FormatM) \
	static const OXTScriptBytecodeOpInfo& Describe(void) \
	{ \
		static OXTScriptBytecodeOpInfo s_info = \
		{ \
			kOXTScriptBytecodeOp##NameM, \
			LabelM, \
			FormatM \
		}; \
		return s_info; \
	}

struct OXTScriptBytecodeOp_Jump
{
	// jump <offset>
	//
	// Jump <offset> bytes in the bytecode relative to the jump opcode's
	// address.
	
	OXT_SCRIPT_DEFINE_BYTECODE(Jump, "jump", "l")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckArity(1);
		ctxt.CheckAddress(ctxt.GetAddress() +
						  ctxt.GetSignedArgument(0));
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
#ifdef DEBUG_EXECUTION
		OXTLog("Jump to %u", ctxt.GetAddress() + ctxt.GetSignedArgument(0));
#endif
		
		ctxt.Jump(ctxt.GetSignedArgument(0));
	}
};

template<bool IfTrue>
struct OXTScriptBytecodeOp_JumpIf
{
	// jump_if* <cond-reg>, <offset>
	//
	// Test <cond-reg> is a bool, and if so jump <offset> bytes in the bytecode
	// relative to the jump_if*'s opcode's address if the value in <cond-reg>
	// is IfTrue.
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckArity(2);
		ctxt.CheckRegister(ctxt.GetArgument(0));
		ctxt.CheckAddress(ctxt.GetAddress() +
						  ctxt.GetSignedArgument(1));
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		if (IfTrue != ctxt.CheckedFetchRegisterAsBool(ctxt.GetArgument(0)))
			return;
		
#ifdef DEBUG_EXECUTION
		OXTLog("Jump to %u", ctxt.GetAddress() + ctxt.GetSignedArgument(2));
#endif
		
		ctxt.Jump(ctxt.GetSignedArgument(1));
	}
};

struct OXTScriptBytecodeOp_JumpIfFalse: public OXTScriptBytecodeOp_JumpIf<false>
{
	OXT_SCRIPT_DEFINE_BYTECODE(JumpIfFalse, "jump_if_false", "rl")
};

struct OXTScriptBytecodeOp_JumpIfTrue: public OXTScriptBytecodeOp_JumpIf<true>
{
	OXT_SCRIPT_DEFINE_BYTECODE(JumpIfTrue, "jump_if_true", "rl")
};

struct OXTScriptBytecodeOp_AssignConstant
{
	// assign_constant <dst-reg>, <constant-idx>
	//
	// Fetch the constant pool value at <constant-idx> and store into
	// <dst-reg>. The constant must conform to the type of register.
	
	OXT_SCRIPT_DEFINE_BYTECODE(AssignConstant, "assign_constant", "rc")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckArity(2);
		ctxt.CheckRegister(ctxt.GetArgument(0));
		ctxt.CheckValue(ctxt.GetArgument(1));
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
#ifdef DEBUG_EXECUTION
		OXTLog("Assign constant %p to register %u",
				ctxt.FetchValue(ctxt.GetArgument(1)),
				ctxt.GetArgument(0));
#endif
		
		ctxt.CheckedStoreRegister(ctxt.GetArgument(0),
								  ctxt.FetchValue(ctxt.GetArgument(1)));
	}
};

struct OXTScriptBytecodeOp_Assign
{
	// assign <dst-reg>, <src-reg>
	//
	// Fetch the value from <src-reg> and store it into <dst-reg>. The value
	// being stored must conform to the type of the register.
	
	OXT_SCRIPT_DEFINE_BYTECODE(Assign, "assign", "rr")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckArity(2);
		ctxt.CheckRegister(ctxt.GetArgument(0));
		ctxt.CheckRegister(ctxt.GetArgument(1));
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
#ifdef DEBUG_EXECUTION
		OXTLog("Assign value %p from register %u to register %u",
			  ctxt.CheckedFetchRegister(ctxt.GetArgument(1)),
			  ctxt.GetArgument(1),
			  ctxt.GetArgument(0));
#endif
		
		ctxt.CheckedStoreRegister(ctxt.GetArgument(0),
								  ctxt.CheckedFetchRegister(ctxt.GetArgument(1)));
	}
};

struct OXTScriptBytecodeOp_Return
{
	// return [ <result-reg> ]
	//
	// Return from the current frame, setting the normal return value to the
	// contents of <result-reg> if specified, and nothing if not. The return
	// value must conform to the type of the handler's return value.
	
	OXT_SCRIPT_DEFINE_BYTECODE(Return, "return", "r?")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckMaximumArity(1);
	
		if (ctxt.GetArity() == 1)
		{
			ctxt.CheckRegister(ctxt.GetArgument(0));
		}
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		// Fetch the return value, this ensures that is it an assigned slot.
		uindex_t t_return_value_reg = UINDEX_MAX;
		if (ctxt.GetArgumentCount() != 0)
			t_return_value_reg = ctxt.GetArgument(0);
		
#ifdef DEBUG_EXECUTION
		OXTLog("Return with value in register %u",
			  t_return_value_reg);
#endif
		
		ctxt.PopFrame(t_return_value_reg);
	}
};

struct OXTScriptBytecodeOp_Invoke
{
	// invoke <handler-idx>, <result-reg>, <arg_1-reg>, ..., <arg_n-reg>
	//
	// Invoke the given handler (which can be a normal handler, foreign handler
	// or a handler group), returning the value into result-reg and using the
	// arg_i-reg's as the in, out and inout parameters.
	
	OXT_SCRIPT_DEFINE_BYTECODE(Invoke, "invoke", "hrr*")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckMinimumArity(2);
		
		ctxt.CheckHandler(ctxt.GetArgument(0));
		
		for(uindex_t i = 1; i < ctxt.GetArity(); i++)
			ctxt.CheckRegister(ctxt.GetArgument(i));
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		// Resolve the import definition chain for the specified definition.
		OXTScriptInstanceRef t_instance = nil;
		OXTScriptDefinition *t_definition = nil;
		ctxt.ResolveDefinition(ctxt.GetArgument(0),
							   t_instance,
							   t_definition);
		
		// The result register is the second argument.
		uindex_t t_result_reg;
		t_result_reg = ctxt.GetArgument(1);
		
		// The argument list starts at the third argument.
		OXTSpan<const uindex_t> t_arguments(ctxt.GetArguments().subspan(2));

#ifdef DEBUG_EXECUTION
		OXTLog("Select handler into register %u", t_result_reg);
		for (OXTSpan<const uindex_t> t_rest = t_arguments; !t_rest.empty(); ++t_rest)
			OXTLog("  argument register %u", *t_rest);
#endif
		
		// If the definition kind is a group, then we must select which handler
		// in the group is appropriate based on the in-mode argument types.
		OXTScriptInstanceRef t_resolved_instance = nil;
		OXTScriptDefinition *t_resolved_definition = nil;
		if (t_definition -> kind == kOXTScriptDefinitionKindDefinitionGroup)
		{
			SelectDefinitionFromGroup(ctxt,
									  t_instance,
									  static_cast<OXTScriptDefinitionGroupDefinition *>(t_definition),
			                          t_arguments,
									  t_resolved_instance,
									  t_resolved_definition);
		}
		else
		{
			t_resolved_instance = t_instance;
			t_resolved_definition = t_definition;
		}
	
		// If we have no definition (due to failure), we return,
		if (t_resolved_definition == nil)
			return;
		
#ifdef DEBUG_EXECUTION
		OXTLog("  handler is %@", OXTScriptGetNameOfDefinitionInModule(t_resolved_instance->module, t_resolved_definition));
#endif
		
		switch(t_resolved_definition->kind)
		{
			case kOXTScriptDefinitionKindHandler:
			{
                OXTScriptModuleRef t_previous = OXTScriptSetCurrentModule(t_resolved_instance->module);
				ctxt.PushFrame(t_resolved_instance,
							   static_cast<OXTScriptHandlerDefinition *>(t_resolved_definition),
							   t_result_reg,
				               t_arguments);
                OXTScriptSetCurrentModule(t_previous);
			}
			break;
				
			case kOXTScriptDefinitionKindForeignHandler:
			{
				ctxt.InvokeForeign(t_resolved_instance,
								   static_cast<OXTScriptForeignHandlerDefinition *>(t_resolved_definition),
								   t_result_reg,
				                   t_arguments);
			}
			break;
				
			default:
			{
				__OXTScriptUnreachable__("invalid definition kind in invoke");
			}
			break;
		}
	}
	
private:
	static void SelectDefinitionFromGroup(OXTScriptExecuteContext& ctxt,
										  OXTScriptInstanceRef p_instance,
										  OXTScriptDefinitionGroupDefinition *p_group,
	                                      OXTSpan<const uindex_t> p_arguments,
										  OXTScriptInstanceRef& r_selected_instance,
										  OXTScriptDefinition*& r_selected_definition)
	{
		// We use a simple scoring mechanism to determine which method to use. If
		// input type for an argument is equal to expected type, then this is a
		// score of zero. If input type for an argument conforms to expected type, then
		// this is a score of 1. The method with the lowest score is chosen
        // unless multiple variants have the same score, which is an error.
		
		uindex_t t_min_score = UINDEX_MAX;
		OXTScriptDefinition *t_min_score_definition = nil;
		OXTScriptInstanceRef t_min_score_instance = nil;
        bool t_min_score_ambiguous = false;
        
		for(uindex_t t_handler_idx = 0; t_handler_idx < p_group -> handler_count; t_handler_idx++)
		{
			OXTScriptInstanceRef t_current_instance;
			OXTScriptDefinition *t_current_definition;
			ctxt.ResolveDefinition(p_group -> handlers[t_handler_idx],
								   t_current_instance,
								   t_current_definition);
			
			OXTScriptCommonHandlerDefinition *t_current_handler;
			t_current_handler = static_cast<OXTScriptCommonHandlerDefinition *>(t_current_definition);
			
			// The signature of handler definitions is always a handler typeinfo.
			OXTTypeInfoRef t_current_signature;
			t_current_signature = t_current_instance -> module -> types[t_current_handler -> type] -> typeinfo;
			
			if (OXTHandlerTypeInfoGetParameterCount(t_current_signature) != (uindex_t)p_arguments.size())
				continue;
			
			uindex_t t_current_score = 0;
			for(uindex_t t_arg_idx = 0; t_arg_idx < (uindex_t)p_arguments.size(); t_arg_idx++)
			{
				// We can't compare types of out arguments as they have no value
				// (yet).
				if (OXTHandlerTypeInfoGetParameterMode(t_current_signature,
													  t_arg_idx) == kOXTHandlerTypeFieldModeOut)
					continue;
				
				// Fetch the value in the register.
				OXTValueRef t_arg_value;
				t_arg_value = ctxt.CheckedFetchRegister(p_arguments[t_arg_idx]);
				
				// If the fetch failed, there was an error.
				if (t_arg_value == nil)
					return;
				
				OXTTypeInfoRef t_arg_type, t_param_type;
				t_arg_type = OXTValueGetTypeInfo(t_arg_value);
				t_param_type = OXTHandlerTypeInfoGetParameterType(t_current_signature,
																 t_arg_idx);
				
				// If the typeinfo's are the same, short-circuit to a score of 0
				if (t_arg_type == t_param_type)
					continue;
				
				// If the types don't conform, then this method is no good.
				if (!OXTTypeInfoConforms(t_arg_type,
										t_param_type))
				{
					t_current_score = UINDEX_MAX;
					break;
				}
				
				// Otherwise we have a score of 1
				t_current_score += 1;
			}

            if (t_current_score == t_min_score)
            {
                // The minimum score is ambiguous - multiple alternatives have
                // equal scores.
                t_min_score_ambiguous = true;
            }
			else if (t_current_score < t_min_score)
			{
                // A new minimum score has been found
                t_min_score = t_current_score;
				t_min_score_definition = t_current_definition;
				t_min_score_instance = t_current_instance;
                t_min_score_ambiguous = false;
			}
		}
		if (t_min_score_ambiguous || t_min_score_definition == NULL)
		{
			ctxt.ThrowUnableToResolveMultiInvoke(p_group, p_arguments);
			return;
		}
		
		r_selected_instance = t_min_score_instance;
		r_selected_definition = t_min_score_definition;
	}
};

struct OXTScriptBytecodeOp_InvokeIndirect
{
	// invoke_indirect <handler-reg>, <result-reg>, <arg_1-reg>, ..., <arg_n-reg>
	//
	// Invoke the handler value in handler-reg, returning the value into
	// result-reg and using the arg_i-reg's as the in, out and inout parameters.
	
	OXT_SCRIPT_DEFINE_BYTECODE(InvokeIndirect, "invoke_indirect", "rrr*")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckMinimumArity(2);
			
		ctxt.CheckRegister(ctxt.GetArgument(0));
		
		for(uindex_t i = 1; i < ctxt.GetArity(); i++)
			ctxt.CheckRegister(ctxt.GetArgument(i));
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		// The result register is the second argument.
		uindex_t t_result_reg;
		t_result_reg = ctxt.GetArgument(1);
		
		// The argument list starts at the third argument.
		OXTSpan<const uindex_t> t_argument_regs(ctxt.GetArguments().subspan(2));
		
		OXTValueRef t_handler;
		t_handler = ctxt.CheckedFetchRegister(ctxt.GetArgument(0));
		if (t_handler == nil)
			return;
		
		if (OXTValueGetTypeCode(t_handler) != kOXTValueTypeCodeHandler)
		{
			ctxt.ThrowNotAHandlerValue(t_handler);
			return;
		}
		
#ifdef DEBUG_EXECUTION
		OXTLog("Invoke handler value %p from register %u into %u", t_handler, t_result_reg);
		for(OXTSpan<const uindex_t> t_rest = t_argument_regs; !t_rest.empty(); ++t_rest)
			OXTLog("  argument register %u", *t_rest);
#endif

		// If the handler-ref is of 'internal' kind (i.e. a instance/definition
		// pair) then we can invoke directly; otherwise the handler-ref must
		// be wrapping some other sort of invokable handler and thus we must
		// use the OXTHandlerRef API.
		if (OXTScriptHandlerIsInternal((OXTHandlerRef)t_handler))
		{
			InternalInvoke(ctxt,
						   (OXTHandlerRef)t_handler,
						   t_result_reg,
			               t_argument_regs);
		}
		else
		{
			ExternalInvoke(ctxt,
						   (OXTHandlerRef)t_handler,
						   t_result_reg,
			               t_argument_regs);
		}
	}
	
private:
	static void InternalInvoke(OXTScriptExecuteContext& ctxt,
							   OXTHandlerRef p_handler,
							   uindex_t p_result_reg,
	                           OXTSpan<const uindex_t> p_argument_regs)
	{
		// An 'internal' handler-ref is nothing more than an instance/definition
		// pair, so we can execute directly inside this execution context. This
		// avoids packing/unpacking the argument list as OXTValueRefs and we can
		// use the register file directly.
		
		OXTScriptInstanceRef t_handler_instance;
		OXTScriptCommonHandlerDefinition *t_handler_def;
		OXTScriptInternalHandlerQuery(p_handler,
									 t_handler_instance,
									 t_handler_def);
		
		// (The handler of a widget, or of an extension, that is gone)
		if (t_handler_instance == nil)
		{
			ctxt.Rethrow(OXTScriptThrowHandlerIsGoneError());
			return;
		}
		
		switch(t_handler_def->kind)
		{
			case kOXTScriptDefinitionKindHandler:
			{
                OXTScriptModuleRef t_previous = OXTScriptSetCurrentModule(t_handler_instance->module);
				ctxt.PushFrame(t_handler_instance,
							   static_cast<OXTScriptHandlerDefinition *>(t_handler_def),
							   p_result_reg,
				               p_argument_regs);
                OXTScriptSetCurrentModule(t_previous);
			}
			break;
				
			case kOXTScriptDefinitionKindForeignHandler:
			{
				ctxt.InvokeForeign(t_handler_instance,
								   static_cast<OXTScriptForeignHandlerDefinition *>(t_handler_def),
								   p_result_reg,
				                   p_argument_regs);
			}
			break;
				
			default:
			{
				__OXTScriptUnreachable__("invalid definition kind in internal handler-ref");
			}
			break;
		}
	}
	
	static void ExternalInvoke(OXTScriptExecuteContext& ctxt,
							   OXTHandlerRef p_handler,
							   uindex_t p_result_reg,
	                           OXTSpan<const uindex_t> p_argument_regs)
	{
		// An 'external' handler-ref could be from anywhere and so we must use
		// the handler-ref API. Unfortunately, this does mean we have to pack
		// up the values into a list of valuerefs, then unpack them again after-
		// wards.
		
		OXTAutoValueRefArray t_linear_args_array;
		if (!t_linear_args_array.Resize(p_argument_regs.size()))
		{
			ctxt.Rethrow();
			return;
		}
		OXTSpan<OXTValueRef> t_linear_args(t_linear_args_array.Span());
		
		OXTTypeInfoRef t_signature;
		t_signature = OXTValueGetTypeInfo(p_handler);
		
		for(uindex_t t_arg_index = 0; t_arg_index < (uindex_t)p_argument_regs.size(); t_arg_index++)
		{
			// (An out parameter has no value yet)
			if (t_arg_index < OXTHandlerTypeInfoGetParameterCount(t_signature) &&
				OXTHandlerTypeInfoGetParameterMode(t_signature,
												  t_arg_index) == kOXTHandlerTypeFieldModeOut)
				continue;
			
			OXTValueRef t_value = ctxt.CheckedFetchRegister(p_argument_regs[t_arg_index]);
			if (t_value == nil)
				return;
			
			// (The array releases what is in it)
			t_linear_args[t_arg_index] = OXTValueRetain(t_value);
		}
		
		OXTAutoValueRef t_result;
		if (!OXTHandlerInvoke(p_handler,
		                     t_linear_args.data(),
		                     t_linear_args.size(),
							 &t_result))
		{
			ctxt.Rethrow();
			return;
		}
		
		for(uindex_t t_arg_index = 0; t_arg_index < (uindex_t)p_argument_regs.size(); t_arg_index++)
		{
			if (OXTHandlerTypeInfoGetParameterMode(t_signature,
												 t_arg_index) == kOXTHandlerTypeFieldModeIn)
				continue;
			
			ctxt.CheckedStoreRegister(p_argument_regs[t_arg_index],
									  t_linear_args[t_arg_index]);
		}
		
		ctxt.CheckedStoreRegister(p_result_reg,
								  *t_result);
	}
};

struct OXTScriptBytecodeOp_Fetch
{
	// fetch <dst-reg>, <index>
	//
	// Fetch the value from definition index <index> and place it into <dst-reg>.
	// The definition can be a variable, constant, handler or foreign handler.
	
	OXT_SCRIPT_DEFINE_BYTECODE(Fetch, "fetch", "rd")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckArity(2);
		ctxt.CheckRegister(ctxt.GetArgument(0));
		ctxt.CheckFetchable(ctxt.GetArgument(1));
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		// Resolve the import definition chain for the specified definition.
		OXTScriptInstanceRef t_instance = nil;
		OXTScriptDefinition *t_definition = nil;
		ctxt.ResolveDefinition(ctxt.GetArgument(1),
							   t_instance,
							   t_definition);
		
		OXTValueRef t_value = nil;
		switch(t_definition->kind)
		{
			case kOXTScriptDefinitionKindVariable:
			{
				OXTScriptVariableDefinition *t_variable_def;
				t_variable_def = static_cast<OXTScriptVariableDefinition *>(t_definition);
				
				t_value = ctxt.CheckedFetchVariable(t_instance,
													t_variable_def);
			}
			break;
				
			case kOXTScriptDefinitionKindConstant:
			{
				OXTScriptConstantDefinition *t_constant_def;
				t_constant_def = static_cast<OXTScriptConstantDefinition *>(t_definition);
				
				t_value = ctxt.FetchConstant(t_instance,
											 t_constant_def);
			}
			break;
			
			case kOXTScriptDefinitionKindHandler:
			{
				OXTScriptHandlerDefinition *t_handler_def;
				t_handler_def = static_cast<OXTScriptHandlerDefinition *>(t_definition);
				
				t_value = ctxt.FetchHandler(t_instance,
											t_handler_def);
			}
			break;
				
			case kOXTScriptDefinitionKindForeignHandler:
			{
				OXTScriptForeignHandlerDefinition *t_foreign_handler_def;
				t_foreign_handler_def = static_cast<OXTScriptForeignHandlerDefinition *>(t_definition);
				
				t_value = ctxt.FetchForeignHandler(t_instance,
												   t_foreign_handler_def);
			}
			break;
				
			default:
				__OXTScriptUnreachable__("unexpected definition kind for fetch");
				break;
		}
		
#ifdef DEBUG_EXECUTION
		OXTLog("Fetch value %p from definition %@ into register %u", t_value, OXTScriptGetNameOfDefinitionInModule(t_instance->module, t_definition), ctxt.GetArgument(0));
#endif
		
		ctxt.CheckedStoreRegister(ctxt.GetArgument(0),
								  t_value);
	}
};

struct OXTScriptBytecodeOp_Store
{
	// store <src-reg>, <index>
	//
	// Store the value from <src-reg> into the variable definition <index>.
	
	OXT_SCRIPT_DEFINE_BYTECODE(Store, "store", "rv")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		ctxt.CheckArity(2);
		ctxt.CheckRegister(ctxt.GetArgument(0));
		ctxt.CheckVariable(ctxt.GetArgument(1));
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		// Resolve the import definition chain for the specified definition.
		OXTScriptInstanceRef t_instance = nil;
		OXTScriptDefinition *t_definition = nil;
		ctxt.ResolveDefinition(ctxt.GetArgument(1),
							   t_instance,
							   t_definition);
		
		OXTValueRef t_value =
				ctxt.CheckedFetchRegister(ctxt.GetArgument(0));
		
#ifdef DEBUG_EXECUTION
		OXTLog("Store value %p from register %u into definition %@", t_value, ctxt.GetArgument(0), OXTScriptGetNameOfDefinitionInModule(t_instance->module, t_definition));
#endif
		
		ctxt.CheckedStoreVariable(t_instance,
								  static_cast<OXTScriptVariableDefinition *>(t_definition),
								  t_value);
	}
};

struct OXTScriptBytecodeOp_AssignList
{
	// assign-list <dst-reg>, <element_1-reg>, ..., <element_n-reg>
	//
	// Construct a (proper) list value from <element_i-reg>'s and assign to
	// <dst-reg>.
	
	OXT_SCRIPT_DEFINE_BYTECODE(AssignList, "assign_list", "rr*")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		if (ctxt.GetArity() < 1)
		{
			ctxt.ReportInvalidArity();
			return;
		}
		
		ctxt.CheckRegister(ctxt.GetArgument(0));
		
		for(uindex_t t_element_idx = 1; t_element_idx < ctxt.GetArity(); t_element_idx++)
		{
			ctxt.CheckRegister(ctxt.GetArgument(t_element_idx));
		}
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		OXTAutoValueRefArray t_elements;
		if (!t_elements.Resize(ctxt.GetArgumentCount() - 1))
		{
			ctxt.Rethrow();
			return;
		}
		
		for(uindex_t t_element_idx = 0; t_element_idx < t_elements.Size(); t_element_idx++)
		{
            OXTValueRef t_raw_value = ctxt.CheckedFetchRegister(ctxt.GetArgument(t_element_idx + 1));
            if (t_raw_value == nullptr)
            {
                return;
            }

            /* When assigning to a normal slot, Convert is called which bridges
             * foreign values when being placed into an explicitly typed non-
             * foreign slot. The case of assigning to an array element is the
             * same, so we must explicitly bridge. */
            if (!ctxt.Bridge(t_raw_value,
                             t_elements[t_element_idx]))
            {
                return;
            }
		}
		
		OXTAutoProperListRef t_list;
        if (!t_elements.TakeAsProperList(&t_list))
        {
			ctxt.Rethrow();
			return;
		}
		
#ifdef DEBUG_EXECUTION
		OXTLog("Assign list %p to register %u", *t_list, ctxt.GetArgument(0));
#endif
		
		ctxt.CheckedStoreRegister(ctxt.GetArgument(0),
								  *t_list);
	}
};

struct OXTScriptBytecodeOp_AssignArray
{
	// assign-array <dst-reg>, <key_1-reg>, <value_1-reg>, ..., <key_n-reg>, <value_n-reg>
	//
	// Construct an array value from the <key_i-reg>, <value_i-reg> pairs and
	// assign to <dst-reg>.
	
	OXT_SCRIPT_DEFINE_BYTECODE(AssignArray, "assign_array", "rr%")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		if (ctxt.GetArity() < 1 ||
			((ctxt.GetArity() - 1) % 2) != 0)
		{
			ctxt.ReportInvalidArity();
			return;
		}
		
		ctxt.CheckRegister(ctxt.GetArgument(0));
		
		for(uindex_t t_src_idx = 1; t_src_idx < ctxt.GetArity(); t_src_idx++)
		{
			ctxt.CheckRegister(ctxt.GetArgument(t_src_idx));
		}
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		OXTAutoArrayRef t_array;
		if (!OXTArrayCreateMutable(&t_array))
		{
			ctxt.Rethrow();
			return;
		}
		
		for(uindex_t t_arg_idx = 1; t_arg_idx < ctxt.GetArgumentCount(); t_arg_idx += 2)
		{
			OXTValueRef t_raw_key;
			t_raw_key = ctxt.CheckedFetchRegister(ctxt.GetArgument(t_arg_idx));
			if (t_raw_key == nil)
			{
				return;
			}

			if (OXTValueGetTypeCode(t_raw_key) != kOXTValueTypeCodeString)
			{
				ctxt.ThrowNotAStringValue(t_raw_key);
				return;
			}
			
			OXTNewAutoNameRef t_key;
			if (!OXTNameCreate(reinterpret_cast<OXTStringRef>(t_raw_key),
							  &t_key))
			{
				ctxt.Rethrow();
				return;
			}
			
			OXTValueRef t_raw_value;
			t_raw_value = ctxt.CheckedFetchRegister(ctxt.GetArgument(t_arg_idx + 1));
			if (t_raw_value == nil)
			{
				return;
			}
            
            /* When assigning to a normal slot, Convert is called which bridges
             * foreign values when being placed into an explicitly typed non-
             * foreign slot. The case of assigning to an array element is the
             * same, so we must explicitly bridge. */
            OXTAutoValueRef t_value;
            if (!ctxt.Bridge(t_raw_value,
                             &t_value))
            {
                return;
            }
			
			if (!OXTArrayStoreValue(*t_array,
								   false,
								   *t_key,
								   *t_value))
			{
				ctxt.Rethrow();
				return;
			}
		}
		
		if (!t_array.MakeImmutable())
		{
			ctxt.Rethrow();
			return;
		}
		
#ifdef DEBUG_EXECUTION
		OXTLog("Assign array %p to register %u", *t_array, ctxt.GetArgument(0));
#endif
		
		ctxt.CheckedStoreRegister(ctxt.GetArgument(0),
								  *t_array);
	}
};

struct OXTScriptBytecodeOp_Reset
{
	// reset <reg-1>, ..., <reg-n>
	//
	// Reset registers to their default (typed) value. If the type does not have
	// a default value, the register becomes unassigned.
	
	OXT_SCRIPT_DEFINE_BYTECODE(Reset, "reset", "r*")
	
	static void Validate(OXTScriptValidateContext& ctxt)
	{
		for(uindex_t t_reg_idx = 0; t_reg_idx < ctxt.GetArity(); t_reg_idx++)
		{
			ctxt.CheckRegister(ctxt.GetArgument(t_reg_idx));
		}
	}
	
	static void Execute(OXTScriptExecuteContext& ctxt)
	{
		for(uindex_t t_arg = 0; t_arg < ctxt.GetArgumentCount(); t_arg++)
		{
			OXTTypeInfoRef t_type =
				ctxt.GetTypeOfRegister(ctxt.GetArgument(t_arg));
			
			OXTValueRef t_default_value = nil;
			if (t_type != nil)
			{
				t_default_value = OXTTypeInfoGetDefault(t_type);
			}
			
#ifdef DEBUG_EXECUTION
			OXTLog("Reset register %u to value %p", ctxt.GetArgument(t_arg), t_default_value);
#endif
			
			ctxt.StoreRegister(ctxt.GetArgument(t_arg),
							   t_default_value);
		}
	}
};

//////////

#define OXT_SCRIPT_DISPATCH_BYTECODE_OP(Name) \
	case kOXTScriptBytecodeOp##Name: \
		if (!p_visitor.template Visit<OXTScriptBytecodeOp_##Name>(p_arg)) \
			return false; \
		break;

template<class Visitor,
		 typename Arg>
inline bool OXTScriptBytecodeDispatchR(OXTScriptBytecodeOp p_op,
									  const Visitor& p_visitor,
									  Arg& p_arg)
{
#ifdef __GNUC__
	_Pragma("GCC diagnostic push")
	_Pragma("GCC diagnostic error \"-Wswitch\"")
#endif
	switch(p_op)
	{
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(Jump)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(JumpIfFalse)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(JumpIfTrue)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(AssignConstant)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(Assign)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(Return)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(Invoke)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(InvokeIndirect)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(Fetch)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(Store)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(AssignList)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(AssignArray)
		OXT_SCRIPT_DISPATCH_BYTECODE_OP(Reset)
	}
#ifdef __GNUC__
	_Pragma("GCC diagnostic pop")
#endif

	return true;
}

#undef OXT_SCRIPT_DISPATCH_BYTECODE

template<class Visitor,
		 typename Arg>

inline bool OXTScriptBytecodeDispatch(OXTScriptBytecodeOp p_op,
									 const Visitor& p_visitor,
									 Arg& p_arg)
{
	return OXTScriptBytecodeDispatchR(p_op,
									 p_visitor,
									 p_arg);
}

template<class Visitor,
		 typename Arg>
inline bool OXTScriptBytecodeForEach(const Visitor& p_visitor,
									Arg& p_arg)
{
	for(OXTScriptBytecodeOp t_op = kOXTScriptBytecodeOp__First; t_op <= kOXTScriptBytecodeOp__Last; t_op = (OXTScriptBytecodeOp)((int)t_op + 1))
	{
		if (!OXTScriptBytecodeDispatch(t_op,
									  p_visitor,
									  p_arg))
			return false;
	}
	
	return true;
}

class OXTScriptBytecodeValidate_Impl
{
public:
	template<typename OpStruct>
	bool Visit(OXTScriptValidateContext& context) const
	{
		OpStruct::Validate(context);
		return true;
	}
};

inline void OXTScriptBytecodeValidate(OXTScriptValidateState& p_state)
{
	OXTScriptValidateContext ctxt(p_state);
	OXTScriptBytecodeDispatch(p_state.operation,
							 OXTScriptBytecodeValidate_Impl(),
							 ctxt);
}

class OXTScriptBytecodeExecute_Impl
{
public:
	template<typename OpStruct>
	bool Visit(OXTScriptExecuteContext& context) const
	{
		OpStruct::Execute(context);
		return true;
	}
};

inline void OXTScriptBytecodeExecute(OXTScriptExecuteContext& p_context)
{
	OXTScriptBytecodeDispatch(p_context.GetOperation(),
							 OXTScriptBytecodeExecute_Impl(),
							 p_context);
}

