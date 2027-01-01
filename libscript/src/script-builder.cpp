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

#include <foundation.h>
#include <foundation-auto.h>

#include <libscript/script.h>

#include "script-private.h"

#include "script-bytecode.hpp"

////////////////////////////////////////////////////////////////////////////////

// Utility functor, used to fetch the bytecode info struct for the given
// opcode.
struct OXTScriptDescribeBytecodeOp_Impl
{
public:
	template<typename OpStruct>
	bool Visit(const OXTScriptBytecodeOpInfo*& r_info) const
	{
		r_info = &OpStruct::Describe();
		return true;
	}
};

static bool
OXTScriptDescribeBytecodeOp(uindex_t p_opcode,
						   const OXTScriptBytecodeOpInfo*& r_info)
{
	if (p_opcode > kOXTScriptBytecodeOp__Last ||
		!OXTScriptBytecodeDispatchR((OXTScriptBytecodeOp)p_opcode,
								   OXTScriptDescribeBytecodeOp_Impl(),
								   r_info))
	{
		return false;
	}
	
	return true;
}

//////////

class OXTScriptCopyBytecodeNames_Impl
{
public:
	template<typename OpStruct>
	bool Visit(OXTProperListRef x_bytecode_names) const
	{
		if (!OXTProperListPushElementOntoBack(x_bytecode_names,
											 OXTSTR(OpStruct::Describe().name)))
			return false;
		
		return true;
	}
};

bool OXTScriptCopyBytecodeNames(OXTProperListRef& r_bytecode_names)
{
	OXTAutoProperListRef t_bytecode_names;
	if (!OXTProperListCreateMutable(&t_bytecode_names))
		return false;
	
	OXTProperListRef t_bytecode_names_arg = *t_bytecode_names;
	if (!OXTScriptBytecodeForEach(OXTScriptCopyBytecodeNames_Impl(),
								 t_bytecode_names_arg))
		return false;
	
	r_bytecode_names = t_bytecode_names.Take();
	
	return true;
}

//////////

struct OXTScriptLookupBytecode_Impl
{
public:
	struct Args
	{
		const char *name;
		uindex_t& _opcode;
		
		Args(const char *p_name,
			 uindex_t& r_opcode)
			: name(p_name),
			  _opcode(r_opcode)
		{
		}
	};
	
	template<typename OpStruct>
	bool Visit(Args p_args) const
	{
		if (0 != strcmp(p_args.name, OpStruct::Describe().name))
			return true;
		
		p_args._opcode = (uindex_t)OpStruct::Describe().code;
		
		return false;
	}
};

bool OXTScriptLookupBytecode(const char *p_name, uindex_t& r_opcode)
{
	// If we get all the way through the bytecodes without returning false, then
	// it means it wasn't found.
	OXTScriptLookupBytecode_Impl::Args t_args(p_name,
											 r_opcode);
	if (OXTScriptBytecodeForEach(OXTScriptLookupBytecode_Impl(),
								t_args))
		return false;
	
	return true;
}

//////////

const char *OXTScriptDescribeBytecode(uindex_t p_opcode)
{
	const OXTScriptBytecodeOpInfo *t_info;
	if (!OXTScriptDescribeBytecodeOp(p_opcode, t_info))
		return "<unknown>";
	return t_info->name;
}

//////////

OXTScriptBytecodeParameterType OXTScriptDescribeBytecodeParameter(uindex_t p_opcode, uindex_t p_index)
{
	const OXTScriptBytecodeOpInfo *t_info;
	if (!OXTScriptDescribeBytecodeOp(p_opcode, t_info))
		return kOXTScriptBytecodeParameterTypeUnknown;
    
    const char *t_desc;
    t_desc = t_info->format;
    
    size_t t_desc_length;
    t_desc_length = strlen(t_desc);
    
    char t_param_type;
    switch(t_desc[t_desc_length - 1])
    {
        case '?':
            if (p_index >= t_desc_length - 1)
                return kOXTScriptBytecodeParameterTypeUnknown;
            t_param_type = t_desc[p_index];
            break;
            
        case '*':
        case '%':
            if (p_index >= t_desc_length - 1)
                t_param_type = t_desc[t_desc_length - 2];
            else
                t_param_type = t_desc[p_index];
            break;
            
        default:
            if (p_index >= t_desc_length)
                return kOXTScriptBytecodeParameterTypeUnknown;
            t_param_type = t_desc[p_index];
            break;
    }
    
    switch(t_param_type)
    {
        case 'l':
            return kOXTScriptBytecodeParameterTypeLabel;
        case 'r':
            return kOXTScriptBytecodeParameterTypeRegister;
        case 'c':
            return kOXTScriptBytecodeParameterTypeConstant;
        case 'd':
            return kOXTScriptBytecodeParameterTypeDefinition;
        case 'v':
            return kOXTScriptBytecodeParameterTypeVariable;
        case 'h':
            return kOXTScriptBytecodeParameterTypeHandler;
        default:
            break;
    }
    
    return kOXTScriptBytecodeParameterTypeUnknown;
}

bool OXTScriptCheckBytecodeParameterCount(uindex_t p_opcode, uindex_t p_proposed_count)
{
	const OXTScriptBytecodeOpInfo *t_info;
	if (!OXTScriptDescribeBytecodeOp(p_opcode, t_info))
		return kOXTScriptBytecodeParameterTypeUnknown;

    const char *t_desc;
    t_desc = t_info->format;
    
    size_t t_desc_length;
    t_desc_length = strlen(t_desc);
    
    switch(t_desc[t_desc_length - 1])
    {
        case '?':
            if (p_proposed_count == t_desc_length - 2 ||
                p_proposed_count == t_desc_length - 1)
                return true;
            break;
            
        case '*':
            if (p_proposed_count >= t_desc_length - 2)
                return true;
            break;
            
        case '%':
            if (p_proposed_count >= t_desc_length - 2 &&
                ((p_proposed_count - (t_desc_length - 2)) % 2 == 0))
                return true;
            break;
            
        default:
            if (p_proposed_count == t_desc_length)
                return true;
            break;
    }
    
    return false;
}

////////////////////////////////////////////////////////////////////////////////

struct OXTScriptBytecodeLabel
{
    uindex_t instruction;
};

struct OXTScriptBytecodeInstruction
{
    OXTScriptBytecodeOp operation;
    uindex_t arity;
    uindex_t operands;
    uindex_t address;
    uindex_t file;
    uindex_t line;
};

struct OXTScriptModuleBuilder
{
    bool valid;
    
    OXTScriptModule module;
    
    uindex_t current_handler;
    uindex_t current_param_count;
    uindex_t current_local_count;
    
    uindex_t *current_handler_group;
    uindex_t current_handler_group_size;
    
    uindex_t current_syntax;
    
    OXTScriptType *current_type;
    
    OXTScriptBytecodeLabel *labels;
    uindex_t label_count;
    OXTScriptBytecodeInstruction *instructions;
    uindex_t instruction_count;
    uindex_t *operands;
    uindex_t operand_count;
    
    uindex_t current_file;
    uindex_t current_line;
    
    OXTProperListRef current_list_value;
	OXTArrayRef current_array_value;

    OXTScriptDefinitionKind *definition_kinds;
    uindex_t definition_kind_count;
};

////////////////////////////////////////////////////////////////////////////////

static void __emit_constant(OXTScriptModuleBuilderRef self, OXTValueRef p_constant, uindex_t& r_index);

////////////////////////////////////////////////////////////////////////////////

static bool __append_definition_name(OXTScriptModuleBuilderRef self, OXTNameRef p_name)
{
    if (!OXTMemoryResizeArray(self -> module . definition_name_count + 1, self -> module . definition_names, self -> module . definition_name_count))
        return false;
    
    self -> module . definition_names[self -> module . definition_name_count - 1] = OXTValueRetain(p_name);
    
    return true;
}

// OXT-Beyond: allocate a definition of type T into the module's definition
// slot p_index. This file used to write the slot through a reference to a
// different pointer type, OXTMemoryNew((T *&)definitions[i]), and then read
// it back as an OXTScriptDefinition *. That is undefined behaviour under
// strict aliasing, and GCC on arm64 duly read the slot back as nil, so
// lc-compile crashed on Linux arm64. Allocating into a T * and storing it is
// well defined.
template<typename T> static bool __new_definition(OXTScriptModuleBuilderRef self, uindex_t p_index)
{
    T *t_definition;
    if (!OXTMemoryNew(t_definition))
        return false;
    self -> module . definitions[p_index] = t_definition;
    return true;
}

