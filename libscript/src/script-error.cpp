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

#include <foundation-auto.h>

#include "libscript/script.h"
#include "script-private.h"

bool
OXTScriptThrowPropertyNotFoundError(OXTScriptInstanceRef p_instance,
								   OXTNameRef p_property_name)
{
	return OXTErrorCreateAndThrow(kOXTScriptPropertyNotFoundErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "property",
								 p_property_name,
								 nil);
}

bool
OXTScriptThrowHandlerNotFoundError(OXTScriptInstanceRef p_instance,
								  OXTNameRef p_handler_name)
{
	return OXTErrorCreateAndThrow(kOXTScriptHandlerNotFoundErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "handler",
								 p_handler_name,
								 nil);
}

bool
OXTScriptThrowPropertyUsedBeforeAssignedError(OXTScriptInstanceRef p_instance,
											 OXTScriptPropertyDefinition *p_property_def)
{
	return OXTErrorCreateAndThrow(kOXTScriptPropertyUsedBeforeAssignedErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "property",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																		   p_property_def),
                                 nil);
}

bool
OXTScriptThrowInvalidValueForPropertyError(OXTScriptInstanceRef p_instance,
										  OXTScriptPropertyDefinition *p_property_def,
                                          OXTTypeInfoRef p_property_type,
										  OXTValueRef p_provided_value)
{
	return OXTErrorCreateAndThrow(kOXTScriptInvalidPropertyValueErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "property",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_property_def),
								 "type",
	                             p_property_type,
								 "value",
								 p_provided_value,
								 nil);
}

bool
OXTScriptThrowWrongNumberOfArgumentsError(OXTScriptInstanceRef p_instance,
										 OXTScriptCommonHandlerDefinition *p_handler_def,
										 uindex_t p_provided_argument_count)
{
	// TODO: Add expected / provided argument counts.
	return OXTErrorCreateAndThrow(kOXTScriptWrongNumberOfArgumentsErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "handler",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_handler_def),
								 nil);
}

bool
OXTScriptThrowInvalidValueForArgumentError(OXTScriptInstanceRef p_instance,
										  OXTScriptCommonHandlerDefinition *p_handler_def,
										  uindex_t p_argument_index,
										  OXTValueRef p_provided_value)
{
	return OXTErrorCreateAndThrow(kOXTScriptInvalidArgumentValueErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "handler",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_handler_def),
								 "parameter",
								 OXTScriptGetNameOfParameterInModule(p_instance->module,
																	p_handler_def,
																	p_argument_index),
								 "type",
								 OXTScriptGetTypeOfParameterInModule(p_instance->module,
																	p_handler_def,
																	p_argument_index),
								 "value",
								 p_provided_value,
								 nil);
}

bool
OXTScriptThrowInvalidValueForReturnValueError(OXTScriptInstanceRef p_instance,
											 OXTScriptCommonHandlerDefinition *p_handler_def,
											 OXTValueRef p_provided_value)
{
	return OXTErrorCreateAndThrow(kOXTScriptInvalidReturnValueErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "handler",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_handler_def),
								 "type",
								 OXTScriptGetTypeOfReturnValueInModule(p_instance->module,
																	  p_handler_def),
								 "value",
								 p_provided_value,
								 nil);
}

bool
OXTScriptThrowHandlerIsGoneError(void)
{
	return OXTErrorThrowGeneric(OXTSTR("the handler's widget or extension no longer exists"));
}

// Whether the last error that handlers were too deep may still be pending.
static bool s_too_deep = false;

bool
OXTScriptThrowTooDeepError(void)
{
	s_too_deep = true;
	return OXTErrorThrowGeneric(OXTSTR("too much recursion"));
}

bool
OXTScriptIsTooDeepErrorPending(void)
{
	if (s_too_deep &&
		!OXTErrorIsPending())
	{
		s_too_deep = false;
	}
	
	return s_too_deep;
}

