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

//
// OXTHandler class declarations
//
#ifndef	STATEMENT_H
#define	STATEMENT_H

class OXTScriptPoint;
class OXTParameter;
class OXTExpression;
class OXTVarref;
class OXTHandler;

class OXTStatement
{
protected:
	uint2 line;
	uint2 pos;
	OXTStatement *next;
public:
	OXTStatement();
	
	virtual ~OXTStatement();
	virtual Parse_stat parse(OXTScriptPoint &);
	virtual void exec_ctxt(OXTExecContext&);
	
	virtual uint4 linecount();
	
	void setnext(OXTStatement *n)
	{
		next = n;
	}
	OXTStatement *getnext()
	{
		return next;
	}
	uint4 countlines(OXTStatement *stmp);
	void deletestatements(OXTStatement *start);
	Parse_stat getparams(OXTScriptPoint &, OXTParameter **params);
	Parse_stat getmods(OXTScriptPoint &, uint2 &mstate);
	Parse_stat gettime(OXTScriptPoint &sp, OXTExpression **in, Functions &units);
	void initpoint(OXTScriptPoint &);
	uint2 getline()
	{
		return line;
	}
	uint2 getpos()
	{
		return pos;
	}
};

#endif
