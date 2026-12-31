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
#include "objdefs.h"

#include "dllst.h"

OXTDLlist::~OXTDLlist()
{
	nptr->pptr = pptr;
	pptr->nptr = nptr;
}

void OXTDLlist::removelink(OXTObject *optr)
{}

void OXTDLlist::totop(OXTDLlist *&list)
{
	if (this != list)
	{
		remove(list);
		insertto(list);
	}
}

void OXTDLlist::appendto(OXTDLlist *&list)
{
	if (list == NULL)
		list = this;
	else
	{
		list->pptr->nptr = this;
		pptr->nptr = list;
		OXTDLlist *tptr = list->pptr;
		list->pptr = pptr;
		pptr = tptr;
	}
}

void OXTDLlist::insertto(OXTDLlist *&list)
{
	appendto(list);
	list = this;
}

void OXTDLlist::append(OXTDLlist *node)
{
	node->pptr->nptr = nptr;
	nptr->pptr = node->pptr;
	node->pptr = this;
	nptr = node;
}

void OXTDLlist::splitat(OXTDLlist *node)
{
	pptr->nptr = node;
	node->pptr->nptr = this;
	OXTDLlist *tptr = node->pptr;
	node->pptr = pptr;
	pptr = tptr;
}

OXTDLlist *OXTDLlist::remove(OXTDLlist *&list)
{
	if (list == this)
	{
		if (list->nptr == this)
			list = NULL;
		else
			list = nptr;
	}
	nptr->pptr = pptr;
	pptr->nptr = nptr;
	pptr = nptr = this;
	return this;
}

#ifdef  _DEBUG_MALLOC_INC
void OXTDLlist::verify(char *where)
{
	OXTDLlist *ptr = this;
	do
	{
		if (ptr->nptr->pptr != ptr)
			fprintf(stderr, "%s list is bad at %d, this is %d\n",
			        where, (int)ptr, (int)this);
		ptr = ptr->nptr;
	}
	while (ptr != this);
}
#endif
