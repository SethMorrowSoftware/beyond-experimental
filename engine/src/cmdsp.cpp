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
#include "objdefs.h"
#include "parsedef.h"
#include "filedefs.h"

#include "scriptpt.h"

#include "cmds.h"
#include "chunk.h"
#include "oxterror.h"
#include "object.h"
#include "stack.h"
#include "card.h"
#include "printer.h"
#include "util.h"
#include "globals.h"
#include "currentstacks.h"
#include "securemode.h"
#include "exec.h"

#include "graphics_util.h"

OXTPrint::OXTPrint()
{
	mode = PM_CARD;
	target = NULL;
	from = NULL;
	to = NULL;
	rect = NULL;
	initial_state = NULL;
	bookmark_closed = false;
}

OXTPrint::~OXTPrint()
{
	delete target;
	delete from;
	delete to;
	delete rect;
	delete initial_state;
}

// This parses the following forms:
//   print break
//   print ( all | marked ) cards [ of <chunk> ] [ from <expr> to <expr> ] [ into <expr> ]
//   print <chunk> [ from <expr> to <expr> ] [ into <expr> ]
//   print <chunk> cards [ from <expr> to <expr> ] [ into <expr> ]
//
// New interactivity related print syntax:
//   print anchor <name> at <position>
//   print link to <anchor or url> with rect[angle] <rect>
//
Parse_stat OXTPrint::parse(OXTScriptPoint &sp)
{
	Symbol_type type;
	const LT *te;
	Boolean single = False;

	initpoint(sp);

	// print anchor <name> at <position>
	//   <name> -> from
	//   <position> -> rect
	//
	if (sp . skip_token(SP_SUGAR, TT_UNDEFINED, SG_ANCHOR) == PS_NORMAL)
	{
		mode = PM_ANCHOR;

		if (sp . parseexp(False, True, &from) != PS_NORMAL)
		{
			sp.adderror(PE_PRINTANCHOR_BADNAMEEXP);
			return PS_ERROR;
		}

		if (sp . skip_token(SP_FACTOR, TT_PREP, PT_AT) != PS_NORMAL)
		{
			sp.adderror(PE_PRINTANCHOR_NOATEXP);
			return PS_ERROR;
		}

		if (sp . parseexp(False, True, &rect) != PS_NORMAL)
		{
			sp.adderror(PE_PRINTANCHOR_BADTOEXP);
			return PS_ERROR;
		}

		return PS_NORMAL;
	}

	// print link to [ url | anchor ] <anchor or url> with rect[angle] <rect>
	//   <anchor or url> -> to
	//   <rect> -> rect
	//
	if (sp . skip_token(SP_SUGAR, TT_UNDEFINED, SG_LINK) == PS_NORMAL)
	{
		mode = PM_LINK;

		if (sp . skip_token(SP_FACTOR, TT_TO, PT_TO) != PS_NORMAL)
		{
			sp.adderror(PE_PRINTLINK_NOTOEXP);
			return PS_ERROR;
		}

		if (sp.skip_token(SP_SUGAR, TT_UNDEFINED, SG_ANCHOR) == PS_NORMAL)
			mode = PM_LINK_ANCHOR;
		else if (sp.skip_token(SP_SUGAR, TT_UNDEFINED, SG_URL) == PS_NORMAL)
			mode = PM_LINK_URL;

		if (sp . parseexp(False, True, &to) != PS_NORMAL)
		{
			sp.adderror(PE_PRINTLINK_BADTOEXP);
			return PS_ERROR;
		}
		
		if (sp . skip_token(SP_REPEAT, TT_UNDEFINED, RF_WITH) != PS_NORMAL ||
			sp . skip_token(SP_FACTOR, TT_PROPERTY, P_RECTANGLE) != PS_NORMAL)
		{
			sp.adderror(PE_PRINTLINK_NOAREAEXP);
			return PS_ERROR;
		}

		if (sp . parseexp(False, True, &rect) != PS_NORMAL)
		{
			sp.adderror(PE_PRINTLINK_BADAREAEXP);
			return PS_ERROR;
		}

		return PS_NORMAL;
	}

	// print [unicode] bookmark <title> [with level <level>] [at <position>]
	//   <title> -> from
	//   <level> -> to
	//   <position> -> rect
	if (sp.skip_token(SP_SUGAR, TT_UNDEFINED, SG_UNICODE) == PS_NORMAL)
		mode = PM_UNICODE_BOOKMARK;
	if (sp . skip_token(SP_SUGAR, TT_UNDEFINED, SG_BOOKMARK) != PS_NORMAL)
	{
		if (mode == PM_UNICODE_BOOKMARK)
		{
			sp.adderror(PE_PRINTBOOKMARK_NOBOOKMARK);
			return PS_ERROR;
		}
	}
	else
	{
		if (mode != PM_UNICODE_BOOKMARK)
			mode = PM_BOOKMARK;

		if (sp.parseexp(False, True, &from) != PS_NORMAL)
		{
			sp.adderror(PE_PRINTBOOKMARK_BADTITLEEXP);
			return PS_ERROR;
		}
		if (sp.skip_token(SP_REPEAT, TT_UNDEFINED, RF_WITH) == PS_NORMAL)
		{
			if (sp.skip_token(SP_SUGAR, TT_UNDEFINED, SG_LEVEL) != PS_NORMAL)
			{
				sp.adderror(PE_PRINTBOOKMARK_NOLEVEL);
				return PS_ERROR;
			}
			if (sp.parseexp(False, True, &to) != PS_NORMAL)
			{
				sp.adderror(PE_PRINTBOOKMARK_BADLEVELEXP);
				return PS_ERROR;
			}
		}
		if (sp.skip_token(SP_FACTOR, TT_PREP, PT_AT) == PS_NORMAL)
		{
			if (sp.parseexp(False, True, &rect) != PS_NORMAL)
			{
				sp.adderror(PE_PRINTBOOKMARK_BADATEXP);
				return PS_ERROR;
			}
		}
		if (sp.skip_token(SP_SUGAR, TT_UNDEFINED, SG_INITIALLY) == PS_NORMAL)
		{
			if (sp.skip_token(SP_SUGAR, TT_UNDEFINED, SG_OPEN) == PS_NORMAL)
				bookmark_closed = false;
			else if (sp.skip_token(SP_SUGAR, TT_UNDEFINED, SG_CLOSED) == PS_NORMAL)
				bookmark_closed = true;
			else if (sp.parseexp(False, True, &initial_state) != PS_NORMAL)
			{
				sp.adderror(PE_PRINTBOOKMARK_BADINITIALEXP);
				return PS_ERROR;
			}
		}

		return PS_NORMAL;
	}

	// Rest of the print syntax
	if (sp.next(type) == PS_NORMAL)
	{
		if (sp.lookup(SP_SHOW, te) == PS_NORMAL)
		{
			if (te->which == SO_ALL || te->which == SO_MARKED)
			{
				mode = (Show_object)te->which == SO_ALL ? PM_ALL : PM_MARKED;
				if (sp.skip_token(SP_FACTOR, TT_CLASS, CT_CARD) != PS_NORMAL)
				{
					sp.adderror(PE_PRINT_BADTARGET);
					return PS_ERROR;
				}
			}
			else if (te->which == SO_BREAK)
			{
				sp.skip_token(SP_SHOW, TT_UNDEFINED, SO_BREAK);
				mode = PM_BREAK;
				return PS_NORMAL;
			}
			else if (te->which == SO_CARD)
			{
				OXTScriptPoint oldsp(sp);
				sp.backup();
				target = new (nothrow) OXTChunk(False);
				OXTErrorsLocked t_locked;
				if (target->parse(sp, False) != PS_NORMAL)
				{
					sp = oldsp;
					delete target;
					target = NULL;
					single = True;
				}
			}
		}
		else
			sp . backup();
	}
	if ((mode != PM_CARD && sp . skip_token(SP_FACTOR, TT_OF) == PS_NORMAL) ||
		(mode == PM_CARD && !single && target == NULL))
	{
		target = new (nothrow) OXTChunk(False);
		if (target->parse(sp, False) != PS_NORMAL)
		{
			sp.adderror(PE_PRINT_BADTARGET);
			return PS_ERROR;
		}
	}
	if (sp.skip_token(SP_FACTOR, TT_CLASS, CT_CARD) == PS_NORMAL)
		mode = PM_SOME;
	if (sp.skip_token(SP_FACTOR, TT_FROM, PT_FROM) == PS_NORMAL)
	{
		if (sp.parseexp(False, True, &from) != PS_NORMAL)
		{
			sp.adderror(PE_PRINT_BADFROMEXP);
			return PS_ERROR;
		}
		if (sp.skip_token(SP_FACTOR, TT_TO) != PS_NORMAL)
		{
			sp.adderror(PE_PRINT_NOTO);
			return PS_ERROR;
		}
		if (sp.parseexp(False, True, &to) != PS_NORMAL)
		{
			sp.adderror(PE_PRINT_BADTOEXP);
			return PS_ERROR;
		}
	}
	if (sp.skip_token(SP_FACTOR, TT_PREP, PT_INTO) == PS_NORMAL)
	{
		sp.skip_token(SP_FACTOR, TT_PROPERTY, P_RECTANGLE);
		if (sp.parseexp(False, True, &rect) != PS_NORMAL)
		{
			sp.adderror(PE_PRINT_BADRECTEXP);
			return PS_ERROR;
		}
	}
	return PS_NORMAL;
}

