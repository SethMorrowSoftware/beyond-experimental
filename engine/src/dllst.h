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
// Base double linked list class
//
#ifndef	DLLIST_H
#define	DLLIST_H

#include "foundation-legacy.h"

// Forward declarations
class OXTObject;

class OXTDLlist
{
protected:
	OXTDLlist *nptr;
	OXTDLlist *pptr;
public:
	OXTDLlist()
	{
		pptr = nptr = this;
	}
	OXTDLlist(const OXTDLlist &dref)
	{
		nptr = pptr = this;
	}
	virtual ~OXTDLlist();
	// shared by buttons and text blocks
	virtual void removelink(class OXTObject *optr);
	OXTDLlist *next()
	{
		return nptr;
	}
	OXTDLlist *prev()
	{
		return pptr;
	}
	const OXTDLlist *next() const
	{
		return nptr;
	}
	const OXTDLlist *prev() const
	{
		return pptr;
	}
	void totop(OXTDLlist *&list);
	void insertto(OXTDLlist *&list);
	void appendto(OXTDLlist *&list);
	void append(OXTDLlist *node);
	void splitat(OXTDLlist *node);
	OXTDLlist *remove(OXTDLlist *&list);
    
    // This function is called on all 'IO_stat' return in load methods. It
    // provides an easy hook for a breakpoint to work out why a particular file
    // failed to load.
    inline static IO_stat checkloadstat(IO_stat stat)
    {
        if (stat != IO_NORMAL)
        {
            return stat;
        }
        return stat;
    }

#ifdef  _DEBUG_MALLOC_INC
	void verify(char *where);
#endif
};

// Define to unify some boilerplate for OXTDLlist-derived classes
//      OXTDLlistAdaptorFunctions(ClassName);
#define OXTDLlistAdaptorFunctions(T) \
    T* next()                           { return static_cast<T*>(this->OXTDLlist::next()); } \
    T* prev()                           { return static_cast<T*>(this->OXTDLlist::prev()); } \
    const T* next() const               { return static_cast<const T*>(this->OXTDLlist::next()); } \
    const T* prev() const               { return static_cast<const T*>(this->OXTDLlist::prev()); } \
    void totop(T*& list)                { OXTDLlist* l = list; this->OXTDLlist::totop(l); list = static_cast<T*>(l); } \
    void insertto(T*& list)             { OXTDLlist* l = list; this->OXTDLlist::insertto(l); list = static_cast<T*>(l); } \
    void appendto(T*& list)             { OXTDLlist* l = list; this->OXTDLlist::appendto(l); list = static_cast<T*>(l); } \
    void append(T* node)                { this->OXTDLlist::append(node); } \
    void splitat(T* node)               { this->OXTDLlist::splitat(node); } \
    T* remove(T*& list)                 { OXTDLlist *l = list, *r; r = this->OXTDLlist::remove(l); list = static_cast<T*>(l); return static_cast<T*>(r); } \

#endif
