/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "express.h"
#include "statemnt.h"

#include "newobj.h"

////////////////////////////////////////////////////////////////////////////////

static MCSyntaxFactory *s_factory = nil;

void MCSyntaxSetFactory(MCSyntaxFactory *p_factory)
{
	s_factory = p_factory;
}

MCStatement *MCN_new_statement(int2 which)
{
	if (s_factory == nil)
		return new MCStatement;
	return s_factory -> NewStatement(which);
}

MCExpression *MCN_new_function(int2 which)
{
	if (s_factory == nil)
		return nil;
	return s_factory -> NewFunction(which);
}

MCExpression *MCN_new_operator(int2 which)
{
	if (s_factory == nil)
		return new MCExpression;
	return s_factory -> NewOperator(which);
}

MCExpression *MCN_new_chunk(void)
{
	if (s_factory == nil)
		return new MCExpression;
	return s_factory -> NewChunk();
}

MCExpression *MCN_new_property(void)
{
	if (s_factory == nil)
		return new MCExpression;
	return s_factory -> NewProperty();
}

////////////////////////////////////////////////////////////////////////////////
