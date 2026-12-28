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

#ifndef __MC_NEW_OBJECT__
#define __MC_NEW_OBJECT__

//
// create new script objects
//
class MCStatement;
class MCExpression;

extern MCStatement *MCN_new_statement(int2 which);
extern MCExpression *MCN_new_function(int2 which);
extern MCExpression *MCN_new_operator(int2 which);

// What reads a chunk ("word 2 of tText", "field 1"), and a property ("the width of me")
extern MCExpression *MCN_new_chunk(void);
extern MCExpression *MCN_new_property(void);

// The compiler knows the words of the language, but not what each command, function and
// property is: those are all over the engine. It gets them from here. The engine's own list
// is in newobj.cpp, and a test can have another.
class MCSyntaxFactory
{
public:
	virtual MCStatement *NewStatement(int2 which) = 0;
	virtual MCExpression *NewFunction(int2 which) = 0;
	virtual MCExpression *NewOperator(int2 which) = 0;
	virtual MCExpression *NewChunk(void) = 0;
	virtual MCExpression *NewProperty(void) = 0;

protected:
	// (nobody deletes one)
	~MCSyntaxFactory(void) = default;
};

// As long as there is none, no command does anything and there are no functions
void MCSyntaxSetFactory(MCSyntaxFactory *p_factory);

#endif
