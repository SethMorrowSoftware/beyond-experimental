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

#include "button.h"
#include "card.h"
#include "exec.h"
#include "field.h"
#include "globals.h"
#include "inputstate.h"
#include "mctheme.h"
#include "stack.h"
#include "templateobjects.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// A stack that is the menu of a button: one that the engine makes from the lines of the button, or
// one of its own that a script names (the menuName). The keys that choose from it.

void MCStack::createmenu(MCControl *nc, uint2 width, uint2 height)
{
	// MW-2014-03-12: [[ Bug 11914 ]] Mark the stack as an engine menu.
	m_is_menu = true;

	allowmessages(False);
	flags &= ~F_RESIZABLE;
	rect.width = minwidth = maxwidth = width;
	rect.height = minheight = maxheight = height;
	controls = nc;
	curcard = cards = MCTemplatesGetCard()->clone(False, False);
	curcard->allowmessages(False);
	curcard->setsprop(P_SHOW_BORDER, MCSTR(MCtruestring));
	setsprop(P_COLORS, kMCEmptyString);
	if (nc->gettype() == CT_FIELD && IsMacLFAM())
	{
		curcard->setsprop(P_BORDER_WIDTH, MCSTR("0"));
		uint2 i;
		MCObject *tparent = getparent();
#if defined(_MACOSX) /* OXT-TOM: macOS */
		if  (!tparent->getcindex(DI_BACK, i) && !tparent->getpindex(DI_BACK,i))
		{
			// tperry 7-12-2025 -- Use dark background for menu windows in dark mode
			// This fixes ComboBox popup menu white background in dark mode
#ifdef _MAC_DESKTOP
			extern bool MCPlatformGetSystemAppearanceIsDark(void);
			if (MCPlatformGetSystemAppearanceIsDark())
				setsprop(P_BACK_COLOR,  MCSTR("61,61,61"));  // Dark gray for dark mode
			else
#endif
				setsprop(P_BACK_COLOR,  MCSTR("255,255,255"));  // White for light mode
		}
#else /* OXT-TOM: Windows */
		if  (!tparent->getcindex(DI_BACK, i) && !tparent->getpindex(DI_BACK,i))
			setsprop(P_BACK_COLOR,  MCSTR("255,255,255"));
#endif /* OXT-TOM */
	}
	else
		if ((nc->gettype() == CT_FIELD && MCThemeGetLook() != LF_MOTIF)
		        || IsMacLF() || (MCThemeGetCurrent() && MCThemeGetCurrent()->getthemeid() == LF_NATIVEWIN))
		{
			curcard->setsprop(P_BORDER_WIDTH, MCSTR("1"));
			if (IsMacLF() || nc->gettype() == CT_FIELD || (MCThemeGetCurrent() && MCThemeGetCurrent()->getthemeid() == LF_NATIVEWIN))
				curcard->setsprop(P_3D, MCSTR(MCfalsestring));
		}
	
	if ( nc->gettype() != CT_FIELD && (MCThemeGetCurrent() && MCThemeGetCurrent()->getthemeid() == LF_NATIVEWIN))
	{
		uint2 i;
		MCObject *tparent = getparent();

		if  (!tparent->getcindex(DI_BACK, i) && !tparent->getpindex(DI_BACK,i))
        {
            MCAutoStringRef colorbuf;
            MCThemeGetCurrent()->getmenucolor(WCOLOR_BACK, &colorbuf);
			setsprop(P_BACK_COLOR, *colorbuf);
        }
		if  (!tparent->getcindex(DI_BORDER, i) && !tparent->getpindex(DI_BORDER,i))
        {
            MCAutoStringRef colorbuf;
            MCThemeGetCurrent()->getmenucolor(WCOLOR_BORDER, &colorbuf);
			setsprop(P_BORDER_COLOR, *colorbuf);
        }
		if  (!tparent->getcindex(DI_FORE, i) && !tparent->getpindex(DI_FORE,i))
        {
            MCAutoStringRef colorbuf;
            MCThemeGetCurrent()->getmenucolor(WCOLOR_TEXT, &colorbuf);
			setsprop(P_FORE_COLOR, *colorbuf);
        }
		if  (!tparent->getcindex( DI_HILITE, i) && !tparent->getpindex( DI_HILITE,i))
        {
            MCAutoStringRef colorbuf;
            MCThemeGetCurrent()->getmenucolor(WCOLOR_HILIGHT, &colorbuf);
			setsprop(P_HILITE_COLOR, *colorbuf);
        }
	}

	cards->setparent(this);
	updatecardsize();
	
	MCControl *cptr = nc;
	do
	{
		cptr->setid(newid());
		cptr->allowmessages(False);
		cards->newcontrol(cptr, False);
		cptr = (MCControl *)cptr->next();
	}
	while (cptr != nc);
}

