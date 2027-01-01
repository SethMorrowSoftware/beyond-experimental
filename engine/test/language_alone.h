// OXT-Beyond: script_language.h for the program that has the script language and nothing else
// of the engine (engine/kernel-language.gyp). It has the same names, so that a test does
// not see which of the two it is in.
//
// The commands of a script are the engine's, bar "get", "return" and the loops and such. So this
// has two of its own, "put" and "add", which do no more than a test needs.

#ifndef __OXT_TEST_LANGUAGE_ALONE__
#define __OXT_TEST_LANGUAGE_ALONE__

#include "actions.h"
#include "callstack.h"
#include "clipboard-keys.h"
#include "date.h"
#include "exec-context.h"
#include "handler.h"
#include "hndlrlst.h"
#include "oxterror.h"
#include "oxtstring.h"
#include "newobj.h"
#include "param.h"
#include "scriptcalls.h"
#include "scriptcontexts.h"
#include "scriptdebugger.h"
#include "scriptflow.h"
#include "scriptobject.h"
#include "scriptpt.h"
#include "scriptresult.h"
#include "statemnt.h"
#include "variable.h"

// (oxtstring.cpp has these; globals.h, which says so, is the whole engine's)
void X_initialize_names(void);
void OXTU_finalize_names(void);

// To the language an object is only whose script it is. Here that is all there is of one. (So this
// is no header for a file that includes the engine's object.h)
class OXTObject
{
};

class TestScript : public OXTObject
{
public:
	bool compile(OXTStringRef p_script)
	{
		return m_handlers.parse(this, p_script) == PS_NORMAL;
	}

	bool compile(const char *p_script)
	{
		return compile(OXTSTR(p_script));
	}

	OXTHandlerlist *gethandlers()
	{
		return &m_handlers;
	}

private:
	OXTHandlerlist m_handlers;
};

class TestSyntax : public OXTSyntaxFactory
{
	// put (what) into, after or before (a variable), and add (what) to (a variable)
	class Store : public OXTStatement
	{
	public:
		Store(bool p_adds)
			: m_adds(p_adds)
		{
		}

		~Store() override
		{
			delete m_what;
			delete m_where;
		}

		Parse_stat parse(OXTScriptPoint& sp) override
		{
			initpoint(sp);
			if (sp.parseexp(False, True, &m_what) != PS_NORMAL)
			{
				sp.adderror(m_adds ? PE_ADD_BADEXP : PE_PUT_BADEXP);
				return PS_ERROR;
			}
			Symbol_type t_type;
			const LT *t_word;
			if (sp.next(t_type) != PS_NORMAL || sp.lookup(SP_FACTOR, t_word) != PS_NORMAL ||
				t_word->type != (m_adds ? TT_TO : TT_PREP))
			{
				sp.adderror(m_adds ? PE_ADD_NOTO : PE_PUT_BADPREP);
				return PS_ERROR;
			}
			m_how = m_adds || t_word->which == PT_INTO ? kOXTVariableSetInto :
				t_word->which == PT_AFTER ? kOXTVariableSetAfter : kOXTVariableSetBefore;
			if (sp.next(t_type) != PS_NORMAL || t_type != ST_ID || sp.findvar(sp.gettoken_nameref(), &m_where) != PS_NORMAL)
			{
				sp.adderror(m_adds ? PE_ADD_BADDEST : PE_PUT_BADCHUNK);
				return PS_ERROR;
			}
			return m_where->parsearray(sp);
		}

		void exec_ctxt(OXTExecContext& ctxt) override
		{
			OXTExecValue t_value;
			if (!ctxt.EvaluateExpression(m_what, m_adds ? EE_ADD_BADSOURCE : EE_PUT_BADEXP, t_value))
				return;
			if (m_adds)
			{
				double t_more, t_so_far;
				OXTExecTypeConvertAndReleaseAlways(ctxt, t_value.type, &t_value, kOXTExecValueTypeDouble, &t_more);
				if (ctxt.HasError() || !ctxt.EvalExprAsDouble(m_where, EE_ADD_BADDEST, t_so_far))
					return;
				t_value.type = kOXTExecValueTypeDouble;
				t_value.double_value = t_so_far + t_more;
			}
			m_where->give_value(ctxt, t_value, m_how);
		}

