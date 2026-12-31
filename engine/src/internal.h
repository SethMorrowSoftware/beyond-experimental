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

#ifndef __INTERNAL_H
#define __INTERNAL_H

#include "statemnt.h"

////////////////////////////////////////////////////////////////////////////////

class OXTScriptPoint;
class OXTStatement;

////////////////////////////////////////////////////////////////////////////////

struct OXTInternalVerbInfo
{
	const char *first_token;
	const char *second_token;
	OXTStatement *(*factory)(void);
};

class OXTInternal: public OXTStatement
{
	OXTStatement *f_statement;

public:
	OXTInternal(void);

	virtual ~OXTInternal(void);
	virtual Parse_stat parse(OXTScriptPoint&);
    virtual void exec_ctxt(OXTExecContext & ctxt);
};

inline OXTInternal::OXTInternal(void)
  : f_statement(NULL)
{
}

////////////////////////////////////////////////////////////////////////////////

#endif