static void __assign_definition_name(OXTScriptModuleBuilderRef self, uindex_t p_index, OXTNameRef p_name)
{
    OXTValueRelease(self -> module . definition_names[p_index]);
    self -> module . definition_names[p_index] = OXTValueRetain(p_name);
}

template<typename T> static bool __extend_array(OXTScriptModuleBuilderRef self, T*& x_array, uindex_t& x_array_size, uindex_t& r_index)
{
    if (!OXTMemoryResizeArray(x_array_size + 1, x_array, x_array_size))
    {
        r_index = 0;
        self -> valid = false;
        return false;
    }
    
    r_index = x_array_size - 1;
    
    return true;
}

void OXTScriptBeginModule(OXTScriptModuleKind p_kind, OXTNameRef p_name, OXTScriptModuleBuilderRef& r_builder)
{
    OXTScriptModuleBuilder *self;
    if (!OXTMemoryNew(self))
    {
        r_builder = nil;
        return;
    }

    self -> valid = true;
    self -> module . module_kind = p_kind;
    self -> module . name = OXTValueRetain(p_name);
    self -> current_handler = UINDEX_MAX;
    
    self -> current_handler_group = nil;
    self -> current_handler_group_size = 0;
    
    self -> current_syntax = UINDEX_MAX;
    
    self -> current_file = 0;
    self -> current_line = 0;
    
    self -> current_list_value = nil;
    self -> current_array_value = nil;
    
    self -> definition_kind_count = 0;
    self -> definition_kinds = nil;
    
    r_builder = self;
}

static bool
OXTScriptValidateModuleBytecode(OXTScriptModule *self)
{
    for(uindex_t i = 0; i < self -> definition_count; i++)
	{
        if (self -> definitions[i] -> kind == kOXTScriptDefinitionKindHandler)
        {
			OXTScriptHandlerDefinition *t_handler;
			t_handler = static_cast<OXTScriptHandlerDefinition *>(self -> definitions[i]);
			
			OXTScriptHandlerType *t_signature;
			t_signature = static_cast<OXTScriptHandlerType *>(self -> types[t_handler -> type]);
			
			uindex_t t_register_count;
			if (!OXTScriptValidateHandlerBytecode(self,
												 t_handler,
												 t_signature -> parameter_count,
												 t_register_count))
				return false;
        }
	}
    
    return true;
}

bool OXTScriptEndModule(OXTScriptModuleBuilderRef self, OXTStreamRef p_stream)
{
    if (self == nil)
        return false;
    
    for(uindex_t i = 0; self -> valid && i < self -> module . definition_count; i++)
    {
        if (self -> module . definitions[i] != nil)
            continue;
        
        self -> valid = false;
    }
    
    if (self->valid)
    {
        if (!OXTScriptValidateModuleBytecode(&self->module))
        {
            self->valid = false;
        }
    }
    
    bool t_success;
    if (self -> valid)
    {
        byte_t t_header[4];
        t_header[0] = 'L';
        t_header[1] = 'C';
        t_header[2] = ((kOXTScriptCurrentModuleVersion >> 0) & 0xFF);
        t_header[3] = ((kOXTScriptCurrentModuleVersion >> 8) & 0xFF);
        
        t_success = OXTStreamWrite(p_stream, t_header, 4) &&
                    OXTScriptWriteRawModule(p_stream, &self -> module);
    }
    else
        t_success = false;
    
    OXTScriptReleaseRawModule(&self -> module);
    
    OXTMemoryDeleteArray(self -> labels);
    OXTMemoryDeleteArray(self -> instructions);
    OXTMemoryDeleteArray(self -> operands);
    
    OXTValueRelease(self -> current_list_value);
    OXTValueRelease(self -> current_array_value);
    
    OXTMemoryDeleteArray(self -> definition_kinds);
    
    OXTMemoryDelete(self);

    return t_success;
}

void OXTScriptAddDependencyToModule(OXTScriptModuleBuilderRef self, OXTNameRef p_dependency, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;
    
    for(uindex_t i = 0; i < self -> module . dependency_count; i++)
        if (OXTNameIsEqualToCaseless(p_dependency, self -> module . dependencies[i] . name))
        {
            r_index = i;
            return;
        }
    
    if (!__extend_array(self, self -> module . dependencies, self -> module . dependency_count, r_index))
        return;
    
    self -> module . dependencies[r_index] . name = OXTValueRetain(p_dependency);
    self -> module . dependencies[r_index] . version = 0;
}

void OXTScriptAddExportToModule(OXTScriptModuleBuilderRef self, uindex_t p_definition)
{
    if (self == nil || !self -> valid)
        return;
    
    uindex_t t_index;
    if (!__extend_array(self, self -> module . exported_definitions, self -> module . exported_definition_count, t_index))
        return;
    
    self -> module  . exported_definitions[t_index] . name = OXTValueRetain(self -> module . definition_names[p_definition]);
    self -> module  . exported_definitions[t_index] . index = p_definition;
    
    // If the definition is a type, then make sure we make it a 'defined' type otherwise
    // it won't get bound globally.
    if (self -> module . definitions[p_definition] -> kind == kOXTScriptDefinitionKindType)
    {
        uindex_t t_type_index;
        OXTScriptAddDefinedTypeToModule(self, p_definition, t_type_index);
    }
}

void OXTScriptAddImportToModuleWithIndex(OXTScriptModuleBuilderRef self, uindex_t p_module_index, OXTNameRef p_name, OXTScriptDefinitionKind p_kind, uindex_t p_type_index, uindex_t p_def_index)
{
    uindex_t t_imp_index;
    if (!__extend_array(self, self -> module . imported_definitions, self -> module . imported_definition_count, t_imp_index) ||
        !__new_definition<OXTScriptExternalDefinition>(self, p_def_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_def_index, p_name);
    
    OXTScriptImportedDefinition *t_import;
    t_import = &self -> module . imported_definitions[t_imp_index];
    
    t_import -> module = p_module_index;
    t_import -> kind = p_kind;
    t_import -> name = OXTValueRetain(p_name);
    
    OXTScriptExternalDefinition *t_definition;
    t_definition = static_cast<OXTScriptExternalDefinition *>(self -> module . definitions[p_def_index]);
    
    t_definition -> kind = kOXTScriptDefinitionKindExternal;
    t_definition -> index = t_imp_index;
}

void OXTScriptAddImportToModule(OXTScriptModuleBuilderRef self, uindex_t p_index, OXTNameRef p_name, OXTScriptDefinitionKind p_kind, uindex_t p_type_index, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
    {
        r_index = 0;
        return;
    }
    
    for(uindex_t i = 0; i < self -> module . imported_definition_count; i++)
        if (OXTNameIsEqualToCaseless(p_name, self -> module . imported_definitions[i] . name) &&
            p_kind == self -> module . imported_definitions[i] . kind &&
            p_index == self -> module . imported_definitions[i] . module)
        {
            for(uindex_t j = 0; j < self -> module . definition_count; j++)
                if (self -> module . definitions[j] != nil &&
                    self -> module . definitions[j] -> kind == kOXTScriptDefinitionKindExternal &&
                    static_cast<OXTScriptExternalDefinition *>(self -> module . definitions[j]) -> index == i)
                {
                    r_index = j;
                    return;
                }
        }
    
    OXTScriptAddDefinitionToModule(self, p_kind, r_index);
    OXTScriptAddImportToModuleWithIndex(self, p_index, p_name, p_kind, p_type_index, r_index);
    
    if (!self -> valid)
        r_index = 0;
}

void OXTScriptAddDefinitionToModule(OXTScriptModuleBuilderRef self, OXTScriptDefinitionKind p_kind, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;
    
    uindex_t t_dindex;
    if (!__extend_array(self, self -> module . definitions, self -> module . definition_count, r_index) ||
        !__extend_array(self, self -> definition_kinds, self -> definition_kind_count, t_dindex) ||
        !__append_definition_name(self, kOXTEmptyName))
    {
        r_index = 0;
        self -> valid = false;
        return;
    }
    
    self -> definition_kinds[t_dindex] = p_kind;
}

void OXTScriptAddValueToModule(OXTScriptModuleBuilderRef self, OXTValueRef p_value, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;
    
    __emit_constant(self, p_value, r_index);
}

void OXTScriptBeginListValueInModule(OXTScriptModuleBuilderRef self)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_list_value != nil ||
        !OXTProperListCreateMutable(self -> current_list_value))
    {
        self -> valid = false;
        return;
    }
}

