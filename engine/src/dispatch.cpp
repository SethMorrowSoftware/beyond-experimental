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
   Seth Morrow (2026), Tom Perry (2026) and docmeth02 (2026); its Git
   history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"


#include "dispatch.h"
#include "stack.h"
#include "tooltip.h"
#include "card.h"
#include "group.h"
#include "field.h"
#include "button.h"
#include "image.h"
#include "aclip.h"
#include "vclip.h"
#include "mcerror.h"
#include "scriptcontexts.h"
#include "hc.h"
#include "util.h"
#include "param.h"
#include "statemnt.h"
#include "funcs.h"
#include "magnify.h"
#include "sellst.h"
#include "undolst.h"
#include "styledtext.h"
#include "external.h"
#include "osspec.h"
#include "flst.h"
#include "systemfonts.h"
#include "globals.h"
#include "scriptresult.h"
#include "currentstacks.h"
#include "lockmessages.h"
#include "engine-settings.h"
#include "startup.h"
#include "inputstate.h"
#include "menukeys.h"
#include "menustate.h"
#include "clipboard.h"
#include "templateobjects.h"
#include "dragdrop.h"
#include "cursors.h"
#include "messagepath.h"
#include "callstack.h"
#include "license.h"
#include "mode.h"
#include "redraw.h"
#include "printer.h"
#include "font.h"
#include "stacksecurity.h"
#include "scriptpt.h"
#include "widget-events.h"
#include "parentscript.h"

#include "exec.h"
#include "files-settings.h"
#include "interface-settings.h"
#include "exec-interface.h"
#include "graphics_util.h"


#define UNLICENSED_TIME 6.0
#ifdef _DEBUG_MALLOC_INC
#define LICENSED_TIME 1.0
#else
#define LICENSED_TIME 3.0
#endif

MCImage *MCDispatch::imagecache;

////////////////////////////////////////////////////////////////////////////////

static MCDispatch *s_dispatcher = nil;
MCDispatch *const& MCdispatcher = s_dispatcher;

void MCDispatcherInitialize(void)
{
	s_dispatcher = nil;
}

void MCDispatcherOpen(void)
{
	s_dispatcher = new (nothrow) MCDispatch;
}

void MCDispatcherClose(void)
{
	// MW-2012-02-14: [[ FontRefs ]] Close the dispatcher before deleting it.
	s_dispatcher -> close();
	s_dispatcher -> deletecontents();
}

void MCDispatcherDelete(void)
{
	delete s_dispatcher;
}

////////////////////////////////////////////////////////////////////////////////

MCDispatch::MCDispatch()
{
	license = NULL;
	stacks = NULL;
	fonts = NULL;
	setname_cstring("dispatch");
	handling = False;
	panels = NULL;
	startdir = NULL;
	enginedir = NULL;
	flags = 0;

	m_drag_source = false;
	m_drag_target = false;
	m_drag_end_sent = false;
    
    m_showing_mnemonic_underline = false;

	m_mainstacks_changed = false;

	m_externals = nil;

    m_transient_stacks = nil;
    
    // AL-2015-02-10: [[ Standalone Inclusions ]] Add resource mapping array to MCDispatch. This stores
    //  any universal name / relative path pairs included in a standalone executable for locating included
    //  resources.
    /* UNCHECKED */ MCArrayCreateMutable(m_library_mapping);
}

MCDispatch::~MCDispatch()
{	
	deletecontents();
}

void MCDispatch::deletecontents(void)
{
	delete license;
	license = NULL;
	while (stacks != NULL)
	{
		MCStack *sptr = stacks->prev()->remove(stacks);
		delete sptr;
	}
	while (imagecache != NULL)
	{
		MCImage *iptr = imagecache->remove(imagecache);
		delete iptr;
	}
	delete fonts;
	fonts = nil;
	
	MCMemoryDeleteArray(startdir); /* Allocated by MCStringConvertToCString() */
	startdir = nil;
	MCMemoryDeleteArray(enginedir); /* Allocated by MCStringConvertToCString() */
	enginedir = nil;
	
	delete m_externals;
	m_externals = nil;
    // AL-2015-02-10: [[ Standalone Inclusions ]] Delete library mapping
    MCValueRelease(m_library_mapping);
    m_library_mapping = nil;
}

bool MCDispatch::visit_self(MCObjectVisitor* p_visitor)
{
    return p_visitor -> OnObject(this);
}

bool MCDispatch::isdragsource(void)
{
	return m_drag_source;
}

bool MCDispatch::isdragtarget(void)
{
	return m_drag_target;
}

// bogus "cut" call actually checks license
Boolean MCDispatch::cut(Boolean home)
{
	if (home)
		return True;
	return !MCStartupHasUI() || (flags & F_WAS_LICENSED) != 0;
}

Exec_stat MCDispatch::handle(Handler_type htype, MCNameRef mess, MCParameter *params, MCObject *pass_from)
{
	Exec_stat stat = ES_NOT_HANDLED;

	if (MCHandlersAreTooDeep((char *)&stat))
	{
		MCeerror->add(EE_RECURSION_LIMIT, 0, 0);
		MCErrorsSetObject(MCObjectHandle(stacks));
		return ES_ERROR;
	}

	// MW-2011-06-30: Move handling of library stacks from MCStack::handle.
	stat = MCMessagePathHandleInBack(htype, mess, params);
	if (stat != ES_NOT_HANDLED && stat != ES_PASS)
		return stat;

	bool t_has_passed;
	t_has_passed = stat == ES_PASS;

	if ((stat == ES_NOT_HANDLED || stat == ES_PASS) && m_externals != nil)
	{
        // TODO[19681]: This can be removed when all engine messages are sent with
        // target.
        bool t_target_was_valid = MCMessagePathGetTarget().IsValid();
    
		Exec_stat oldstat = stat;
		stat = m_externals -> Handle(this, htype, mess, params);

		// MW-2011-08-22: [[ Bug 9686 ]] Make sure we exit as soon as the
		//   message is handled.
		if (stat != ES_NOT_HANDLED && stat != ES_PASS)
			return stat;

		if (oldstat == ES_PASS && stat == ES_NOT_HANDLED)
			stat = ES_PASS;
        
        if (stat == ES_PASS || stat == ES_NOT_HANDLED)
        {
            if (t_target_was_valid && !MCMessagePathGetTarget().IsValid())
            {
                stat = ES_NORMAL;
                t_has_passed = false;
            }
        }
	}

//#ifdef _MOBILE
//	if (stat == ES_NOT_HANDLED || stat == ES_PASS)
//	{
//		stat = MCHandlePlatformMessage(htype, MCNameGetOldString(mess), params);
//
//		// MW-2011-08-22: [[ Bug 9686 ]] Make sure we exit as soon as the
//		//   message is handled.
//		if (stat != ES_NOT_HANDLED && stat != ES_PASS)
//			return stat;
//	}
//#endif

    if ((stat == ES_NOT_HANDLED || stat == ES_PASS))
    {
        // TODO[19681]: This can be removed when all engine messages are sent with
        // target.
        bool t_target_was_valid = MCMessagePathGetTarget().IsValid();
        
        extern Exec_stat MCEngineHandleLibraryMessage(MCNameRef name, MCParameter *params);
        stat = MCEngineHandleLibraryMessage(mess, params);
        
        if (stat == ES_PASS || stat == ES_NOT_HANDLED)
        {
            if (t_target_was_valid && !MCMessagePathGetTarget().IsValid())
            {
                stat = ES_NORMAL;
                t_has_passed = false;
            }
        }
    }
    
	if (MCMessageWatcher::IsTold() && stat != ES_PASS && MCMessagePathGetTarget())
		MCMessagePathGetTarget() -> sendmessage(htype, mess, False);
		
	if (t_has_passed)
		return ES_PASS;

	return stat;
}

