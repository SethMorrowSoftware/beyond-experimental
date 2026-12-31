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

#include "dispatch.h"
#include "clipboard.h"
#include "currentstacks.h"
#include "exec.h"
#include "field.h"
#include "image.h"
#include "paragraf.h"
#include "redraw.h"
#include "sellst.h"
#include "stack.h"
#include "templateobjects.h"

////////////////////////////////////////////////////////////////////////////////

// We have three contexts to be concerned with:
//   - text editing : OXTField::getactive() != NULL
//   - image editing : OXTImage::getactive() != NULL
//   - stack editing
//
// We try each of these in turn, attempting appropriate things in each case.
//
bool OXTDispatch::dopaste(OXTObject*& r_objptr, bool p_explicit)
{
    // We haven't created a new object as the result of this paste (yet...)
    r_objptr = NULL;

	// MW-2012-03-16: [[ Bug ]] Fetch the current active field since it can be
	//   unset as a result of pasting (due to scrollbarDrag).
	if (OXTField *t_field = OXTField::getactive())
	{
        // There is an active field so paste the clipboard into it.
        OXTParagraph *t_paragraphs;
        t_paragraphs = OXTClipboard::GetSystemClipboard()->CopyAsParagraphs(t_field);

		if (t_paragraphs != NULL)
		{
			// (A handler of undoChanged may delete the field)
			OXTObjectKeeper t_keeper(t_field);

			// MW-2012-02-16: [[ Bug ]] Bracket any actions that result in
			//   textChanged message by a lock screen pair.
			OXTRedrawLockScreen();
			t_field -> pastetext(t_paragraphs, true);
			OXTRedrawUnlockScreen();

			// MW-2012-02-08: [[ TextChanged ]] Invoke textChanged as this method
			//   was called as a result of a user action (paste cmd, paste key).
			t_field -> textchanged();
			return true;
		}
	}
	
	OXTImage *t_active = OXTImage::getactive();
	if (t_active != nil && OXTClipboard::GetSystemClipboard()->HasImage())
	{
        // There is a selected image object and there is an image on the
        // clipboard so paste the image into it.
        OXTAutoDataRef t_data;
		if (OXTClipboard::GetSystemClipboard()->CopyAsImage(&t_data))
        {
            OXTExecContext ctxt(nil, nil, nil);

			OXTImage *t_image;
			t_image = new (nothrow) OXTImage;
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
	
	if (OXTDefaultStackGet() != nil && (p_explicit || OXTDefaultStackGet() -> gettool(OXTDefaultStackGet()) == T_POINTER))
	{
		OXTObject *t_objects;
		t_objects = NULL;

        // Lock the clipboard so we have a consistent view while we check for
        // various pasteable data formats.
		OXTClipboard::AutoLock t_lock(OXTClipboard::GetSystemClipboard());
		if (!t_lock.IsCurrent())
			return false;
        
        // Does the clipboard contain LiveCode objects?
		if (OXTClipboard::GetSystemClipboard()->HasLiveCodeObjects())
		{
			OXTAutoDataRef t_data;
			if (OXTClipboard::GetSystemClipboard()->CopyAsLiveCodeObjects(&t_data))
				t_objects = OXTObject::unpickle(*t_data, OXTDefaultStackGet());
		}
        // What about image data (limited to the formats LiveCode can understand
        // natively)?
		else if (OXTClipboard::GetSystemClipboard()->HasImage())
		{
			OXTAutoDataRef t_data;
			if (OXTClipboard::GetSystemClipboard()->CopyAsImage(&t_data))
            {
                OXTExecContext ctxt(nil, nil, nil);
				
				t_objects = new (nothrow) OXTImage(*OXTTemplatesGetImage());
				t_objects -> open();
				static_cast<OXTImage *>(t_objects) -> SetText(ctxt, *t_data);
				t_objects -> close();
			}
		}
        
        // Let the clipboard update automatically again.
        t_lock.Unlock();

		if (t_objects != NULL)
		{
			OXTSelectedObjectsClear(false);
			OXTSelectedObjectsSetKept(true);

			// (A handler of the messages about one may delete it, or those before)
			OXTObjectHandle t_pasted;
			while(t_objects != NULL)
			{
				OXTObject *t_object;
				t_object = t_objects -> remove(t_objects);

				// OXT-Beyond: a handler of the messages about it may delete it, or
				// its card. Then it goes as all that is deleted does.
				bool t_has_no_owner;
				{
					OXTObjectKeeper t_keeper(t_object);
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

			OXTSelectedObjectsSetKept(false);
			r_objptr = t_pasted . IsValid() ? t_pasted . Get() : nil;
	
			return true;
		}
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////
