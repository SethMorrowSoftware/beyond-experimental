/* Copyright (C) 2003-2017 LiveCode Ltd.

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
   Seth Morrow (2026), Stam Kapetanakis (2026) and
   Emily-Elizabeth Howard (2026); its Git history and CHANGELOG.md say what
   changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "object.h"

#include "variable.h"

#include "objectpropsets.h"


////////////////////////////////////////////////////////////////////////////////

extern bool MCStringsSplit(MCStringRef p_string, codepoint_t p_delimiter, MCStringRef*& r_array, uindex_t& r_count);

////////////////////////////////////////////////////////////////////////////////

bool MCObjectPropertySet::clone(MCObjectPropertySet*& r_set) const
{
    MCAutoPointer<MCObjectPropertySet> t_new_set;
    if (!createwithname(*m_name, &t_new_set))
        return false;
    if (!t_new_set->store(fetch_nocopy()))
        return false;
    r_set = t_new_set.Release();
    return true;
}

bool MCObjectPropertySet::createwithname_nocopy(MCNameRef p_name, MCObjectPropertySet*& r_set)
{
	MCObjectPropertySet *t_new_set;
	t_new_set = new (nothrow) MCObjectPropertySet;
	if (t_new_set == nil)
		return false;

	t_new_set->m_name.Give(p_name);

	r_set = t_new_set;

	return true;
}

bool MCObjectPropertySet::createwithname(MCNameRef p_name, MCObjectPropertySet*& r_set)
{
	MCNameRef t_new_name = MCValueRetain(p_name);

	MCObjectPropertySet *t_new_set;
	if (!createwithname_nocopy(t_new_name, t_new_set))
	{
		MCValueRelease(t_new_name);
		return false;
	}

	r_set = t_new_set;

	return true;
}

//////////

MCArrayRef MCObjectPropertySet::fetch_nocopy() const
{
    return m_props.IsSet() ? *m_props : kMCEmptyArray;
}

MCAutoArrayRef MCObjectPropertySet::fetch_ensure()
{
    if (!m_props.IsSet())
        MCArrayCreateMutable(&m_props);
    return m_props;
}

bool MCObjectPropertySet::list(MCStringRef& r_keys) const
{
    return MCArrayListKeys(fetch_nocopy(), '\n', r_keys);
}

bool MCObjectPropertySet::clear(void)
{
    m_props.Reset();
    return true;
}

bool MCObjectPropertySet::fetch(MCArrayRef& r_array) const
{
    return MCArrayCopy(fetch_nocopy(), r_array);
}

bool MCObjectPropertySet::store(MCArrayRef p_array)
{
    MCAutoArrayRef t_mutable;
    if (!MCArrayMutableCopy(p_array, &t_mutable))
        return false;
    m_props.Give(t_mutable.Take());
    return true;
}

bool MCObjectPropertySet::fetchelement(MCExecContext& ctxt, MCNameRef p_name, MCValueRef& r_value) const
{
    return MCArrayFetchValue(fetch_nocopy(), ctxt . GetCaseSensitive(),
                             p_name, r_value);
}

bool MCObjectPropertySet::storeelement(MCExecContext& ctxt, MCNameRef p_name, MCValueRef p_value)
{
    MCAutoArrayRef t_props = fetch_ensure();
    if (!t_props.IsSet())
        return false;
    return MCArrayStoreValue(*t_props, ctxt . GetCaseSensitive(), p_name, p_value);
}

bool MCObjectPropertySet::restrict(MCStringRef p_string)
{
    bool t_success;
    t_success = true;
    MCAutoStringRefArray t_split;
    if (!MCStringsSplit(p_string, '\n', t_split . PtrRef(), t_split . CountRef()))
        return false;

    MCAutoArrayRef t_old_props(fetch_nocopy());
    MCAutoArrayRef t_new_props;
    MCArrayCreateMutable(&t_new_props);
    uinteger_t t_size;
    t_size = t_split . Count();
    for (uindex_t i = 0; i < t_size && t_success; i++)
    {
        MCNewAutoNameRef t_key_name;
        if (t_success)
            t_success = MCNameCreate(t_split[i], &t_key_name);
        MCValueRef t_value;
        if (!MCArrayFetchValue(*t_old_props, false, *t_key_name, t_value))
            t_value = kMCEmptyString;
        if (t_success)
            t_success = MCArrayStoreValue(*t_new_props, false, *t_key_name, t_value);
    }
    m_props.Give(t_new_props.Take());
    return t_success;
}

//////////

MCNameRef MCObject::getdefaultpropsetname(void)
{
	return props != nil ? props -> getname() : kMCEmptyName;
}

bool MCObject::findpropset(MCNameRef p_name, bool p_empty_is_default, MCObjectPropertySet*& r_set)
{
	MCObjectPropertySet *t_set;
	t_set = props;
	if (!p_empty_is_default || !MCNameIsEmpty(p_name))
		while(t_set != nil && !t_set -> hasname(p_name))
			t_set = t_set -> getnext();

	if (t_set != nil)
	{
		r_set = t_set;
		return true;
	}

	return false;
}

// OXT-Beyond: whether the object's current custom property set holds a
// property of this name (the name compared as custom property names are,
// ignoring case). A widget asks, to keep reading the effect properties it
// stored as custom properties before it drew them (MCWidget), and so does
// "the markdownText of <field>", to keep a custom property of that name
// (MCChunk::getsetmarkdowntext)
bool MCObject::hascustomprop(MCNameRef p_name)
{
	MCObjectPropertySet *t_set;
	if (!findpropset(kMCEmptyName, true, t_set))
		return false;

	MCAutoArrayRef t_props;
	if (!t_set -> fetch(&t_props))
		return false;

	MCValueRef t_value;
	return MCArrayFetchValue(*t_props, false, p_name, t_value);
}

bool MCObject::ensurepropset(MCNameRef p_name, bool p_empty_is_default, MCObjectPropertySet*& r_set)
{
	if (props == nil)
		if (!MCObjectPropertySet::createwithname(kMCEmptyName, props))
			return false;

	MCObjectPropertySet *t_set;
	t_set = props;
	if (!p_empty_is_default || !MCNameIsEmpty(p_name))
		while(t_set != nil && !t_set -> hasname(p_name))
			t_set = t_set -> getnext();

	if (t_set == nil)
	{
		if (!MCObjectPropertySet::createwithname(p_name, t_set))
			return false;

		t_set -> setnext(props -> getnext());
		props -> setnext(t_set);
	}

	r_set = t_set;

	return true;
}

bool MCObject::clonepropsets(MCObjectPropertySet*& r_new_props) const
{
	MCObjectPropertySet *t_new_props, *t_set, *t_new_props_tail;
	t_set = props;
	t_new_props = nil;
	t_new_props_tail = nil;
	while(t_set != nil)
	{
		MCObjectPropertySet *t_new_set = nullptr;

		/* UNCHECKED */ t_set -> clone(t_new_set);
		if (t_new_props_tail != nil)
			t_new_props_tail -> setnext(t_new_set);
		else
			t_new_props = t_new_set;

		t_new_props_tail = t_new_set;

		t_set = t_set -> getnext();
	}

	r_new_props = t_new_props;

	return true;
}

void MCObject::deletepropsets(void)
{
	while(props != NULL)
	{
		MCObjectPropertySet *t_next;
		t_next = props -> getnext();
		delete props;
		props = t_next;
	}
}
