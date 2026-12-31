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

#include "handler.h"
#include "param.h"
#include "oxterror.h"
#include "object.h"
#include "globals.h"
#include "hooks.h"

#include "scriptcontexts.h"
#include "scriptflow.h"

#include "language-host.h"
#include "messagepath.h"
#include "uncaughterror.h"

#include "scriptcalls.h"

////////////////////////////////////////////////////////////////////////////////

static void resolve_command_or_function(OXTExecContext& ctxt, OXTNameRef p_name, bool is_function, OXTHandler*& r_handler)
{
    // MW-2008-01-28: [[ Inherited parentScripts ]]
    // If we are in parentScript context, then the object we search for
    // private handlers in is the parentScript's object, rather than the
    // ep's.
    OXTObject *t_object;
    if (ctxt . GetParentScript() == NULL)
        t_object = ctxt . GetObject();
    else
        t_object = ctxt . GetParentScriptObject();
    
    // MW-2008-10-28: [[ ParentScripts ]] Private handlers are resolved
    //   relative to the object containing the handler we are executing.
    OXTHandler *t_resolved_handler;
    t_resolved_handler = t_object -> findhandler(is_function ? HT_FUNCTION : HT_MESSAGE, p_name);
    if (t_resolved_handler == NULL ||
        !t_resolved_handler -> isprivate())
    {
        t_resolved_handler = nullptr;
    }
    r_handler = t_resolved_handler;
}

////////////////////////////////////////////////////////////////////////////////

// OXT-Beyond: the messages HyperCard sent that did nothing when they came
//   to the end of its message path, HyperCard itself: a script could call
//   one, or send it, whether or not a handler took it ("send mouseUp to bg
//   btn 3", "openCard" to run the card's openCard again, "send idle to me").
//   The messages whose end HyperCard acted on (tabKey, returnKey, arrowKey,
//   doMenu, help...) are not here
static bool OXTKeywordsIsHyperCardMessage(OXTNameRef p_name)
{
	static const char * const s_messages[] =
	{
		"closeBackground", "closeCard", "closeField", "closePalette",
		"closePicture", "closeStack", "deleteBackground", "deleteButton",
		"deleteCard", "deleteField", "deleteStack", "exitField", "idle",
		"mouseDown", "mouseEnter", "mouseLeave", "mouseStillDown", "mouseUp",
		"mouseWithin", "moveWindow", "newBackground", "newButton", "newCard",
		"newField", "newStack", "openBackground", "openCard", "openField",
		"openPalette", "openPicture", "openStack", "resume", "resumeStack",
		"sizeWindow", "startUp", "suspend", "suspendStack",
	};
	for (uindex_t i = 0; i < sizeof(s_messages) / sizeof(s_messages[0]); i++)
		if (OXTStringIsEqualToCString(OXTNameGetString(p_name), s_messages[i], kOXTCompareCaseless))
			return true;
	return false;
}

