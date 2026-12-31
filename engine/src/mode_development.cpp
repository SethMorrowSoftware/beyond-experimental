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
#include "oxtio.h"


#include "dispatch.h"
#include "stack.h"
#include "tooltip.h"
#include "card.h"
#include "field.h"
#include "button.h"
#include "image.h"
#include "aclip.h"
#include "vclip.h"
#include "stacklst.h"
#include "oxterror.h"
#include "hc.h"
#include "util.h"
#include "param.h"
#include "debug.h"
#include "statemnt.h"
#include "funcs.h"
#include "magnify.h"
#include "sellst.h"
#include "undolst.h"
#include "styledtext.h"
#include "hndlrlst.h"
#include "handler.h"
#include "property.h"
#include "internal.h"
#include "player.h"
#include "objptr.h"
#include "osspec.h"

#include "globals.h"
#include "scriptresult.h"
#include "currentstacks.h"
#include "lockmessages.h"
#include "startup.h"
#include "engine-settings.h"
#include "license.h"
#include "mode.h"
#include "oxtbuild.h"
#include "parentscript.h"
#include "chunk.h"
#include "scriptpt.h"

#include "resolution.h"
#include "group.h"

#if defined(TARGET_PLATFORM_MACOS_X) || defined(TARGET_PLATFORM_LINUX)
#include <unistd.h>
#endif


////////////////////////////////////////////////////////////////////////////////

 void X_main_loop(void);

//////////

bool OXTFiltersDecompress(OXTDataRef p_source, OXTDataRef& r_result);

////////////////////////////////////////////////////////////////////////////////

// MM-2012-09-05: [[ Property Listener ]]
#ifdef FEATURE_PROPERTY_LISTENER
void OXTInternalObjectListenerMessagePendingListeners(void);
void OXTInternalObjectListenerGetListeners(OXTExecContext& ctxt, OXTStringRef*& r_listeners, uindex_t& r_count);
uint32_t OXTInternalObjectListenerGetThrottleTime(void);
void OXTInternalObjectListenerSetThrottleTime(uint32_t p_time);
#endif

////////////////////////////////////////////////////////////////////////////////
//
//  Globals specific to DEVELOPMENT mode
//

Boolean OXTcrashreportverbose = False;
OXTStringRef OXTcrashreportfilename = nil;

////////////////////////////////////////////////////////////////////////////////
//
//  Property tables specific to DEVELOPMENT mode
//

OXTPropertyInfo OXTProperty::kModeProperties[] =
{    
	DEFINE_RW_PROPERTY(P_REV_CRASH_REPORT_SETTINGS, Array, Mode, RevCrashReportSettings)
    DEFINE_RO_PROPERTY(P_REV_OBJECT_LISTENERS, LinesOfString, Mode, RevObjectListeners)
    DEFINE_RW_PROPERTY(P_REV_PROPERTY_LISTENER_THROTTLE_TIME, UInt32, Mode, RevPropertyListenerThrottleTime)
};

OXTPropertyTable OXTProperty::kModePropertyTable =
{
	sizeof(kModeProperties) / sizeof(kModeProperties[0]),
	&kModeProperties[0],
};

////////////////////////////////////////////////////////////////////////////////
//
//  Commands and functions specific to development mode.
//

class OXTRevRelicense : public OXTStatement
{
public:
	OXTRevRelicense()
	{
	}
	
	virtual ~OXTRevRelicense();
	virtual Parse_stat parse(OXTScriptPoint &);
	virtual void exec_ctxt(OXTExecContext &);
};

static OXTStringRef s_command_path = nil;

#if defined(TARGET_PLATFORM_WINDOWS)
// (mode_development_w32.cpp)
extern void OXTModeStartEngineAgain(OXTStringRef p_path);
#endif

