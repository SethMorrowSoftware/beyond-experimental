/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "external.h"

////////////////////////////////////////////////////////////////////////////////

typedef bool (*OXTExternalStartupProc)(void);
typedef void (*OXTExternalShutdownProc)(void);

typedef struct OXTExternalHandler
{
	uint32_t type;
	const char *name;
	bool (*function)(OXTVariableRef *, uint32_t, OXTVariableRef);
} OXTExternalHandler;

typedef enum OXTExternalContextVar
{
	kOXTExternalContextVarMe = 1,
	kOXTExternalContextVarTarget = 2,
	kOXTExternalContextVarResult = 3,
	kOXTExternalContextVarIt = 4,

	kOXTExternalContextVarCaseSensitive = 5,
	kOXTExternalContextVarConvertOctals = 6,
	kOXTExternalContextVarNumberFormat = 7,

	kOXTExternalContextVarItemDelimiter = 8,
	kOXTExternalContextVarLineDelimiter = 9,
	kOXTExternalContextVarColumnDelimiter = 10,
	kOXTExternalContextVarRowDelimiter = 11,
	
	kOXTExternalContextVarDefaultStack = 12,
	kOXTExternalContextVarDefaultCard = 13
} OXTExternalContextVar;

typedef enum OXTExternalVariableQuery
{
	kOXTExternalVariableQueryIsTemporary = 1,
	kOXTExternalVariableQueryIsTransient = 2,
	kOXTExternalVariableQueryFormat = 3,
	kOXTExternalVariableQueryRetention = 4,
	kOXTExternalVariableQueryIsAnArray = 5,
	kOXTExternalVariableQueryIsAString = 6,
	kOXTExternalVariableQueryIsANumber = 7,
	kOXTExternalVariableQueryIsAnInteger = 8,
	kOXTExternalVariableQueryIsABoolean = 9,
} OXTExternalVariableQuery;

typedef struct OXTExternalInterface
{
	uint32_t version;

	//////////
	
	OXTError (*engine_run_on_main_thread)(void *callback, void *callback_state, uint32_t options);

	//////////

	OXTError (*context_query)(OXTExternalContextVar op, void *result);

	//////////

	OXTError (*variable_create)(OXTVariableRef* var);
	OXTError (*variable_retain)(OXTVariableRef var);
	OXTError (*variable_release)(OXTVariableRef var);

	OXTError (*variable_query)(OXTVariableRef var, OXTExternalVariableQuery query, void *result);
	OXTError (*variable_clear)(OXTVariableRef var);
	OXTError (*variable_exchange)(OXTVariableRef var_a, OXTVariableRef var_b);
	
	OXTError (*variable_store)(OXTVariableRef var, OXTValueOptions options, void *value);
	OXTError (*variable_fetch)(OXTVariableRef var, OXTValueOptions options, void *value);
	OXTError (*variable_append)(OXTVariableRef var, OXTValueOptions options, void *value);
	OXTError (*variable_prepend)(OXTVariableRef var, OXTValueOptions options, void *value);

	OXTError (*variable_edit)(OXTVariableRef var, OXTValueOptions options, uint32_t reserve_length, void **r_buffer, uint32_t *r_current_length);

	OXTError (*variable_count_keys)(OXTVariableRef var, uint32_t* r_count);
	OXTError (*variable_iterate_keys)(OXTVariableRef var, OXTVariableIteratorRef *iterator, OXTValueOptions options, void *key, OXTVariableRef *r_value);
	OXTError (*variable_remove_key)(OXTVariableRef var, OXTValueOptions options, void *key);
	OXTError (*variable_lookup_key)(OXTVariableRef var, OXTValueOptions options, void *key, bool p_ensure, OXTVariableRef *r_var);

	/////////

	OXTError (*object_resolve)(const char *chunk, OXTObjectRef* r_object);
	OXTError (*object_exists)(OXTObjectRef object, bool *r_exists);
	OXTError (*object_retain)(OXTObjectRef object);
	OXTError (*object_release)(OXTObjectRef object);
	OXTError (*object_dispatch)(OXTObjectRef object, OXTDispatchType type, const char *message, OXTVariableRef *argv, uint32_t argc, OXTDispatchStatus *r_status);
	
	/////////
	
	// MM-2014-03-18: [[ iOS 7.1 Support ]] Added new WaitRun and WaitBreak functions required by reviphone external for iOS 7.1 support.
	OXTError (*wait_run)(void *unused, unsigned int options);
	OXTError (*wait_break)(void *unused, unsigned int options);
	
	/////////
	
} OXTExternalInterface;