void MCStack::menuset(uint2 button, uint2 defy)
{
	MCButton *bptr = (MCButton *)curcard->getnumberedchild(button, CT_BUTTON, CT_UNDEFINED);
	if (bptr == NULL)
	{
		lasty = defy;
		return;
	}
	MCRectangle trect = bptr->getrect();
	lasty = trect.y + (trect.height >> 1);
}

void MCStack::menumup(uint2 which, MCStringRef &r_string, uint2 &selline)
{
	// The original behaviour of this function interprets an empty string and
	// the null string as different things: the empty string means that the
	// function succeeded but there is no text while the null string indicates
	// that no menu handled the key event.
	r_string = nil;
	// IM-2014-08-06: [[ Bug 13059 ]] menumup() can be called on pop-up menu stacks
	// configured through menuname so remove check for m_is_menu
	{
        MCControl *focused = curcard->getmfocused();
        if (focused == NULL)
            focused = curcard->getkfocused();
        MCButton *bptr = (MCButton *)focused;
        if (focused != NULL && (focused->gettype() == CT_FIELD
                                || (focused->gettype() == CT_BUTTON
                                    && bptr->getmenumode() != WM_CASCADE)))
        {
            bool t_has_tags = bptr->getmenuhastags();
            
            MCExecContext ctxt(this, nil, nil);
            MCAutoStringRef t_label;
            MCStringRef t_name = nil;
            if (focused -> gettype() == CT_FIELD)
			/* UNCHECKED */ static_cast<MCField *>(focused) -> selectedtext(&t_label);
            else
                focused->getstringprop(ctxt, 0, P_LABEL, true, &t_label);
            t_name = MCNameGetString(focused->getname());
            if (!MCStringIsEmpty(t_name) && t_has_tags)
                r_string = MCValueRetain(t_name);
            else
                r_string = MCValueRetain(*t_label);
            
            /*		{
             // If the name exists, use it in preference to the label
             if (t_has_tags && !MCStringIsEqualTo(*t_label, t_name, kMCStringOptionCompareExact))
             r_string = MCValueRetain(t_name);
             else
             r_string = MCValueRetain(*t_label);
             }*/
            
            if (focused->gettype() == CT_FIELD)
            {
                MCField *f = (MCField *)focused;
                selline = f->hilitedline();
			}
			else
				curcard->count(CT_LAYER, CT_UNDEFINED, focused, selline, True);
		}
	}
	curcard->mup(which, false);
}

void MCStack::menukdown(MCStringRef p_string, KeySym key, MCStringRef &r_string, uint2 &selline)
{
	r_string = nil;
	// MW-2014-03-12: [[ Bug 11914 ]] Only do internal menu actions if this is an
	//   engine menu.
	if (m_is_menu)
	{
        MCControl *kfocused = curcard->getkfocused();
        if (kfocused != NULL)
        {
            // OK-2010-03-08: [[Bug 8650]] - Check its actually a button before casting,
            // with combo boxes on OS X this will be a field.
            if (kfocused ->gettype() == CT_BUTTON && ((MCButton*)kfocused)->getmenuhastags())
            {
                r_string = MCValueRetain(MCNameGetString(kfocused->getname()));
            }
            else
            {
                MCAutoStringRef t_string;
                MCExecContext ctxt(this, nil, nil);
                kfocused->getstringprop(ctxt, 0, P_LABEL, True, &t_string);
                r_string = MCValueRetain(*t_string);
                
			}
			curcard->count(CT_LAYER, CT_UNDEFINED, kfocused, selline, True);
        }
        
        curcard->kdown(p_string, key);
        curcard->kunfocus();
    }
	else
		curcard -> kdown(p_string, key);
}

