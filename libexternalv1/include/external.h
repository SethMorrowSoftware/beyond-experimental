/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXTERNAL__
#define __OXT_EXTERNAL__

////////////////////////////////////////////////////////////////////////////////

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_MSC_VER)

typedef signed int int32_t;
typedef unsigned int uint32_t;

#ifndef __cplusplus
typedef unsigned char bool;
enum
{
	false = 0,
	true = 1
};
#endif

#elif defined(__APPLE__)

typedef signed int int32_t;
typedef unsigned int uint32_t;

#ifndef __cplusplus

#ifdef __ppc__
typedef unsigned int bool;
#else
typedef unsigned char bool;
#endif
	
enum
{
	false = 0,
	true = 1
};

#endif
	
#else
	
	typedef signed int int32_t;
	typedef unsigned int uint32_t;
	
#ifndef __cplusplus

	typedef unsigned char bool;
	
	enum
	{
		false = 0,
		true = 1
	};
	
#endif
	
#endif

#ifndef nil
#define nil (0)
#endif

////////////////////////////////////////////////////////////////////////////////

// OXTVariableRef is an opaque type given direct access to the contents of a
// Revolution variable.
typedef struct __OXTVariable *OXTVariableRef;

// OXTVariableIteratorRef is an opaque type used by the variable iteration
// interface.
typedef struct __OXTVariableIterator *OXTVariableIteratorRef;

// OXTObjectRef is an opaque type given access to an object handle.
typedef struct __OXTObject *OXTObjectRef;

// OXTError assigns a unique value to each of the possible errors that can be
// generated while using the externals interface.
typedef enum OXTError
{
	// No errors occurred, the operation succeeded.
	kOXTErrorNone = 0,

	// Memory ran out while performing the operation.
	kOXTErrorOutOfMemory = 1,

	// The requested operation, or operation with requested options is not
	// supported.
	kOXTErrorNotImplemented = 2,

	// A nil reference was passed as the 'var' parameter to the operation.
	kOXTErrorNoVariable = 3,
	
	// A nil pointer was passed as the 'value' parameter to the operation.
	kOXTErrorNoValue = 4,

	// A nil pointer was passed as the 'iterator' parameter to the operation.
	kOXTErrorNoIterator = 5,

	// Nil pointers were passed to the buffer parameters.
	kOXTErrorNoBuffer = 6,

	// The given var cannot be destroyed as it was not created with Create.
	kOXTErrorNotAnExternalTemporary = 7,

	// An unrecognised value type was requested.
	kOXTErrorInvalidValueType = 8,

	// A request was made for a boolean value, but the coercion failed.
	kOXTErrorNotABoolean = 9,

	// A request was made for a numeric value, but the coercion failed.
	kOXTErrorNotANumber = 10,

	// A request was made for an integer value, but the coercion failed.
	kOXTErrorNotAnInteger = 11,

	// A request was made for a string value, but the coercion failed.
	kOXTErrorNotAString = 12,

	// A request was made for a cstring value, but the coercion failed.
	kOXTErrorNotACString = 13,

	// An array operations was attempted on a non-array value.
	kOXTErrorNotAnArray = 14,

	// The numeric value would not fit in desired type.
	kOXTErrorNumericOverflow = 15,

	// An invalid setting of the 'convert octals' option was passed.
	kOXTErrorInvalidCovertOctalsOption = 16,

	// An invalid setting of the 'case sensitive' option was passed.
	kOXTErrorInvalidCaseSensitiveOption = 17,

	// An invalid setting was specified in the variable query function
	kOXTErrorInvalidVariableQuery = 18,

	// An invalid setting was specified in the context query function
	kOXTErrorInvalidContextQuery = 19,

	// An attempt was used to access/use a variable that no longer exists
	kOXTErrorVariableNoLongerExists = 20,

	// An invalid edit operation was performed on a variable.
	kOXTErrorVariableInvalidEdit = 21,

	// No object handle was passed to an object manipulation function
	kOXTErrorNoObject = 22,

	// No long id string was passed to object resolve
	kOXTErrorNoObjectId = 23,

	// No message string was passed to dispatch
	kOXTErrorNoObjectMessage = 24,

	// No arguments were passed to dispatch when a non-zero arg count was passed
	kOXTErrorNoObjectArguments = 25,

	// The chunk string passed to object resolve was malformed
	kOXTErrorMalformedObjectChunk = 26,

	// The object chunk could not be resolved
	kOXTErrorCouldNotResolveObject = 27,

	// The object has been deleted since the handle was acquired
	kOXTErrorObjectDoesNotExist = 28,
	
	// There is no 'defaultStack' in the requested context
	kOXTErrorNoDefaultStack = 29,

	////////

	kOXTErrorVariableAlreadyBound = 32768
} OXTError;

// OXTValueOptions gives control over the interpretation of a variable's
// contents when performing various manipulation operations.
typedef uint32_t OXTValueOptions;
enum
{
	// The 'value' is an OXTVariableRef.
	kOXTOptionAsVariable = 0,

	// The 'value' is a pointer to 'bool'
	kOXTOptionAsBoolean = 1,

	// The 'value' is a pointer to 'int32_t'
	kOXTOptionAsInteger = 2,

	// The 'value' is a pointer to 'uint32_t'
	kOXTOptionAsCardinal = 3,