void OXTScriptContinueListValueInModule(OXTScriptModuleBuilderRef self, uindex_t p_const_idx)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_list_value == nil ||
        !OXTProperListPushElementOntoBack(self -> current_list_value, self -> module . values[p_const_idx]))
    {
        self -> valid = false;
        return;
    }
}

void OXTScriptEndListValueInModule(OXTScriptModuleBuilderRef self, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;
    
    OXTScriptAddValueToModule(self, self -> current_list_value, r_index);
    
    OXTValueRelease(self -> current_list_value);
    self -> current_list_value = nil;
}

void OXTScriptBeginArrayValueInModule(OXTScriptModuleBuilderRef self)
{
    if (self == nil || !self -> valid)
        return;

    if (self -> current_array_value != nil ||
        !OXTArrayCreateMutable(self -> current_array_value))
    {
        self -> valid = false;
        return;
    }
}

void OXTScriptContinueArrayValueInModule(OXTScriptModuleBuilderRef self,
                                        uindex_t p_key_idx,
                                        uindex_t p_value_idx)
{
	OXTNewAutoNameRef t_key;

    if (self == nil || !self -> valid)
        return;

    if (self -> current_array_value == nil ||
        !OXTNameCreate(reinterpret_cast<OXTStringRef>(self->module.values[p_key_idx]), &t_key) ||
        !OXTArrayStoreValue(self -> current_array_value, false,
                           *t_key, self -> module . values[p_value_idx]))
    {
        self -> valid = false;
        return;
    }
}

void OXTScriptEndArrayValueInModule(OXTScriptModuleBuilderRef self, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;

    OXTScriptAddValueToModule(self, self -> current_array_value, r_index);

    OXTValueRelease(self -> current_array_value);
    self -> current_array_value = nil;
}

void OXTScriptAddTypeToModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_type, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (p_index >= self -> module . definition_count ||
        self -> module . definitions[p_index] != nil ||
        !__new_definition<OXTScriptTypeDefinition>(self, p_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_index, p_name);
    
    OXTScriptTypeDefinition *t_definition;
    t_definition = static_cast<OXTScriptTypeDefinition *>(self -> module . definitions[p_index]);
    
    t_definition -> kind = kOXTScriptDefinitionKindType;
    t_definition -> type = p_type;
}

void OXTScriptAddConstantToModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_const_idx, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (p_index >= self -> module . definition_count ||
        self -> module . definitions[p_index] != nil ||
        !__new_definition<OXTScriptConstantDefinition>(self, p_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_index, p_name);
    
    OXTScriptConstantDefinition *t_definition;
    t_definition = static_cast<OXTScriptConstantDefinition *>(self -> module . definitions[p_index]);
    
    t_definition -> kind = kOXTScriptDefinitionKindConstant;
    t_definition -> value = p_const_idx;
}

void OXTScriptAddVariableToModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_type, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (p_index >= self -> module . definition_count ||
        self -> module . definitions[p_index] != nil ||
        !__new_definition<OXTScriptVariableDefinition>(self, p_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_index, p_name);
    
    OXTScriptVariableDefinition *t_definition;
    t_definition = static_cast<OXTScriptVariableDefinition *>(self -> module . definitions[p_index]);
    
    t_definition -> kind = kOXTScriptDefinitionKindVariable;
    t_definition -> type = p_type;
}

void OXTScriptAddForeignHandlerToModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_signature, OXTStringRef p_binding, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (p_index >= self -> module . definition_count ||
        self -> module . definitions[p_index] != nil ||
        !__new_definition<OXTScriptForeignHandlerDefinition>(self, p_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_index, p_name);
    
    OXTScriptForeignHandlerDefinition *t_definition;
    t_definition = static_cast<OXTScriptForeignHandlerDefinition *>(self -> module . definitions[p_index]);
    
    t_definition -> kind = kOXTScriptDefinitionKindForeignHandler;
    t_definition -> type = p_signature;
    t_definition -> binding = OXTValueRetain(p_binding);
}

void OXTScriptAddPropertyToModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_getter, uindex_t p_setter, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (p_index >= self -> module . definition_count ||
        self -> module . definitions[p_index] != nil ||
        !__new_definition<OXTScriptPropertyDefinition>(self, p_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_index, p_name);
    
    OXTScriptPropertyDefinition *t_definition;
    t_definition = static_cast<OXTScriptPropertyDefinition *>(self -> module . definitions[p_index]);
    
    // The property getters and setter references are stored with +1 indices, 0 meaning
    // no getter/setter.
    t_definition -> kind = kOXTScriptDefinitionKindProperty;
    t_definition -> getter = p_getter + 1;
    t_definition -> setter = p_setter == UINDEX_MAX ? 0 : p_setter + 1;
}

void OXTScriptAddEventToModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_type, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (p_index >= self -> module . definition_count ||
        self -> module . definitions[p_index] != nil ||
        !__new_definition<OXTScriptEventDefinition>(self, p_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_index, p_name);
    
    OXTScriptEventDefinition *t_definition;
    t_definition = static_cast<OXTScriptEventDefinition *>(self -> module . definitions[p_index]);
    
    t_definition -> kind = kOXTScriptDefinitionKindEvent;
    t_definition -> type = p_type;
}

///////////

static void __add_script_type(OXTScriptModuleBuilderRef self, OXTScriptType *p_type, uindex_t& r_index)
{
    if (!__extend_array(self, self -> module . types, self -> module . type_count, r_index))
        return;
    
    self -> module . types[r_index] = p_type;
}

void OXTScriptAddDefinedTypeToModule(OXTScriptModuleBuilderRef self, uindex_t p_index, uindex_t& r_type)
{
    for(uindex_t i = 0; i < self -> module . type_count; i++)
        if (self -> module . types[i] -> kind == kOXTScriptTypeKindDefined)
            if (static_cast<OXTScriptDefinedType *>(self -> module . types[i]) -> index == p_index)
            {
                r_type = i;
                return;
            }
    
    OXTScriptDefinedType *t_type;
    if (!OXTMemoryNew(t_type))
    {
        self -> valid = false;
        return;
    }
    
    t_type -> kind = kOXTScriptTypeKindDefined;
    t_type -> index = p_index;
    
    __add_script_type(self, t_type, r_type);
}

void OXTScriptAddForeignTypeToModule(OXTScriptModuleBuilderRef self, OXTStringRef p_binding, uindex_t& r_type)
{
    for(uindex_t i = 0; i < self -> module . type_count; i++)
        if (self -> module . types[i] -> kind == kOXTScriptTypeKindForeign)
            if (OXTStringIsEqualTo(static_cast<OXTScriptForeignType *>(self -> module . types[i]) -> binding, p_binding, kOXTStringOptionCompareExact))
            {
                r_type = i;
                return;
            }
    
    OXTScriptForeignType *t_type;
    if (!OXTMemoryNew(t_type))
    {
        self -> valid = false;
        return;
    }
    
    t_type -> kind = kOXTScriptTypeKindForeign;
    t_type -> binding = OXTValueRetain(p_binding);
    
    __add_script_type(self, t_type, r_type);
}

void OXTScriptAddOptionalTypeToModule(OXTScriptModuleBuilderRef self, uindex_t p_type, uindex_t& r_type)
{
    // (A type that is added later isn't known yet)
    if (p_type < self -> module . type_count &&
        self -> module . types[p_type] -> kind == kOXTScriptTypeKindOptional)
    {
        r_type = p_type;
        return;
    }
        
    for(uindex_t i = 0; i < self -> module . type_count; i++)
        if (self -> module . types[i] -> kind == kOXTScriptTypeKindOptional)
            if (static_cast<OXTScriptOptionalType *>(self -> module . types[i]) -> type == p_type)
            {
                r_type = i;
                return;
            }
    
    OXTScriptOptionalType *t_type;
    if (!OXTMemoryNew(t_type))
    {
        self -> valid = false;
        return;
    }
    
    t_type -> kind = kOXTScriptTypeKindOptional;
    t_type -> type = p_type;
    
    __add_script_type(self, t_type, r_type);
}

