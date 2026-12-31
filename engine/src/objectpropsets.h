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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#ifndef __OXT_OBJECT_PROP_SETS__
#define __OXT_OBJECT_PROP_SETS__

////////////////////////////////////////////////////////////////////////////////

class OXTObjectPropertySet
{
public:
	OXTObjectPropertySet(void)
	{
		m_next = nil;
	}

	bool hasname(OXTNameRef p_name) const
	{
        return m_name.IsSet() &&
            OXTNameIsEqualToCaseless(*m_name, p_name);
	}

	OXTNameRef getname(void) const
	{
		return *m_name;
	}

	OXTObjectPropertySet *getnext(void) const
	{
		return m_next;
	}

	void setnext(OXTObjectPropertySet *p_next)
	{
		m_next = p_next;
	}

	void changename_nocopy(OXTNameRef p_name)
	{
        m_name.Give(p_name);
	}

	/* CAN FAIL */ bool clone(OXTObjectPropertySet*& r_set) const;
	/* CAN FAIL */ static bool createwithname_nocopy(OXTNameRef p_name, OXTObjectPropertySet*& r_set);
	/* CAN FAIL */ static bool createwithname(OXTNameRef p_name, OXTObjectPropertySet*& r_set);

	//////////

	// List the props in the property set into the ep.
    bool list(OXTStringRef& r_keys) const;

	// Clear the contents of the propset.
	bool clear(void);

	// Remove any props not in the list in ep.
    /* WRAPPER */ bool restrict(OXTStringRef p_string);
    
	// Copy the prop set into the ep.
    bool fetch(OXTArrayRef& r_array) const;
    
	// Store the contents of the ep as the prop set.
    bool store(OXTArrayRef p_array);

    bool fetchelement(OXTExecContext& ctxt, OXTNameRef p_name, OXTValueRef& r_value) const;
    bool storeelement(OXTExecContext& ctxt, OXTNameRef p_name, OXTValueRef p_value);
    
	//////////
	
	// MW-2013-12-05: [[ UnicodeFileFormat ]] These are the non-unicode propset
	//   pickle routines.
	IO_stat loadprops_new(IO_handle stream);
	IO_stat saveprops_new(IO_handle stream) const;
	
	// MW-2013-12-05: [[ UnicodeFileFormat ]] These are the non-unicode propset
	//   pickle routines.

	// Returns the (old-style) serialized size of the array. If 'nested_only'
	// is true, then it only counts the size of the props containing arrays.
	bool measure_legacy(bool p_nested_only, uint32_t& r_size) const;
	// Returns true if the prop set has nested arrays.
	bool isnested_legacy(void) const;
	// Load the props from the given stream - this merges the existing array
	// with any we find (since nested and non-nested props are stored separately).
	IO_stat loadprops_legacy(IO_handle stream);
	// Load the array props from the given stream - this merges the existing
	// array with any we find.
	IO_stat loadarrayprops_legacy(OXTObjectInputStream& stream);
	// Save the non-array props to the given stream.
	IO_stat saveprops_legacy(IO_handle stream) const;
	// Save the array props to the given stream.
	IO_stat savearrayprops_legacy(OXTObjectOutputStream& stream) const;

private:
    /* Always returns a valid array, even if m_props isn't set.  The
     * returned array is _not_ owned by the caller */
    OXTArrayRef fetch_nocopy() const;
    /* Returns the contents array, creating it if necessary.  If
     * creation fails, returns an unset array reference. */
    OXTAutoArrayRef fetch_ensure();

	OXTObjectPropertySet *m_next;
	OXTNewAutoNameRef m_name;
	OXTAutoArrayRef m_props;
};

////////////////////////////////////////////////////////////////////////////////

#endif