	// The 'value' is a pointer to 'double'
	kOXTOptionAsReal = 4,

	// The 'value' is a pointer to 'OXTString'
	kOXTOptionAsString = 5,

	// The 'value' is a pointer to 'const char *'
	kOXTOptionAsCString = 6,

	/////////
    
    // SN-2014-10-29: [[ Bug 13827 ]] Update libexternalv1 to match the Unicode-strings update
    // V6-ADDITIONS-START
    kOXTOptionAsUTF8String = 7,
    kOXTOptionAsUTF8CString = 8,
    kOXTOptionAsUTF16String = 9,
    kOXTOptionAsUTF16CString = 10,
    
#ifdef __HAS_CORE_FOUNDATION__
    kOXTExternalValueOptionAsNSNumber = 17,
    kOXTExternalValueOptionAsCFNumber = 18,
    kOXTExternalValueOptionAsNSString = 19,
    kOXTExternalValueOptionAsCFString = 20,
    kOXTExternalValueOptionAsNSData = 21,
    kOXTExternalValueOptionAsCFData = 22,
    kOXTExternalValueOptionAsNSArray = 23,
    kOXTExternalValueOptionAsCFArray = 24,
    kOXTExternalValueOptionAsNSDictionary = 25,
    kOXTExternalValueOptionAsCFDictionary = 26,
#endif
    // V6-ADDITIONS-END

	// Use the numberFormat settings in the calling context.
	kOXTOptionNumberFormatDefault = 0 << 26,

	// Format the number as a decimal (%f stdio format).
	kOXTOptionNumberFormatDecimal = 1 << 26,

	// Format the number using exponential notation (%e stdio format).
	kOXTOptionNumberFormatScientific = 2 << 26,

	// Format the number using the shortest format (%g stdio format).
	kOXTOptionNumberFormatGeneral = 3 << 26,

	/////////

	// Use the convertOctals setting from the calling context.
	kOXTOptionConvertOctalsDefault = 0 << 28,

	// Convert as if convertOctals were true.
	kOXTOptionConvertOctalsTrue = 1 << 28,

	// Convert as if convertOctals were false.
	kOXTOptionConvertOctalsFalse = 2 << 28,

	//////////

	// Use the caseSensitive setting from the calling context.
	kOXTOptionCaseSensitiveDefault = 0 << 30,

	// Do the operation as if caseSensitive were true.
	kOXTOptionCaseSensitiveTrue = 1 << 30,

	// Do the operation as if caseSesntivie were false.
	kOXTOptionCaseSensitiveFalse = 2 << 30
};

// OXTDispatchType is used to determine how to dispatch a message
typedef enum OXTDispatchType
{
	// Dispatch the message as a command
	kOXTDispatchTypeCommand = 0,

	// Dispatch the message as a function
	kOXTDispatchTypeFunction = 1
} OXTDispatchType;

// OXTDispatchStatus is used to return the status of a message dispatch
typedef enum OXTDispatchStatus
{
	// The message was successfully sent and handled.
	kOXTDispatchStatusHandled = 0,

	// The message was sent, but no handler existed in the message path.
	kOXTDispatchStatusNotHandled = 1,

	// The message was sent, handled by at least one handler then passed.
	kOXTDispatchStatusPassed = 2,

	// The message was sent and handled, but an error was raised during execution.
	kOXTDispatchStatusError = 3,

	// The message was sent and handled, but 'exit to top' was performed during execution.
	kOXTDispatchStatusExit = 4
} OXTDispatchStatus;

// OXTInvokeStatus is used to return the status of a script execution
typedef enum OXTInvokeStatus
{
	// The script was successfully executed.
	kOXTInvokeStatusSuccess = 0,
	
	// A parse error occurred while compiling the script
	kOXTInvokeStatusParseError = 1,
	
	// An execution error occurred while running the script
	kOXTInvokeStatusExecutionError = 2
} OXTInvokeStatus;
	
// OXTThreadCallback is the signature of the function to be invoked when a run on main thread
// callback is requested.
typedef void (*OXTThreadCallback)(void *state);

// OXTRunOnMainThreadOptions is used to pass options to the RunOnMainThread call.
typedef uint32_t OXTRunOnMainThreadOptions;
enum
{
	// The callback will be invoked as soon as possible, and the calling thread
	// will block until it has been invoked.
	kOXTRunOnMainThreadNow = 0 << 0,

	// The callback will be added to a queue to be called at the next available
	// opportunity. The calling thread will not block in this case.
	kOXTRunOnMainThreadLater = 1 << 0
};

// OXTString is used to store a string, unlike C strings, OXTStrings can store
// NUL bytes as the length is explicitly stated.
typedef struct OXTString
{
	char *buffer;
	uint32_t length;
} OXTString;

////////////////////////////////////////////////////////////////////////////////
//
//  CONTAINER MANIPULATION FUNCTIONS
//

// Function:
//   OXTVariableCreate
// Parameters:
//   (out) r_var - OXTVariableRef *
// Errors:
//   OutOfMemory - memory ran out while trying to create the variable
// Semantics:
//   Create a new temporary variable, placing its handle in *r_var. The new
//   variable's lifetime is managed by using Retain/Release.
//
//   A variable created in this fashion can be used in exactly the same way as
//   any other variable and reports true for both IsTemporary and IsExternal.
//
//   The variable is created containing the 'undefined' value.
//
OXTError OXTVariableCreate(OXTVariableRef *r_var);

