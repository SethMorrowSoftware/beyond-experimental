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

#ifndef __COMMANDS_ASK_H
#define __COMMANDS_ASK_H

#ifndef __EXECUTION_POINT_H

#endif

#ifndef __VARIABLE_H
#include "variable.h"
#endif

#ifndef __EXPRESSION_H
#include "express.h"
#endif

#ifndef __STATEMENT_H
#include "statemnt.h"
#endif

class OXTAsk : public OXTStatement
{
	Ask_type mode;
	OXTExpression *title;
	Boolean sheet;

	union
	{
		struct
		{
			OXTExpression *prompt;
			OXTExpression *answer;
			bool hint : 1;
		} question;
		struct
		{
			OXTExpression *prompt;
			OXTExpression *answer;
			bool hint : 1;
		} password;
		struct
		{
			OXTExpression *prompt;
			OXTExpression *initial;
			OXTExpression *filter;
			OXTExpression **types;
			uint4 type_count;
		} file;
	};

public:
	OXTAsk(void)
	{
		title = NULL;
		file . prompt = file . initial = file . filter = NULL;
		file . types = NULL;
		file . type_count = 0;
		mode = AT_UNDEFINED;
		sheet = False;
	}
	virtual ~OXTAsk(void);

	virtual Parse_stat parse(OXTScriptPoint &);
	virtual void exec_ctxt(OXTExecContext &);

private:
	Parse_errors parse_question(OXTScriptPoint& sp);
	Parse_errors parse_password(OXTScriptPoint& sp);
	Parse_errors parse_file(OXTScriptPoint& sp);
};

#endif