bool
OXTScriptThrowNotAHandlerValueError(OXTValueRef p_provided_value)
{
	return OXTErrorCreateAndThrow(kOXTScriptNotAHandlerValueErrorTypeInfo,
								 "value",
								 p_provided_value,
								 nil);
}

bool
OXTScriptThrowNotAStringValueError(OXTValueRef p_provided_value)
{
	return OXTErrorCreateAndThrow(kOXTScriptNotAStringValueErrorTypeInfo,
								 "value",
								 p_provided_value,
								 nil);
}

bool
OXTScriptThrowNotABooleanOrBoolValueError(OXTValueRef p_provided_value)
{
	return OXTErrorCreateAndThrow(kOXTScriptNotABooleanValueErrorTypeInfo,
								 "value",
								 p_provided_value,
								 nil);
}

bool
OXTScriptThrowGlobalVariableUsedBeforeAssignedError(OXTScriptInstanceRef p_instance,
												   OXTScriptVariableDefinition *p_variable_def)
{
	return OXTErrorCreateAndThrow(kOXTScriptVariableUsedBeforeAssignedErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "variable",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_variable_def),
								 nil);
}

bool
OXTScriptThrowInvalidValueForGlobalVariableError(OXTScriptInstanceRef p_instance,
												OXTScriptVariableDefinition *p_variable_def,
												OXTValueRef p_provided_value)
{
	return OXTErrorCreateAndThrow(kOXTScriptInvalidVariableValueErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "variable",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_variable_def),
								 "type",
								 OXTScriptGetTypeOfGlobalVariableInModule(p_instance->module,
																		 p_variable_def),
								 "value",
								 p_provided_value,
								 nil);
}

bool
OXTScriptThrowLocalVariableUsedBeforeAssignedError(OXTScriptInstanceRef p_instance,
												  OXTScriptHandlerDefinition *p_handler,
												  uindex_t p_index)
{
	return OXTErrorCreateAndThrow(kOXTScriptVariableUsedBeforeAssignedErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "handler",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_handler),
								 "variable",
								 OXTScriptGetNameOfLocalVariableInModule(p_instance->module,
																		p_handler,
																		p_index),
								 nil);
}

bool
OXTScriptThrowInvalidValueForLocalVariableError(OXTScriptInstanceRef p_instance,
											   OXTScriptHandlerDefinition *p_handler,
											   uindex_t p_index,
											   OXTValueRef p_provided_value)
{
	return OXTErrorCreateAndThrow(kOXTScriptInvalidVariableValueErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "handler",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_handler),
								 "variable",
								 OXTScriptGetNameOfLocalVariableInModule(p_instance->module,
																		p_handler,
																		p_index),
								 "type",
								 OXTScriptGetTypeOfLocalVariableInModule(p_instance->module,
																		p_handler,
																		p_index),
								 "value",
								 p_provided_value,
								 nil);
}

bool
OXTScriptThrowUnableToResolveMultiInvokeError(OXTScriptInstanceRef p_instance,
											 OXTScriptDefinitionGroupDefinition *p_definition,
											 OXTProperListRef p_arguments)
{
	OXTAutoListRef t_handlers;
	if (!OXTListCreateMutable(',',
							 &t_handlers))
	{
		return false;
	}
	
	OXTScriptDefinitionGroupDefinition *t_group;
	t_group = static_cast<OXTScriptDefinitionGroupDefinition *>(p_definition);
	for(uindex_t i = 0; i < t_group -> handler_count; i++)
	{
		OXTNameRef t_name;
		t_name = OXTScriptGetNameOfDefinitionInModule(p_instance->module,
													 p_instance->module->definitions[t_group->handlers[i]]);
		if (!OXTListAppend(*t_handlers,
						  t_name))
		{
			return false;
		}
	}
	
	OXTAutoListRef t_types;
	if (!OXTListCreateMutable(',',
							 &t_types))
	{
		return false;
	}
	
	for(uindex_t i = 0; i < OXTProperListGetLength(p_arguments); i++)
	{
		OXTTypeInfoRef t_type;
		t_type = OXTValueGetTypeInfo(OXTProperListFetchElementAtIndex(p_arguments,
																	i));
		
		OXTAutoStringRef t_type_name;
		if (!OXTValueCopyDescription(t_type,
									&t_type_name))
		{
			return false;
		}
		
		if (!OXTListAppend(*t_types, *t_type_name))
		{
			return false;
		}
	}
	
	OXTAutoStringRef t_handler_list, t_type_list;
	if (!OXTListCopyAsString(*t_handlers, &t_handler_list) ||
		!OXTListCopyAsString(*t_types, &t_type_list))
	{
		return false;
	}
	
	return OXTErrorCreateAndThrow(kOXTScriptNoMatchingHandlerErrorTypeInfo,
								 "handlers",
								 *t_handler_list,
								 "types",
								 *t_type_list,
								 nil);
}