// Function:
//   OXTVariableRetain
// Parameters:
//   (in) var - OXTVariableRef
// Errors:
//   NoVariable - the 'var' parameter is nil
// Semantics:
//   Increases the retain count of the given temporary variable. For non-
//   temporary variables, it has no effect.
//
OXTError OXTVariableRetain(OXTVariableRef var);

// Function:
//   OXTVariableRelease
// Parameters:
//   (in) var - OXTVariableRef
// Error:
//   NoVariable - the 'var' parameter is nil
// Semantics:
//   Decreases the retain count of the given temporary variable. When the
//   retain count reaches zero, the variable is destroyed.
//
OXTError OXTVariableRelease(OXTVariableRef var);

// Function:
//   OXTVariableIsTransient
// Parameters:
//   (in) var - OXTVariableRef
//   (out) r_temporary - bool *
// Errors:
//   NoVariable - the 'var' parameter is nil
// Semantics:
//   Returns true if 'var' does not represent a script-accessible variable. In
//   particular, variables created with 'Create' are transient as are parameters
//   computed from non-variable expressions.
//
OXTError OXTVariableIsTransient(OXTVariableRef var, bool *r_transient);

// Function:
//   OXTVariableIsTemporary
// Parameters:
//   (in) var - OXTVariableRef
//   (out) r_external - bool *
// Errors:
//   NoVariable - the 'var' parameter is nil
// Semantics:
//   Returns 'true' if 'var' was created using Create.
//
OXTError OXTVariableIsTemporary(OXTVariableRef var, bool *r_temporary);

// Function:
//   OXTVariableIsAnArray
// Parameters:
//   (in) var - OXTVariableRef
//   (out) r_array - bool *
// Errors:
//   NoVaraible - the 'var' parameter is nil
// Semantics:
//   Returns 'true' if 'var' is an array. (Note that the empty value
//   is taken to be the zero-element array).
//
OXTError OXTVariableIsAnArray(OXTVariableRef var, bool *r_success);

// Function:
//   OXTVariableClear
// Paramaeters:
//   (in) var - OXTVariableRef
// Errors:
//   NoVariable - the 'var' parameter is nil
// Semantics:
//   Reset the variable's value to 'undefined', releasing any resources it
//   currently uses.
//
OXTError OXTVariableClear(OXTVariableRef var);

// Function:
//   OXTVariableExchange
// Parameters:
//   (in) var_a - OXTVariableRef
//   (in) var_b - OXTVariableRef
// Errors:
//   NoVariable - the 'var_a' or 'var_b' parameters are nil
// Semantics:
//   Swap the values held in the two variables. After this call, 'var_b' will
//   hold what 'var_a' held before the call, and 'var_a' will hold what 'var_a'
//   held before the call.
//
//   Note: Only the contents of the variables is affects - the temporary and/or
//     transient status of them remain unchanged.
//
OXTError OXTVariableExchange(OXTVariableRef var_a, OXTVariableRef var_b);

////////////////////////////////////////////////////////////////////////////////
//
//  CONTENTS MANIPULATION FUNCTIONS
//

// The following functions all allow access and manipulation of a variable's
// contents using a number of native types, and with full consideration to the
// numberFormat, convertOctals and caseSensitive Revolution context properties.
//
// Each of the functions take a pair of parameters: a variable handle (var) and
// a pointer to a native type variable, the particular type being determined by
// the options parameter.
//
// The native type options currently known are Boolean, Integer, Cardinal, Real,
// String and CString. These correspond to the native types 'bool', 'int32_t',
// 'uint32_t', 'double', 'OXTString' and 'char *'. In all of these cases, the
// 'value' parameter must be a pointer to a native variable holding the
// appropriate type - even for CString's:
//
//   const char *t_my_cstring = "Hello World!";
//   // The following call is the correct usage...
//   OXTVariableStore(var, kOXTValueOptionAsCString, (void *)&t_my_cstring);
//   // The following call is incorrect and will likely crash-and-burn...
//   OXTVariableStore(var, kOXTValueOptionAsCString, (void *)t_my_cstring);
//
// Additionally, these functions can all take a value of type OXTVariableRef and
// in this case, no indirection is necessary:
//
//   OXTVariableRef t_my_temp_var;
//   OXTVariableCreate(&t_my_temp_var);
//   // The following call is the correct usage...
//   OXTVariableFetch(var, kOXTValueOptionAsVariable, t_my_temp);
//   // The following call is incorrect and will do bad things...
//   OXTVariableStore(var, kOXTValueOptionAsVariable, (void *)&t_my_temp);
//
// [ The apparant discrepancy here vanishes when one considers these functions as
// requiring an 'l-value' ]
//
// When converting a number to a string, the 'numberFormat' comes into play. This
// option determines how the numeric string is formatted:
//   - kOXTValueOptionDefaultNumberFormat uses 'the numberFormat' setting in the
//     current context.
//   - kOXTValueOptionDecimalNumberFormat converts a number to a decimal string
//     without rounding: dddddddd.dddddddddddd
//   - kOXTValueOptionScientificNumberFormat converts a number to a decimal string
//     with normalized exponent: d.ddddddddddde+/-ddddd
//   - kOXTValueOptionCompactNumberFormat converts the number using either Decimal
//     or Scientific form, whichever is shorter.

