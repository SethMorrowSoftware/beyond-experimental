/* Copyright (C) 2009-2015 LiveCode Ltd.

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

#ifndef __OXT_THUNK__
#define __OXT_THUNK__

#ifndef __OXT_CORE__
#include "core.h"
#endif

////////////////////////////////////////////////////////////////////////////////

bool OXTThunkInitialize(void);
void OXTThunkFinalize(void);

// Create a thunk from stdcall -> fastcall
bool OXTThunkNew(void *object, void *method, void*& r_closure);

// Create a thunk from stdcall -> stdcall
bool OXTThunkNewStdCall(void *object, void *function, void*& r_closure);

void OXTThunkDelete(void *closure);


/////////

#define __OXTThunkNewTemplate(m_result, m_args) \
	inline bool OXTThunkNew(T *p_object, m_result (__thiscall T::*p_method) m_args, m_result (__stdcall *& r_closure) m_args) \
	{ \
		typedef m_result (__stdcall *Closure) m_args; \
		void *t_closure; \
		if (OXTThunkNew(p_object, *reinterpret_cast<void **>(&p_method), t_closure)) \
		{ \
			r_closure = static_cast<Closure>(t_closure); \
			return true; \
		} \
		return false; \
	}

//////////

// These don't seem needed...
#if 0
template<typename T>
__OXTThunkNewTemplate(void, (void))

template<typename T, typename P1>
__OXTThunkNewTemplate(void, (P1))

template<typename T, typename P1, typename P2>
__OXTThunkNewTemplate(void, (P1, P2))

template<typename T, typename P1, typename P2, typename P3>
__OXTThunkNewTemplate(void, (P1, P2, P3))

template<typename T, typename P1, typename P2, typename P3, typename P4>
__OXTThunkNewTemplate(void, (P1, P2, P3, P4))
#endif

//////////

template<typename T, typename R>
__OXTThunkNewTemplate(R, (void))

template<typename T, typename R, typename P1>
__OXTThunkNewTemplate(R, (P1))

template<typename T, typename R, typename P1, typename P2>
__OXTThunkNewTemplate(R, (P1, P2))

template<typename T, typename R, typename P1, typename P2, typename P3>
__OXTThunkNewTemplate(R, (P1, P2, P3))

template<typename T, typename R, typename P1, typename P2, typename P3, typename P4>
__OXTThunkNewTemplate(R, (P1, P2, P3, P4))

////////////////////////////////////////////////////////////////////////////////

#endif
