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
#include "parsedef.h"
#include "oxtio.h"
#include "sysdefs.h"

#include "object.h"
#include "stack.h"
#include "cdata.h"
#include "objptr.h"
#include "field.h"
#include "object.h"
#include "button.h"
#include "card.h"
#include "exec.h"
#include "aclip.h"
#include "player.h"

#include "exec-interface.h"

////////////////////////////////////////////////////////////////////////////////

OXTPropertyInfo OXTAudioClip::kProperties[] =
{
	DEFINE_RO_OBJ_PROPERTY(P_SIZE, UInt16, OXTAudioClip, Size)
	DEFINE_RW_OBJ_ENUM_PROPERTY(P_PLAY_DESTINATION, InterfacePlayDestination, OXTAudioClip, PlayDestination)
	DEFINE_RW_OBJ_PROPERTY(P_PLAY_LOUDNESS, Int16, OXTAudioClip, PlayLoudness)
};

OXTObjectPropertyTable OXTAudioClip::kPropertyTable =
{
	&OXTObject::kPropertyTable,
	sizeof(kProperties) / sizeof(kProperties[0]),
	&kProperties[0],
	nil,
};

////////////////////////////////////////////////////////////////////////////////

static OXTExecEnumTypeElementInfo _kOXTInterfacePlayDestinationElementInfo[] =
{	
	{ "external", 0, false },
	{ "internal", 1, false },
};

static OXTExecEnumTypeInfo _kOXTInterfacePlayDestinationTypeInfo =
{
	"Interface.PlayDestination",
	sizeof(_kOXTInterfacePlayDestinationElementInfo) / sizeof(OXTExecEnumTypeElementInfo),
	_kOXTInterfacePlayDestinationElementInfo
};

////////////////////////////////////////////////////////////////////////////////

OXTExecEnumTypeInfo *kOXTInterfacePlayDestinationTypeInfo = &_kOXTInterfacePlayDestinationTypeInfo;

////////////////////////////////////////////////////////////////////////////////

void OXTAudioClip::GetPlayDestination(OXTExecContext& ctxt, intenum_t& r_dest)
{
	r_dest = (flags & F_EXTERNAL) ? 0 : 1;
}

void OXTAudioClip::SetPlayDestination(OXTExecContext& ctxt, intenum_t p_dest)
{
	if (p_dest == 0)
		flags |= F_EXTERNAL;
	else
		flags &= ~F_EXTERNAL;
}

void OXTAudioClip::GetPlayLoudness(OXTExecContext& ctxt, integer_t& r_value)
{
	r_value = loudness;
}

void OXTAudioClip::SetPlayLoudness(OXTExecContext& ctxt, integer_t p_value)
{
	loudness = OXTU_max(OXTU_min(p_value, 100), 0);
	if (loudness == 100)
		flags &= ~F_LOUDNESS;
	else
		flags |= F_LOUDNESS;
}

void OXTAudioClip::GetSize(OXTExecContext& ctxt, uinteger_t& r_size)
{
	r_size = size;
}