// Function:
//   OXTVariableStore
// Parameters:
//   (in) var - OXTVariableRef
//   (in) options - OXTValueOptions
//   (inout) value - (see above)
// Errors:
//   OutOfMemory - memory ran out while trying to complete the operation
//   NoVariable - the 'var' parameter was nil
//   NoValue - the 'value' parameter was nil
//   InvalidValueType - an unknown value type was passed in 'options'
// Semantics:
//   Store the given (native) type in the destination variable.
//
//   This call will automatically map the native types to the types that the
//   engine understands:
//     - boolean values get converted to the strings 'true' or 'false'
//     - integer and cardinal values get promoted to double
//
OXTError OXTVariableStore(OXTVariableRef var, OXTValueOptions options, void *value);

// Function:
//   OXTVariableFetch
// Parameters:
//   (in) var - OXTVariableRef
//   (in) options - OXTValueOptions
//   (inout) value - (see above)
// Errors:
//   OutOfMemory - memory ran out while trying to complete the operation
//   NoVariable - the 'var' parameter was nil
//   NoValue - the 'value' parameter was nil
//   InvalidValueType - an unknown value type was passed in 'options'
//   NotABoolean - a boolean value was requested, but the variable's contents
//     cannot be converted to a bool.
//   NotANumber - a numeric value was requeted, but the variable's contents
//     cannot be converted to a number.
//   NotAnInteger - the numeric value of the variable has a fractional part.
//   NotAString - a string value was requested, but the variable's contents
//     cannot be converted to a string (i.e. it is undefined or an array).
//   NotACString - the string value of the variable contains NUL bytes and
//    so cannot be accessed as a C string.
//   NumberOverflow - a numeric value was requested, but the result will not
//     fit in the requested native type.
//   InvalidConvertOctalsOption - an unrecognized value for convertOctals option
//     was supplied.
//   InvalidCaseSensitiveOption - an unrecognized value for the caseSensitive
//     option was supplied.
// Semantics:
//   Fetch the contents of 'var' as the given (native) type.
//
//   When requesting a 'Boolean' type, the contents of the var must be either
//   the 'true' or 'false' strings. The comparison needed to determine this is
//   *not* affected by the caseSensitive option.
//
//   When requesting a numeric type, the contents of the var must be either a
//   number or a numeric string. By default a numeric string is one of:
//     - an integer
//     - a hexademical integer (has prefix '0x')
//     - a decimal with optional exponent
//   If the 'convertOctals' option is set, then an octal integer will also be
//   recognized (has prefix '0'). If an integral type is requested and the
//   (converted) number has a fractional part, an error is returned.
//
//   When requesting a cstring or string, the contents of the var must not
//   be an array nor undefined. Additionally, in the case of a CString, the
//   string value of the variable must not contain any NUL bytes. If the
//   contents of the variable is numeric, a conversion to a string will be
//   performed as per the 'numberFormat' option.
//
//   In the case of string and cstring, ownership of the underlying buffers
//   remains with the engine and their contents must not be modified. The
//   buffers will remain valid until the current external handler returns, or
//   the var is next accessed.
//
OXTError OXTVariableFetch(OXTVariableRef var, OXTValueOptions options, void *value);

OXTError OXTVariableAppend(OXTVariableRef var, OXTValueOptions options, void *value);

//////////

OXTError OXTVariableCountKeys(OXTVariableRef var, uint32_t *r_count);
OXTError OXTVariableRemoveKey(OXTVariableRef var, OXTValueOptions key_type, void *key);
OXTError OXTVariableLookupKey(OXTVariableRef var, OXTValueOptions key_type, void *key, bool ensure, OXTVariableRef* r_value);

OXTError OXTVariableIterateKeys(OXTVariableRef var, OXTVariableIteratorRef *iterator, OXTValueOptions options, void *key, OXTVariableRef* r_value);

////////////////////////////////////////////////////////////////////////////////

OXTError OXTContextMe(OXTObjectRef *r_me);
OXTError OXTContextTarget(OXTObjectRef *r_target);
OXTError OXTContextResult(OXTVariableRef *r_result);
OXTError OXTContextIt(OXTVariableRef *r_it);

OXTError OXTContextCaseSensitive(bool *r_is_case_sensitive);
OXTError OXTContextConvertOctals(bool *r_should_convert_octals);

OXTError OXTContextItemDelimiter(uint32_t *r_delimiter);
OXTError OXTContextLineDelimiter(uint32_t *r_delimiter);
OXTError OXTContextRowDelimiter(uint32_t *r_delimiter);
OXTError OXTContextColumnDelimiter(uint32_t *r_delimiter);

OXTError OXTContextDefaultStack(OXTObjectRef *r_default_stack);
OXTError OXTContextDefaultCard(OXTObjectRef *r_default_card);	
	
////////////////////////////////////////////////////////////////////////////////

OXTError OXTRunOnMainThread(OXTThreadCallback callback, void *state, OXTRunOnMainThreadOptions options);

////////////////////////////////////////////////////////////////////////////////
	
// MM-2014-03-18: [[ iOS 7.1 Support ]] Added new WaitRun and WaitBreak functions required by reviphone external for iOS 7.1 support.
OXTError OXTWaitRun(void);
OXTError OXTWaitBreak(void);
	