static void restart_livecode(void)
{
#if defined(TARGET_PLATFORM_WINDOWS)
	OXTModeStartEngineAgain(s_command_path);
#elif defined(TARGET_PLATFORM_MACOS_X) || defined(TARGET_PLATFORM_LINUX)
	if (fork() == 0)
	{
        OXTAutoStringRefAsUTF8String t_mccmd;
        t_mccmd . Lock(OXTStartupGetEnginePath());
		usleep(250000);
		execl(*t_mccmd, *t_mccmd, NULL);
	}
#elif defined(__EMSCRIPTEN__)
	// OXT-Beyond: a web page cannot start itself again; the web IDE quits
	// (reloading the page starts it)
#else
#error restart not defined
#endif
}

OXTRevRelicense::~OXTRevRelicense(void)
{
}

Parse_stat OXTRevRelicense::parse(OXTScriptPoint& sp)
{
  initpoint(sp);
	
	return PS_NORMAL;
}

void OXTRevRelicense::exec_ctxt(OXTExecContext& ctxt)
{
	switch(OXTDefaultStackGet() -> getcard() -> message(OXTM_shut_down_request))
	{
	case ES_PASS:
	case ES_NOT_HANDLED:
		break;
		
	default:
        ctxt . SetTheResultToCString("cancelled");
        return;
	}
	
    if (OXTlicenseparameters . license_token == NULL || OXTStringIsEmpty(OXTlicenseparameters . license_token))
	{
		ctxt . SetTheResultToCString("no token");
		return;
	}

    if (!OXTS_unlink(OXTlicenseparameters . license_token))
	{
		ctxt . SetTheResultToCString("token deletion failed");
		return;
	}

	OXTEngineSetExitStatus(0);
	OXTEngineQuitAndExitHandlers();
    
    OXTAutoStringRef t_command_path;
    OXTS_resolvepath(OXTStartupGetEnginePath(), &t_command_path);
	
	s_command_path = OXTValueRetain(*t_command_path);

	atexit(restart_livecode);
}

////////////////////////////////////////////////////////////////////////////////
//
//  Implementation of OXTDispatch::startup method for DEVELOPMENT mode.
//

extern void send_relaunch(void);
extern void send_startup_message(bool p_do_relaunch = true);

extern uint4 OXTstartupstack_length;
extern uint1 OXTstartupstack[];

#if defined(__EMSCRIPTEN__)

// OXT-Beyond: the web IDE's engine (engine.gyp's development-web). Before
// this runs, em-main.cpp has unpacked the page's standalone.zip at "/", and
// the zip holds the IDE's folders in /boot (tools/web-ide), the web
// engine's folder (specialFolderPath("engine")), as an installed Linux IDE
// has them beside its engine. The IDE's home stack is loaded as the home
// stack and sent startup, then opened, as the desktop's environment stack
// has the installed IDE's home stack loaded: there is no environment stack
// (no licensing, no choice of IDE) on the web.
#define kOXTEmscriptenIDEHomeStack "/boot/Toolset/home.livecodescript"

IO_stat OXTDispatch::startup(void)
{
	// set up image cache before the first stack is opened
	OXTCachedImageRep::init();

	startdir = OXTS_getcurdir();
	/* UNCHECKED */ OXTStringConvertToCString(OXTStartupGetEnginePath(), enginedir);
	char *eptr = strrchr(enginedir, PATH_SEPARATOR);
	if (eptr != NULL)
		*eptr = '\0';
	else
		*enginedir = '\0';

	// The licence the desktop's environment stack sets (licenseUnlock in
	// environment/stackbehavior.livecodescript): community, which
	// OXTStackSecurityInit has set, with no limits; of the platforms, only
	// the web can be built for in a browser
	OXTlicenseparameters . license_multiplicity = 1;
	OXTlicenseparameters . deploy_targets = kOXTLicenseDeployToHTML5;

	// The first stack loaded is the home stack
	OXTStack *sptr;
	if (loadfile(OXTSTR(kOXTEmscriptenIDEHomeStack), sptr) != IO_NORMAL)
	{
		OXTScriptResultSet("failed to read the IDE's home stack " kOXTEmscriptenIDEHomeStack);
		return IO_ERROR;
	}

	OXTscreen -> resetcursors();
	OXTImage::init();

	// As the desktop IDE does once its environment stack has run
	OXTEngineChangeAllowInterrupts(true);
	sptr -> setparent(this);
	OXTDefaultStackSetForGood(stacks);
	send_startup_message(false);
	if (!OXTEngineIsQuitting())
		sptr -> open();

	return IO_NORMAL;
}