typedef struct OXTExternalInfo
{
	uint32_t version;
	uint32_t flags;
	const char *name;
	OXTExternalHandler *handlers;
} OXTExternalInfo;

#if defined(_WIN32)
#define OXT_EXTERNAL_EXPORT __declspec(dllexport)
#else
#define OXT_EXTERNAL_EXPORT
#endif

////////////////////////////////////////////////////////////////////////////////

static OXTExternalInterface *s_interface = 0;

//////////

OXTError OXTVariableCreate(OXTVariableRef *r_var)
{
	return s_interface -> variable_create(r_var);
}

OXTError OXTVariableRetain(OXTVariableRef var)
{
	return s_interface -> variable_retain(var);
}

OXTError OXTVariableRelease(OXTVariableRef var)
{
	return s_interface -> variable_release(var);
}

OXTError OXTVariableIsTransient(OXTVariableRef var, bool *r_transient)
{
	return s_interface -> variable_query(var, kOXTExternalVariableQueryIsTransient, r_transient);
}

OXTError OXTVariableIsTemporary(OXTVariableRef var, bool *r_temporary)
{
	return s_interface -> variable_query(var, kOXTExternalVariableQueryIsTemporary, r_temporary);
}

OXTError OXTVariableIsAnArray(OXTVariableRef var, bool *r_array)
{
	return s_interface -> variable_query(var, kOXTExternalVariableQueryIsAnArray, r_array);
}

OXTError OXTVariableClear(OXTVariableRef var)
{
	return s_interface -> variable_clear(var);
}

OXTError OXTVariableExchange(OXTVariableRef var_a, OXTVariableRef var_b)
{
	return s_interface -> variable_exchange(var_a, var_b);
}

OXTError OXTVariableStore(OXTVariableRef var, OXTValueOptions options, void *value)
{
	return s_interface -> variable_store(var, options, value);
}

OXTError OXTVariableFetch(OXTVariableRef var, OXTValueOptions options, void *value)
{
	return s_interface -> variable_fetch(var, options, value);
}

OXTError OXTVariableAppend(OXTVariableRef var, OXTValueOptions options, void *value)
{
	return s_interface -> variable_append(var, options, value);
}

OXTError OXTVariableCountKeys(OXTVariableRef var, uint32_t *r_count)
{
	return s_interface -> variable_count_keys(var, r_count);
}

OXTError OXTVariableIterateKeys(OXTVariableRef var, OXTVariableIteratorRef *iterator, OXTValueOptions options, void *key, OXTVariableRef* r_value)
{
	return s_interface -> variable_iterate_keys(var, iterator, options, key, r_value);
}

OXTError OXTVariableRemoveKey(OXTVariableRef var, OXTValueOptions key_type, void *key)
{
	return s_interface -> variable_remove_key(var, key_type, key);
}

OXTError OXTVariableLookupKey(OXTVariableRef var, OXTValueOptions key_type, void *key, bool ensure, OXTVariableRef *r_value)
{
	return s_interface -> variable_lookup_key(var, key_type, key, ensure, r_value);
}

//////////

OXTError OXTObjectResolve(const char *id, OXTObjectRef *r_object)
{
	return s_interface -> object_resolve(id, r_object);
}

OXTError OXTObjectDispatch(OXTObjectRef object, OXTDispatchType type, const char *message, OXTVariableRef *argv, uint32_t argc, OXTDispatchStatus *r_status)
{
	return s_interface -> object_dispatch(object, type, message, argv, argc, r_status);
}

OXTError OXTObjectRetain(OXTObjectRef object)
{
	return s_interface -> object_retain(object);
}

OXTError OXTObjectRelease(OXTObjectRef object)
{
	return s_interface -> object_release(object);
}

OXTError OXTObjectExists(OXTObjectRef object, bool *r_exists)
{
	return s_interface -> object_exists(object, r_exists);
}

//////////

OXTError OXTContextMe(OXTObjectRef *r_object)
{
	return s_interface -> context_query(kOXTExternalContextVarMe, r_object);
}

OXTError OXTContextTarget(OXTObjectRef *r_target)
{
	return s_interface -> context_query(kOXTExternalContextVarTarget, r_target);
}

OXTError OXTContextResult(OXTVariableRef *r_result)
{
	return s_interface -> context_query(kOXTExternalContextVarResult, r_result);
}

OXTError OXTContextIt(OXTVariableRef *r_it)
{
	return s_interface -> context_query(kOXTExternalContextVarIt, r_it);
}