static void OXTScriptBeginCommonHandlerTypeInModule(OXTScriptModuleBuilderRef self, bool p_is_foreign, uindex_t p_return_type)
{
    if (self == nil ||
        !self -> valid)
        return;
    
    OXTScriptHandlerType *t_type;
    if (!OXTMemoryNew(t_type))
    {
        self -> valid = false;
        return;
    }
    
    t_type -> kind = p_is_foreign ? kOXTScriptTypeKindForeignHandler : kOXTScriptTypeKindHandler;
    t_type -> return_type = p_return_type;
    
    self -> current_type = t_type;
}

void OXTScriptBeginHandlerTypeInModule(OXTScriptModuleBuilderRef self, uindex_t p_return_type)
{
    OXTScriptBeginCommonHandlerTypeInModule(self, false, p_return_type);
}

void OXTScriptBeginForeignHandlerTypeInModule(OXTScriptModuleBuilderRef self, uindex_t p_return_type)
{
    OXTScriptBeginCommonHandlerTypeInModule(self, true, p_return_type);
}

void OXTScriptContinueHandlerTypeInModule(OXTScriptModuleBuilderRef self, OXTScriptHandlerTypeParameterMode p_mode, OXTNameRef p_name, uindex_t p_type)
{
    if (self == nil ||
        !self -> valid ||
        self -> current_type == nil)
        return;
    
    OXTScriptHandlerType *t_type;
    t_type = static_cast<OXTScriptHandlerType *>(self -> current_type);
    
    uindex_t t_param_index, t_name_index;
    if (!__extend_array(self, t_type -> parameters, t_type -> parameter_count, t_param_index) ||
        !__extend_array(self, t_type -> parameter_names, t_type -> parameter_name_count, t_name_index))
        return;
    
    t_type -> parameters[t_param_index] . mode = p_mode;
    t_type -> parameters[t_param_index] . type = p_type;
    t_type -> parameter_names[t_name_index] = OXTValueRetain(p_name);
}

void OXTScriptEndHandlerTypeInModule(OXTScriptModuleBuilderRef self, uindex_t& r_new_type)
{
    if (self == nil ||
        !self -> valid ||
        self -> current_type == nil)
        return;
    
    OXTScriptHandlerType *t_type;
    t_type = static_cast<OXTScriptHandlerType *>(self -> current_type);
    
    for(uindex_t i = 0; i < self -> module . type_count; i++)
    {
        if (self -> module . types[i] -> kind != t_type -> kind)
            continue;
        
        OXTScriptHandlerType *t_other_type;
        t_other_type = static_cast<OXTScriptHandlerType *>(self -> module . types[i]);
        
        if (t_type -> parameter_count != t_other_type -> parameter_count)
            continue;
        
        if (t_type -> return_type != t_other_type -> return_type)
            continue;
        
        bool t_equal;
        t_equal = true;
        for(uindex_t j = 0; j < t_type -> parameter_count; j++)
            if (t_type -> parameters[j] . mode != t_other_type -> parameters[j] . mode ||
                t_type -> parameters[j] . type != t_other_type -> parameters[j] . type)
            {
                t_equal = false;
                break;
            }
        
        if (!t_equal)
            continue;
        
        OXTMemoryDeleteArray(t_type -> parameters);
        OXTMemoryDelete(t_type);
        
        r_new_type = i;
        return;
    }
    
    __add_script_type(self, t_type, r_new_type);
}

void OXTScriptBeginRecordTypeInModule(OXTScriptModuleBuilderRef self)
{
    if (self == nil ||
        !self -> valid)
        return;
    
    OXTScriptRecordType *t_type;
    if (!OXTMemoryNew(t_type))
    {
        self -> valid = false;
        return;
    }
    
    t_type -> kind = kOXTScriptTypeKindRecord;
    
    self -> current_type = t_type;
}

void OXTScriptContinueRecordTypeInModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_type)
{
    if (self == nil ||
        !self -> valid ||
        self -> current_type == nil)
        return;
    
    OXTScriptRecordType *t_type;
    t_type = static_cast<OXTScriptRecordType *>(self -> current_type);
    
    uindex_t t_index;
    if (!__extend_array(self, t_type -> fields, t_type -> field_count, t_index))
        return;
    
    t_type -> fields[t_index] . name = OXTValueRetain(p_name);
    t_type -> fields[t_index] . type = p_type;
}

void OXTScriptEndRecordTypeInModule(OXTScriptModuleBuilderRef self, uindex_t& r_new_type)
{
    if (self == nil ||
        !self -> valid ||
        self -> current_type == nil)
        return;
    
    OXTScriptRecordType *t_type;
    t_type = static_cast<OXTScriptRecordType *>(self -> current_type);
    
    for(uindex_t i = 0; i < self -> module . type_count; i++)
    {
        if (self -> module . types[i] -> kind != kOXTScriptTypeKindRecord)
            continue;
        
        OXTScriptRecordType *t_other_type;
        t_other_type = static_cast<OXTScriptRecordType *>(self -> module . types[i]);
        
        if (t_type -> field_count != t_other_type -> field_count)
            continue;
        
        bool t_equal;
        t_equal = true;
        for(uindex_t j = 0; j < t_type -> field_count; j++)
            if (!OXTNameIsEqualToCaseless(t_type -> fields[j] . name, t_other_type -> fields[j] . name) ||
                t_type -> fields[j] . type != t_other_type -> fields[j] . type)
            {
                t_equal = false;
                break;
            }
        
        if (!t_equal)
            continue;
        
        for(uindex_t j = 0; j < t_type -> field_count; j++)
            OXTValueRelease(t_type -> fields[i] . name);
        OXTMemoryDeleteArray(t_type -> fields);
        OXTMemoryDelete(t_type);
        
        r_new_type = i;
        return;
    }
    
    __add_script_type(self, t_type, r_new_type);
}


///////////

void OXTScriptBeginSyntaxInModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (p_index >= self -> module . definition_count ||
        self -> module . definitions[p_index] != nil ||
        !__new_definition<OXTScriptSyntaxDefinition>(self, p_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_index, p_name);
    
    OXTScriptSyntaxDefinition *t_definition;
    t_definition = static_cast<OXTScriptSyntaxDefinition *>(self -> module . definitions[p_index]);
    
    t_definition -> kind = kOXTScriptDefinitionKindSyntax;
    
    self -> current_syntax = p_index;
}

void OXTScriptBeginSyntaxMethodInModule(OXTScriptModuleBuilderRef self, uindex_t p_handler)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_syntax == UINDEX_MAX)
    {
        self -> valid = false;
        return;
    }
    
    OXTScriptSyntaxDefinition *t_syntax;
    t_syntax = static_cast<OXTScriptSyntaxDefinition *>(self -> module . definitions[self -> current_syntax]);
    
    uindex_t t_index;
    if (!__extend_array(self, t_syntax -> methods, t_syntax -> method_count, t_index))
    {
        self -> valid = false;
        return;
    }
    
    t_syntax -> methods[t_index] . handler = p_handler;
}

static void OXTScriptAddArgumentToSyntaxMethodInModule(OXTScriptModuleBuilderRef self, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_syntax == UINDEX_MAX)
    {
        self -> valid = false;
        return;
    }
    
    OXTScriptSyntaxDefinition *t_syntax;
    t_syntax = static_cast<OXTScriptSyntaxDefinition *>(self -> module . definitions[self -> current_syntax]);
    
    OXTScriptSyntaxMethod *t_method;
    t_method = &t_syntax -> methods[t_syntax -> method_count - 1];
    
    uindex_t t_arg_index;
    if (!__extend_array(self, t_method -> arguments, t_method -> argument_count, t_arg_index))
        return;
    
    t_method -> arguments[t_arg_index] = p_index;
}

void OXTScriptAddBuiltinArgumentToSyntaxMethodInModule(OXTScriptModuleBuilderRef self, uindex_t p_index)
{
    // Encode builtin arguments 0, 1, 2, 3
    p_index = (p_index + 1) << 1;
    OXTScriptAddArgumentToSyntaxMethodInModule(self, p_index);
}