bool
OXTScriptThrowUnableToResolveForeignHandlerError(OXTScriptInstanceRef p_instance,
												OXTScriptForeignHandlerDefinition *p_definition)
{
	return OXTErrorCreateAndThrow(kOXTScriptForeignHandlerBindingErrorTypeInfo,
								 "module",
								 p_instance->module->name,
								 "handler",
								 OXTScriptGetNameOfDefinitionInModule(p_instance->module,
																	 p_definition),
								 nil);
}

bool
OXTScriptThrowUnknownForeignLanguageError(void)
{
	return OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo,
								 "reason",
								 OXTSTR("unknown language"),
								 nil);
}

bool
OXTScriptThrowUnknownForeignCallingConventionError(void)
{
	return OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo,
								 "reason",
								 OXTSTR("unknown calling convention"),
								 nil);
}

bool
OXTScriptThrowMissingFunctionInForeignBindingError(void)
{
	return OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo,
								 "reason",
								 OXTSTR("no function specified in binding string"),
								 nil);
}

bool
OXTScriptThrowUnableToLoadForiegnLibraryError(OXTStringRef p_library)
{
	/* The loader (the engine, or libfoundation) throws the system's reason
	 * when it has one, so that it can be added here. */
	OXTAutoErrorRef t_cause;
	if (OXTErrorCatch(&t_cause) &&
		!OXTStringIsEmpty(OXTErrorGetMessage(*t_cause)))
	{
		return OXTErrorThrowGenericWithMessage(OXTSTR("unable to load foreign library '%{library}': %{reason}"),
											  "library", p_library,
											  "reason", OXTErrorGetMessage(*t_cause),
											  nil);
	}
	
	return OXTErrorThrowGenericWithMessage(OXTSTR("unable to load foreign library '%{library}'"),
										  "library", p_library,
										  nil);
}

bool
OXTScriptThrowUnknownThreadAffinityError(void)
{
    return OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo,
                                 "reason",
                                 OXTSTR("unknown thread affinity specified in binding string"),
                                 nil);
}

bool
OXTScriptThrowJavaBindingNotSupported(void)
{
	return OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo,
								 "reason",
								 OXTSTR("java binding not supported on this platform"),
								 nil);
}

bool
OXTScriptThrowForeignExceptionError(OXTStringRef p_reason)
{
    return OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo,
                                 "reason",
                                 p_reason,
                                 nil);
}

bool
OXTScriptThrowObjCBindingNotSupported(void)
{
	return OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo,
								 "reason",
								 OXTSTR("objc binding not supported on this platform"),
								 nil);
}

bool
OXTScriptCreateErrorExpectedError(OXTErrorRef& r_error)
{
	return OXTErrorCreateS(r_error,
						  kOXTGenericErrorTypeInfo,
						  "reason",
						  OXTSTR("error propagated without error object"),
						  nil);
}

bool OXTScriptThrowCannotSetReadOnlyPropertyError(OXTScriptInstanceRef p_instance, OXTNameRef p_property)
{
    return OXTErrorCreateAndThrow(kOXTScriptCannotSetReadOnlyPropertyErrorTypeInfo,
                                 "module",
                                 p_instance -> module -> name,
                                 "property",
                                 p_property,
                                 nil);
}