#else

IO_stat OXTDispatch::startup(void)
{
	IO_stat stat;
	// OXT-Beyond: none until a file gives one (see the check before
	// setparent below)
	OXTStack *sptr;
	sptr = nullptr;

	// set up image cache before the first stack is opened
	OXTCachedImageRep::init();
    OXTAutoStringRef t_startdir;
    OXTS_getcurdir(&t_startdir);
	
    char *t_startdir_cstring, *t_mccmd;
    /* UNCHECKED */ OXTStringConvertToCString(*t_startdir, t_startdir_cstring);
    /* UNCHECKED */ OXTStringConvertToCString(OXTStartupGetEnginePath(), t_mccmd);
    startdir = t_startdir_cstring;
    enginedir = t_mccmd;


	char *eptr;
	eptr = strrchr(enginedir, PATH_SEPARATOR);
	if (eptr != NULL)
		*eptr = '\0';
	else
		*enginedir = '\0';
    
    if (!OXTStartupHasUI() && OXTStartupCountStacks() > 0 && OXTlicenseparameters . license_class == kOXTLicenseClassCommunity)
    {
        if (OXTdispatcher -> loadfile(OXTStartupGetStack(0), sptr) != IO_NORMAL)
        {
            OXTScriptResultSetValue(OXTSTR("failed to read stackfile"));
            return IO_ERROR;
        }
        
        OXTStartupRemoveStack();
    }
    else if (!OXTStartupHasUI())
    {
        OXTScriptResultSetValue(OXTSTR("cannot run in command line mode"));
        return IO_ERROR;
    }
    else
    {
        OXTAutoDataRef t_decompressed;
        {
            OXTAutoDataRef t_compressed;
            /* UNCHECKED */ OXTDataCreateWithBytes((const char_t*)OXTstartupstack,
                                                  OXTstartupstack_length,
                                                  &t_compressed);
            /* UNCHECKED */ OXTFiltersDecompress(*t_compressed, &t_decompressed);
        }
        
        IO_handle stream = OXTS_fakeopen(OXTDataGetBytePtr(*t_decompressed),
                                        OXTDataGetLength(*t_decompressed));
        if ((stat = OXTdispatcher -> readfile(NULL, NULL, stream, sptr)) != IO_NORMAL)
        {
            if (OXTStartupCountStacks() == 0 ||
                OXTdispatcher -> loadfile(OXTStartupGetStack(0), sptr) != IO_NORMAL)
            {
                OXTScriptResultSet("failed to read stackfile");
                return IO_ERROR;
            }
            
            OXTStartupRemoveStack();
        }

        OXTS_close(stream);

        /* FRAGILE */ memset((void *)OXTDataGetBytePtr(*t_decompressed), 0,
                             OXTDataGetLength(*t_decompressed));

        // Temporary fix to make sure environment stack doesn't get lost behind everything.
        OXTscreen -> bringprogramtofront();

        OXTLicenseSetEnvironmentActive(true);
        sptr -> setfilename(OXTStartupGetEnginePath());
        OXTDefaultStackSetForGood(stacks);

        {
            OXTDefaultStackGet() -> setextendedstate(true, ECS_DURING_STARTUP);
            OXTDefaultStackGet() -> message(OXTM_start_up, nil, False, True);
            OXTDefaultStackGet() -> setextendedstate(false, ECS_DURING_STARTUP);
        }
        
        if (!OXTEngineIsQuitting())
        {
            OXTExecContext ctxt(nil, nil, nil);
            OXTValueRef t_valueref;
            t_valueref = nil;
            OXTValueRef t_valueref2;
            t_valueref2 = nil;
            OXTScriptResultCopy(t_valueref);
            
            if (OXTValueIsEmpty(t_valueref))
            {
                sptr -> open();
                OXTImage::init();
                
                X_main_loop();
                OXTScriptResultCopy(t_valueref2);
                if (OXTValueIsEmpty(t_valueref2))
                {
                    OXTValueRelease(t_valueref);
                    OXTValueRelease(t_valueref2);
                    return IO_NORMAL;
                }
                else
                    OXTValueAssign(t_valueref, t_valueref2);
                    
            }

            // TODO: Script Wiping
            // if (sptr -> getscript() != NULL)
            //	memset(sptr -> getscript(), 0, strlen(sptr -> getscript()));

            destroystack(sptr, True);
            OXTTopStackSet(nil);
            OXTEngineCancelQuit();
            OXTLicenseSetEnvironmentActive(false);
            
            send_relaunch();
            OXTNewAutoNameRef t_name;
            if(!ctxt . ConvertToName(t_valueref, &t_name))
            {
                ctxt . Throw();
                return IO_ERROR;
            }

            sptr = findstackname(*t_name);
            if (t_valueref != nil)
                OXTValueRelease(t_valueref);
            if (t_valueref2 != nil)
                OXTValueRelease(t_valueref2);

            if (sptr == NULL && (stat = loadfile(OXTNameGetString(*t_name), sptr)) != IO_NORMAL)
                return stat;
        }
    }
    
	if (!OXTEngineIsQuitting())
	{
		// OXT-Beyond: a file that is neither a stack nor a script-only stack,
		// such as a script without its script "name" first line, leaves no
		// stack to start: with no stack open yet, loadfile takes it for a lone
		// script (MetaCard's way), puts it in a stack of its own and gives
		// back none. The engine crashed on that below (signal 11 with -ui);
		// it now ends with this error, as it does for a file it cannot read.
		if (sptr == nullptr)
		{
			OXTScriptResultSetValue(OXTSTR("file is not a stack (a script-only stack's first line is script \"name\")"));
			return IO_ERROR;
		}

		// OK-2007-11-13 : Bug 5525, after opening the IDE engine, the allowInterrupts should always default to false,
		// regardless of what the environment stack may have set it to.
		OXTEngineChangeAllowInterrupts(true);
		sptr -> setparent(this);
		OXTDefaultStackSetForGood(stacks);
		send_startup_message(false);
		if (!OXTEngineIsQuitting())
			sptr -> open();
	}

	return IO_NORMAL;
}