////////////////////////////////////////////////////////////////////////////////

OXTError OXTObjectResolve(const char *chunk, OXTObjectRef *r_object);
OXTError OXTObjectExists(OXTObjectRef object, bool *r_exists);
OXTError OXTObjectRetain(OXTObjectRef object);
OXTError OXTObjectRelease(OXTObjectRef object);
OXTError OXTObjectDispatch(OXTObjectRef object, OXTDispatchType type, const char *message, OXTVariableRef *argv, uint32_t argc, OXTDispatchStatus *r_status);

//OXTError OXTObjectExecute(OXTObjectRef object, const char *script, OXTVariableRef result, OXTInvokeStatus *r_status);
//OXTError OXTObjectEvaluate(OXTObjectRef object, const char *expr, OXTVariableRef result, OXTInvokeStatus *r_status);	
	
////////////////////////////////////////////////////////////////////////////////

const char *OXTErrorToString(OXTError t_error);

////////////////////////////////////////////////////////////////////////////////

#if !defined(__cplusplus)

#define OXT_EXTERNAL_NAME(m_name) \
	const char *kOXTExternalName = m_name;

#define OXT_EXTERNAL_STARTUP(m_startup) \
	bool (*kOXTExternalStartup)(void) = m_startup;

#define OXT_EXTERNAL_SHUTDOWN(m_shutdown) \
	void (*kOXTExternalShutdown)(void) = m_shutdown;

#define OXT_EXTERNAL_HANDLERS_BEGIN \
	struct { uint32_t t; const char *n; bool (*f)(OXTVariableRef *, uint32_t, OXTVariableRef); } kOXTExternalHandlers[] = { \

#define OXT_EXTERNAL_COMMAND(m_name, m_function) \
	{ 1, m_name, m_function },

#define OXT_EXTERNAL_FUNCTION(m_name, m_function) \
	{ 2, m_name, m_function },

#define OXT_EXTERNAL_HANDLERS_END \
	{ 0, nil, nil } };

#elif !defined(__EXCEPTIONS)

#define OXT_EXTERNAL_NAME(m_name) \
	extern "C" { const char *kOXTExternalName = m_name; }

#define OXT_EXTERNAL_STARTUP(m_startup) \
	extern "C" { bool (*kOXTExternalStartup)(void) = m_startup; }

#define OXT_EXTERNAL_SHUTDOWN(m_shutdown) \
	extern "C" { void (*kOXTExternalShutdown)(void) = m_shutdown; }

#define OXT_EXTERNAL_HANDLERS_BEGIN \
	extern "C" { struct { uint32_t t; const char *n; bool (*f)(OXTVariableRef *, uint32_t, OXTVariableRef); } kOXTExternalHandlers[] = { \

#define OXT_EXTERNAL_COMMAND(m_name, m_function) \
	{ 1, m_name, m_function },

#define OXT_EXTERNAL_FUNCTION(m_name, m_function) \
	{ 2, m_name, m_function },

#define OXT_EXTERNAL_HANDLERS_END \
	{ 0, nil, nil } }; }

#endif

////////////////////////////////////////////////////////////////////////////////

#ifdef __cplusplus
}
#endif

////////////////////////////////////////////////////////////////////////////////

#if defined(__cplusplus) && defined(__EXCEPTIONS)

#include <exception>

class OXTException: public std::exception
{
public:
	OXTException(const char *p_why)
	{
		m_why = p_why;
	}
	
	virtual const char *what(void) const throw()
	{
		return m_why;
	}
	
private:
	const char *m_why;
};

template<class T> class OXTVariableIterator;

class OXTVariable
{
public:
	OXTVariable(void);
	OXTVariable(const OXTVariable& other);
	~OXTVariable(void);

	bool operator ! (void) const;

	OXTVariable& operator = (const OXTVariable& other);

	operator OXTVariableRef (void) const;

	//////////

	void Make(void);

	//////////

	bool IsTemporary(void) const;
	bool IsTransient(void) const;

	//////////

	bool IsAnArray(void) const;

	//////////

	void Clear(void);

	void Exchange(const OXTVariable& other);
	void Fetch(const OXTVariable& other);
	void Store(const OXTVariable& other);
	void Append(const OXTVariable& other);

	/////////

	const char *FetchAsCString(void);
	OXTString FetchAsString(void);
	int32_t FetchAsInteger(void);
	double FetchAsReal(void);
	bool FetchAsBoolean(void);

	bool TryFetch(const char*& r_cstring);
	bool TryFetch(OXTString& r_string);
	bool TryFetch(const void*& r_buffer, uint32_t& r_length);
	bool TryFetch(int32_t& r_integer);
	bool TryFetch(double& r_real);
	bool TryFetch(bool& r_boolean);

	void Fetch(const char*& r_cstring);
	void Fetch(OXTString& r_string);
	void Fetch(const void*& r_buffer, uint32_t& r_length);
	void Fetch(int32_t& r_integer);
	void Fetch(double& r_real);
	void Fetch(bool& r_boolean);

	/////////

	void Store(const char *cstring);
	void Store(const OXTString& string);
	void Store(const void *buffer, uint32_t length);
	void Store(int32_t integer);
	void Store(double number);
	void Store(bool boolean);

	/////////