bool OXTPrint::evaluate_src_rect(OXTExecContext& ctxt, OXTPoint& r_from, OXTPoint& r_to)
{
    OXTPoint t_from, t_to;
    if (!ctxt . EvalExprAsPoint(from, EE_PRINT_CANTGETCOORD, t_from))
        return false;

    if (!ctxt . EvalExprAsPoint(to, EE_PRINT_CANTGETCOORD, t_to))
        return false;

    r_from = t_from;
    r_to = t_to;

    return true;
}

void OXTPrint::exec_ctxt(OXTExecContext &ctxt)
{
	if (mode == PM_ANCHOR)
    {
        OXTAutoStringRef t_name;
        if (!ctxt . EvalExprAsStringRef(from, EE_DO_BADEXP, &t_name))
            return;
		
		OXTPoint t_location;
        if (!ctxt . EvalExprAsPoint(rect, EE_PRINTANCHOR_BADLOCATION, t_location))
            return;

		OXTPrintingExecPrintAnchor(ctxt, *t_name, t_location);
	}
	else if (mode == PM_LINK || mode == PM_LINK_ANCHOR || mode == PM_LINK_URL)
	{
		OXTPrinterLinkType t_type;
		if (mode == PM_LINK_ANCHOR)
			t_type = kOXTPrinterLinkAnchor;
		else if (mode == PM_LINK_URL)
			t_type = kOXTPrinterLinkURI;
		else
            t_type = kOXTPrinterLinkUnspecified;

		OXTAutoStringRef t_target;
        if (!ctxt . EvalExprAsStringRef(to, EE_PRINTLINK_BADDEST, &t_target))
            return;

		OXTRectangle t_area;
        if (!ctxt . EvalExprAsRectangle(rect, EE_PRINTLINK_BADAREA, t_area))
            return;

		OXTPrintingExecPrintLink(ctxt, (int)t_type, *t_target, t_area);
	}
	else if (mode == PM_BOOKMARK || mode == PM_UNICODE_BOOKMARK)
    {
		OXTAutoValueRef t_title;
        if (mode != PM_UNICODE_BOOKMARK)
        {
            if (!ctxt . EvalExprAsStringRef(from, EE_PRINTBOOKMARK_BADTITLE, (OXTStringRef&)&t_title))
                return;
        }
        else
        {
            if (!ctxt . EvalExprAsDataRef(from, EE_PRINTBOOKMARK_BADTITLE, (OXTDataRef&)&t_title))
                return;
        }

		uint32_t t_level;
        if (!ctxt . EvalOptionalExprAsUInt(to, 0, EE_PRINTBOOKMARK_BADLEVEL, t_level))
            return;

		OXTPoint t_location;
        t_location . x = t_location . y = 0;

        OXTPoint *t_location_ptr;
        t_location_ptr = &t_location;
        if (!ctxt . EvalOptionalExprAsPoint(rect, t_location_ptr, EE_PRINTBOOKMARK_BADAT, t_location_ptr))
            return;

		bool t_initially_closed;
		t_initially_closed = false;
		if (initial_state != nil)
		{
            OXTAutoStringRef t_state;
            if (!ctxt . EvalExprAsStringRef(initial_state, EE_PRINTBOOKMARK_BADINITIAL, &t_state))
                return;

            if (OXTStringIsEqualToCString(*t_state, "closed", kOXTCompareExact))
				t_initially_closed = true;
            else if (OXTStringIsEqualToCString(*t_state, "open", kOXTCompareExact))
				t_initially_closed = false;
			else
			{
                ctxt . LegacyThrow(EE_PRINTBOOKMARK_BADINITIAL);
                return;
			}
		}
		else
			t_initially_closed = bookmark_closed;


		if (mode != PM_UNICODE_BOOKMARK)
            OXTPrintingExecPrintBookmark(ctxt, (OXTStringRef)*t_title, t_location, t_level, t_initially_closed);
		else
            OXTPrintingExecPrintUnicodeBookmark(ctxt, (OXTDataRef)*t_title, t_location, t_level, t_initially_closed);
	}
	else if (mode == PM_BREAK)
	{
		OXTPrintingExecPrintBreak(ctxt);
	}
	else if (mode == PM_MARKED || mode == PM_ALL)
	{
		OXTStack *t_stack;
		t_stack = nil;
		if (target != nil)
		{
			OXTObject *optr;
			uint32_t parid;
            if (!target -> getobj(ctxt, optr, parid, True)
                    || optr -> gettype() != CT_STACK)
			{
                ctxt . LegacyThrow(EE_PRINT_NOTARGET);
                return;
			}

			t_stack = (OXTStack *)optr;
		}

		OXTPoint t_area_from, t_area_to;
		OXTObjectHandle t_there(t_stack);
		if (from != nil &&
                !evaluate_src_rect(ctxt, t_area_from, t_area_to))
            return;
		if (!ctxt . EnsureObjectIsThere(t_there, EE_PRINT_NOTARGET))
			return;

		if (from == nil)
			OXTPrintingExecPrintAllCards(ctxt, t_stack, mode == PM_MARKED);
		else
			OXTPrintingExecPrintRectOfAllCards(ctxt, t_stack, mode == PM_MARKED, t_area_from, t_area_to);
	}
	else if (mode == PM_CARD)
	{
		OXTObject *t_object;
		if (target != NULL)
		{
			uint32_t parid;
            if (!target -> getobj(ctxt, t_object, parid, True))
			{
                ctxt . LegacyThrow(EE_PRINT_NOTARGET);
                return;
			}
			if (t_object -> gettype() != CT_CARD && t_object -> gettype() != CT_STACK)
			{
                ctxt . LegacyThrow(EE_PRINT_NOTACARD);
                return;
			}
		}
		else
			t_object = OXTDefaultStackGet() -> getcurcard();

		OXTPoint t_from, t_to;
		OXTObjectHandle t_there(t_object);
		if (from != nil &&
                !evaluate_src_rect(ctxt, t_from, t_to))
            return;
		if (!ctxt . EnsureObjectIsThere(t_there, EE_PRINT_NOTARGET))
			return;

		if (t_object -> gettype() == CT_STACK)
		{
			if (from == nil)
				OXTPrintingExecPrintAllCards(ctxt, (OXTStack *)t_object, mode == PM_MARKED);
			else
				OXTPrintingExecPrintRectOfAllCards(ctxt, (OXTStack *)t_object, mode == PM_MARKED, t_from, t_to);
		}
		else if (rect == nil)
		{
			if (from == nil)
				OXTPrintingExecPrintCard(ctxt, (OXTCard *)t_object);
			else
				OXTPrintingExecPrintRectOfCard(ctxt, (OXTCard *)t_object, t_from, t_to);
		}
		else
		{
            OXTRectangle t_dst_area;
            if (!ctxt . EvalExprAsRectangle(rect, EE_PRINT_CANTGETRECT, t_dst_area) ||
                !ctxt . EnsureObjectIsThere(t_there, EE_PRINT_NOTARGET))
                return;

			if (from == nil)
				OXTPrintingExecPrintCardIntoRect(ctxt, (OXTCard *)t_object, t_dst_area);
			else
				OXTPrintingExecPrintRectOfCardIntoRect(ctxt, (OXTCard *)t_object, t_from, t_to, t_dst_area);
		}
	}
	else if (mode == PM_SOME)
	{
        integer_t t_count;
        if (!ctxt . EvalExprAsInt(target, EE_PRINT_CANTGETCOUNT, t_count))
            return;

		OXTPoint t_from, t_to;
		if (from != nil &&
            !evaluate_src_rect(ctxt, t_from, t_to))
            return;

		if (from == nil)
			OXTPrintingExecPrintSomeCards(ctxt, t_count);
		else
			OXTPrintingExecPrintRectOfSomeCards(ctxt, t_count, t_from, t_to);
    }
}
