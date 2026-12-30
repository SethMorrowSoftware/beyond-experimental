/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "aclip.h"
#include "button.h"
#include "card.h"
#include "chunk.h"
#include "cpalette.h"
#include "eps.h"
#include "field.h"
#include "graphic.h"
#include "group.h"
#include "image.h"
#include "magnify.h"
#include "mcerror.h"
#include "native-layer.h"
#include "object-host.h"
#include "player.h"
#include "scriptpt.h"
#include "scrolbar.h"
#include "stack.h"
#include "stacksecurity.h"
#include "styledtext.h"
#include "vclip.h"
#include "widget.h"

#ifdef FEATURE_PLATFORM_PLAYER
#include "platform.h"
#endif

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as the base of all objects knows it (object-host.h)

namespace
{

class EngineObjectHost : public MCObjectHost
{
public:
	bool FindObject(MCExecContext& ctxt, MCStringRef p_text, MCObject*& r_object) override
	{
		// Create a script point with the text as source.
		MCScriptPoint sp(p_text);

		// Create a new chunk object to parse the reference into
		/* UNCHECKED */ MCAutoPointer<MCChunk> t_chunk = new (nothrow) MCChunk(False);

		// Attempt to parse a chunk. We also check that there is no 'junk' at
		// the end of the string - if there is, its an error. Note the errorlock
		// here - it stops parse errors being pushed onto MCperror.
		Symbol_type t_next_type;
		bool t_success;
		{
			MCErrorsLocked t_locked;
			t_success = (t_chunk -> parse(sp, False) == PS_NORMAL &&
			             sp.next(t_next_type) == PS_EOF);
		}

		// Now attempt to evaluate the object reference - this will only succeed
		// if the object exists.
		uint32_t t_part_id;
		if (t_success)
			t_success = t_chunk -> getobj(ctxt, r_object, t_part_id, False);
		return t_success;
	}

	MCStack *FindStack(MCStack *p_from, MCNameRef p_name) override
	{
		return p_from -> findstackname(p_name);
	}

	MCObject *FindImage(MCStack *p_from, MCNameRef p_name) override
	{
		return p_from -> getobjname(CT_IMAGE, p_name);
	}

	MCObject *CreateObject(uint1 p_type) override
	{
		switch (p_type)
		{
		case OT_STACK:
		case OT_ENCRYPT_STACK:
			{
				MCStack *t_stack = nil;
				/* UNCHECKED */ MCStackSecurityCreateStack(t_stack);
				return t_stack;
			}
		case OT_CARD:
			return new (nothrow) MCCard;
		case OT_GROUP:
			return new (nothrow) MCGroup;
		case OT_BUTTON:
			return new (nothrow) MCButton;
		case OT_FIELD:
			return new (nothrow) MCField;
		case OT_IMAGE:
			return new (nothrow) MCImage;
		case OT_SCROLLBAR:
			return new (nothrow) MCScrollbar;
		case OT_GRAPHIC:
			return new (nothrow) MCGraphic;
		case OT_PLAYER:
			return new (nothrow) MCPlayer;
		case OT_MCEPS:
			return new (nothrow) MCEPS;
		case OT_WIDGET:
			return new (nothrow) MCWidget;
		case OT_MAGNIFY:
			return new (nothrow) MCMagnify;
		case OT_COLORS:
			return new (nothrow) MCColors;
		case OT_AUDIO_CLIP:
			return new (nothrow) MCAudioClip;
		case OT_VIDEO_CLIP:
			return new (nothrow) MCVideoClip;
		case OT_STYLED_TEXT:
			return new (nothrow) MCStyledText;
		default:
			return nil;
		}
	}

	bool CreatePattern(MCImage *p_image, MCPatternRef& r_pattern) override
	{
		return p_image -> createpattern(r_pattern);
	}

	void WaitForPlayers(double p_seconds) override
	{
#ifdef FEATURE_PLATFORM_PLAYER
		MCPlatformWaitForEvent(p_seconds, true);
#endif
	}

	MCNativeLayer *CreateNativeLayer(MCObject *p_object, void *p_view) override
	{
		return MCNativeLayer::CreateNativeLayer(p_object, p_view);
	}

	void UpdateMenubar(MCStack *p_stack) override
	{
		p_stack -> updatemenubar();
	}
};

} // namespace

void MCEngineConnectObjects(void)
{
	static EngineObjectHost s_objects;
	MCObjectSetHost(&s_objects);
}

////////////////////////////////////////////////////////////////////////////////