bool MCDispatch::getmainstacknames(MCListRef& r_list)
{
	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
		return false;

	MCStack *tstk = stacks;
	do
	{
		MCAutoValueRef t_string;
		if (!tstk->names(P_SHORT_NAME, &t_string))
			return false;
		if (!MCListAppend(*t_list, (MCStringRef)*t_string))
			return false;
		tstk = (MCStack *)tstk->next();
	}
	while (tstk != stacks);

	return MCListCopy(*t_list, r_list);
}

void MCDispatch::appendstack(MCStack *sptr)
{
	sptr->appendto(stacks);
	
	// MW-2013-03-20: [[ MainStacksChanged ]]
	m_mainstacks_changed = true;
}

void MCDispatch::removestack(MCStack *sptr)
{
	sptr->remove(stacks);
	
	// MW-2013-03-20: [[ MainStacksChanged ]]
	m_mainstacks_changed = true;
}

void MCDispatch::destroystack(MCStack *sptr, Boolean needremove)
{
    /* Make sure no messages are sent when destroying the given stack as this
     * destruction method is only ever used for stacks which are not-yet-alive
     * (e.g. failed to deserialize) or in restricted contexts (e.g. licensing
     * dialog on startup). */
    MCMessagesLocked t_locked;
    
	if (needremove)
    {
        MCStack *t_substacks = sptr -> getsubstacks();
        while(t_substacks != nullptr)
        {
            /* The MCStack::dodel() method removes the stack from its mainstack 
             * so we must explicitly delete it explicitly. Note that there is
             * no need to scheduledelete() in this case as destroystack() is
             * only called when it is known that no script is running from the
             * stack. */
            t_substacks -> dodel();
            delete t_substacks;
            
            /* Refetch the substacks list - the substack we just processed will
             * have been removed from it. */
            t_substacks = sptr -> getsubstacks();
        }
        
        /* Release any references to the mainstack */
        sptr -> dodel();
    }
	if (MCAudioClip::getplaying() != nil && MCAudioClip::getmessagestack() == sptr)
		MCAudioClip::setmessagestack(nil);
    
    /* Delete the stack explicitly. Note that there is no need to use
     * scheduledelete here as destroystack() is only called when it is known
     * that no script is running from the stack. */
	delete sptr;
}

void MCDispatch::clearstacks(void)
{
	// Delete all stacks from the dispatcher's internal linked list.
	// This mirrors the logic in ~MCDispatch but leaves the dispatcher alive.
	MCMessagesLocked t_locked;

	while (stacks != NULL)
	{
		MCStack *sptr = stacks->prev()->remove(stacks);
		delete sptr;
	}

	// Also clear the image cache list
	while (imagecache != NULL)
	{
		MCImage *iptr = imagecache->remove(imagecache);
		delete iptr;
	}

	// Reset startdir/enginedir as startup() will re-set them
	MCMemoryDeleteArray(startdir);
	startdir = nil;
	MCMemoryDeleteArray(enginedir);
	enginedir = nil;
}

#ifdef FEATURE_RELAUNCH_SUPPORT
extern bool relaunch_startup(MCStringRef p_id);
#endif

void send_relaunch(void)
{
#ifdef FEATURE_RELAUNCH_SUPPORT
	bool t_do_relaunch;
	t_do_relaunch = false;
	MCAutoStringRef t_id;

	t_do_relaunch = MCModeHandleRelaunch(&t_id);

	if (t_do_relaunch)
		if (relaunch_startup(*t_id))
			exit(0);
#endif
}

void send_startup_message(bool p_do_relaunch = true)
{
	if (p_do_relaunch)
		send_relaunch();

	MCDefaultStackGet() -> setextendedstate(true, ECS_DURING_STARTUP);

	Exec_stat t_stat;
	t_stat = MCDefaultStackGet() -> getcard() -> message(MCM_start_up);

	MCDefaultStackGet() -> setextendedstate(false, ECS_DURING_STARTUP);

	// With no UI (-ui) a script error in startup has already been written to
	// stderr by MCObject::message and there is nobody to show a dialog to.
	// Carrying on to open the stack runs the rest of the scripts on a
	// half-initialised state, which HyperXTalk saw crash in sptr->open() on
	// Linux, so quit instead. The exit status is 1 so that a shell script or a
	// CI harness cannot see success after its startup handler failed; a script
	// that already quit keeps the status it chose.
	if (t_stat == ES_ERROR && !MCStartupHasUI() && !MCEngineIsQuitting())
	{
		MCEngineSetExitStatus(1);
		MCEngineQuit();
	}
}

void MCDispatch::wclose(Window w)
{
	MCStack *target = findstackd(w);
	if (target != NULL && !target -> getextendedstate(ECS_DISABLED_FOR_MODAL))
	{
		Exec_stat stat = target->getcurcard()->message(MCM_close_stack_request);
		// (A handler may have deleted the stack)
		if ((stat == ES_NOT_HANDLED || stat == ES_PASS) && !target->isdeleted())
		{
			MCObjectKeeper t_keeper(target);
			target->kunfocus();
			target->close();
			target->checkdestroy();
		}
	}
}

void MCDispatch::wkfocus(Window w)
{
	MCStack *target = findstackd(w);
	if (target != NULL)
		target->kfocus();
}

void MCDispatch::wkunfocus(Window w)
{
	MCStack *target = findstackd(w);
	if (target != NULL)
		target->kunfocus();
}

Boolean MCDispatch::wkdown(Window w, MCStringRef p_string, KeySym key)
{
    // Trigger a redraw as mnemonic underlines will need to be drawn
    if ((MCInputGetModifiers() & MS_ALT) && !m_showing_mnemonic_underline)
    {
        m_showing_mnemonic_underline = true;
        MCRedrawDirtyScreen();
    }
    
    // (A handler of what is sent to the object of an open menu may close that and delete the
    // object, here and below)
    MCObject *t_menu = getmenu();
    MCObjectKeeper t_keeper(t_menu);
    if (t_menu != nil)
		return t_menu->kdown(p_string, key);
    
	MCStack *target = findstackd(w);
	if (target == NULL || !target->kdown(p_string, key))
	{
		if (MCInputGetModifiers() & MS_MOD1)
		{
            MCButton *bptr = MCMenuLettersFind(key);
			if (bptr != NULL)
			{
				t_keeper.keep(bptr);
				bptr->activate(True, key);
				return True;
			}
		}
	}
	else
		if (target != NULL)
			return True;
	return False;
}