	void Append(const char *cstring);
	void Append(const OXTString& string);
	void Append(const void *buffer, uint32_t length);
	void Append(int32_t integer);
	void Append(double number);
	void Append(bool boolean);

	/////////

	uint32_t CountKeys(void);

	void RemoveKey(const char *cstring);
	void RemoveKey(const OXTString& string);

	OXTVariable LookupKey(const char *cstring);
	OXTVariable LookupKey(const OXTString& string);

	OXTVariable EnsureKey(const char *cstring);
	OXTVariable EnsureKey(const OXTString& string);

	static void Throw(OXTError t_error);

private:
	OXTVariable(OXTVariableRef p_ref);
	void Take(OXTVariableRef p_ref);

	OXTVariableRef m_ref;

	template<class T> friend class OXTVariableIterator;
};

template<>
class OXTVariableIterator<const char *>
{
public:
	OXTVariableIterator(const OXTVariable& var);
	~OXTVariableIterator(void);

	bool Next(void);

	const char *Key(void);

	OXTVariable& Value(void);

private:
	OXTVariableRef m_var_ref;
	OXTVariableIteratorRef m_iterator_ref;
	const char *m_key;
	OXTVariable m_value;
};

////////////////////////////////////////////////////////////////////////////////

inline OXTVariable::OXTVariable(void)
	: m_ref(0)
{
}

inline OXTVariable::OXTVariable(OXTVariableRef p_ref)
	: m_ref(p_ref)
{
}

inline OXTVariable::OXTVariable(const OXTVariable& other)
	: m_ref(0)
{
	if (other . m_ref != 0)
	{
		OXTError t_error;
		t_error = OXTVariableRetain(other . m_ref);
		if (t_error != kOXTErrorNone)
			Throw(t_error);

		m_ref = other . m_ref;
	}
}

inline OXTVariable::~OXTVariable(void)
{
	if (m_ref != 0)
		OXTVariableRelease(m_ref);
}

inline bool OXTVariable::operator ! (void) const
{
	return m_ref == 0;
}

inline OXTVariable& OXTVariable::operator = (const OXTVariable& p_other)
{
	if (m_ref != 0)
	{
		OXTError t_error;
		t_error = OXTVariableRelease(p_other . m_ref);
		if (t_error != kOXTErrorNone)
			Throw(t_error);
		m_ref = 0;
	}

	if (p_other . m_ref != 0)
	{
		OXTError t_error;
		t_error = OXTVariableRetain(p_other . m_ref);
		if (t_error != kOXTErrorNone)
			Throw(t_error);
		m_ref = p_other . m_ref;
	}

	return *this;
}

/////////

inline OXTVariable::operator OXTVariableRef (void) const
{
	return m_ref;
}

inline void OXTVariable::Take(OXTVariableRef p_ref)
{
	if (m_ref != 0)
		OXTVariableRelease(m_ref);
	m_ref = p_ref;
}

/////////

inline void OXTVariable::Make(void)
{
	if (m_ref != 0)
		Throw(kOXTErrorVariableAlreadyBound);

	OXTVariableRef t_new_var;
	OXTError t_error;
	t_error = OXTVariableCreate(&t_new_var);
	if (t_error != kOXTErrorNone)
		Throw(t_error);

	m_ref = t_new_var;
}

inline bool OXTVariable::IsTemporary(void) const
{
	OXTError t_error;
	bool t_result;
	t_error = OXTVariableIsTemporary(m_ref, &t_result);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_result;
}

inline bool OXTVariable::IsTransient(void) const
{
	OXTError t_error;
	bool t_result;
	t_error = OXTVariableIsTransient(m_ref, &t_result);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_result;
}

/////////

inline bool OXTVariable::IsAnArray(void) const
{
	OXTError t_error;
	bool t_result;
	t_error = OXTVariableIsAnArray(m_ref, &t_result);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_result;
}

/////////