void OXTScriptAddConstantArgumentToSyntaxMethodInModule(OXTScriptModuleBuilderRef self, OXTValueRef p_value)
{
    uindex_t t_index;
    __emit_constant(self, p_value, t_index);
    
    if (self == nil || !self -> valid)
        return;
    
    // Encode constants as 4 + (index * 2)
    OXTScriptAddArgumentToSyntaxMethodInModule(self, (t_index + 2) << 1);
}

void OXTScriptAddVariableArgumentToSyntaxMethodInModule(OXTScriptModuleBuilderRef self, uindex_t p_index)
{
    // Encode variables as 4 + (index * 2) + 1
    OXTScriptAddArgumentToSyntaxMethodInModule(self, (p_index << 2));
}

void OXTScriptAddIndexedVariableArgumentToSyntaxMethodInModule(OXTScriptModuleBuilderRef self, uindex_t p_var_index, uindex_t p_element_index)
{
    // Encode indexed variables as bottom bit 0, subsequent bit 1, next 2 bits index.
    OXTScriptAddArgumentToSyntaxMethodInModule(self, (1 << 1) | ((p_element_index & 0x3) << 2) | (p_var_index << 4));
}

void OXTScriptEndSyntaxMethodInModule(OXTScriptModuleBuilderRef self)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_syntax == UINDEX_MAX)
    {
        self -> valid = false;
        return;
    }
}

void OXTScriptEndSyntaxInModule(OXTScriptModuleBuilderRef self)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_syntax == UINDEX_MAX)
    {
        self -> valid = false;
        return;
    }

    self -> current_syntax = UINDEX_MAX;
}

///////////

void OXTScriptBeginDefinitionGroupInModule(OXTScriptModuleBuilderRef self)
{
    if (self == nil || !self -> valid)
        return;
    
    if (!OXTMemoryResizeArray(0, self -> current_handler_group, self -> current_handler_group_size))
    {
        self -> valid = false;
        return;
    }
}

void OXTScriptAddHandlerToDefinitionGroupInModule(OXTScriptModuleBuilderRef self, uindex_t index)
{
    if (self == nil || !self -> valid)
        return;
    
    for(uindex_t i = 0; i < self -> current_handler_group_size; i++)
        if (self -> current_handler_group[i] == index)
            return;
    
    uindex_t t_gindex;
    if (!__extend_array(self, self -> current_handler_group, self -> current_handler_group_size, t_gindex))
        return;
    
    self -> current_handler_group[t_gindex] = index;
}

void OXTScriptEndDefinitionGroupInModule(OXTScriptModuleBuilderRef self, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;
    
    for(uindex_t i = 0; i < self -> module . definition_count; i++)
    {
        if (self -> module . definitions[i] == nil)
            continue;
        
        if (self -> module . definitions[i] -> kind != kOXTScriptDefinitionKindDefinitionGroup)
            continue;
        
        OXTScriptDefinitionGroupDefinition *t_group;
        t_group = (OXTScriptDefinitionGroupDefinition *)self -> module . definitions[i];
        if (self -> current_handler_group_size != t_group -> handler_count)
            continue;
        
        if (OXTMemoryCompare(t_group -> handlers, self -> current_handler_group, sizeof(uindex_t) * self -> current_handler_group_size) != 0)
            continue;
        
        r_index = i;
        return;
    }
    
    uindex_t t_index;
    OXTScriptAddDefinitionToModule(self, kOXTScriptDefinitionKindDefinitionGroup, t_index);
    if (!self -> valid)
        return;
    
    if (!__new_definition<OXTScriptDefinitionGroupDefinition>(self, t_index))
    {
        self -> valid = false;
        return;
    }
    
    OXTScriptDefinitionGroupDefinition *t_group;
    t_group = (OXTScriptDefinitionGroupDefinition *)self -> module . definitions[t_index];
    
    t_group -> kind = kOXTScriptDefinitionKindDefinitionGroup;
    t_group -> handler_count = self -> current_handler_group_size;
    t_group -> handlers = self -> current_handler_group;
    
    self -> current_handler_group_size = 0;
    self -> current_handler_group = nil;
    
    r_index = t_index;
}

///////////

static uindex_t __measure_uint(uindex_t p_value)
{
    if ((p_value & (1 << 31)) != 0)
        return 2;
    
    if (p_value < (1 << 7))
        return 1;
    if (p_value < (1 << 14))
        return 2;
    if (p_value < (1 << 21))
        return 3;
    if (p_value < (1 << 28))
        return 4;
    return 5;
}

static uindex_t __measure_instruction(OXTScriptModuleBuilderRef self, OXTScriptBytecodeInstruction *p_instruction)
{
    uindex_t t_size;
    t_size = 1;
    
    if (p_instruction -> arity >= kOXTScriptBytecodeOpArityMax)
        t_size += 1;
    
    if (p_instruction -> operation == kOXTScriptBytecodeOpJump)
        t_size += 2;
    else if (p_instruction -> operation >= kOXTScriptBytecodeOpJumpIfFalse && p_instruction -> operation <= kOXTScriptBytecodeOpJumpIfTrue)
    {
        t_size += __measure_uint(self -> operands[p_instruction -> operands]);
        t_size += 2;
    }
    else
    {
        for(uindex_t i = 0; i < p_instruction -> arity; i++)
            t_size += __measure_uint(self -> operands[p_instruction -> operands + i]);
    }
    
    return t_size;
}

static void __emit_bytecode_byte(OXTScriptModuleBuilderRef self, uint8_t p_byte)
{
    if (self == nil || !self -> valid)
        return;
    
    uindex_t t_index;
    if (!__extend_array(self, self -> module . bytecode, self -> module . bytecode_count, t_index))
        return;
    
    self -> module . bytecode[t_index] = p_byte;
}

static void __emit_bytecode_uint(OXTScriptModuleBuilderRef self, uindex_t p_value)
{
    if (self == nil || !self -> valid)
        return;
    
    uint8_t t_bytes[5];
    uindex_t t_index;
    if ((p_value & (1 << 31)) != 0)
    {
        p_value &= ~(1 << 31);
        
        t_bytes[0] = (p_value & 0x7f) | 0x80;
        t_bytes[1] = ((p_value >> 7) & 0x7f);
        t_index = 2;
        
        if ((p_value >> 14) != 0)
            OXTAssert(false);
    }
    else
    {
        t_index = 0;
        do
        {
            // Fetch the next 7 bits.
            uint8_t t_byte;
            t_byte = p_value & 0x7f;
            
            // Remove from the value.
            p_value = p_value >> 7;
            
            // If there is anything left in the value, mark the top-bit.
            if (p_value != 0)
                t_byte |= 1 << 7;
            
            t_bytes[t_index++] = t_byte;
        }
        while(p_value != 0);
    }
    
    if (!OXTMemoryResizeArray(self -> module . bytecode_count + t_index, self -> module . bytecode, self -> module . bytecode_count))
    {
        self -> valid = false;
        return;
    }
    
    OXTMemoryCopy(self -> module . bytecode + self -> module . bytecode_count - t_index, t_bytes, t_index);
}

static void __emit_constant(OXTScriptModuleBuilderRef self, OXTValueRef p_constant, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;
    
    for(uindex_t i = 0; i < self -> module . value_count; i++)
        if (OXTValueIsEqualTo(p_constant, self -> module . values[i]))
        {
            r_index = i;
            return;
        }
    
    uindex_t t_vindex;
    if (!__extend_array(self, self -> module . values, self -> module . value_count, t_vindex))
        return;
    
    self -> module . values[t_vindex] = OXTValueRetain(p_constant);
    
    r_index = t_vindex;
}

static void __begin_instruction(OXTScriptModuleBuilderRef self, OXTScriptBytecodeOp p_operation)
{
    uindex_t t_index;
    if (!__extend_array(self, self -> instructions, self -> instruction_count, t_index))
        return;
    
    self -> instructions[t_index] . file = self -> current_file;
    self -> instructions[t_index] . line = self -> current_line;
    
    self -> instructions[t_index] . operation = p_operation;
    self -> instructions[t_index] . arity = 0;
    self -> instructions[t_index] . operands = self -> operand_count;
}

static void __continue_instruction(OXTScriptModuleBuilderRef self, uindex_t p_argument)
{
    uindex_t t_op_index;
    if (!__extend_array(self, self -> operands, self -> operand_count, t_op_index))
        return;
    
    if (self -> instructions[self -> instruction_count - 1] . arity == 256)
    {
        self -> valid = false;
        return;
    }
    
    self -> instructions[self -> instruction_count - 1] . arity += 1;
    self -> operands[t_op_index] = p_argument;
}