void MCDispatch::wkup(Window w, MCStringRef p_string, KeySym key)
{
    // Trigger a redraw as mnemonic underlines will need to be cleared
    if (!(MCInputGetModifiers() & MS_ALT) && m_showing_mnemonic_underline)
    {
        m_showing_mnemonic_underline = false;
        MCRedrawDirtyScreen();
    }
    
    MCObject *t_menu = getmenu();
    MCObjectKeeper t_keeper(t_menu);
    if (t_menu != nil)
		t_menu->kup(p_string, key);
	else
	{
        MCStack *target = findstackd(w);
		if (target != NULL)
			target->kup(p_string, key);
	}
}

void MCDispatch::wmfocus_stack(MCStack *target, int2 x, int2 y)
{
	// IM-2013-09-23: [[ FullscreenMode ]] transform view -> stack coordinates
	MCPoint t_stackloc;
	t_stackloc = MCPointMake(x, y);

	// IM-2014-02-12: [[ StackScale ]] mfocus will translate target stack to menu stack coords
	//   so in both cases we pass target stack coords.
	// IM-2014-02-14: [[ StackScale ]] Don't try to convert if target is null
	if (target != nil)
		t_stackloc = target->windowtostackloc(t_stackloc);

	MCObject *t_menu = getmenu();
	MCObjectKeeper t_keeper(t_menu);
	if (t_menu != nil)
		t_menu->mfocus(t_stackloc.x, t_stackloc.y);
	else if (target != NULL)
		target->mfocus(t_stackloc.x, t_stackloc.y);
}

void MCDispatch::wmfocus(Window w, int2 x, int2 y)
{
	MCStack *target = findstackd(w);
	wmfocus_stack(target, x, y);
}

void MCDispatch::wmunfocus(Window w)
{
	MCStack *target = findstackd(w);
	if (target != NULL)
		target->munfocus();
}

void MCDispatch::wmdrag(Window w)
{
	if (!MCModeMakeLocalWindows())
		return;

    // Don't re-enter the drag-and-drop modal loop
	if (isdragsource())
		return;

	MCStack *target = findstackd(w);

	if (target != NULL)
		target->mdrag();

	// Did an object indicate that it is draggable (by setting itself as the
    // drag object) and by putting some data on the drag board?
	const MCObjectHandle& t_candidate = MCDragDropGetCandidate();
	if (!MCClipboard::GetSystemDragboard()->IsEmpty() && t_candidate)
	{
		m_drag_source = true;
		m_drag_end_sent = false;

		// Search for the appropriate image object using the standard method - note
		// here we search relative to the target of the dragStart message.
		MCObjectHandle t_image_object;
		const MCDragDropOptions& t_options = MCDragDropGetOptions();
		if (t_options . image_id != 0)
			t_image_object = t_candidate -> resolveimageid(t_options . image_id);
		
		MCDragDropSetSource(t_candidate);

		// PLATFORM-TODO: This is needed at the moment to make sure that we don't
		//   get the selection 'going away' when we start dragging. At the moment
		//   MouseRelease is mapped to mup without messages, which isn't quite
		//   correct from the point of view of the field.
		if (t_candidate->gettype() > CT_CARD)
		{
			/* FIXME This is horrible */
			if (t_candidate->gettype() != CT_WIDGET)
			{
				MCKeptControl(t_candidate.GetAs<MCControl>())->munfocus();
			}
			else
			{
				MCWidgetGetEventManager()->event_munfocus(t_candidate.GetAs<MCWidget>());
			}

			// (A handler of mouseRelease may delete it. What it had to drag still is)
			if (t_candidate)
				t_candidate->getcard()->ungrab();
		}
		if (t_candidate)
		{
			t_candidate->getstack()->resetcursor(True);
			t_candidate -> getstack() -> munfocus();
		}
		
        // Ensure all of the data placed onto the drag board has been passed to
        // the OS' drag board.
        MCClipboard::GetSystemDragboard()->PushUpdates();
        
        // OXT-Beyond: this drag is over nothing yet. What another program
        // dropped something on last was still here, and dodrop() took it for
        // where this one ended when that was in another program too: the
        // source got no dragEnd.
        MCDragDropSetDestination(nil);

        // Begin the drag-drop modal loop. (Not without the window that it comes from: a
        // handler of mouseRelease may close it)
		MCImage *t_image = t_image_object . IsValid() ? t_image_object . GetAs<MCImage>() : NULL;
		if (findstackd(w) != NULL)
			MCDragDropSetAction(MCscreen -> dodragdrop(w, t_options . allowed_actions, t_image, t_image != NULL ? &t_options . image_offset : NULL));
		else
			MCDragDropSetAction(DRAG_ACTION_NONE);

        // Perform the drop operation.
		dodrop(true);
        
        // Clear the drag board as its contents are no longer required. A manual
        // push is required as the drag board doesn't update automatically.
        MCClipboard::GetSystemDragboard()->Clear();
        MCClipboard::GetSystemDragboard()->PushUpdates();

		MCDragDropEnd();
		m_drag_source = false;
	}
	else
	{
        // Ensure that anything that got added to the drag board has been
        // removed (this might happen, for example, if a script encountered
        // an error after placing some of the drag data).
        MCClipboard::GetSystemDragboard()->Clear();
		MCDragDropEnd();
		m_drag_source = false;
	}
}

void MCDispatch::wmdown_stack(MCStack *target, uint2 which)
{
	MCObject *t_menu = getmenu();
	MCObjectKeeper t_keeper(t_menu);
	if (t_menu != nil)
		t_menu -> mdown(which);
	else
	{
		if (!isdragsource())
		{
            // We are not currently a source for a drag-and-drop operation so
            // reset all drag settings in case this is the start of one.
			MCDragDropPrepare();
            MCClipboard::GetSystemDragboard()->Clear();
		}
		
		if (target != NULL)
			target->mdown(which);
	}
}

void MCDispatch::wmdown(Window w, uint2 which)
{
	MCStack *target = findstackd(w);
	wmdown_stack(target, which);
}

void MCDispatch::wmup_stack(MCStack *target, uint2 which)
{
	MCObject *t_menu = getmenu();
	MCObjectKeeper t_keeper(t_menu);
	if (t_menu != nil)
		t_menu->mup(which, false);
	else
	{
		if (target != NULL)
			target->mup(which, false);
	}
}

void MCDispatch::wmup(Window w, uint2 which)
{
	MCStack *target = findstackd(w);
	wmup_stack(target, which);
}

void MCDispatch::wdoubledown(Window w, uint2 which)
{
	MCObject *t_menu = getmenu();
	MCObjectKeeper t_keeper(t_menu);
	if (t_menu != nil)
		t_menu->doubledown(which);
	else
	{
		MCStack *target = findstackd(w);
		if (target != NULL)
			target->doubledown(which);
	}
}

