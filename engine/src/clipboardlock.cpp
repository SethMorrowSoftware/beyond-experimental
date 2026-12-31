/* Copyright (C) 2015 LiveCode Ltd.
 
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

#include "clipboard.h"
#include "exec.h"
#include "exec-pasteboard.h"

////////////////////////////////////////////////////////////////////////////////

// The lock of a clipboard: while somebody has it, what is on the clipboard stays as it is, and
// what is put there goes to the system when the last one unlocks it

bool OXTClipboard::Lock(bool p_skip_pull) const
{
    // Increase the lock count. If it moves from zero to one, update the
    // contents of this clipboard.
    //
    // TODO: atomic operations
    if (m_lock_count++ == 0 && !p_skip_pull)
    {
        return PullUpdates();
    }
    
    return true;
}

bool OXTClipboard::Unlock() const
{
    OXTAssert(m_lock_count > 0);
    // Decrement the lock count. If it moves from one to zero, push any changes
    // out to the underlying OS clipboard.
    //
    // TODO: atomic operations
    if (--m_lock_count == 0)
    {
        return PushUpdates();
    }
    
    return true;
}

bool OXTClipboard::IsLocked() const
{
    return m_lock_count != 0;
}

bool OXTClipboard::PullUpdates() const
{
    // If ownership has changed, the private clipboard data needs to be cleared
	if (!this->IsDragboard() && !m_clipboard->IsOwned())
		const_cast<OXTClipboard*>(this)->ClearPrivateData();
	
	// Pass on the request
    return m_clipboard->PullUpdates();
}

bool OXTClipboard::PushUpdates() const
{
    // Pass on the request. (It is the underlying clipboard that knows whether
    // it has been changed: its items are changed without this one, too.)
    return m_clipboard->PushUpdates();
}

void OXTClipboard::ClearPrivateData()
{
    m_private_data.Reset();
}

////////////////////////////////////////////////////////////////////////////////

// How many of the scripts' locks of the clipboard are still to be unlocked
static uindex_t s_clipboard_locks;

void OXTPasteboardInitialize(void)
{
	s_clipboard_locks = 0;
}

void OXTPasteboardUnlockClipboardFully(void)
{
	while (s_clipboard_locks > 0)
	{
		s_clipboard_locks--;
		OXTClipboard::GetSystemClipboard()->Unlock();
	}
}

void OXTPasteboardExecLockClipboard(OXTExecContext& ctxt)
{
    // Lock the main clipboard. This has the side-effect of pulling updates.
    OXTClipboard::GetSystemClipboard()->Lock();
    s_clipboard_locks++;
    
    // The script finds these contents until it unlocks the clipboard
    OXTClipboard::GetSystemClipboard()->GetRawClipboard()->KeepContents();
}

void OXTPasteboardExecUnlockClipboard(OXTExecContext& ctxt)
{
    // Unlock the main clipboard. This will push any changes to the system.
    if (s_clipboard_locks > 0)
    {
        s_clipboard_locks--;
        OXTClipboard::GetSystemClipboard()->Unlock();
    }
}

////////////////////////////////////////////////////////////////////////////////