#endif

////////////////////////////////////////////////////////////////////////////////
//
//  Implementation of OXTObject::getmodeprop for DEVELOPMENT mode.
//

////////////////////////////////////////////////////////////////////////////////
//
//  Implementation of mode hooks for DEVELOPMENT mode.
//

// All stacks can be saved in development mode, so this is a no-op.
IO_stat OXTModeCheckSaveStack(OXTStack *stack, const OXTStringRef p_filename)
{
	return IO_NORMAL;
}

// In development mode, we say what it is that does not start, and why.
void OXTModeGetStartupErrorMessage(OXTStringRef p_reason, OXTStringRef& r_caption, OXTStringRef& r_text)
{
	r_caption = OXTValueRetain(OXTSTR("Initialization Error"));
	if (!OXTStringFormat(r_text, "Error while initializing development environment: %@", p_reason))
		r_text = OXTValueRetain(p_reason);
}

bool OXTModeHandleRelaunch(OXTStringRef & r_id)
{
	r_id = OXTSTR("LiveCodeTools");
	return true;
}

OXTStatement *OXTModeNewCommand(int2 which)
{
	switch(which)
	{
	case S_REV_RELICENSE:
		return new OXTRevRelicense;
	default:
		break;
	}

	return NULL;
}

OXTExpression *OXTModeNewFunction(int2 which)
{
	return NULL;
}