void MCDispatch::wdoubleup(Window w, uint2 which)
{
	MCObject *t_menu = getmenu();
	MCObjectKeeper t_keeper(t_menu);
	if (t_menu != nil)
		t_menu->doubleup(which);
	else
	{
		MCStack *target = findstackd(w);
		if (target != NULL)
			target->doubleup(which);
	}
}

void MCDispatch::kfocusset(Window w)
{
	MCStack *target = findstackd(w);
	if (target != NULL)
		target->kfocusset(NULL);
}

void MCDispatch::wmdragenter(Window w)
{
    // Find the stack that is being dragged over
    MCStack *target = findstackd(w);
	
    // LiveCode is now the drop target for this drag-and-drop operation
	m_drag_target = true;

    // Update the contents of the drag board
    MCClipboard::GetSystemDragboard()->PullUpdates();

    // Change the mouse focus to the stack that has had the drag enter it
	if (MCInputGetMouseStack() != nil && MCInputGetMouseStack() != target)
		MCInputGetMouseStack() -> munfocus();

	MCInputSetMouseStack(target);
}

MCDragAction MCDispatch::wmdragmove(Window w, int2 x, int2 y)
{
	// We must also issue a new focus event if the modifierstate
	// changes.
	static uint4 s_old_modifiers = 0;

	MCStack *target = findstackd(w);
    if (target == nil)
        return DRAG_ACTION_NONE;
	
	// IM-2013-10-08: [[ FullscreenMode ]] Translate mouse location to stack coords
	MCPoint t_mouseloc;
	t_mouseloc = target->windowtostackloc(MCPointMake(x, y));
	
	if (MCInputGetMouseX() != t_mouseloc.x || MCInputGetMouseY() != t_mouseloc.y || MCInputGetModifiers() != s_old_modifiers)
	{
		MCInputSetMouseLoc(t_mouseloc.x, t_mouseloc.y);
		s_old_modifiers = MCInputGetModifiers();
		target -> mfocus(t_mouseloc.x, t_mouseloc.y);
	}
	return MCDragDropGetAction();
}

void MCDispatch::wmdragleave(Window w)
{
    // No stacks have mouse focus now
    MCStack *target = findstackd(w);
	if (target != nullptr && MCInputGetMouseStack() == target)
	{
		target -> munfocus();
		MCInputSetMouseStack(nil);
	}
    
    // We are no longer the drop target and no longer care about the drag data.
    //
    // OXT-Beyond: what is dragged stays with the program that drags it. When it
    // was another one, it lost its data here, and dropped nothing after that.
    if (isdragsource())
        MCClipboard::GetSystemDragboard()->PushUpdates();
    MCClipboard::GetSystemDragboard()->ReleaseData();
	m_drag_target = false;
}

MCDragAction MCDispatch::wmdragdrop(Window w)
{
	// MW-2011-02-08: Make sure we store the drag action that is in effect now
	//   otherwise it can change as a result of message sends which is bad :o)
	uint32_t t_drag_action;
	t_drag_action = MCDragDropGetAction();
	
    // If a drag action was selected, do it.
	if (t_drag_action != DRAG_ACTION_NONE)
		dodrop(false);

    // The drag operation has ended. Remove the drag board contents.
    MCInputSetMouseStack(findstackd(w));
    MCClipboard::GetSystemDragboard()->Clear();
	m_drag_target = false;

	return t_drag_action;
}

void MCDispatch::wreshape(Window p_window, const MCRectangle *p_rect)
{
	MCStack *t_stack;
	t_stack = findstackd(p_window);
	if (t_stack == nil)
		return;
	
	if (p_rect != nil)
		t_stack -> view_configure_with_rect(true, *p_rect);
	else
		t_stack -> view_configure(true);
	
	// The wreshape() invocation occurs as a direct result of a system resize window
	// request. These can occur whilst nested inside a system modal loop thus the normal
	// force unlock which occurs at the root loop does not happen. Therefore we
	// do that here to ensure that a 'lock screen' inside a resizeStack does not cause
	// subsequent resize requests (in the same user resizing action) to not have an
	// effect.
	MCRedrawForceUnlockScreen();

	// Now make sure we force an update screen.
	MCRedrawUpdateScreen();
}

void MCDispatch::enter(Window w)
{
	MCStack *target = findstackd(w);
	if (target != NULL)
		target->enter();
}

void MCDispatch::redraw(Window w, MCRegionRef p_dirty_region)
{
	MCStack *target = findstackd(w);
	if (target == NULL)
		return;

	target -> updatewindow(p_dirty_region);
}

MCFontlist *MCDispatch::getfontlist()
{
	if (fonts == nil)
		fonts = new (nothrow) MCFontlist(MCSystemFonts::open());
	return fonts;
}

MCFontStruct *MCDispatch::loadfont(MCNameRef fname, uint2 size, uint2 style, Boolean printer)
{
	return getfontlist() -> getfont(fname, size, style, printer);
}

MCFontStruct *MCDispatch::loadfontwithhandle(MCSysFontHandle p_handle, MCNameRef p_name)
{
	return getfontlist() -> getfontbyhandle(p_handle, p_name);
}