static void __end_instruction(OXTScriptModuleBuilderRef self)
{
    // Nothing to do!
}

static void __emit_position(OXTScriptModuleBuilderRef self, uindex_t p_address, uindex_t p_file, uindex_t p_line)
{
    OXTScriptPosition *t_last_pos;
    if (self -> module . position_count > 0)
        t_last_pos = &self -> module . positions[self -> module . position_count - 1];
    else
        t_last_pos = nil;
    
    if (t_last_pos != nil &&
        t_last_pos -> file == p_file &&
        t_last_pos -> line == p_line)
        return;
    
    uindex_t t_pindex;
    if (!__extend_array(self, self -> module . positions, self -> module . position_count, t_pindex))
        return;
    
    self -> module . positions[t_pindex] . address = p_address;
    self -> module . positions[t_pindex] . file = p_file;
    self -> module . positions[t_pindex] . line = p_line;
}

void OXTScriptBeginHandlerInModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_type, OXTScriptHandlerAttributes p_attributes, uindex_t p_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (p_index >= self -> module . definition_count ||
        self -> module . definitions[p_index] != nil ||
        !__new_definition<OXTScriptHandlerDefinition>(self, p_index))
    {
        self -> valid = false;
        return;
    }
    
    __assign_definition_name(self, p_index, p_name);
    
    OXTScriptHandlerDefinition *t_definition;
    t_definition = static_cast<OXTScriptHandlerDefinition *>(self -> module . definitions[p_index]);
    
    t_definition -> kind = kOXTScriptDefinitionKindHandler;
    t_definition -> type = p_type;
    t_definition -> attributes = p_attributes;
    t_definition -> start_address = self -> module . bytecode_count;
    
    self -> current_handler = p_index;
    self -> current_param_count = 0;
}

void OXTScriptEndHandlerInModule(OXTScriptModuleBuilderRef self)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_handler == UINDEX_MAX)
    {
        self -> valid = false;
        return;
    }
    
    OXTScriptHandlerDefinition *t_handler;
    t_handler = static_cast<OXTScriptHandlerDefinition *>(self -> module . definitions[self -> current_handler]);

    // Compute addresses for each instruction.
    uindex_t t_address;
    t_address = 0;
    for(uindex_t i = 0; i < self -> instruction_count; i++)
    {
        self -> instructions[i] . address = t_address;
        t_address += __measure_instruction(self, &self -> instructions[i]);
    }

    // Compute real addresses for jumps.
    for(uindex_t i = 0; i < self -> instruction_count; i++)
    {
        OXTScriptBytecodeOp t_op;
        uindex_t *t_operands;
        
        t_address = self -> instructions[i] . address;
        t_op = self -> instructions[i] . operation;
        t_operands = &self -> operands[self -> instructions[i] . operands];
        
        uindex_t t_address_index;
        if (t_op == kOXTScriptBytecodeOpJump)
            t_address_index = 0;
        else if (t_op == kOXTScriptBytecodeOpJumpIfFalse || t_op == kOXTScriptBytecodeOpJumpIfTrue)
            t_address_index = 1;
        else
            continue;
        
        index_t t_target_address;
        t_target_address = self -> instructions[self -> labels[t_operands[t_address_index] - 1] . instruction] . address - t_address;
        
        uindex_t t_encoded_target_address;
        if (t_target_address >= 0)
            t_encoded_target_address = t_target_address * 2;
        else
            t_encoded_target_address = (-t_target_address) * 2 + 1;
        
        t_operands[t_address_index] = (1 << 31) | t_encoded_target_address;
    }
    
    uindex_t t_pos_address_offset;
    t_pos_address_offset = self -> module . bytecode_count;
    for(uindex_t i = 0; i < self -> instruction_count; i++)
    {
        OXTScriptBytecodeOp t_op;
        uindex_t t_arity;
        uindex_t *t_operands;
        
        t_op = self -> instructions[i] . operation;
        t_address = self -> instructions[i] . address;
        t_arity = self -> instructions[i] . arity;
        t_operands = &self -> operands[self -> instructions[i] . operands];
        
        __emit_position(self, t_pos_address_offset + t_address, self -> instructions[i] . file, self -> instructions[i] . line);
        
        __emit_bytecode_byte(self, (uint8_t)(t_op | (OXTMin(t_arity, (uindex_t)kOXTScriptBytecodeOpArityMax) << kOXTScriptBytecodeOpArityShift)));
        
        if (t_arity >= kOXTScriptBytecodeOpArityMax)
            __emit_bytecode_byte(self, uint8_t(t_arity - kOXTScriptBytecodeOpArityMax));
        
        for(uindex_t j = 0; j < t_arity; j++)
            __emit_bytecode_uint(self, t_operands[j]);
    }
    
    t_handler -> finish_address = self -> module . bytecode_count;
    
    self -> instruction_count = 0;
    self -> operand_count = 0;
    self -> label_count = 0;
    self -> current_handler = UINDEX_MAX;
}

void OXTScriptAddParameterToHandlerInModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_type, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_handler == UINDEX_MAX)
    {
        r_index = 0;
        self -> valid = false;
        return;
    }

    r_index = self -> current_param_count;
    
    self -> current_param_count += 1;
}

void OXTScriptAddVariableToHandlerInModule(OXTScriptModuleBuilderRef self, OXTNameRef p_name, uindex_t p_type, uindex_t& r_index)
{
    if (self == nil || !self -> valid)
        return;
    
    if (self -> current_handler == UINDEX_MAX)
    {
        r_index = 0;
        self -> valid = false;
        return;
    }
    
    OXTScriptHandlerDefinition *t_handler;
    t_handler = static_cast<OXTScriptHandlerDefinition *>(self -> module . definitions[self -> current_handler]);
    
    uindex_t t_tindex, t_nindex;
    if (!__extend_array(self, t_handler -> local_types, t_handler -> local_type_count, t_tindex) ||
        !__extend_array(self, t_handler -> local_names, t_handler -> local_name_count, t_nindex))
    {
        r_index = 0;
        return;
    }

    t_handler -> local_types[t_tindex] = p_type;
    t_handler -> local_names[t_nindex] = OXTValueRetain(p_name);
    
    r_index = self -> current_param_count + t_handler -> local_type_count - 1;
}

void OXTScriptDeferLabelForBytecodeInModule(OXTScriptModuleBuilderRef self, uindex_t& r_label)
{
    if (self == nil || !self -> valid)
        return;
 
    uindex_t t_lindex;
    if (!__extend_array(self, self -> labels, self -> label_count, t_lindex))
    {
        r_label = 0;
        return;
    }
    
    self -> labels[t_lindex] . instruction = UINDEX_MAX;
    
    r_label = t_lindex + 1;
}

void OXTScriptResolveLabelForBytecodeInModule(OXTScriptModuleBuilderRef self, uindex_t p_label)
{
    if (self == nil || !self -> valid)
        return;
 
    self -> labels[p_label - 1] . instruction = self -> instruction_count;
}

static OXTScriptDefinitionKind __kind_of_definition(OXTScriptModuleBuilderRef self, uindex_t p_index)
{
    if (self -> module . definitions[p_index] == nil)
        return self -> definition_kinds[p_index];
    
    if (self -> module . definitions[p_index] -> kind == kOXTScriptDefinitionKindExternal)
    {
        OXTScriptExternalDefinition *t_ext_definition;
        t_ext_definition = static_cast<OXTScriptExternalDefinition *>(self -> module . definitions[p_index]);
        return self -> module . imported_definitions[t_ext_definition -> index] . kind;
    }
    
    return self -> module . definitions[p_index] -> kind;
}

static bool __is_valid_definition(OXTScriptModuleBuilderRef self, uindex_t p_index)
{
    if (p_index >= self -> module . definition_count)
        return false;
    
    switch(__kind_of_definition(self, p_index))
    {
        case kOXTScriptDefinitionKindVariable:
        case kOXTScriptDefinitionKindHandler:
        case kOXTScriptDefinitionKindForeignHandler:
        case kOXTScriptDefinitionKindConstant:
            return true;
            
        default:
            break;
    }
    
    return false;
}

