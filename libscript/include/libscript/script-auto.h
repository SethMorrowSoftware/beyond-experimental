/*                                                                     -*-c++-*-
Copyright (C) 2015-2016 LiveCode Ltd.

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

#ifndef __OXT_SCRIPT_AUTO__
#define __OXT_SCRIPT_AUTO__

#include "script.h"
#include "foundation-span.h"

/* ================================================================ */

template <typename T, T (*REF)(T), void (*UNREF)(T)>
class OXTAutoScriptObjectRefBase
{
public:
	OXTAutoScriptObjectRefBase (void)
		: m_value(nil)
	{}

	explicit OXTAutoScriptObjectRefBase (T p_value)
		: m_value(nil)
	{
		if (nil != p_value)
			m_value = REF (p_value);
	}

	~OXTAutoScriptObjectRefBase (void)
	{
		UNREF (m_value);
	}

	OXTAutoScriptObjectRefBase operator = (T value)
	{
		OXTAssert (nil == m_value);
		m_value = REF (value);
		return value;
	}

	T & operator & (void)
	{
		OXTAssert (nil == m_value);
		return m_value;
	}

	T operator * (void) const
	{
		return m_value;
	}

	T Release(void)
	{
		T t_value = m_value;
		m_value = nil;
		return t_value;
	}

private:
	T m_value;
	OXTAutoScriptObjectRefBase<T,REF,UNREF> & operator = (OXTAutoScriptObjectRefBase<T,REF,UNREF> & x);
};

typedef OXTAutoScriptObjectRefBase<OXTScriptModuleRef, OXTScriptRetainModule, OXTScriptReleaseModule> OXTAutoScriptModuleRef;
typedef OXTAutoScriptObjectRefBase<OXTScriptInstanceRef, OXTScriptRetainInstance, OXTScriptReleaseInstance> OXTAutoScriptInstanceRef;

/* ================================================================ */

template <typename T, T (*REF)(T), void (*UNREF)(T)>
class OXTAutoScriptObjectRefArrayBase
{
public:
	OXTAutoScriptObjectRefArrayBase (void)
		: m_values(nil), m_count(0)
	{}

	~OXTAutoScriptObjectRefArrayBase (void)
	{
		if (nil == m_values) return;
		for (size_t i = 0; i < m_count; ++i)
		{
			UNREF(m_values[i]);
		}
		OXTMemoryDeleteArray (m_values);
		m_values = 0;
		m_count = 0;
	}

	bool New (uindex_t p_size)
	{
		OXTAssert (nil == m_values);
		return OXTMemoryNewArray (p_size, m_values, m_count);
	}

	T* Ptr ()
	{
		return m_values;
	}

	uindex_t Size() const
	{
		return m_count;
	}

	bool Resize(uindex_t p_new_count)
	{
		return OXTMemoryResizeArray (p_new_count, m_values, m_count);
	}

	bool Extend(uindex_t p_new_count)
	{
		OXTAssert(p_new_count >= m_count);
		return Resize(p_new_count);
	}

	bool Push(T p_value)
	{
		if (!(nil == m_values ? New(1) : Extend(m_count + 1)))
			return false;
		m_values[m_count - 1] = REF(p_value);
		return true;
	}

	OXTSpan<T> Span()
	{
		return OXTMakeSpan(Ptr(), Size());
	}

	T & operator [] (const int p_index)
	{
		OXTAssert (nil != m_values);
		OXTAssert (p_index >= 0);
		return m_values[p_index];
	}

    OXTSpan<T> Release(void)
    {
        OXTSpan<T> t_value = Span();
        m_values = nullptr;
        m_count = 0;
        return t_value;
    }

private:
	T *m_values;
	uindex_t m_count;
};

typedef OXTAutoScriptObjectRefArrayBase<OXTScriptModuleRef, OXTScriptRetainModule, OXTScriptReleaseModule> OXTAutoScriptModuleRefArray;
typedef OXTAutoScriptObjectRefArrayBase<OXTScriptInstanceRef, OXTScriptRetainInstance, OXTScriptReleaseInstance> OXTAutoScriptInstanceRefArray;

/* ================================================================
 * libscript functions relying on managed-lifetime types
 * ================================================================
 *
 * This header declares some libscript functions in addition to those
 * declared in "script.h".  These functions rely on the managed
 * lifetime types declared in this header but not available in
 * "script.h".
 */

/* ----------------------------------------------------------------
 * Module-related functions
 * ---------------------------------------------------------------- */
OXT_DLLEXPORT bool OXTScriptCreateModulesFromStream(OXTStreamRef p_stream,
                                                  OXTAutoScriptModuleRefArray& x_modules);
OXT_DLLEXPORT bool OXTScriptCreateModulesFromData(OXTDataRef p_data,
                                                OXTAutoScriptModuleRefArray& x_modules);

#endif /* !__OXT_SCRIPT_AUTO__ */