static void exec_command_or_function(OXTExecContext& ctxt, OXTHandler *handler, OXTParameter *params, OXTNameRef name, uint2 line, uint2 pos, bool global_handler, bool is_function)
{
	if (OXTScriptsAreStoppedByUser())
	{
		ctxt . LegacyThrow(EE_HANDLER_ABORT);
		return;
	}
        
    if (is_function)
        OXTExitToTop::SetAsked(false);

    Exec_stat stat;
    stat = ES_NOT_HANDLED;
    OXTObject *p = ctxt . GetObject();
	OXTScriptCaller t_caller(ctxt);
	OXTScriptContextsEntry t_entry(ctxt, line, pos);
    
    if (handler != nil)
	{
        // MW-2008-10-28: [[ ParentScripts ]] If we are in the context of a
        //   parent, then use a special method.
        if (ctxt . GetParentScript() == nil)
            stat = p -> exechandler(handler, params);
        else
            stat = p -> execparenthandler(handler, params, ctxt . GetParentScript(), ctxt . GetParentScriptObject());
        
        switch(stat)
        {
            case ES_ERROR:
            case ES_PASS:
                OXTeerror->add(is_function ? EE_FUNCTION_BADFUNCTION : EE_STATEMENT_BADCOMMAND, line, pos, handler -> getname());
                OXTUncaughtErrorLeaves(p);
                stat = ES_ERROR;
                break;
                
            case ES_EXIT_HANDLER:
                stat = ES_NORMAL;
                break;
                
            default:
                break;
        }
	}
	else
	{
		stat = OXTMessagePathHandleInFront(is_function ? HT_FUNCTION : HT_MESSAGE, name, params);
		OXTMessagePathStart t_start(true);
		if (stat == ES_PASS || stat == ES_NOT_HANDLED)
        {
            if (is_function)
            {
                // PASS STATE FIX
                Exec_stat oldstat = stat;
                stat = p->handle(HT_FUNCTION, name, params, p);
                if (oldstat == ES_PASS && stat == ES_NOT_HANDLED)
                    stat = ES_PASS;
                
                /* The following clause was pulled in from OXTFuncref::eval_ctxt
                 * it is not quite clear why this code path is different from
                 * commands; however without the clause a test failure occurs
                 * in 'TestExtensionLibraryHandlerCallErrors'. */
                // MW-2007-08-09: [[ Bug 5705 ]] Throws inside private functions don't trigger an
                //   exception.
                if (!global_handler &&
                    stat != ES_NORMAL &&
                    stat != ES_PASS &&
                    stat != ES_EXIT_HANDLER)
                {
                    OXTeerror->add(EE_FUNCTION_BADFUNCTION, line, pos, name);
                    stat = ES_ERROR;
                }
            }
            else
            {
                switch (stat = p->handle(HT_MESSAGE, name, params, p))
                {
                    case ES_ERROR:
                    case ES_NOT_FOUND:
                    case ES_NOT_HANDLED:
                    case ES_PASS:
                        // OXT-Beyond: in a stack whose hyperTalkCompatible
                        //   is true, one of HyperCard's own messages that no
                        //   handler takes, or that the last one passes, ends
                        //   there, as it did at the end of HyperCard's path,
                        //   where it stops the script otherwise. This is the
                        //   statement and, through domess, send. An error in
                        //   a handler that took it is still an error
                        if (stat != ES_ERROR && !global_handler &&
                                OXTKeywordsIsHyperCardMessage(name) &&
                                ctxt . IsHyperTalkCompatible())
                        {
                            stat = ES_NORMAL;
                            break;
                        }
                        if (!global_handler)
                        {
                            OXTeerror->add(EE_STATEMENT_BADCOMMAND, line, pos, name);
                            stat = ES_ERROR;
                        }
                        break;
                    case ES_EXIT_HANDLER:
                        stat = ES_NORMAL;
                        break;
                    default:
                        break;
                }
            }
            
            if (global_handler && (stat == ES_NOT_FOUND || stat == ES_NOT_HANDLED))
            {
                if (!OXTRunGlobalHandler(name, params, stat))
                    stat = ES_NOT_HANDLED;
                
                // AL-2014-03-14: Currently no mobile handler's execution is halted when ES_ERROR
                //  is returned. Error info is returned via the result.
#ifdef _MOBILE
                if (stat != ES_NOT_HANDLED)
                    stat = ES_NORMAL;
#endif
            }
        }
	}
    
    if (stat != ES_NORMAL && stat != ES_PASS && stat != ES_EXIT_HANDLER)
        ctxt . SetExecStat(stat);
    else
        ctxt . SetExecStat(ES_NORMAL);
}

////////////////////////////////////////////////////////////////////////////////

const OXTScriptCallHost *OXTEngineGetScriptCalls(void)
{
	static const OXTScriptCallHost s_calls =
	{
		resolve_command_or_function,
		exec_command_or_function,
	};
	return &s_calls;
}

////////////////////////////////////////////////////////////////////////////////