inline void OXTVariable::Clear(void)
{
	OXTError t_error;
	t_error = OXTVariableClear(m_ref);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Exchange(const OXTVariable& other)
{
	OXTError t_error;
	t_error = OXTVariableExchange(m_ref, other . m_ref);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Store(const OXTVariable& other)
{
	OXTError t_error;
	t_error = OXTVariableStore(m_ref, kOXTOptionAsVariable, other . m_ref);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Fetch(const OXTVariable& other)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsVariable, other . m_ref);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Append(const OXTVariable& other)
{
	OXTError t_error;
	t_error = OXTVariableAppend(m_ref, kOXTOptionAsVariable, other . m_ref);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

/////////

inline void OXTVariable::Store(const char *p_value)
{
	OXTError t_error;
	t_error = OXTVariableStore(m_ref, kOXTOptionAsCString, &p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Store(const OXTString& p_value)
{
	OXTError t_error;
	t_error = OXTVariableStore(m_ref, kOXTOptionAsString, (void *)&p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Store(const void *p_buffer, uint32_t p_length)
{
	OXTString t_value;
	t_value . buffer = (char *)p_buffer;
	t_value . length = p_length;

	OXTError t_error;
	t_error = OXTVariableStore(m_ref, kOXTOptionAsString, &t_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Store(int32_t p_value)
{
	OXTError t_error;
	t_error = OXTVariableStore(m_ref, kOXTOptionAsInteger, &p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Store(double p_value)
{
	OXTError t_error;
	t_error = OXTVariableStore(m_ref, kOXTOptionAsReal, &p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Store(bool p_value)
{
	OXTError t_error;
	t_error = OXTVariableStore(m_ref, kOXTOptionAsBoolean, &p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

/////////

inline const char *OXTVariable::FetchAsCString(void)
{
	OXTError t_error;
	const char *t_result;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsCString, &t_result);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_result;
}

inline OXTString OXTVariable::FetchAsString(void)
{
	OXTError t_error;
	OXTString t_result;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsString, &t_result);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_result;
}

inline int32_t OXTVariable::FetchAsInteger(void)
{
	OXTError t_error;
	int32_t t_result;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsInteger, &t_result);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_result;
}

inline double OXTVariable::FetchAsReal(void)
{
	OXTError t_error;
	int32_t t_result;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsReal, &t_result);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_result;
}

inline bool OXTVariable::FetchAsBoolean(void)
{
	OXTError t_error;
	bool t_result;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsBoolean, &t_result);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_result;
}

/////////

inline bool OXTVariable::TryFetch(const char*& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsCString, &r_value);
	if (t_error == kOXTErrorNone)
		return true;
	if (t_error == kOXTErrorNotAString || t_error == kOXTErrorNotACString)
		return false;
	Throw(t_error);
	return false;
}

inline bool OXTVariable::TryFetch(OXTString& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsString, &r_value);
	if (t_error == kOXTErrorNone)
		return true;
	if (t_error == kOXTErrorNotAString)
		return false;
	Throw(t_error);
	return false;
}

inline bool OXTVariable::TryFetch(const void *&r_buffer, uint32_t& r_length)
{
	OXTString t_value;
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsString, &t_value);
	if (t_error == kOXTErrorNone)
	{
		r_buffer = (const void *)t_value . buffer;
		r_length = t_value . length;
		return true;
	}
	if (t_error == kOXTErrorNotAString)
		return false;
	Throw(t_error);
	return false;
}

inline bool OXTVariable::TryFetch(int32_t& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsInteger, &r_value);
	if (t_error == kOXTErrorNone)
		return true;
	if (t_error == kOXTErrorNotANumber || t_error == kOXTErrorNotAnInteger)
		return false;
	Throw(t_error);
	return false;
}

inline bool OXTVariable::TryFetch(double& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsReal, &r_value);
	if (t_error == kOXTErrorNone)
		return true;
	if (t_error == kOXTErrorNotANumber)
		return false;
	Throw(t_error);
	return false;
}

inline bool OXTVariable::TryFetch(bool& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsBoolean, &r_value);
	if (t_error == kOXTErrorNone)
		return true;
	if (t_error == kOXTErrorNotABoolean)
		return false;
	Throw(t_error);
	return false;
}

/////////

inline void OXTVariable::Fetch(const char*& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsCString, &r_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Fetch(OXTString& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsCString, &r_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Fetch(const void *& r_buffer, uint32_t& r_length)
{
	OXTString t_value;
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsString, &t_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);

	r_buffer = t_value . buffer;
	r_length = t_value . length;
}

inline void OXTVariable::Fetch(int32_t& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsInteger, &r_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Fetch(double& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsReal, &r_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Fetch(bool& r_value)
{
	OXTError t_error;
	t_error = OXTVariableFetch(m_ref, kOXTOptionAsBoolean, &r_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

/////////

inline void OXTVariable::Append(const char *p_value)
{
	OXTError t_error;
	t_error = OXTVariableAppend(m_ref, kOXTOptionAsCString, &p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Append(const OXTString& p_value)
{
	OXTError t_error;
	t_error = OXTVariableAppend(m_ref, kOXTOptionAsString, (void *)&p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Append(const void *p_buffer, uint32_t p_length)
{
	OXTString t_value;
	t_value . buffer = (char *)p_buffer;
	t_value . length = p_length;

	OXTError t_error;
	t_error = OXTVariableAppend(m_ref, kOXTOptionAsString, &t_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Append(int32_t p_value)
{
	OXTError t_error;
	t_error = OXTVariableAppend(m_ref, kOXTOptionAsInteger, &p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Append(double p_value)
{
	OXTError t_error;
	t_error = OXTVariableAppend(m_ref, kOXTOptionAsReal, &p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::Append(bool p_value)
{
	OXTError t_error;
	t_error = OXTVariableAppend(m_ref, kOXTOptionAsBoolean, &p_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

/////////

inline uint32_t OXTVariable::CountKeys(void)
{
	uint32_t t_count;
	OXTError t_error;
	t_error = OXTVariableCountKeys(m_ref, &t_count);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return t_count;
}

inline void OXTVariable::RemoveKey(const char *p_key)
{
	OXTError t_error;
	t_error = OXTVariableRemoveKey(m_ref, kOXTOptionAsCString, &p_key);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline void OXTVariable::RemoveKey(const OXTString& p_key)
{
	OXTError t_error;
	t_error = OXTVariableRemoveKey(m_ref, kOXTOptionAsString, (void *)&p_key);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
}

inline OXTVariable OXTVariable::LookupKey(const char *p_key)
{
	OXTVariableRef t_value;
	OXTError t_error;
	t_error = OXTVariableLookupKey(m_ref, kOXTOptionAsCString, &p_key, false, &t_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	if (t_value == 0)
		return OXTVariable();
	return OXTVariable(t_value);
}

inline OXTVariable OXTVariable::LookupKey(const OXTString& p_key)
{
	OXTVariableRef t_value;
	OXTError t_error;
	t_error = OXTVariableLookupKey(m_ref, kOXTOptionAsString, (void *)&p_key, false, &t_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	if (t_value == 0)
		return OXTVariable();
	return OXTVariable(t_value);
}

inline OXTVariable OXTVariable::EnsureKey(const char *p_key)
{
	OXTVariableRef t_value;
	OXTError t_error;
	t_error = OXTVariableLookupKey(m_ref, kOXTOptionAsCString, &p_key, true, &t_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return OXTVariable(t_value);
}

inline OXTVariable OXTVariable::EnsureKey(const OXTString& p_key)
{
	OXTVariableRef t_value;
	OXTError t_error;
	t_error = OXTVariableLookupKey(m_ref, kOXTOptionAsString, (void *)&p_key, true, &t_value);
	if (t_error != kOXTErrorNone)
		Throw(t_error);
	return OXTVariable(t_value);
}

/////////

inline void OXTVariable::Throw(OXTError p_error)
{
	throw OXTException(OXTErrorToString(p_error));
}

////////////////////////////////////////////////////////////////////////////////

inline OXTVariableIterator<const char *>::OXTVariableIterator(const OXTVariable& p_var)
{
	m_var_ref = p_var;
	m_iterator_ref = 0;
	m_key = 0;
}

inline OXTVariableIterator<const char *>::~OXTVariableIterator(void)
{
	if (m_iterator_ref != 0)
		OXTVariableIterateKeys(m_var_ref, &m_iterator_ref, 0, 0, 0);
}

inline bool OXTVariableIterator<const char *>::Next(void)
{
	OXTError t_error;
	OXTVariableRef t_value;
	t_error = OXTVariableIterateKeys(m_var_ref, &m_iterator_ref, kOXTOptionAsCString, &m_key, &t_value);
	if (t_error != kOXTErrorNone)
		OXTVariable::Throw(t_error);
	if (m_iterator_ref != 0)
	{
		m_value . Take(t_value);
		return true;
	}
	return false;
}

inline const char *OXTVariableIterator<const char *>::Key(void)
{
	return m_key;
}

inline OXTVariable& OXTVariableIterator<const char *>::Value(void)
{
	return m_value;
}

////////////////////////////////////////////////////////////////////////////////

typedef bool (*OXTExternalStartupProc)(void);
typedef void (*OXTExternalShutdownProc)(void);
typedef bool (*OXTExternalHandlerProc)(OXTVariableRef *argv, uint32_t argc, OXTVariableRef result);

template<OXTExternalStartupProc u_startup> bool OXTExternalStartupWrapper(void)
{
	try
	{
		if (!u_startup())
			return false;
	}
	catch(...)
	{
		return false;
	}

	return true;
}

template<OXTExternalShutdownProc u_shutdown> void OXTExternalShutdownWrapper(void)
{
	try
	{
		u_shutdown();
	}
	catch(...)
	{
	}
}

template<OXTExternalHandlerProc u_handler> bool OXTExternalHandlerWrapper(OXTVariableRef *argv, uint32_t argc, OXTVariableRef result)
{
	try
	{
		if (!((bool(*)(OXTVariableRef*,int32_t,OXTVariableRef))u_handler)(argv, argc, result))
			return false;
	}
	catch(std::exception& t_exception)
	{
		const char *t_reason;
		t_reason = t_exception . what();
		OXTVariableStore(result, kOXTOptionAsCString, &t_reason);
		return false;
	}
	catch(...)
	{
		const char *t_reason;
		t_reason = "unknown C++ exception";
		OXTVariableStore(result, kOXTOptionAsCString, &t_reason);
		return false;
	}

	return true;
}

#define OXT_EXTERNAL_NAME(m_name) \
	extern "C" { const char *kOXTExternalName = m_name; }

#define OXT_EXTERNAL_STARTUP(m_startup) \
	extern "C" { bool (*kOXTExternalStartup)(void) = OXTExternalStartupWrapper<m_startup>; }

#define OXT_EXTERNAL_SHUTDOWN(m_shutdown) \
	extern "C" { void (*kOXTExternalShutdown)(void) = OXTExternalShutdownWrapper<m_shutdown>; }

#define OXT_EXTERNAL_HANDLERS_BEGIN \
	extern "C" { struct { uint32_t t; const char *n; bool (*f)(OXTVariableRef *, uint32_t, OXTVariableRef); } kOXTExternalHandlers[] = { \

#define OXT_EXTERNAL_COMMAND(m_name, m_function) \
	{ 1, m_name, OXTExternalHandlerWrapper<m_function> },

#define OXT_EXTERNAL_FUNCTION(m_name, m_function) \
	{ 2, m_name, OXTExternalHandlerWrapper<m_function> },

#define OXT_EXTERNAL_COMMAND_C(m_name, m_function) \
	{ 1, m_name, m_function },

#define OXT_EXTERNAL_FUNCTION_C(m_name, m_function) \
	{ 2, m_name, m_function },

#define OXT_EXTERNAL_HANDLERS_END \
	{ 0, nil, nil } }; }

#endif

////////////////////////////////////////////////////////////////////////////////

#endif
