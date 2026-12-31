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
   Seth Morrow (2026), Mark Wieder (2026), Emily-Elizabeth Howard (2026) and
   Stam Kapetanakis (2026); its Git history and CHANGELOG.md say what
   changed. */

#ifndef __OXT_THERE_IS__
#define __OXT_THERE_IS__

#include "express.h"

class OXTChunk;

// "there is a" and "there is not a", with what is asked about: a file, a folder, a process, or
// an object of a stack. Nothing of this is in a script, so the class is not one of the script
// language's own operators (operator.h); it is made for the parser by newobj.cpp.

class OXTThere : public OXTExpression
{
	Is_type form;
	OXTChunk *object;
	There_mode mode;
public:
	OXTThere()
	{
		rank = FR_UNARY;
		form = IT_NORMAL;
		object = NULL;
	}
	virtual ~OXTThere();
	virtual Parse_stat parse(OXTScriptPoint &, Boolean the);
	// OXT-Beyond: (what is on the right of an object is only there for the parser)
	virtual OXTExpression **getfirst(void)
	{
		return object == NULL ? &right : NULL;
	}
    virtual void eval_ctxt(OXTExecContext &ctxt, OXTExecValue &r_value);
};

#endif