bool OXTModeShouldQueueOpeningStacks(void)
{
	return OXTscreen == NULL || OXTLicenseIsEnvironmentActive();
}

Window OXTModeGetParentWindow(void)
{
	Window t_window;
	t_window = OXTDefaultStackGet() -> getwindow();
	if (t_window == NULL && OXTTopStackGet() != nil)
		t_window = OXTTopStackGet() -> getwindow();
	return t_window;
}

void OXTModeQueueEvents(void)
{
#ifdef FEATURE_PROPERTY_LISTENER
	// MM-2012-09-05: [[ Property Listener ]]
	OXTInternalObjectListenerMessagePendingListeners();
	
	// MW-2013-03-20: [[ MainStacksChanged ]]
	if (OXTdispatcher != nil && OXTdispatcher -> getmainstackschanged())
	{
        OXTdispatcher -> gethome() -> message(OXTM_main_stacks_changed);
		// (what the handler does to them is not told)
		OXTdispatcher -> clearmainstackschanged();
	}
#endif
}

void OXTModeActivateIme(OXTStack *p_stack, bool p_activate)
{
	OXTscreen -> activateIME(p_activate);
}

void OXTModeConfigureIme(OXTStack *p_stack, bool p_enabled, int32_t x, int32_t y)
{
	if (!p_enabled)
		OXTscreen -> clearIME(p_stack -> getwindow());
    else
        OXTscreen -> configureIME(x, y);
}

void OXTModeFinalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////
//
//  Implementation of remote dialog methods
//

////////////////////////////////////////////////////////////////////////////////
//
//  Refactored object property getters and setters for DEVELOPMENT mode.
//

////////////////////////////////////////////////////////////////////////////////
//
//  Refactored global property getters and setters for DEVELOPMENT mode.
//

void OXTModeSetRevCrashReportSettings(OXTExecContext& ctxt, OXTArrayRef p_settings)
{
    bool t_case_sensitive = ctxt . GetCaseSensitive();
    OXTValueRef t_verbose, t_filename;
    if (OXTArrayFetchValue(p_settings, t_case_sensitive, OXTNAME("verbose"), t_verbose))
        OXTcrashreportverbose = (OXTBooleanRef)t_verbose == kOXTTrue;
    
    if (OXTArrayFetchValue(p_settings, t_case_sensitive, OXTNAME("filename"), t_filename))
    {
        if (OXTcrashreportfilename != nil)
            OXTValueRelease(OXTcrashreportfilename);
        if (OXTStringIsEmpty((OXTStringRef)t_filename))
            OXTcrashreportfilename = nil;
        else
            OXTcrashreportfilename = OXTValueRetain((OXTStringRef)t_filename);
    }
}
            
void OXTModeSetRevPropertyListenerThrottleTime(OXTExecContext& ctxt, uinteger_t p_time)
{
#ifdef FEATURE_PROPERTY_LISTENER
	// MM-2012-11-06: [[ Property Listener ]]
	OXTInternalObjectListenerSetThrottleTime(p_time);
#endif
}

void OXTModeGetRevCrashReportSettings(OXTExecContext& ctxt, OXTArrayRef& r_settings)
{
    r_settings = OXTValueRetain(kOXTEmptyArray);
}

void OXTModeGetRevObjectListeners(OXTExecContext& ctxt, uindex_t& r_count, OXTStringRef*& r_listeners)
{
#ifdef FEATURE_PROPERTY_LISTENER
    // MM-2012-09-05: [[ Property Listener ]]
    OXTInternalObjectListenerGetListeners(ctxt, r_listeners, r_count);
#else
    r_count = 0;
#endif
}
void OXTModeGetRevPropertyListenerThrottleTime(OXTExecContext& ctxt, uinteger_t& r_time)
{
#ifdef FEATURE_PROPERTY_LISTENER
    r_time = OXTInternalObjectListenerGetThrottleTime();
#else
    r_time = 0;
#endif
}
