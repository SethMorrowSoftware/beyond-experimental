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
#include "filedefs.h"
#include "parsedef.h"
#include "objdefs.h"
#include "oxtio.h"

#include "stack.h"
#include "OXTBlock.h"
#include "line.h"
#include "field.h"
#include "paragraf.h"

#include "util.h"
#include "styledtext.h"

OXTStyledText::OXTStyledText(void)
{
	m_paragraphs = NULL;
}

OXTStyledText::~OXTStyledText(void)
{
	while(m_paragraphs != NULL)
		delete m_paragraphs -> remove(m_paragraphs);
}

void OXTStyledText::setparagraphs(OXTParagraph *p_paragraphs)
{
	m_paragraphs = p_paragraphs;
}

OXTParagraph *OXTStyledText::getparagraphs(void)
{
	return m_paragraphs;
}

OXTParagraph *OXTStyledText::grabparagraphs(OXTField *p_field)
{
	if (m_paragraphs == NULL)
		return NULL;

	OXTParagraph *t_current;
	t_current = m_paragraphs;
	do
	{
		t_current -> setparent(p_field);
		t_current = t_current -> next();
	}
	while(t_current != m_paragraphs);

	OXTParagraph *t_result;
	t_result = m_paragraphs;
	m_paragraphs = NULL;
	return t_result;
}

bool OXTStyledText::visit_self(OXTObjectVisitor *p_visitor)
{
	return p_visitor->OnStyledText(this);
}

bool OXTStyledText::visit_children(OXTObjectVisitorOptions p_options, uint32_t p_part, OXTObjectVisitor *p_visitor)
{
	bool t_continue;
	t_continue = true;

	if (t_continue && m_paragraphs != NULL)
	{
		OXTParagraph *pgptr = m_paragraphs;
		OXTParagraph *tpgptr = pgptr;
		do
		{
			t_continue = tpgptr -> visit(p_options, p_part, p_visitor);
			tpgptr = tpgptr->next();
		}
		while(t_continue && tpgptr != pgptr);
	}

	return t_continue;
}