MCStack *MCDispatch::findstackname(MCNameRef p_name)
{
	if (p_name == nil || MCNameIsEmpty(p_name))
		return NULL;

	MCStack *tstk = stacks;
	if (tstk != NULL)
	{
		do
		{
			MCStack *foundstk;
			if ((foundstk = (MCStack *)tstk->findsubstackname(p_name)) != NULL)
				return foundstk;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}

	tstk = stacks;
	if (tstk != NULL)
	{
		do
		{
			MCStack *foundstk;
			if ((foundstk = (MCStack *)tstk->findstackfile(p_name)) != NULL)
				return foundstk;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}

	if (loadfile(MCNameGetString(p_name), tstk) != IO_NORMAL)
	{
		MCAutoStringRef t_name;
		/* UNCHECKED */ MCStringMutableCopy(MCNameGetString(p_name), &t_name);
		/* UNCHECKED */ MCStringLowercase(*t_name, kMCLocaleBasic);
		
		// Remove all special characters from the input string
		// TODO: what about other 'special' chars added by unicode?
        //  => the unicode chars shouldn't be changed
		MCStringRef t_replace = MCSTR("\r\n\t *?<>/\\()[]{}|'`\"");
        uindex_t t_offset;
		for (uindex_t i = 0; i < MCStringGetLength(*t_name); i++)
		{
			if (MCStringFirstIndexOfChar(t_replace, MCStringGetCharAtIndex(*t_name, i), 0, kMCStringOptionCompareExact, t_offset))
				/* UNCHECKED */ MCStringReplace(*t_name, MCRangeMake(i, 1), MCSTR("_"));
		}
		
		MCAutoStringRef t_name_mc;
		/* UNCHECKED */ MCStringFormat(&t_name_mc, "%@.mc", *t_name);
		if (loadfile(*t_name_mc, tstk) != IO_NORMAL)
		{
			MCAutoStringRef t_name_rev;
			/* UNCHECKED */ MCStringFormat(&t_name_rev, "%@.rev", *t_name);
			if (loadfile(*t_name_rev, tstk) != IO_NORMAL)
				return NULL;
		}
	}

	return tstk;
}

MCStack *MCDispatch::findstackid(uint4 fid)
{
	if (fid == 0)
		return NULL;
	MCStack *tstk = stacks;
	do
	{
		MCStack *foundstk;
		if ((foundstk = (MCStack *)tstk->findsubstackid(fid)) != NULL)
			return foundstk;
		tstk = (MCStack *)tstk->next();
	}
	while (tstk != stacks);
	return NULL;
}

bool MCDispatch::foreachstack(MCStackForEachCallback p_callback, void *p_context)
{
	bool t_continue;
	t_continue = true;
	
	if (stacks)
	{
		MCStack *t_stack;
		t_stack = stacks;
		
		do
		{
			t_continue = t_stack->foreachstack(p_callback, p_context);
			
			t_stack = (MCStack*)t_stack->next();
		}
		while (t_continue && t_stack != stacks);
	}
	
	return t_continue;
}

bool MCDispatch::foreachchildstack(MCStack *p_stack, MCStackForEachCallback p_callback, void *p_context)
{
	bool t_continue;
	t_continue = true;
	
	if (stacks)
	{
		MCStack *t_stack;
		t_stack = stacks;
		
		do
		{
			t_continue = t_stack->foreachchildstack(p_callback, p_context);
			
			t_stack = (MCStack*)t_stack->next();
		}
		while (t_continue && t_stack != stacks);
	}
	
	return t_continue;
}

MCStack *MCDispatch::findstackwindowid(uintptr_t p_win_id)
{
	if (p_win_id == 0)
		return NULL;
	
	if (stacks != NULL)
	{
		MCStack *tstk = stacks;
		do
		{
			MCStack *foundstk;
			if ((foundstk = tstk->findstackwindowid(p_win_id)) != NULL)
				return foundstk;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}
	if (panels != NULL)
	{
		MCStack *tstk = panels;
		do
		{
			MCStack *foundstk;
			if ((foundstk = tstk->findstackwindowid(p_win_id)) != NULL)
				return foundstk;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != panels);
	}

	if (m_transient_stacks != nil)
    {
        MCStack *tstk = m_transient_stacks;
        do
        {
            MCStack *foundstk;
            if ((foundstk = tstk -> findstackwindowid(p_win_id)) != NULL)
                return foundstk;
			tstk = (MCStack *)tstk->next();
        }
        while(tstk != m_transient_stacks);
    }
    
    return NULL;
}

MCStack *MCDispatch::findstackd(Window w)
{
	// IM-2014-07-09: [[ Bug 12225 ]] Use window ID to find stack
	return findstackwindowid(MCscreen->dtouint((Drawable)w));
}

MCObject *MCDispatch::getobjid(Chunk_term type, uint4 inid)
{
	if (stacks != NULL)
	{
		MCStack *tstk = stacks;
		do
		{
			MCObject *optr;
			if ((optr = tstk->getsubstackobjid(type, inid)) != NULL)
				return optr;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}
	return NULL;
}

MCObject *MCDispatch::getobjname(Chunk_term type, MCNameRef p_name)
{
	if (stacks != NULL)
	{
		MCStack *tstk = stacks;
		do
		{
			MCObject *optr;
			if ((optr = tstk->getsubstackobjname(type, p_name)) != NULL)
				return optr;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}

	if (type == CT_IMAGE)
	{
		MCNewAutoNameRef t_image_name;
        uindex_t t_colon;
        t_colon = 0;
        if (MCStringFirstIndexOfChar(MCNameGetString(p_name), ':', 0, kMCCompareExact, t_colon))
			/* UNCHECKED */ t_image_name = MCValueRetain(p_name);
		
		MCImage *iptr = imagecache;
		if (iptr != NULL)
		{
			do
			{
check:
				if (*t_image_name != nil && iptr -> hasname(*t_image_name))
					return iptr;
				if (!iptr->getopened())
				{
					iptr->remove(imagecache);
					delete iptr;
					iptr = imagecache;
					if (iptr == NULL)
						break;
					goto check;
				}
				iptr = (MCImage *)iptr->next();
			}
			while (iptr != imagecache);
		}

        uindex_t t_second_colon;
        if (MCStringFirstIndexOfChar(MCNameGetString(p_name), ':', t_colon, kMCCompareExact, t_second_colon))
		{
            MCExecContext default_ctxt(MCDefaultStackGet(), nil, nil);
            MCExecContext *ctxt = MCScriptCaller::Get();
            if (ctxt == nil)
                ctxt = &default_ctxt;
            default_ctxt . SetTheResultToEmpty();

            MCAutoValueRef t_output;
            MCU_geturl(*ctxt, MCNameGetString(p_name), &t_output);
            // SN-2014-05-09 [[ Bug 12409 ]] Fields in LC 7 fail to display binfile url imagesource
            // isempty is not what we want to use, since it returns false for a cleared result
			if (MCScriptResultIsClear() || MCScriptResultIsEmpty())
            {
                MCAutoDataRef t_data;

                if (MCValueGetTypeCode(*t_output) == kMCValueTypeCodeData)
                {
                    t_data = (MCDataRef)*t_output;
                }
                else
                {
                    MCAutoStringRef t_output_str;
                    /* UNCHECKED */ ctxt -> ConvertToString(*t_output, &t_output_str);
                    
                    if (MCStringIsNative(*t_output_str))
                    {
                        const char_t *t_bytes = MCStringGetNativeCharPtr(*t_output_str);
                        MCDataCreateWithBytes((byte_t*)t_bytes, MCStringGetLength(*t_output_str), &t_data);
                    }
                    else
                    {
                        const unichar_t *t_bytes = MCStringGetCharPtr(*t_output_str);
                        MCDataCreateWithBytes((byte_t*)t_bytes, MCStringGetLength(*t_output_str) * 2, &t_data);
                    }
                }
                
				iptr = new (nothrow) MCImage;
                iptr->appendto(imagecache);
                iptr->SetText(*ctxt, *t_data);
				iptr->setname(*t_image_name);
				return iptr;
			}
		}
	}
	return NULL;
}

MCStack *MCDispatch::gethome()
{
	return stacks;
}

Boolean MCDispatch::ismainstack(MCStack *sptr)
{
	if (stacks != NULL)
	{
		MCStack *tstk = stacks;
		do
		{
			if (tstk == sptr)
				return True;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}
	return False;
}

void MCDispatch::addmenu(MCObject *target)
{
	menu = target->GetHandle();
	target->getcard()->ungrab();
}

void MCDispatch::removemenu()
{
	//  menu->getstack()->mfocus(MCInputGetMouseX(), MCInputGetMouseY()); //disrupts card kfocus
	menu = nil;
}

void MCDispatch::closemenus()
{
	MCObject *t_menu = getmenu();
	if (t_menu != nil)
	{
		MCObjectKeeper t_keeper(t_menu);
		t_menu->closemenu(True, True);
		
		// Closing the menu of a button leaves that the menu object while a
		// message about its menu is on its way, as scripts ask for the
		// menuButton in menuPick. Here nothing is the menu object any more.
		MCMenusForgetMenuObject(t_menu);
	}
}

void MCDispatch::appendpanel(MCStack *sptr)
{
	sptr->appendto(panels);
}

void MCDispatch::removepanel(MCStack *sptr)
{
	sptr->remove(panels);
}

bool MCDispatch::is_transient_stack(MCStack *sptr)
{
	if (m_transient_stacks != NULL)
	{
		MCStack *tstk = m_transient_stacks;
		do
		{
			if (tstk == sptr)
				return true;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != m_transient_stacks);
	}
	return false;
}

void MCDispatch::add_transient_stack(MCStack *sptr)
{
	sptr->appendto(m_transient_stacks);
}

void MCDispatch::remove_transient_stack(MCStack *sptr)
{
    
	sptr->remove(m_transient_stacks);
}

void MCDispatch::timer(MCNameRef p_message, MCParameter *p_parameters)
{
	if (MCNameIsEqualToCaseless(p_message, MCM_internal))
	{
		MCStackSecurityExecutionTimeout();
	}
	else
		MCObject::timer(p_message, p_parameters);
}

///////////////////////////////////////////////////////////////////////////////

bool MCDispatch::loadexternal(MCStringRef p_external)
{
	MCStringRef t_filename;
#if defined(TARGET_SUBPLATFORM_ANDROID)
	extern bool revandroid_loadExternalLibrary(MCStringRef p_external, MCStringRef &r_filename);
	// MW-2013-08-07: [[ ExternalsApiV5 ]] Make sure we only use the leaf name
	//   of the external when loading.
    uindex_t t_slash_index;
    uindex_t t_ext_length = MCStringGetLength(p_external);
    MCStringRef t_external_leaf;
    
	if (MCStringLastIndexOfChar(p_external, '/', t_ext_length, kMCStringOptionCompareExact, t_slash_index))
    {
		if (!MCStringCopySubstring(p_external, MCRangeMakeMinMax(t_slash_index + 1, t_ext_length), t_external_leaf))
            return false;
    }
    else
        t_external_leaf = MCValueRetain(p_external);

	if (!revandroid_loadExternalLibrary(t_external_leaf, t_filename))
    {
        MCValueRelease(t_external_leaf);
		return false;
    }

	// Don't try and load any drivers as externals.
	if (MCStringBeginsWithCString(t_external_leaf, (const char_t *)"db", kMCStringOptionCompareExact))
	{
        MCValueRelease(t_external_leaf);
		MCValueRelease(t_filename);
		return true;
	}
    
    MCValueRelease(t_external_leaf);
#else
    // AL-2015-02-10: [[ SB Inclusions ]] New module loading utility deals with path resolution
    t_filename = MCValueRetain(p_external);
#endif
	
	if (m_externals == nil)
		m_externals = new (nothrow) MCExternalHandlerList;
	
	bool t_loaded;
	t_loaded = m_externals -> Load(t_filename);
	MCValueRelease(t_filename);
	
	if (m_externals -> IsEmpty())
	{
		delete m_externals;
		m_externals = nil;
}

	return t_loaded;
}

///////////////////////////////////////////////////////////////////////////////

// We have three contexts to be concerned with:
//   - text editing : MCField::getactive() != NULL
//   - image editing : MCImage::getactive() != NULL
//   - stack editing
//
// We try each of these in turn, attempting appropriate things in each case.
//
bool MCDispatch::dopaste(MCObject*& r_objptr, bool p_explicit)
{
    // We haven't created a new object as the result of this paste (yet...)
    r_objptr = NULL;

	// MW-2012-03-16: [[ Bug ]] Fetch the current active field since it can be
	//   unset as a result of pasting (due to scrollbarDrag).
	if (MCField *t_field = MCField::getactive())
	{
        // There is an active field so paste the clipboard into it.
        MCParagraph *t_paragraphs;
        t_paragraphs = MCClipboard::GetSystemClipboard()->CopyAsParagraphs(t_field);

		if (t_paragraphs != NULL)
		{
			// (A handler of undoChanged may delete the field)
			MCObjectKeeper t_keeper(t_field);

			// MW-2012-02-16: [[ Bug ]] Bracket any actions that result in
			//   textChanged message by a lock screen pair.
			MCRedrawLockScreen();
			t_field -> pastetext(t_paragraphs, true);
			MCRedrawUnlockScreen();

			// MW-2012-02-08: [[ TextChanged ]] Invoke textChanged as this method
			//   was called as a result of a user action (paste cmd, paste key).
			t_field -> textchanged();
			return true;
		}
	}
	
	MCImage *t_active = MCImage::getactive();
	if (t_active != nil && MCClipboard::GetSystemClipboard()->HasImage())
	{
        // There is a selected image object and there is an image on the
        // clipboard so paste the image into it.
        MCAutoDataRef t_data;
		if (MCClipboard::GetSystemClipboard()->CopyAsImage(&t_data))
        {
            MCExecContext ctxt(nil, nil, nil);

			MCImage *t_image;
			t_image = new (nothrow) MCImage;
			t_image -> open();
			t_image -> openimage();
			t_image -> SetText(ctxt, *t_data);
			t_active -> pasteimage(t_image);
			t_image -> closeimage();
			t_image -> close();

			delete t_image;
			return true; 
		}

		return false;
	}
	
	if (MCDefaultStackGet() != nil && (p_explicit || MCDefaultStackGet() -> gettool(MCDefaultStackGet()) == T_POINTER))
	{
		MCObject *t_objects;
		t_objects = NULL;

        // Lock the clipboard so we have a consistent view while we check for
        // various pasteable data formats.
		MCClipboard::AutoLock t_lock(MCClipboard::GetSystemClipboard());
		if (!t_lock.IsCurrent())
			return false;
        
        // Does the clipboard contain LiveCode objects?
		if (MCClipboard::GetSystemClipboard()->HasLiveCodeObjects())
		{
			MCAutoDataRef t_data;
			if (MCClipboard::GetSystemClipboard()->CopyAsLiveCodeObjects(&t_data))
				t_objects = MCObject::unpickle(*t_data, MCDefaultStackGet());
		}
        // What about image data (limited to the formats LiveCode can understand
        // natively)?
		else if (MCClipboard::GetSystemClipboard()->HasImage())
		{
			MCAutoDataRef t_data;
			if (MCClipboard::GetSystemClipboard()->CopyAsImage(&t_data))
            {
                MCExecContext ctxt(nil, nil, nil);
				
				t_objects = new (nothrow) MCImage(*MCTemplatesGetImage());
				t_objects -> open();
				static_cast<MCImage *>(t_objects) -> SetText(ctxt, *t_data);
				t_objects -> close();
			}
		}
        
        // Let the clipboard update automatically again.
        t_lock.Unlock();

		if (t_objects != NULL)
		{
			MCSelectedObjectsClear(false);
			MCSelectedObjectsSetKept(true);

			// (A handler of the messages about one may delete it, or those before)
			MCObjectHandle t_pasted;
			while(t_objects != NULL)
			{
				MCObject *t_object;
				t_object = t_objects -> remove(t_objects);

				// OXT-Beyond: a handler of the messages about it may delete it, or
				// its card. Then it goes as all that is deleted does.
				bool t_has_no_owner;
				{
					MCObjectKeeper t_keeper(t_object);
					t_object -> paste();

					// OK-2009-04-02: [[Bug 7881]] - Parentscripts broken by cut and pasting object
					if (!t_object -> isdeleted())
						t_object -> resolveparentscript();

					t_has_no_owner = !t_object -> isdeleted() && t_object -> getparent() == NULL;
					if (!t_object -> isdeleted() && !t_has_no_owner)
						t_pasted = t_object;
				}

				if (t_has_no_owner)
					delete t_object;
			}

			MCSelectedObjectsSetKept(false);
			r_objptr = t_pasted . IsValid() ? t_pasted . Get() : nil;
	
			return true;
		}
	}

	return false;
}

// Something was dropped on a field, and that is done with: the field shows the pointer it
// always does. (A handler may have deleted the field meanwhile)
static void finish_drop_on_field(void)
{
	const MCFieldHandle& t_field = MCDragDropGetDropField();
	if (!t_field)
		return;

	t_field -> setstate(False, CS_DRAG_TEXT);
	t_field -> computedrag();
	t_field -> getstack() -> resetcursor(True);
}

void MCDispatch::dodrop(bool p_source)
{
	const MCObjectHandle& t_source = MCDragDropGetSource();
	const MCObjectHandle& t_destination = MCDragDropGetDestination();

	if (!m_drag_end_sent && t_source && (!t_destination || MCDragDropGetAction() == DRAG_ACTION_NONE))
	{
		// We are only the source
		m_drag_end_sent = true;
        
#ifdef WIDGETS_HANDLE_DND
        if (t_source->gettype() == CT_WIDGET)
            MCWidgetGetEventManager()->event_dnd_end(t_source.GetAs<MCWidget>());
        else
#endif
            t_source -> message(MCM_drag_end);

		// OK-2008-10-21 : [[Bug 7316]] - Cursor in script editor follows mouse after dragging to non-LiveCode target.
		// I have no idea why this apparently only happens in the script editor, but this seems to fix it and doesn't seem too risky :)
		// MW-2008-10-28: [[ Bug 7316 ]] - This happens because the script editor is doing stuff with drag messages
		//   causing the default engine behaviour to be overriden. In this case, some things have to happen to the field
		//   when the drag is over. Note that we have to check that the source was a field in this case since we don't
		//   need to do anything if it is not!
		// IM-2014-02-28: [[ Bug 11715 ]] dragsource may have changed or unset after sending message so check for valid ptr
		if (t_source && t_source -> gettype() == CT_FIELD)
		{
			MCField *t_field = t_source.GetAs<MCField>();
			t_field -> setstate(False, CS_DRAG_TEXT);
			t_field -> computedrag();
			t_field -> getstack() -> resetcursor(True);
		}

		return;
	}
	
	if (p_source)
		return;

	// The field it is dropped on, if it is one, and where in its text
	const MCFieldHandle& t_drop_field = MCDragDropGetDropField();
	MCDragDropSetDropField(nil, 0);

	findex_t t_start_index, t_end_index;
	t_start_index = t_end_index = 0;
	if (t_destination && t_destination -> gettype() == CT_FIELD)
	{
		MCField *t_field = t_destination.GetAs<MCField>();
		if (t_field -> getstate(CS_DRAG_TEXT))
			t_field -> locmark(False, False, False, False, True, t_start_index, t_end_index);
		MCDragDropSetDropField(t_field, t_start_index);
	}

	// If source is a field and the engine handled the start of the drag operation
	bool t_auto_source;
	t_auto_source = t_source && t_source -> gettype() == CT_FIELD && t_source -> getstate(CS_SOURCE_TEXT);

	// If dest is a field and the engine handled the accepting of the operation
	bool t_auto_dest;
	t_auto_dest = t_destination && t_destination -> gettype() == CT_FIELD && t_destination -> getstate(CS_DRAG_TEXT);

    // Is the engine handling this drag internally AND the same field is both
    // the source and destination for the drag?
	if (t_auto_source && t_auto_dest && t_source == t_destination)
	{
		// Source and target are the same field
		MCField *t_field = t_source.GetAs<MCField>();

		findex_t t_from_start_index, t_from_end_index;
		t_field -> selectedmark(False, t_from_start_index, t_from_end_index, False);

		// We are dropping in the target selection - so just send the messages and do nothing
		if (t_start_index >= t_from_start_index && t_start_index < t_from_end_index)
		{
			t_field -> message(MCM_drag_drop);
			if (t_source)
				t_source -> message(MCM_drag_end);
			finish_drop_on_field();
			return;
		}

        // Give the script the opportunity to intercept the drop (and to delete
        // the field)
		if (t_field -> message(MCM_drag_drop) != ES_NORMAL && t_drop_field)
		{
			// MW-2012-02-16: [[ Bug ]] Bracket any actions that result in
			//   textChanged message by a lock screen pair.
			MCRedrawLockScreen();

			if (MCDragDropGetAction() == DRAG_ACTION_MOVE)
			{
				// (a script can have emptied the dragData. Then the text stays
				// where it is)
				MCParagraph *t_paragraphs;
				t_paragraphs = MCClipboard::GetSystemDragboard()->CopyAsParagraphs(t_drop_field);
				if (t_paragraphs != nil)
				{
					t_drop_field -> movetext(t_paragraphs, t_start_index);
					Ustruct *us = t_drop_field ? MCUndoGetState(t_drop_field) : nil;
					if (us != nil && us->type == UT_MOVE_TEXT)
						t_drop_field->seltext(us -> ud.text.index, us -> ud.text.index + us->ud.text.newchars, False, True);
				}
			}
			else
			{
				t_drop_field -> seltext(t_start_index, t_start_index, True);

				if (t_drop_field)
					t_drop_field -> pastetext(MCClipboard::GetSystemDragboard()->CopyAsParagraphs(t_drop_field), true);

				Ustruct *us = t_drop_field ? MCUndoGetState(t_drop_field) : nil;
				if (us != nil && us->type == UT_TYPE_TEXT)
					t_drop_field->seltext(t_start_index, t_start_index + us->ud.text.newchars, False, True);
			}

			// MW-2012-02-16: [[ Bug ]] Bracket any actions that result in
			//   textChanged message by a lock screen pair.
			MCRedrawUnlockScreen();
			
			// MW-2012-02-08: [[ TextChanged ]] Invoke textChanged as this method
			//   was called as a result of a user action (result of drop in field).
			if (MCField *t_active_field = MCField::getactive())
				t_active_field -> textchanged();
		}

		finish_drop_on_field();

		return;
	}

	findex_t t_src_start, t_src_end;
	t_src_start = t_src_end = 0;
	if (t_auto_source)
		t_source.GetAs<MCField>()->selectedmark(False, t_src_start, t_src_end, False);

	bool t_auto_drop = t_destination.IsValid();
    if (t_auto_drop)
    {
#ifdef WIDGETS_HANDLE_DND
        if (t_destination->gettype() == CT_WIDGET)
        {
            MCWidgetGetEventManager()->event_dnd_drop(t_destination.GetAs<MCWidget>());
            t_auto_drop = false;
        }
        else
#endif
        {
            t_auto_drop = t_destination -> message(MCM_drag_drop) != ES_NORMAL;
        }
    }

    // Is the engine handling this drag-and-drop operation internally AND both
    // the source and target are fields?
    //
    // There is a case above for if they are the same field so getting here
    // implies that the source and destination are different fields.
	if (t_auto_dest && t_auto_drop && MCClipboard::GetSystemDragboard() != NULL && t_drop_field)
	{
		// MW-2012-02-16: [[ Bug ]] Bracket any actions that result in
		//   textChanged message by a lock screen pair.
		MCRedrawLockScreen();

		// Process an automatic drop action. (The field comes into focus, and
		// a handler of that can delete it)
		t_drop_field -> seltext(t_start_index, t_start_index, True);

        // Convert the clipboard contents to paragraphs
		if (t_drop_field)
			t_drop_field -> pastetext(MCClipboard::GetSystemDragboard()->CopyAsParagraphs(t_drop_field), true);

		Ustruct *us = t_drop_field ? MCUndoGetState(t_drop_field) : nil;
		if (us != nil && us->type == UT_TYPE_TEXT)
			t_drop_field->seltext(t_start_index, t_start_index + us->ud.text.newchars, False, True);
		finish_drop_on_field();
		
		// MW-2012-02-16: [[ Bug ]] Bracket any actions that result in
		//   textChanged message by a lock screen pair.
		MCRedrawUnlockScreen();

		// MW-2012-02-08: [[ TextChanged ]] Invoke textChanged as this method
		//   was called as a result of a user action (drop from different field).
		if (MCField *t_active = MCField::getactive())
			t_active -> textchanged();
	}
	else
		finish_drop_on_field();

	bool t_auto_end;
	if (t_source)
	{
		m_drag_end_sent = true;
#ifdef WIDGETS_HANDLE_DND
        if (t_source->gettype() == CT_WIDGET)
        {
            MCWidgetGetEventManager()->event_dnd_end(t_source.GetAs<MCWidget>());
            t_auto_end = false;
        }
        else
#endif
        {
            t_auto_end = t_source -> message(MCM_drag_end) != ES_NORMAL;
        }
	}
	else
		t_auto_end = false;

	if (t_auto_source && t_auto_end && t_source && MCDragDropGetAction() == DRAG_ACTION_MOVE)
	{
		// MW-2012-02-16: [[ Bug ]] Bracket any actions that result in
		//   textChanged message by a lock screen pair.
		MCRedrawLockScreen();
		MCField *t_field = t_source.GetAs<MCField>();
		// (a handler of the drop may have put less into the field than it had)
		findex_t t_length = t_field->getpgsize(nil) - 1;
		t_src_end = MCMin(t_src_end, t_length);
		if (t_src_start < t_src_end)
			t_field->deletetext(t_src_start, t_src_end);
		MCRedrawUnlockScreen();

		// MW-2012-02-08: [[ TextChanged ]] Invoke textChanged as this method
		//   was called as a result of a user action (move from one field to another).
		if (MCField *t_active = MCField::getactive())
			t_active -> textchanged();
	}
}

////////////////////////////////////////////////////////////////////////////////

void MCDispatch::clearcursors(void)
{
	MCCursorsForgetStandard();

	MCStack *t_stack;
	t_stack = stacks;
	do
	{
		t_stack -> clearcursor();
		t_stack = t_stack -> next();
	}
	while(t_stack != stacks -> prev());
}

////////////////////////////////////////////////////////////////////////////////

void MCDispatch::changehome(MCStack *stack)
{
	MCStack *t_stack;
	t_stack = stacks;
	do
	{
		if (t_stack -> getparent() == stacks)
			t_stack -> setparent(stack);
		t_stack = t_stack -> next();
	}
	while(t_stack != stacks -> prev());

	stack -> setparent(this);
	stack -> totop(stacks);
}

////////////////////////////////////////////////////////////////////////////////

void MCDispatch::flushfonts(void)
{
	delete fonts;
	fonts = nil;

	// OXT-Beyond: the text measure cache (libgraphics/src/context.cpp) keeps
	// each width under the font's handle (a PangoFontDescription's address
	// on Linux, an HFONT on Windows, a CTFontRef on macOS). Deleting the font
	// list frees them all, and MCFontRemap then makes new ones, often at
	// freed addresses of other fonts: a font found widths measured in
	// another, and bold text measured as plain had its words drawn against
	// each other. `start using font file` and `stop using font file` come
	// here, and the IDE loads a font file as Home and Learn open. Emptying
	// the cache costs only measuring again. tools/ci/fontfile_check.py
	MCGraphicsCompact();
}

// AL-2015-02-10: [[ Standalone Inclusions ]] Add functions to fetch relative paths present
//  in the resource mapping array of MCdispatcher.
void MCDispatch::addlibrarymapping(MCStringRef p_mapping)
{
    MCAutoStringRef t_name, t_target;
    MCNewAutoNameRef t_name_as_nameRef;

    if (!MCStringDivideAtChar(p_mapping, ':', kMCStringOptionCompareExact, &t_name, &t_target)
            || !MCNameCreate(*t_name, &t_name_as_nameRef))
        return;

    MCArrayStoreValue(m_library_mapping, false, *t_name_as_nameRef, *t_target);
}

// SN-2015-04-07: [[ Bug 15164 ]] Change p_name to be a StringRef.
bool MCDispatch::fetchlibrarymapping(MCStringRef p_name, MCStringRef& r_path)
{
    MCNewAutoNameRef t_name;
    MCStringRef t_value;

    if (!MCNameCreate(p_name, &t_name))
        return false;

    // m_library_mapping only stores strings (function above)
    if (!MCArrayFetchValue(m_library_mapping, false, *t_name, (MCValueRef&)t_value))
        return false;

    if (MCStringIsEmpty(t_value))
        return false;

    r_path = MCValueRetain(t_value);
    return true;
}

bool MCDispatch::haslibrarymapping(MCStringRef p_name)
{
    MCAutoStringRef t_mapping;
    return fetchlibrarymapping(p_name, &t_mapping);
}

bool MCDispatch::recomputefonts(MCFontRef, bool p_force)
{
    // Call the general recompute function first
    MCObject::recomputefonts(NULL, p_force);
    
    // OXT-Beyond: there is no stack yet while the engine starts, nor while it
    // says why it can't. A setting of the system can change even then.
    if (stacks == NULL)
        return true;

    // Recompute the fonts for all stacks
    MCStack* t_stack = stacks;
    do
    {
        t_stack->recomputefonts(m_font, p_force);
        t_stack = t_stack->next();
    }
    while (t_stack != stacks);
    
    return true;
}
