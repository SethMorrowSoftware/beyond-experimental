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

// What the groups of a card are told when it opens or closes: preOpenControl,
// openControl and closeControl, and a background also preOpenBackground,
// openBackground and closeBackground.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "globals.h"
#include "group.h"
#include "objptr.h"

////////////////////////////////////////////////////////////////////////////////

// MW-2008-10-31: [[ ParentScripts ]] This method sends the appropriate messages
//   to any backgrounds and their controls on this card
Exec_stat MCCard::openbackgrounds(bool p_is_preopen, MCCard *p_other)
{
	if (objptrs != NULL)
	{
		MCObjptr *optr = objptrs;
		do
		{
			// MW-2011-08-08: [[ Groups ]] Use 'getrefasgroup()' to test for groupness.
			MCGroup *t_group;
			t_group = optr -> getrefasgroup();
			
			// MW-2009-11-01: [[ Bug 8364 ]] Background messages were being sent incorrectly due
			//   to using p_other rather than optr - Doh!
			// MW-2011-08-08: [[ Groups ]] Use 'isbackground()' rather than !F_GROUP_ONLY.
			if (t_group != nil && t_group -> isbackground() &&
				(p_other == NULL || !p_other->getchildid(t_group->getid())))
			{
				if (message_with_args(p_is_preopen ? MCM_preopen_background : MCM_open_background, t_group -> getid()) == ES_ERROR)
					return ES_ERROR;

				if (t_group -> conditionalmessage(p_is_preopen ? HH_PREOPEN_CONTROL : HH_OPEN_CONTROL, p_is_preopen ? MCM_preopen_control : MCM_open_control) == ES_ERROR)
					return ES_ERROR;

				if (t_group -> opencontrols(p_is_preopen) == ES_ERROR)
					return ES_ERROR;
			}
			optr = optr->next();
		}
		while(optr != objptrs);
	}
	return ES_NORMAL;
}

Exec_stat MCCard::closebackgrounds(MCCard *p_other)
{
	if (objptrs != NULL)
	{
		MCObjptr *optr = objptrs;
		do
		{
			// MW-2011-08-08: [[ Groups ]] Use 'getrefasgroup()' to test for groupness.
			MCGroup *t_group;
			t_group = optr -> getrefasgroup();
			
			// MW-2009-11-01: [[ Bug 8364 ]] Background messages were being sent incorrectly due
			//   to using p_other rather than optr - Doh!
			// MW-2011-08-08: [[ Groups ]] Use 'isbackground()' rather than !F_GROUP_ONLY.
			if (t_group != nil && t_group -> isbackground() &&
				(p_other == NULL || !p_other->getchildid(t_group->getid())))
			{
				if (t_group -> closecontrols() == ES_ERROR)
					return ES_ERROR;
					
				if (t_group -> conditionalmessage(HH_CLOSE_CONTROL, MCM_close_control) == ES_ERROR)
					return ES_ERROR;
					
				if (message_with_args(MCM_close_background, t_group -> getid()) == ES_ERROR)
					return ES_ERROR;
			}
			optr = optr->next();
		}
		while(optr != objptrs);
	}
	return ES_NORMAL;
}

Exec_stat MCCard::opencontrols(bool p_is_preopen)
{
	if (objptrs != NULL)
	{
		MCObjptr *optr = objptrs;
		do
		{
			// MW-2011-08-08: [[ Groups ]] Use 'getrefasgroup()' to test for groupness.
			MCGroup *t_group;
			t_group = optr -> getrefasgroup();
			
			// MW-2011-08-08: [[ Groups ]] Use '!isbackground()' rather than F_GROUP_ONLY.
			if (t_group != nil && !t_group -> isbackground())
			{
				if (t_group -> conditionalmessage(p_is_preopen ? HH_PREOPEN_CONTROL : HH_OPEN_CONTROL, p_is_preopen ? MCM_preopen_control : MCM_open_control) == ES_ERROR)
					return ES_ERROR;
					
				if (t_group  -> opencontrols(p_is_preopen) == ES_ERROR)
					return ES_ERROR;
			}		
			
			optr = optr->next();
		}
		while (optr != objptrs);
	}
	return ES_NORMAL;
}

Exec_stat MCCard::closecontrols(void)
{
	if (objptrs != NULL)
	{
		MCObjptr *optr = objptrs -> prev();
		do
		{
			// MW-2011-08-08: [[ Groups ]] Use 'getrefasgroup()' to test for groupness.
			MCGroup *t_group;
			t_group = optr -> getrefasgroup();
			
			// MW-2011-08-08: [[ Groups ]] Use '!isbackground()' rather than F_GROUP_ONLY.
			if (t_group != nil && !t_group -> isbackground())
			{
				if (t_group -> closecontrols() == ES_ERROR)
					return ES_ERROR;
				
				if (t_group -> conditionalmessage(HH_CLOSE_CONTROL, MCM_close_control) == ES_ERROR)
					return ES_ERROR;
			}
					
			optr = optr->prev();
		}
		while (optr != objptrs -> prev());
	}
	return ES_NORMAL;
}

Exec_stat MCGroup::opencontrols(bool p_is_preopen)
{
	if (controls != NULL)
	{
		MCControl *cptr = controls;
		do
		{
			if (cptr -> gettype() == CT_GROUP)
			{
				if (cptr -> conditionalmessage(p_is_preopen ? HH_PREOPEN_CONTROL : HH_OPEN_CONTROL, p_is_preopen ? MCM_preopen_control : MCM_open_control) == ES_ERROR)
					return ES_ERROR;
			
				if (cptr -> gettype() == CT_GROUP)
					if (static_cast<MCGroup *>(cptr) -> opencontrols(p_is_preopen) == ES_ERROR)
						return ES_ERROR;
			}
				
			cptr = cptr->next();
		}
		while (cptr != controls);
	}
	
	return ES_NORMAL;
}

Exec_stat MCGroup::closecontrols(void)
{
	if (controls != NULL)
	{
		MCControl *cptr = controls;
		do
		{
			if (cptr -> gettype() == CT_GROUP)
			{
				if (static_cast<MCGroup *>(cptr) -> closecontrols() == ES_ERROR)
					return ES_ERROR;
					
				if (cptr -> conditionalmessage(HH_CLOSE_CONTROL, MCM_close_control) == ES_ERROR)
					return ES_ERROR;
			}
				
			cptr = cptr->next();
		}
		while (cptr != controls);
	}

	return ES_NORMAL;
}
