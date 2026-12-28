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

void MCInterfaceVisualEffectArgumentCopy(MCExecContext& ctxt, MCInterfaceVisualEffectArgument p_source, MCInterfaceVisualEffectArgument& r_target)
{
	r_target . key = (MCStringRef)MCValueRetain(p_source . key);
	r_target . value = (MCStringRef)MCValueRetain(p_source . value);
}

void MCInterfaceVisualEffectArgumentFree(MCExecContext& ctxt, MCInterfaceVisualEffectArgument& p_arg)
{
	MCValueRelease(p_arg . key);
	MCValueRelease(p_arg . value);
}

static MCExecCustomTypeInfo _kMCInterfaceVisualEffectArgumentTypeInfo =
{
	"Interface.VisualEffectArgument",
	sizeof(MCInterfaceVisualEffectArgument),
	(void *)nil,
	(void *)nil,
	(void *)MCInterfaceVisualEffectArgumentFree
};

//////////

void MCInterfaceVisualEffectFree(MCExecContext& ctxt, MCInterfaceVisualEffect& p_effect)
{
	MCValueRelease(p_effect . name);
	MCValueRelease(p_effect . sound);
	if (p_effect . arguments != nil)
	{
		for (uindex_t i = 0; i < p_effect . nargs; i++)
			MCInterfaceVisualEffectArgumentFree(ctxt, p_effect . arguments[i]);
		MCMemoryDeallocate(p_effect . arguments);
	}
}

static MCExecCustomTypeInfo _kMCInterfaceVisualEffectTypeInfo =
{
	"Interface.VisualEffect",
	sizeof(MCInterfaceVisualEffect),
	(void *)nil,
	(void *)nil,
	(void *)MCInterfaceVisualEffectFree
};

//////////

MCExecCustomTypeInfo *kMCInterfaceVisualEffectTypeInfo = &_kMCInterfaceVisualEffectTypeInfo;
MCExecCustomTypeInfo *kMCInterfaceVisualEffectArgumentTypeInfo = &_kMCInterfaceVisualEffectArgumentTypeInfo;

//////////

void MCInterfaceMakeVisualEffect(MCExecContext& ctxt, MCStringRef name, MCStringRef sound, MCInterfaceVisualEffectArgument *effect_args, uindex_t count, Visual_effects type, Visual_effects direction, Visual_effects speed, Visual_effects image, MCInterfaceVisualEffect& r_effect)
{
	MCMemoryClear(r_effect);
	if (MCMemoryAllocate(count * sizeof(MCInterfaceVisualEffectArgument), r_effect . arguments))
	{
		for (uindex_t i = 0; i < count; i++)
			MCInterfaceVisualEffectArgumentCopy(ctxt, effect_args[i], r_effect . arguments[i]);
		r_effect . nargs = count;
		r_effect . name = (MCStringRef)MCValueRetain(name);
		if (sound != nil)
			r_effect . sound = (MCStringRef)MCValueRetain(sound);
		else
			r_effect . sound = (MCStringRef)MCValueRetain(kMCEmptyString);

		r_effect . type = type;
		r_effect . direction = direction;
		r_effect . speed = speed;
		r_effect . image = image;
		return;
	}

	ctxt . Throw();
}

void MCInterfaceMakeVisualEffectArgument(MCExecContext& ctxt, MCStringRef p_value, MCStringRef p_key, bool p_has_id, MCInterfaceVisualEffectArgument& r_arg)
{
    // AL-2014-08-14: [[ Bug 13176 ]] Use p_value for argument value
	if (p_has_id)
	{
		if (!MCStringFormat(r_arg . value, "id %@", p_value))
		{
			ctxt . Throw();
			return;
		}
	}
	else
		r_arg . value = (MCStringRef)MCValueRetain(p_value);

	r_arg . key = (MCStringRef)MCValueRetain(p_key);
}

////////////////////////////////////////////////////////////////////////////////

void MCInterfaceExecVisualEffect(MCExecContext& ctxt, MCInterfaceVisualEffect p_effect)
{
	MCEffectList *effectptr = new (nothrow) MCEffectList;
	
	effectptr -> type = p_effect . type;
	effectptr -> direction = p_effect . direction;
	effectptr -> speed = p_effect . speed;
	effectptr -> image = p_effect . image;
	effectptr -> name = MCValueRetain(p_effect . name);
	if (MCStringGetLength(p_effect . sound) == 0)
		effectptr -> sound = NULL;
	else
		effectptr -> sound = MCValueRetain(p_effect . sound);
	
	MCEffectArgument *t_arguments = nil;
    MCInterfaceVisualEffectArgument t_arg;
	for (uindex_t i = 0; i < p_effect . nargs; i++)
	{
        t_arg = p_effect . arguments[i];
		MCEffectArgument *t_kv;
		t_kv = new (nothrow) MCEffectArgument;
		t_kv -> next = t_arguments;
		t_kv -> key = MCValueRetain(t_arg . key);
		t_kv -> value = MCValueRetain(t_arg . value);
		t_arguments = t_kv;
	}

	effectptr -> arguments = t_arguments;
	
	MCEffectsAdd(effectptr);
}

////////////////////////////////////////////////////////////////////////////////