static bool __is_valid_variable_definition(OXTScriptModuleBuilderRef self, uindex_t p_index)
{
    if (p_index >= self -> module . definition_count)
        return false;
    
    switch(__kind_of_definition(self, p_index))
    {
        case kOXTScriptDefinitionKindVariable:
            return true;
            
        default:
            break;
    }
    
    return false;
}

static bool __is_valid_handler_definition(OXTScriptModuleBuilderRef self, uindex_t p_index)
{
    if (p_index >= self -> module . definition_count)
        return false;
    
    switch(__kind_of_definition(self, p_index))
    {
        case kOXTScriptDefinitionKindHandler:
        case kOXTScriptDefinitionKindForeignHandler:
        case kOXTScriptDefinitionKindDefinitionGroup:
            return true;
            
        default:
            break;
    }
    
    return false;
}

void OXTScriptEmitBytecodeInModuleA(OXTScriptModuleBuilderRef self, uindex_t p_opcode, uindex_t *p_arguments, uindex_t p_argument_count)
{
    if (self == nil || !self -> valid)
        return;
	
	const OXTScriptBytecodeOpInfo *t_info;
	if (!OXTScriptDescribeBytecodeOp(p_opcode, t_info) ||
		!OXTScriptCheckBytecodeParameterCount(p_opcode, p_argument_count))
	{
		self -> valid = false;
		return;
	}
    
    for(uindex_t i = 0; i < p_argument_count; i++)
    {
        OXTScriptBytecodeParameterType t_param_type;
        t_param_type = OXTScriptDescribeBytecodeParameter(p_opcode,
                                                         i);
        switch(t_param_type)
        {
			case kOXTScriptBytecodeParameterTypeUnknown:
                self -> valid = false;
                return;
                
            case kOXTScriptBytecodeParameterTypeLabel:
                if (p_arguments[i] == 0 ||
                    p_arguments[i] > self -> label_count)
				{
                    self -> valid = false;
                    return;
                }
                break;
                
            case kOXTScriptBytecodeParameterTypeRegister:
                // Register file is open ended
                break;
                
            case kOXTScriptBytecodeParameterTypeConstant:
                if (p_arguments[i] >= self -> module . value_count)
				{
                    self -> valid = false;
                    return;
                }
                break;
                
            case kOXTScriptBytecodeParameterTypeDefinition:
                if (!__is_valid_definition(self, p_arguments[i]))
				{
                    self -> valid = false;
                    return;
                }
                break;
                
            case kOXTScriptBytecodeParameterTypeVariable:
                if (!__is_valid_variable_definition(self, p_arguments[i]))
				{
                    self -> valid = false;
                    return;
                }
                break;
                
            case kOXTScriptBytecodeParameterTypeHandler:
                if (!__is_valid_handler_definition(self, p_arguments[i]))
				{
                    self -> valid = false;
                    return;
                }
                break;
        }
    }
    
    __begin_instruction(self,
                        t_info->code);
    for(uindex_t i = 0; i < p_argument_count; i++)
        __continue_instruction(self,
                               p_arguments[i]);
    __end_instruction(self);
}

void OXTScriptEmitBytecodeInModuleV(OXTScriptModuleBuilderRef self, uindex_t p_opcode, va_list p_args)
{
    OXTAutoArray<uindex_t> t_args;
    for(;;)
    {
        uindex_t t_arg;
        t_arg = va_arg(p_args, uindex_t);
        if (t_arg == UINDEX_MAX)
            break;
        
        if (!t_args.Push(t_arg))
        {
            self -> valid = false;
            return;
        }
    }
    
    OXTScriptEmitBytecodeInModuleA(self,
                                  p_opcode,
                                  t_args.Ptr(),
                                  t_args.Size());
}

void OXTScriptEmitBytecodeInModule(OXTScriptModuleBuilderRef self, uindex_t p_opcode, ...)
{
    va_list t_args;
    va_start(t_args, p_opcode);
    OXTScriptEmitBytecodeInModuleV(self,
                                  p_opcode,
                                  t_args);
    va_end(t_args);
}

void OXTScriptEmitPositionForBytecodeInModule(OXTScriptModuleBuilderRef self, OXTNameRef p_file, uindex_t p_line)
{
    if (self == nil || !self -> valid)
        return;

    self -> current_line = p_line;
    
    for(uindex_t i = 0; i < self -> module . source_file_count; i++)
        if (OXTNameIsEqualToCaseless(p_file, self -> module . source_files[i]))
        {
            self -> current_file = i;
            return;
        }
    
    uindex_t t_findex;
    if (!__extend_array(self, self -> module . source_files, self -> module . source_file_count, t_findex))
        return;
    
    self -> module . source_files[t_findex] = OXTValueRetain(p_file);
    self -> current_file = t_findex;
}

////////////////////////////////////////////////////////////////////////////////