	private:
		bool m_adds;
		OXTVariableSettingStyle m_how = kOXTVariableSetInto;
		OXTExpression *m_what = nullptr;
		OXTVarref *m_where = nullptr;
	};

public:
	OXTStatement *NewStatement(int2 p_which) override
	{
		return p_which == S_PUT || p_which == S_ADD ? new Store(p_which == S_ADD) : new OXTStatement;
	}

	OXTExpression *NewFunction(int2) override
	{
		return nullptr;
	}

	OXTExpression *NewOperator(int2) override
	{
		return new OXTExpression;
	}

	// (Whoever reads one of these gets an error)
	OXTExpression *NewChunk() override
	{
		return new OXTExpression;
	}

	OXTExpression *NewProperty() override
	{
		return new OXTExpression;
	}
};

// Runs the handlers of the same script, and knows of no other
class TestCalls
{
public:
	static void resolve(OXTExecContext& ctxt, OXTNameRef p_name, bool p_is_function, OXTHandler*& r_handler)
	{
		if (static_cast<TestScript *>(ctxt.GetObject())->gethandlers()->findhandler(
				p_is_function ? HT_FUNCTION : HT_MESSAGE, p_name, r_handler) != ES_NORMAL)
			r_handler = nullptr;
	}

	static void call(OXTExecContext& ctxt, OXTHandler *p_handler, OXTParameter *p_parameters, OXTNameRef p_name, uint2 p_line, uint2 p_column, bool, bool p_is_function)
	{
		if (OXTScriptsAreStoppedByUser())
		{
			ctxt.LegacyThrow(EE_HANDLER_ABORT);
			return;
		}
		if (p_is_function)
			OXTExitToTop::SetAsked(false);

		Exec_stat t_stat = ES_NOT_HANDLED;
		OXTScriptCaller t_caller(ctxt);
		OXTScriptContextsEntry t_entry(ctxt, p_line, p_column);
		if (p_handler != nullptr)
		{
			if (OXTHandlersAreTooDeep((char *)&t_stat))
			{
				OXTeerror->add(EE_RECURSION_LIMIT, 0, 0);
				t_stat = ES_ERROR;
			}
			else
			{
				TestScript *t_script = static_cast<TestScript *>(ctxt.GetObject());
				OXTExecContext t_inner(t_script, t_script->gethandlers(), p_handler);
				t_stat = p_handler->exec(t_inner, p_parameters);
			}
		}
		if (t_stat == ES_NORMAL || t_stat == ES_EXIT_HANDLER)
		{
			ctxt.SetExecStat(ES_NORMAL);
			return;
		}
		OXTeerror->add(p_is_function ? EE_FUNCTION_BADFUNCTION : EE_STATEMENT_BADCOMMAND, p_line, p_column, p_name);
		ctxt.SetExecStat(ES_ERROR);
	}
};

// The rest of the engine, as script_language.h asks for it
struct TestEngine
{
	// What scripts can say here, and who runs what they call
	static OXTSyntaxFactory *syntax(void)
	{
		static TestSyntax s_syntax;
		return &s_syntax;
	}

	static void connect(void)
	{
		static const OXTScriptCallHost s_calls = { TestCalls::resolve, TestCalls::call };
		OXTSyntaxSetFactory(syntax());
		OXTScriptCallSetHost(&s_calls);
		OXTScriptObjectSetHost(nullptr);
		OXTScriptDebuggerSetHost(nullptr);
		OXTClipboardKeysSetHost(nullptr);
		OXTActionsSetHost(nullptr);
	}

	void open(void)
	{
		connect();
	}

	void open_objects(void)
	{
	}

	void close_objects(void)
	{
	}

	void close(void)
	{
	}
};

#endif