void MCStack::findaccel(uint2 key, MCStringRef &r_pick, bool &r_disabled)
{
	if (controls != NULL)
	{
		MCButton *bptr = (MCButton *)controls;
		bool t_menuhastags = bptr->getmenuhastags();
		do
		{
			if (bptr->getaccelkey() == key && bptr->getaccelmods() == MCInputGetModifiers())
			{
				if (t_menuhastags)
					r_pick = MCValueRetain(MCNameGetString(bptr->getname()));
				else 
					r_pick = MCValueRetain(bptr->getlabeltext());
				r_disabled = bptr->isdisabled() == True;
				return;
			}
			if (bptr->getmenumode() == WM_CASCADE && bptr->getmenu() != NULL)
			{
				MCStringRef t_accel = nil;
				bptr->getmenu()->findaccel(key, t_accel, r_disabled);
				if (!MCStringIsEmpty(t_accel))
				{
					MCAutoStringRef t_label;
					/* UNCHECKED */ MCStringCreateMutable(0, &t_label);
					if (t_menuhastags)
						/* UNCHECKED */ MCStringAppend(*t_label, MCNameGetString(bptr->getname()));
					else
						/* UNCHECKED */ MCStringAppend(*t_label, bptr->getlabeltext());
					
					/* UNCHECKED */ MCStringAppendFormat(*t_label, "|%@", t_accel);

                    // SN-2014-09-11: [[ Bug 13405 ]] The string we just built should be returned.
                    // Changed to a stringCopy, to avoid returning a mutable string.
					MCStringCopy(*t_label, r_pick);
					return;
				}
			}
			bptr = (MCButton *)bptr->next();

		}
		while (bptr != controls);
	}
	r_pick = MCValueRetain(kMCEmptyString);
}

////////////////////////////////////////////////////////////////////////////////

// The keys of the menus in a stack, and the buttons that show it as their menu

void MCStack::addmnemonic(MCButton *button, KeySym p_key)
{
	MCU_realloc((char **)&mnemonics, nmnemonics,
	            nmnemonics + 1, sizeof(Mnemonic));
	mnemonics[nmnemonics].button = button;
	
	// Ensure that letter mnemonics are added case-insensitively
	// (the shift state is handled by the button)
	KeySym t_key;
	t_key = MCKeySymToLower(p_key);
	mnemonics[nmnemonics].key = t_key;
	nmnemonics++;
}

void MCStack::deletemnemonic(MCButton *button)
{
	uint2 i;
	for (i = 0 ; i < nmnemonics ; i++)
		if (mnemonics[i].button == button)
		{
			while (++i < nmnemonics)
				mnemonics[i - 1] = mnemonics[i];
			nmnemonics--;
			break;
		}
}

MCButton *MCStack::findmnemonic(KeySym p_key)
{
	uint2 i;
	KeySym t_key;
	t_key = MCKeySymToLower(p_key);
	for (i = 0 ; i < nmnemonics ; i++)
		if (mnemonics[i].key == t_key)
			return mnemonics[i].button;
	return NULL;
}

void MCStack::installaccels(MCStack *stack)
{
	curcard->installaccels(stack);

}

void MCStack::removeaccels(MCStack *stack)
{
	curcard->removeaccels(stack);
}

void MCStack::addneed(MCButton *bptr)
{
	MCU_realloc((char **)&needs, nneeds, nneeds + 1, sizeof(MCButton *));
	needs[nneeds++] = bptr;
}

void MCStack::removeneed(MCButton *bptr)
{
	uint2 i;
	for (i = 0 ; i < nneeds ; i++)
		if (needs[i] == bptr)
		{
			while (++i < nneeds)
				needs[i - 1] = needs[i];
			nneeds--;
			break;
		}
}

////////////////////////////////////////////////////////////////////////////////
