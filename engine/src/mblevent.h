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

#ifndef MBLEVENTS_H
#define MBLEVENTS_H

#include "eventqueue.h"

class OXTMovieTouchedEvent: public OXTCustomEvent
{
public:
	OXTMovieTouchedEvent(OXTObject *p_object) :
      m_object(p_object->GetHandle())
	{
	}
    
    virtual ~OXTMovieTouchedEvent()
    {
    }
	
	void Destroy(void)
	{
		delete this;
	}
	
	void Dispatch(void)
	{
		if (m_object.IsValid())
			m_object->message(OXTM_movie_touched);
	}
	
private:
	OXTObjectHandle m_object;
};

#endif // MBLEVENTS_H
