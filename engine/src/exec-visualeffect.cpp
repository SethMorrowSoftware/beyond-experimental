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
   Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
   CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "exec.h"
#include "exec-interface.h"
#include "visual.h"

////////////////////////////////////////////////////////////////////////////////

// The command "visual effect": it says which effect the next change of the card is shown with

void OXTInterfaceVisualEffectArgumentCopy(OXTExecContext& ctxt, OXTInterfaceVisualEffectArgument p_source, OXTInterfaceVisualEffectArgument& r_target)
{
	r_target . key = (OXTStringRef)OXTValueRetain(p_source . key);
	r_target . value = (OXTStringRef)OXTValueRetain(p_source . value);
}

void OXTInterfaceVisualEffectArgumentFree(OXTExecContext& ctxt, OXTInterfaceVisualEffectArgument& p_arg)
{
	OXTValueRelease(p_arg . key);
	OXTValueRelease(p_arg . value);
}

static OXTExecCustomTypeInfo _kOXTInterfaceVisualEffectArgumentTypeInfo =
{
	"Interface.VisualEffectArgument",
	sizeof(OXTInterfaceVisualEffectArgument),
	(void *)nil,
	(void *)nil,
	(void *)OXTInterfaceVisualEffectArgumentFree
};

//////////

void OXTInterfaceVisualEffectFree(OXTExecContext& ctxt, OXTInterfaceVisualEffect& p_effect)
{
	OXTValueRelease(p_effect . name);
	OXTValueRelease(p_effect . sound);
	if (p_effect . arguments != nil)
	{
		for (uindex_t i = 0; i < p_effect . nargs; i++)
			OXTInterfaceVisualEffectArgumentFree(ctxt, p_effect . arguments[i]);
		OXTMemoryDeallocate(p_effect . arguments);
	}
}

static OXTExecCustomTypeInfo _kOXTInterfaceVisualEffectTypeInfo =
{
	"Interface.VisualEffect",
	sizeof(OXTInterfaceVisualEffect),
	(void *)nil,
	(void *)nil,
	(void *)OXTInterfaceVisualEffectFree
};

//////////

OXTExecCustomTypeInfo *kOXTInterfaceVisualEffectTypeInfo = &_kOXTInterfaceVisualEffectTypeInfo;
OXTExecCustomTypeInfo *kOXTInterfaceVisualEffectArgumentTypeInfo = &_kOXTInterfaceVisualEffectArgumentTypeInfo;

//////////

void OXTInterfaceMakeVisualEffect(OXTExecContext& ctxt, OXTStringRef name, OXTStringRef sound, OXTInterfaceVisualEffectArgument *effect_args, uindex_t count, Visual_effects type, Visual_effects direction, Visual_effects speed, Visual_effects image, OXTInterfaceVisualEffect& r_effect)
{
	OXTMemoryClear(r_effect);
	if (OXTMemoryAllocate(count * sizeof(OXTInterfaceVisualEffectArgument), r_effect . arguments))
	{
		for (uindex_t i = 0; i < count; i++)
			OXTInterfaceVisualEffectArgumentCopy(ctxt, effect_args[i], r_effect . arguments[i]);
		r_effect . nargs = count;
		r_effect . name = (OXTStringRef)OXTValueRetain(name);
		if (sound != nil)
			r_effect . sound = (OXTStringRef)OXTValueRetain(sound);
		else
			r_effect . sound = (OXTStringRef)OXTValueRetain(kOXTEmptyString);

		r_effect . type = type;
		r_effect . direction = direction;
		r_effect . speed = speed;
		r_effect . image = image;
		return;
	}

	ctxt . Throw();
}

void OXTInterfaceMakeVisualEffectArgument(OXTExecContext& ctxt, OXTStringRef p_value, OXTStringRef p_key, bool p_has_id, OXTInterfaceVisualEffectArgument& r_arg)
{
    // AL-2014-08-14: [[ Bug 13176 ]] Use p_value for argument value
	if (p_has_id)
	{
		if (!OXTStringFormat(r_arg . value, "id %@", p_value))
		{
			ctxt . Throw();
			return;
		}
	}
	else
		r_arg . value = (OXTStringRef)OXTValueRetain(p_value);

	r_arg . key = (OXTStringRef)OXTValueRetain(p_key);
}

////////////////////////////////////////////////////////////////////////////////

void OXTInterfaceExecVisualEffect(OXTExecContext& ctxt, OXTInterfaceVisualEffect p_effect)
{
	OXTEffectList *effectptr = new (nothrow) OXTEffectList;
	
	effectptr -> type = p_effect . type;
	effectptr -> direction = p_effect . direction;
	effectptr -> speed = p_effect . speed;
	effectptr -> image = p_effect . image;
	effectptr -> name = OXTValueRetain(p_effect . name);
	if (OXTStringGetLength(p_effect . sound) == 0)
		effectptr -> sound = NULL;
	else
		effectptr -> sound = OXTValueRetain(p_effect . sound);
	
	OXTEffectArgument *t_arguments = nil;
    OXTInterfaceVisualEffectArgument t_arg;
	for (uindex_t i = 0; i < p_effect . nargs; i++)
	{
        t_arg = p_effect . arguments[i];
		OXTEffectArgument *t_kv;
		t_kv = new (nothrow) OXTEffectArgument;
		t_kv -> next = t_arguments;
		t_kv -> key = OXTValueRetain(t_arg . key);
		t_kv -> value = OXTValueRetain(t_arg . value);
		t_arguments = t_kv;
	}

	effectptr -> arguments = t_arguments;
	
	OXTEffectsAdd(effectptr);
}

////////////////////////////////////////////////////////////////////////////////