static OXTScriptForeignPrimitiveType
OXTScriptMapTypeToForeignPrimitiveTypeInModule(OXTScriptModuleBuilderRef self, uindex_t p_type_index, bool p_is_return_type = false)
{
    OXTScriptType *t_type = self->module.types[p_type_index];
    if (t_type->kind == kOXTScriptTypeKindDefined)
    {
        auto t_def_type = static_cast<OXTScriptDefinedType *>(t_type);
        
        OXTNameRef t_name = nullptr;

        OXTScriptDefinition *t_def = self->module.definitions[t_def_type->index];
        if (t_def->kind == kOXTScriptDefinitionKindType)
        {
            uindex_t t_other_type_index = static_cast<OXTScriptTypeDefinition *>(t_def)->type;
            OXTScriptType *t_other_type = self->module.types[t_other_type_index];
            if (t_other_type->kind != kOXTScriptTypeKindForeign)
            {
                return OXTScriptMapTypeToForeignPrimitiveTypeInModule(self, t_other_type_index);
            }
            
            t_name = self->module.definition_names[t_def_type->index];
        }
        else if (t_def->kind == kOXTScriptDefinitionKindExternal)
        {
            const OXTScriptImportedDefinition& t_imp_def = self->module.imported_definitions[static_cast<OXTScriptExternalDefinition *>(t_def)->index];
            t_name = t_imp_def.name;
        }
        else
        {
            OXTLog("can't handle type of kind %d", t_def->kind);
            return kOXTScriptForeignPrimitiveTypeUnknown;
        }
        
        if (p_is_return_type &&
            OXTStringIsEqualToCString(OXTNameGetString(t_name),
                                     "undefined",
                                     kOXTStringOptionCompareCaseless))
        {
            return kOXTScriptForeignPrimitiveTypeVoid;
        }
        
        /* This list must be kept up to date with all types which we bind to
         * to in foreign handlers in the modules embedded in the engine. */
        static struct { const char *name; OXTScriptForeignPrimitiveType type; } s_ext_mappings[] =
        {
            /* Foundation Types */
            { "undefined", kOXTScriptForeignPrimitiveTypePointer },
            { "any", kOXTScriptForeignPrimitiveTypePointer },
            { "bool", kOXTScriptForeignPrimitiveTypeCBool },
            { "double", kOXTScriptForeignPrimitiveTypeCDouble },
            { "sint", kOXTScriptForeignPrimitiveTypeSInt },
            { "uint", kOXTScriptForeignPrimitiveTypeUInt },
            
            { "Boolean", kOXTScriptForeignPrimitiveTypePointer },
            { "Number", kOXTScriptForeignPrimitiveTypePointer },
            { "String", kOXTScriptForeignPrimitiveTypePointer },
            { "Data", kOXTScriptForeignPrimitiveTypePointer },
            { "Array", kOXTScriptForeignPrimitiveTypePointer },
            { "List", kOXTScriptForeignPrimitiveTypePointer },
            
            /* Foreign C Types */
            { "SInt8", kOXTScriptForeignPrimitiveTypeSInt8 },
            { "UInt8", kOXTScriptForeignPrimitiveTypeUInt8 },
            { "SInt16", kOXTScriptForeignPrimitiveTypeSInt16 },
            { "UInt16", kOXTScriptForeignPrimitiveTypeUInt16 },
            { "SInt32", kOXTScriptForeignPrimitiveTypeSInt32 },
            { "UInt32", kOXTScriptForeignPrimitiveTypeUInt32 },
            { "SInt64", kOXTScriptForeignPrimitiveTypeSInt64 },
            { "UInt64", kOXTScriptForeignPrimitiveTypeUInt64 },
            
            { "SIntSize", kOXTScriptForeignPrimitiveTypeSIntSize },
            { "UIntSize", kOXTScriptForeignPrimitiveTypeUIntSize },
            { "SIntPtr", kOXTScriptForeignPrimitiveTypeSIntPtr },
            { "UIntPtr", kOXTScriptForeignPrimitiveTypeUIntPtr },
            
            { "CBool", kOXTScriptForeignPrimitiveTypeCBool },
            { "CChar", kOXTScriptForeignPrimitiveTypeCChar },
            { "CSChar", kOXTScriptForeignPrimitiveTypeCSChar },
            { "CUChar", kOXTScriptForeignPrimitiveTypeCUChar },
            { "CSShort", kOXTScriptForeignPrimitiveTypeCSShort },
            { "CShort", kOXTScriptForeignPrimitiveTypeCSShort },
            { "CUShort", kOXTScriptForeignPrimitiveTypeCUShort },
            { "CSInt", kOXTScriptForeignPrimitiveTypeCSInt },
            { "CInt", kOXTScriptForeignPrimitiveTypeCSInt },
            { "CUInt", kOXTScriptForeignPrimitiveTypeCUInt },
            { "CSLong", kOXTScriptForeignPrimitiveTypeCSLong },
            { "CLong", kOXTScriptForeignPrimitiveTypeCSLong },
            { "CULong", kOXTScriptForeignPrimitiveTypeCULong },
            { "CSLongLong", kOXTScriptForeignPrimitiveTypeCSLongLong },
            { "CLongLong", kOXTScriptForeignPrimitiveTypeCSLongLong },
            { "CULongLong", kOXTScriptForeignPrimitiveTypeCULongLong },
            { "CDouble", kOXTScriptForeignPrimitiveTypeCDouble },
            { "CFloat", kOXTScriptForeignPrimitiveTypeCFloat },
            { "LCSInt", kOXTScriptForeignPrimitiveTypeSInt },
            { "LCInt", kOXTScriptForeignPrimitiveTypeSInt },
            { "LCIndex", kOXTScriptForeignPrimitiveTypeSInt },
            { "LCUInt", kOXTScriptForeignPrimitiveTypeUInt },
            { "LCUIndex", kOXTScriptForeignPrimitiveTypeUInt },
            
            { "Float32", kOXTScriptForeignPrimitiveTypeFloat32 },
            { "Float64", kOXTScriptForeignPrimitiveTypeFloat64 },
            
            { "Pointer", kOXTScriptForeignPrimitiveTypePointer },
            
            { "ZStringNative", kOXTScriptForeignPrimitiveTypePointer },
            { "ZStringUTF8", kOXTScriptForeignPrimitiveTypePointer },
            { "ZStringUTF16", kOXTScriptForeignPrimitiveTypePointer },
            
            /* Natural Types */
            { "NaturalUInt", kOXTScriptForeignPrimitiveTypeNaturalUInt },
            { "NaturalSInt", kOXTScriptForeignPrimitiveTypeNaturalSInt },
            { "NaturalFloat", kOXTScriptForeignPrimitiveTypeNaturalFloat },
            
            /* Java FFI Types */
            { "JObject", kOXTScriptForeignPrimitiveTypePointer },
            
            /* ObjC FFI Types */
            { "ObjcObject", kOXTScriptForeignPrimitiveTypePointer },
            { "ObjcId", kOXTScriptForeignPrimitiveTypePointer },
            { "ObjcRetainedId", kOXTScriptForeignPrimitiveTypePointer },
            { "ObjcAutoreleasedId", kOXTScriptForeignPrimitiveTypePointer },
            
            /* JavaScript FFI Types */
            { "JSObject", kOXTScriptForeignPrimitiveTypePointer },
            
            /* Extra Foundation Types */
            { "Stream", kOXTScriptForeignPrimitiveTypePointer },
            
            /* Canvas Types */
            { "Rectangle", kOXTScriptForeignPrimitiveTypePointer },
            { "Point", kOXTScriptForeignPrimitiveTypePointer },
            { "Image", kOXTScriptForeignPrimitiveTypePointer },
            { "Color", kOXTScriptForeignPrimitiveTypePointer },
            { "Paint", kOXTScriptForeignPrimitiveTypePointer },
            { "SolidPaint", kOXTScriptForeignPrimitiveTypePointer },
            { "Pattern", kOXTScriptForeignPrimitiveTypePointer },
            { "Gradient", kOXTScriptForeignPrimitiveTypePointer },
            { "GradientStop", kOXTScriptForeignPrimitiveTypePointer },
            { "Path", kOXTScriptForeignPrimitiveTypePointer },
            { "Effect", kOXTScriptForeignPrimitiveTypePointer },
            { "Font", kOXTScriptForeignPrimitiveTypePointer },
            { "Canvas", kOXTScriptForeignPrimitiveTypePointer },
            { "Transform", kOXTScriptForeignPrimitiveTypePointer },
            
            /* Engine Types */
            { "Widget", kOXTScriptForeignPrimitiveTypePointer },
            { "ScriptObject", kOXTScriptForeignPrimitiveTypePointer },
        };
        
        for(const auto t_mapping : s_ext_mappings)
        {
            if (OXTStringIsEqualToCString(OXTNameGetString(t_name), t_mapping.name, kOXTStringOptionCompareCaseless))
            {
                return t_mapping.type;
            }
        }

        return kOXTScriptForeignPrimitiveTypeUnknown;
    }
    else if (t_type->kind == kOXTScriptTypeKindForeign)
    {
        return kOXTScriptForeignPrimitiveTypeUnknown;
    }
    else if (t_type->kind == kOXTScriptTypeKindOptional)
    {
        return kOXTScriptForeignPrimitiveTypePointer;
    }
    else if (t_type->kind == kOXTScriptTypeKindForeignHandler ||
             t_type->kind == kOXTScriptTypeKindHandler)
    {
        return kOXTScriptForeignPrimitiveTypePointer;
    }
    
    return kOXTScriptForeignPrimitiveTypeUnknown;
}

OXTScriptForeignPrimitiveType
OXTScriptQueryForeignHandlerReturnTypeInModule(OXTScriptModuleBuilderRef self, uindex_t p_type_index)
{
    if (self->module.types[p_type_index]->kind != kOXTScriptTypeKindForeignHandler)
    {
        return kOXTScriptForeignPrimitiveTypeUnknown;
    }
    
    auto t_handler_type = static_cast<OXTScriptHandlerType *>(self -> module . types[p_type_index]);
    
    return OXTScriptMapTypeToForeignPrimitiveTypeInModule(self, t_handler_type->return_type, true);
}

uindex_t
OXTScriptQueryForeignHandlerParameterCountInModule(OXTScriptModuleBuilderRef self, uindex_t p_type_index)
{
    if (self->module.types[p_type_index]->kind != kOXTScriptTypeKindForeignHandler)
    {
        return 0;
    }
    
    auto t_handler_type = static_cast<OXTScriptHandlerType *>(self -> module . types[p_type_index]);
    
    return t_handler_type->parameter_count;

}

OXTScriptForeignPrimitiveType
OXTScriptQueryForeignHandlerParameterTypeInModule(OXTScriptModuleBuilderRef self, uindex_t p_type_index, uindex_t p_arg_index)
{
    if (self->module.types[p_type_index]->kind != kOXTScriptTypeKindForeignHandler)
    {
        return kOXTScriptForeignPrimitiveTypeUnknown;
    }
    
    auto t_handler_type = static_cast<OXTScriptHandlerType *>(self -> module . types[p_type_index]);
    if (p_arg_index >= t_handler_type->parameter_count)
    {
        return kOXTScriptForeignPrimitiveTypeUnknown;
    }
    
    /* Non-in modes map to a primitive pointer type from the point of view of
       FFI. */
    if (t_handler_type->parameters[p_arg_index].mode != kOXTScriptHandlerTypeParameterModeIn)
    {
        return kOXTScriptForeignPrimitiveTypePointer;
    }
    
    return OXTScriptMapTypeToForeignPrimitiveTypeInModule(self, t_handler_type->parameters[p_arg_index].type);
}

////////////////////////////////////////////////////////////////////////////////
