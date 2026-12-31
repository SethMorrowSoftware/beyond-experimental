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
   Seth Morrow (2026), Emily-Elizabeth Howard (2026) and Tom Perry (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "aclip.h"
#include "actions.h"
#include "card.h"
#include "cardlst.h"
#include "debug.h"
#include "globals.h"
#include "group.h"
#include "messagepath.h"
#include "object.h"
#include "parentscript.h"
#include "scriptcontexts.h"
#include "stack.h"
#include "uidc.h"
#include "vclip.h"

////////////////////////////////////////////////////////////////////////////////

// What happens when an object is deleted: whoever knows it forgets it, and its memory is given
// back when nothing can use it any more.

void OXTObject::removereferences()
{
    if (m_in_id_cache)
        getstack()->uncacheobjectbyid(this);
    
    OXTscreen->cancelmessageobject(this, NULL);
    OXTMessagePathForgetObject(this);
    
    // MW-2009-11-03: Clear all current breakpoints for this object
    OXTDebugger::ForgetObject(this);
    
    // If the object is marked as being used as a parentScript, flush the parentScript
    // table so we don't get any dangling pointers.
    if (m_script . IsBehavior())
    {
        OXTParentScript::FlushObject(this);
        m_script . SetIsBehavior(false);
    }
    
    // This object is in the process of being deleted; invalidate any weak refs
    // and prevent any new ones from being created.
    m_weak_proxy->Clear();
    m_weak_proxy = nil;
}

////////////////////////////////////////////////////////////////////////////////

// The engine has a tendency to store pointers to objects on the stack and other
// 'temporary' places as script executes. This means that it is unsafe to delete
// an object unless we are sure that there is no pointer to it on the stack.
//
// The culprit for the stack pointers is the event handling code. Thus, whether
// or not we can safely delete an object depends which event it was created in
// response to. More specifically, if an object was created as a result of a wait
// which is older than the current wait, then its deletion must be deferred because
// it might be the target or events being handled in the current wait.

struct OXTDeletedObjectPool
{
    uindex_t references;
    OXTDeletedObjectPool *parent;
    OXTObject *to_delete;
    bool defunct : 1;
};

static OXTDeletedObjectPool *OXTsparedeletedobjectpool = nil;
static OXTDeletedObjectPool *OXTdeletedobjectpool = nil;
static OXTDeletedObjectPool *OXTrootdeletedobjectpool = nil;
static uint32_t OXTdeletedobjectpoolfreezedepth = 0;

static void OXTDeletedObjectsDrainPool(bool p_force);

static bool OXTDeletedObjectPoolCreate(OXTDeletedObjectPool*& r_pool)
{
    OXTDeletedObjectPool *t_pool;
    if (OXTsparedeletedobjectpool != nil)
    {
        t_pool = OXTsparedeletedobjectpool;
        OXTsparedeletedobjectpool = nil;
        
        t_pool -> references = 0;
        t_pool -> parent = nil;
        t_pool -> to_delete = nil;
        t_pool -> defunct = false;
    }
    else if (!OXTMemoryNew(t_pool))
        return false;
    
    r_pool = t_pool;
    
    return true;
}

static void OXTDeletedObjectPoolDestroy(OXTDeletedObjectPool *p_pool)
{
    p_pool -> parent -> references -= 1;

    if (OXTsparedeletedobjectpool == nil)
    {
        OXTsparedeletedobjectpool = p_pool;
        return;
    }
    
    OXTMemoryDelete(p_pool);
}

static OXTDeletedObjectPool* OXTDeletedObjectPoolCleanup(OXTDeletedObjectPool *p_pool)
{
	while (p_pool != nil && p_pool->defunct && p_pool->references == 0)
	{
		OXTDeletedObjectPool *t_this_pool = p_pool;
		p_pool = p_pool->parent;
		OXTDeletedObjectPoolDestroy(t_this_pool);
	}
	
	return p_pool;
}

/* Release the given pool. If the pool becomes unreferenced as a result,
 * it and any defunct unreferenced ancestors are destroyed. */
static void OXTDeletedObjectPoolRelease(OXTDeletedObjectPool *p_pool)
{
	if (p_pool == nil)
		return;
	
	p_pool->references -= 1;
	
	OXTDeletedObjectPoolCleanup(p_pool);
}

/* Mark the given pool as defunct, destroying it (and any defunct, unreferenced
 * ancestors) if it is unreferenced. */
static void OXTDeletedObjectPoolMakeDefunct(OXTDeletedObjectPool* p_pool)
{
	if (p_pool == nil)
		return;
	
	p_pool->defunct = true;
	
	OXTDeletedObjectPoolCleanup(p_pool);
}

/* Release the given object pool, and return the nearest non-defunct ancestor.
 * Any intermediate, unreferenced, defunct pools are destroyed. */
static OXTDeletedObjectPool* OXTDeletedObjectPoolUnwind(OXTDeletedObjectPool *p_pool)
{
	if (p_pool == nil)
		return nil;
	
	p_pool->references -= 1;
	
	p_pool = OXTDeletedObjectPoolCleanup(p_pool);
	
	while (p_pool != nil && p_pool->defunct)
		p_pool = p_pool->parent;
	
	return p_pool;
}

void OXTDeletedObjectsSetup(void)
{
    // Setup occurs before the outer wait loop so if we get here we should not
    // have a deletedobjectpool.
    OXTAssert(OXTdeletedobjectpool == nil);
	
	// First create the root object pool - this is only drained right at the end
	// and will only ever temporarily contain objects which have deletion suspended
	// whilst they are executing.
    if (!OXTMemoryNew(OXTrootdeletedobjectpool))
        return;
	
	// Now create the root object pool which is drained during the top-level
	// event loop.
	if (!OXTMemoryNew(OXTdeletedobjectpool))
		return;
	
	// Set the references to 2 - this is the reference from the active deleted object
	// pool list, and the reference from the OXTrootdeletedobjectpool var. This stops
	// the root pool getting flushed.
	OXTrootdeletedobjectpool -> references = 2;
	OXTdeletedobjectpool -> parent = OXTrootdeletedobjectpool;
}

// OXT-Beyond: every object that was deleted goes, as nothing runs any more that may still use
// one. The pool stays: what has not been deleted counts in it.
void OXTDeletedObjectsDrainAll(void)
{
	// This occurs in X_close and can occur whilst inside a nested wait.
	// In particular, on Mac the NSApp willTerminate method will never return
	// meaning there are inbalanced waits on the stack. Therefore, we must
	// 'LeaveWait' until the OXTdeletedobjetpool is the root pool.
	while(OXTdeletedobjectpool -> parent != nil)
		OXTDeletedObjectsLeaveWait(true);
	
    // Ensure all objects in the pool are deleted.
    OXTDeletedObjectsDrainPool(true);
}

void OXTDeletedObjectsTeardown(void)
{
	// Teardown should always happen (at some point) after Setup so we
	// should always have a pool to deal with.
	OXTAssert(OXTdeletedobjectpool != nil);
	
	OXTDeletedObjectsDrainAll();
    
    OXTMemoryDelete(OXTrootdeletedobjectpool);
    OXTrootdeletedobjectpool = nil;
    
    if (OXTsparedeletedobjectpool != nil)
    {
        OXTMemoryDelete(OXTsparedeletedobjectpool);
        OXTsparedeletedobjectpool = nil;
    }
}

void OXTDeletedObjectsFreezePool(void)
{
    OXTdeletedobjectpoolfreezedepth += 1;
}

void OXTDeletedObjectsThawPool(void)
{    
    OXTdeletedobjectpoolfreezedepth -= 1;
}

void OXTDeletedObjectsEnterWait(bool p_dispatching)
{
    // If the current pool is frozen, do nothing
    if (OXTdeletedobjectpoolfreezedepth > 0)
        return;
    
    // If this isn't a dispatching wait, then no objects can be created.
    if (!p_dispatching)
        return;
    
    // First drain any objects in the current pool.
    OXTDeletedObjectsDoDrain();
    
    // Fetch the spare object pool if there is one, otherwise allocate a new
    // one.
    OXTDeletedObjectPool *t_pool;
    if (!OXTDeletedObjectPoolCreate(t_pool))
        return;
    t_pool -> parent = OXTdeletedobjectpool;
    t_pool -> references = 0;
    t_pool -> to_delete = nil;
    t_pool -> defunct = false;
    
    // Reference the parent pool.
    t_pool -> parent -> references += 1;
    
    // Reference the new pool.
    OXTdeletedobjectpool = t_pool;
}

void OXTDeletedObjectsLeaveWait(bool p_dispatching)
{
    // If the current pool is frozen, do nothing
    if (OXTdeletedobjectpoolfreezedepth > 0)
        return;
    
    // If this isn't a dispatching wait, then no objects can be created.
    if (!p_dispatching)
        return;
    
    // Drain any objects in the pool.
    OXTDeletedObjectsDoDrain();
    
    // Make the parent pool the current one.
    OXTDeletedObjectPool *t_pool;
    t_pool = OXTdeletedobjectpool;
    OXTdeletedobjectpool = OXTdeletedobjectpool -> parent;
    
    // OXT-Beyond: objects still in use stay to be deleted; they go to the
    // pool that is current now, because a defunct pool is destroyed
    // without its objects.
    while (t_pool -> to_delete != nil)
    {
        OXTObject *t_object;
        t_object = t_pool -> to_delete -> remove(t_pool -> to_delete);
        t_object -> appendto(OXTdeletedobjectpool -> to_delete);
    }
    
    // The previous pool is now defunct.
    OXTDeletedObjectPoolMakeDefunct(t_pool);
    
    // Now drain any objects which have accumulated in this pool.
    OXTDeletedObjectsDoDrain();
}

// OXT-Beyond: true if an object of the list (a group's controls, or a
// stack's cards, controls, clips or substacks), or one that it would destroy
// with it, is in use (see OXTDeletedObjectIsInUse).
static bool OXTDeletedObjectIsInUse(OXTObject *p_object);
template<typename T>
static bool OXTDeletedObjectListIsInUse(T *p_list)
{
    if (p_list == nil)
        return false;
    T *t_object = p_list;
    do
    {
        if (OXTDeletedObjectIsInUse(t_object))
            return true;
        t_object = t_object -> next();
    }
    while (t_object != p_list);
    return false;
}

// OXT-Beyond: true if the object, or one that its destructor destroys with
// it, is handling a message: OXTObject::message suspends the deletion of its
// object until the message is done. The object itself is safe already
// (suspending moves it to its pool's parent, which is not drained until
// the wait that holds the message ends), but a group's destructor deletes
// its controls, and a stack's its cards, controls and substacks, whatever
// they are doing. So a control whose message went on to a script that
// deleted its group, made in the same wait, was freed under that message
// and used after the free when it returned (mwieder,
// openxtalk.org: rc.6.10 crashed on the Mac when a breakpoint was turned
// off in the Script Editor's Breakpoints pane, whose click rebuilds the
// pane; at a breakpoint the debugger freezes the pool, so the pane's
// controls are all in the current one).
//
// And an audio or a video clip can delete the stack that it is in while a
// handler of its own runs: OXTStack::isdeletable refuses that for a card and a
// control, but has never looked at the clips. The clip is in use then, however
// its handler was called.
static bool OXTDeletedObjectIsInUse(OXTObject *p_object)
{
    if (p_object -> getdeletionissuspended() || p_object -> getscriptdepth() != 0)
        return true;

    switch (p_object -> gettype())
    {
        case CT_GROUP:
            return OXTDeletedObjectListIsInUse(static_cast<OXTGroup *>(p_object) -> getfirstcontrol());

        case CT_STACK:
        {
            OXTStack *t_stack = static_cast<OXTStack *>(p_object);
            return OXTDeletedObjectListIsInUse(t_stack -> getcards()) ||
                   OXTDeletedObjectListIsInUse(t_stack -> getcontrols()) ||
                   OXTDeletedObjectListIsInUse(t_stack -> getaudioclips()) ||
                   OXTDeletedObjectListIsInUse(t_stack -> getvideoclips()) ||
                   OXTDeletedObjectListIsInUse(t_stack -> getsubstacks());
        }

        default:
            return false;
    }
}

// OXT-Beyond: an object that would be destroyed now, if it were not in use or
// kept. For scripts it is gone, so what they can still see of it must go: go
// back and pop card would count the cards of such a stack.
static void OXTDeletedObjectIsKept(OXTObject *p_object)
{
    if (p_object -> gettype() == CT_STACK)
        OXTRecentCardsForgetStack(static_cast<OXTStack *>(p_object));
}

// Delete the objects in the current pool. An object in use (see above)
// stays in the pool, to be deleted by a drain after its message is done
// (OXTDeletedObjectsOnObjectResumeDeletion schedules one), unless p_force:
// the engine is shutting down, and deletes everything, as it always did.
static void OXTDeletedObjectsDrainPool(bool p_force)
{
    if (OXTdeletedobjectpool -> to_delete == nil)
        return;
    
    // Actually delete all objects from the pool.
    OXTObject *t_in_use = nil;
    while(OXTdeletedobjectpool -> to_delete != nil)
    {
        OXTObject *t_object;
        t_object = OXTdeletedobjectpool -> to_delete -> remove(OXTdeletedobjectpool -> to_delete);
        if (!p_force && OXTDeletedObjectIsInUse(t_object))
        {
            OXTDeletedObjectIsKept(t_object);
            t_object -> appendto(t_in_use);
        }
        else
            delete t_object;
    }
    OXTdeletedobjectpool -> to_delete = t_in_use;
}

void OXTDeletedObjectsDoDrain(void)
{
    OXTDeletedObjectsDrainPool(false);
}

void OXTDeletedObjectsOnObjectCreated(OXTObject *p_object)
{
    OXTdeletedobjectpool -> references += 1;
    p_object -> setdeletedobjectpool(OXTdeletedobjectpool);
	p_object -> setdeletionissuspended(false);
}

void OXTDeletedObjectsOnObjectDeleted(OXTObject *p_object)
{
    OXTDeletedObjectPool *t_pool;
    t_pool = p_object -> getdeletedobjectpool();
    if (t_pool == nil)
        return;
    
    // Unreference the pool.
    p_object -> setdeletedobjectpool(nil);
    t_pool = OXTDeletedObjectPoolUnwind(t_pool);
    
    // We now have a pool in which to place the object.
    p_object -> appendto(t_pool -> to_delete);
    
    // If the pool is the current one, then schedule a drain.
    if (t_pool == OXTdeletedobjectpool)
        OXTActionsSchedule(kOXTActionsDrainDeletedObjects);
    
    // OXT-Beyond: but for what keeps it (OXTObjectKeeper), this one would be in
    // the current pool
    else if (p_object -> getdeletionissuspended() && t_pool == OXTdeletedobjectpool -> parent)
        OXTDeletedObjectIsKept(p_object);
}

void OXTDeletedObjectsOnObjectDestroyed(OXTObject *p_object)
{
    OXTDeletedObjectPool *t_pool;
    t_pool = p_object -> getdeletedobjectpool();
    if (t_pool == nil)
        return;
    
    OXTDeletedObjectPoolRelease(t_pool);
}

void OXTDeletedObjectsOnObjectSuspendDeletion(OXTObject *p_object, void*& r_deletion_cookie)
{
	if (p_object -> getdeletionissuspended())
	{
		r_deletion_cookie = nil;
		return;
	}
	
	OXTDeletedObjectPool *t_pool;
	t_pool = p_object -> getdeletedobjectpool();
	
	OXTAssert(t_pool != nil && t_pool -> parent != nil);
	
	// Reference parent pool to prevent deletion.
	t_pool->parent->references += 1;
	
	r_deletion_cookie = t_pool;
	p_object -> setdeletedobjectpool(t_pool -> parent);
	p_object -> setdeletionissuspended(true);
}

void OXTDeletedObjectsOnObjectResumeDeletion(OXTObject *p_object, void *p_deletion_cookie, bool p_free_now)
{
	if (p_deletion_cookie == nil)
		return;
	
	OXTDeletedObjectPool *t_pool = (OXTDeletedObjectPool*)p_deletion_cookie;
	OXTDeletedObjectPool *t_current_pool = p_object->getdeletedobjectpool();
	
	if (t_current_pool != nil)
	{
		// Restore the link to the saved deleted object pool, removing any reference
		//    to the pool currently set on the object.
		OXTDeletedObjectPoolRelease(t_current_pool);

		p_object -> setdeletedobjectpool(t_pool);
	}
	else
	{
		// OXT-Beyond: this is where it was put (OXTDeletedObjectsOnObjectDeleted)
		OXTDeletedObjectPool *t_put_into = t_pool->parent;
		while (t_put_into->defunct)
			t_put_into = t_put_into->parent;

		// If the current pool is nil then the object must have been deleted, so
		//    remove the reference to the saved deleted object pool.
		t_pool = OXTDeletedObjectPoolUnwind(t_pool);

		if (p_free_now && t_pool != t_put_into)
		{
			p_object->remove(t_put_into->to_delete);
			p_object->appendto(t_pool->to_delete);
		}
	}
	
	p_object -> setdeletionissuspended(false);
	
	OXTDeletedObjectsOnObjectNoLongerInUse();
}

// OXT-Beyond: a deleted object may have been left in the pool while another
// one was handling its message, or ran a handler (OXTDeletedObjectIsInUse);
// delete it now.
void OXTDeletedObjectsOnObjectNoLongerInUse(void)
{
	if (OXTdeletedobjectpool -> to_delete != nil)
		OXTActionsSchedule(kOXTActionsDrainDeletedObjects);
}

OXTObjectDeletion *OXTObjectDeletion::s_innermost = nullptr;

OXTObjectDeletion::OXTObjectDeletion(OXTObject *p_object)
	: m_object(p_object), m_count(0), m_takes(false), m_outer(s_innermost)
{
	s_innermost = this;
}

OXTObjectDeletion::~OXTObjectDeletion(void)
{
	s_innermost = m_outer;
}

bool OXTObjectDeletion::hassent(OXTNameRef p_message) const
{
	for (uindex_t i = 0; i < m_count; i++)
		if (m_sent[i] == p_message)
			return true;
	return false;
}

bool OXTObjectDeletion::sends(OXTObject *p_object, OXTNameRef p_message)
{
	OXTObjectDeletion *t_deletion = s_innermost;
	while (t_deletion != nullptr && t_deletion->m_object != p_object)
		t_deletion = t_deletion->m_outer;
	if (t_deletion == nullptr)
		return true;

	for (const OXTObjectDeletion *t_outer = t_deletion->m_outer; t_outer != nullptr; t_outer = t_outer->m_outer)
		if (t_outer->m_object == p_object && t_outer->hassent(p_message))
			return false;

	if (!t_deletion->hassent(p_message))
	{
		OXTAssert(t_deletion->m_count < kMaxMessages);
		t_deletion->m_sent[t_deletion->m_count++] = p_message;
	}
	return true;
}

void OXTObjectDeletion::message(OXTNameRef p_message)
{
	if (sends(m_object, p_message))
		m_object->message(p_message);
}

bool OXTObjectDeletion::takes(void)
{
	if (m_object->isdeleted())
		return false;

	for (const OXTObjectDeletion *t_outer = m_outer; t_outer != nullptr; t_outer = t_outer->m_outer)
		if (t_outer->m_object == m_object && t_outer->m_takes)
			return false;

	m_takes = true;
	return true;
}

void OXTObjectKeeper::keep(OXTObject *p_object, Deleted p_deleted)
{
	if (p_object == nullptr || p_object->isdeleted())
		return;

	void *t_cookie;
	OXTDeletedObjectsOnObjectSuspendDeletion(p_object, t_cookie);
	if (t_cookie == nullptr)
		return;

	Kept *t_kept = new (nothrow) Kept;
	if (t_kept == nullptr)
	{
		OXTDeletedObjectsOnObjectResumeDeletion(p_object, t_cookie);
		return;
	}
	t_kept->object = p_object;
	t_kept->cookie = t_cookie;
	t_kept->deleted = p_deleted;
	t_kept->next = m_kept;
	m_kept = t_kept;
}

OXTObjectKeeper::~OXTObjectKeeper(void)
{
	while (m_kept != nullptr)
	{
		Kept *t_kept = m_kept;
		m_kept = t_kept->next;
		OXTDeletedObjectsOnObjectResumeDeletion(t_kept->object, t_kept->cookie, t_kept->deleted == kIsFreed);
		delete t_kept;
	}
}

OXTOwnersKeeper::OXTOwnersKeeper(OXTObject *p_object)
	: OXTObjectKeeper(nullptr)
{
	OXTObject *t_object = p_object;
	while (t_object->gettype() != CT_STACK
	        && (t_object = t_object->getparent()) != nullptr)
		keep(t_object);
}

////////////////////////////////////////////////////////////////////////////////