OXTError OXTContextCaseSensitive(bool *r_cs)
{
	return s_interface -> context_query(kOXTExternalContextVarCaseSensitive, r_cs);
}

OXTError OXTContextConvertOctals(bool *r_co)
{
	return s_interface -> context_query(kOXTExternalContextVarConvertOctals, r_co);
}

OXTError OXTContextItemDelimiter(uint32_t *r_del)
{
	return s_interface -> context_query(kOXTExternalContextVarItemDelimiter, r_del);
}

OXTError OXTContextLineDelimiter(uint32_t *r_del)
{
	return s_interface -> context_query(kOXTExternalContextVarLineDelimiter, r_del);
}

OXTError OXTContextColumnDelimiter(uint32_t *r_del)
{
	return s_interface -> context_query(kOXTExternalContextVarColumnDelimiter, r_del);
}

OXTError OXTContextRowDelimiter(uint32_t *r_del)
{
	return s_interface -> context_query(kOXTExternalContextVarRowDelimiter, r_del);
}

OXTError OXTContextDefaultStack(OXTObjectRef *r_object)
{
	return s_interface -> context_query(kOXTExternalContextVarDefaultStack, r_object);
}

OXTError OXTContextDefaultCard(OXTObjectRef *r_object)
{
	return s_interface -> context_query(kOXTExternalContextVarDefaultCard, r_object);
}

//////////

OXTError OXTRunOnMainThread(OXTThreadCallback callback, void *state, OXTRunOnMainThreadOptions options)
{
	return s_interface -> engine_run_on_main_thread(callback, state, options);
}

//////////
// MM-2014-03-18: [[ iOS 7.1 Support ]] Added new WaitRun and WaitBreak functions required by reviphone external for iOS 7.1 support.

OXTError OXTWaitRun(void)
{
	return s_interface -> wait_run(nil, 0);
}

OXTError OXTWaitBreak(void)
{
	return s_interface -> wait_break(nil, 0);
}

////////////////////////////////////////////////////////////////////////////////

const char *OXTErrorToString(OXTError p_error)
{
	static const char *s_engine_strings[] =
	{
		"",
		"out of memory",
		"not implemented",
		"no variable",
		"no value",
		"no iterator",
		"no buffer",
		"not an external temporary",
		"invalid value type",
		"not a boolean",
		"not a number",
		"not an integer",
		"not a string",
		"not a cstring",
		"not an array",
		"numeric overflow",
		"invalid convert octals option",
		"invalid case sensitive option",
		"invalid variable query",
		"invalid context query",
		"variable no longer exists",
		"invalid variable edit",
		"no object",
		"no object id",
		"no object message",
		"no object arguments",
		"malformed object chunk",
		"could not resolve object",
		"object does not exist",
		"no default stack"
	};

	if (p_error < sizeof(s_engine_strings)/sizeof(*s_engine_strings))
		return s_engine_strings[p_error];

	return "variable already bound";
}

////////////////////////////////////////////////////////////////////////////////

extern const char *kOXTExternalName;
extern OXTExternalStartupProc kOXTExternalStartup;
extern OXTExternalShutdownProc kOXTExternalShutdown;
extern OXTExternalHandler kOXTExternalHandlers[];

#if defined(_LINUX) || defined(_MACOSX)
OXTExternalInfo OXT_EXTERNAL_EXPORT *MCExternalDescribe(void)  __attribute__((visibility("default")));
bool OXT_EXTERNAL_EXPORT MCExternalInitialize(OXTExternalInterface *p_interface)  __attribute__((visibility("default")));
void OXT_EXTERNAL_EXPORT MCExternalFinalize(void)  __attribute__((visibility("default")));
#endif

OXTExternalInfo OXT_EXTERNAL_EXPORT *MCExternalDescribe(void)
{
	static OXTExternalInfo s_info;
	s_info . version = 1;
	s_info . flags = 0;
	s_info . name = kOXTExternalName;
	s_info . handlers = kOXTExternalHandlers;
	return &s_info;
}

bool OXT_EXTERNAL_EXPORT MCExternalInitialize(OXTExternalInterface *p_interface)
{
	s_interface = p_interface;
	if (kOXTExternalStartup != 0 && !kOXTExternalStartup())
		return false;

	return true;
}

void OXT_EXTERNAL_EXPORT MCExternalFinalize(void)
{
	if (kOXTExternalShutdown != 0)
		kOXTExternalShutdown();
}

////////////////////////////////////////////////////////////////////////////////
