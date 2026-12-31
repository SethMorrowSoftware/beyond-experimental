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
#include "parsedef.h"
#include "filedefs.h"

#include "literal.h"
#include "scriptpt.h"

Parse_stat OXTLiteral::parse(OXTScriptPoint &sp, Boolean the)
{
	initpoint(sp);
	return PS_NORMAL;
}

void OXTLiteral::eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value)
{
	r_value . type = kOXTExecValueTypeValueRef;
	r_value . valueref_value = OXTValueRetain(value);
}

////////////////////////////////////////////////////////////////////////////////

OXTArrayLiteral::OXTArrayLiteral(bool p_keyed)
	: m_keyed(p_keyed),
	  m_elements(nil),
	  m_count(0),
	  m_room(0)
{
}

OXTArrayLiteral::~OXTArrayLiteral(void)
{
	for (uindex_t i = 0; i < m_count; i++)
	{
		delete m_elements[i] . key;
		delete m_elements[i] . value;
	}
	OXTMemoryDeleteArray(m_elements);
}

// (OXTScriptPoint::parseexp has read the "[" or "{")
Parse_stat OXTArrayLiteral::parse(OXTScriptPoint &sp, Boolean the)
{
	initpoint(sp);

	// A colon ends a key's expression only while it is read: this literal
	// may be in a key of another
	bool t_key_colon = sp . getkeycolon();
	Parse_stat t_stat = parseelements(sp);
	sp . setkeycolon(t_key_colon);
	return t_stat;
}

// Whether a comma is next, where an element's key or value should begin:
// parseexp reads nothing before a comma as empty, as in a list of
// parameters, but an element is written with its key and its value
static bool OXTArrayLiteralAtComma(OXTScriptPoint &sp)
{
	Symbol_type t_type;
	Parse_stat t_stat = sp . next(t_type);
	sp . backup();
	return t_stat == PS_NORMAL && t_type == ST_SEP;
}

Parse_stat OXTArrayLiteral::parseelements(OXTScriptPoint &sp)
{
	Symbol_type t_end = m_keyed ? ST_RC : ST_RB;
	Symbol_type t_type;

	while (true)
	{
		// "]" or "}": the literal is empty, or a comma followed its last
		sp . setkeycolon(false);
		if (sp . next(t_type) != PS_NORMAL)
		{
			sp.adderror(PE_ARRAYLITERAL_NOEND);
			return PS_ERROR;
		}
		if (t_type == t_end)
			return PS_NORMAL;
		sp . backup();

		if (!OXTMemoryExtendArray(m_count + 1, m_elements, m_count, m_room))
		{
			sp.adderror(PE_OUTOFMEMORY);
			return PS_ERROR;
		}
		Element &t_element = m_elements[m_count - 1];

		if (m_keyed)
		{
			// The key ends at the colon after it, which is a token of its
			// own, so that a value such as +1 is not read as part of it
			sp . setkeycolon(true);
			if (OXTArrayLiteralAtComma(sp) ||
				sp . parseexp(False, False, &t_element . key) != PS_NORMAL)
			{
				sp.adderror(PE_ARRAYLITERAL_BADKEY);
				return PS_ERROR;
			}
			if (sp . next(t_type) != PS_NORMAL || t_type != ST_OP ||
				!sp . token_is_cstring(":"))
			{
				sp.adderror(PE_ARRAYLITERAL_NOCOLON);
				return PS_ERROR;
			}
			sp . setkeycolon(false);
		}

		if (OXTArrayLiteralAtComma(sp) ||
			sp . parseexp(False, False, &t_element . value) != PS_NORMAL)
		{
			sp.adderror(PE_ARRAYLITERAL_BADVALUE);
			return PS_ERROR;
		}

		// A comma, and another element or the end, or the end
		if (sp . next(t_type) != PS_NORMAL)
		{
			sp.adderror(PE_ARRAYLITERAL_NOEND);
			return PS_ERROR;
		}
		if (t_type == t_end)
			return PS_NORMAL;
		if (t_type != ST_SEP)
		{
			sp.adderror(PE_ARRAYLITERAL_NOEND);
			return PS_ERROR;
		}
	}
}

OXTExpression *OXTArrayLiteral::findnonstatic(void)
{
	for (uindex_t i = 0; i < m_count; i++)
	{
		OXTExpression *t_part = nil;
		if (m_elements[i] . key != nil)
			t_part = m_elements[i] . key -> findnonstatic();
		if (t_part == nil)
			t_part = m_elements[i] . value -> findnonstatic();
		if (t_part != nil)
			return t_part;
	}
	return nil;
}

void OXTArrayLiteral::eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value)
{
	OXTAutoArrayRef t_array;
	if (!OXTArrayCreateMutable(&t_array))
	{
		ctxt . Throw();
		return;
	}

	for (uindex_t i = 0; i < m_count; i++)
	{
		OXTAutoValueRef t_value;
		if (m_keyed)
		{
			// The key first, as it is written first. A key is text: an array
			// with elements in it is none (as text it would be empty, and
			// its elements lost), and an empty one is empty, as anywhere
			OXTAutoValueRef t_key_value;
			OXTNewAutoNameRef t_key;
			if (!ctxt . EvalExprAsValueRef(m_elements[i] . key, EE_ARRAYLITERAL_BADKEY, &t_key_value))
				return;
			if ((OXTValueIsArray(*t_key_value) && !OXTArrayIsEmpty(static_cast<OXTArrayRef>(*t_key_value))) ||
				!ctxt . ConvertToName(*t_key_value, &t_key))
			{
				ctxt . LegacyThrow(EE_ARRAYLITERAL_BADKEY);
				return;
			}
			if (!ctxt . EvalExprAsValueRef(m_elements[i] . value, EE_ARRAYLITERAL_BADVALUE, &t_value))
				return;
			if (!OXTArrayStoreValue(*t_array, ctxt . GetCaseSensitive(), *t_key, *t_value))
			{
				ctxt . Throw();
				return;
			}
		}
		else
		{
			if (!ctxt . EvalExprAsValueRef(m_elements[i] . value, EE_ARRAYLITERAL_BADVALUE, &t_value))
				return;
			if (!OXTArrayStoreValueAtIndex(*t_array, i + 1, *t_value))
			{
				ctxt . Throw();
				return;
			}
		}
	}

	// A sequence or a dictionary, as LiveCode 11 says: "[...]" is marked a
	// sequence, and "{...}" a dictionary (OXTArrayKindMark). The mark changes
	// nothing the array was before; only what reads it ("is strictly a
	// sequence" and the like, OXTIs) tells the two apart
	if (!OXTArraySetKindMark(*t_array, m_keyed ? kOXTArrayKindMarkDictionary : kOXTArrayKindMarkSequence))
	{
		ctxt . Throw();
		return;
	}

	OXTArrayRef t_result;
	if (!OXTArrayCopy(*t_array, t_result))
	{
		ctxt . Throw();
		return;
	}
	OXTExecValueTraits<OXTArrayRef>::set(r_value, t_result);
}
