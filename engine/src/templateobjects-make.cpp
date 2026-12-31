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
#include "dispatch.h"
#include "eps.h"
#include "field.h"
#include "globals.h"
#include "graphic.h"
#include "group.h"
#include "image.h"
#include "object-host.h"
#include "player.h"
#include "scrolbar.h"
#include "stack.h"
#include "templateobjects.h"
#include "vclip.h"

////////////////////////////////////////////////////////////////////////////////

// Making the template objects, having new ones made, and deleting them

static void create(MCStack*& r_stack)
{
	r_stack = static_cast<MCStack *>(MCObjectGetHost() -> CreateObject(OT_STACK));
}

template<typename T>
static void create(T*& r_object)
{
	r_object = new (nothrow) T;
}

template<typename T>
static void destroy(T*& x_object)
{
	delete x_object;
	x_object = nil;
}

// The object that goes can be the one whose handler says reset, or be in the message path
// (insert script), or have a message on its way to it (send in): so it goes as one that is
// deleted does
template<typename T>
static void replace(T*& x_object)
{
	T *t_object;
	create(t_object);
	if (t_object == nil)
		return;
	x_object -> removereferences();
	x_object -> scheduledelete(false);
	x_object = t_object;
}

// A stack can be editing the templateGroup (start editing): it goes on with the new one
static bool edit_new_group(MCStack *p_stack, void *p_old_group)
{
	if (p_stack -> getediting() == p_old_group)
		p_stack -> setediting(MCTemplatesGetState() . group);
	return true;
}

////////////////////////////////////////////////////////////////////////////////

void MCTemplatesOpen(void)
{
	create(MCTemplatesGetState() . stack);
	create(MCTemplatesGetState() . audio_clip);
	MCTemplatesGetState() . audio_clip -> init();
	create(MCTemplatesGetState() . video_clip);
	create(MCTemplatesGetState() . group);
	create(MCTemplatesGetState() . card);
	create(MCTemplatesGetState() . button);
	create(MCTemplatesGetState() . graphic);
	create(MCTemplatesGetState() . scrollbar);
	create(MCTemplatesGetState() . player);
	create(MCTemplatesGetState() . image);
	create(MCTemplatesGetState() . field);
}

void MCTemplatesOpenWithScreen(void)
{
	create(MCTemplatesGetState() . eps);
}

void MCTemplatesClose(void)
{
	destroy(MCTemplatesGetState() . stack);
	destroy(MCTemplatesGetState() . audio_clip);
	destroy(MCTemplatesGetState() . video_clip);
	destroy(MCTemplatesGetState() . group);
	destroy(MCTemplatesGetState() . card);
	destroy(MCTemplatesGetState() . button);
	destroy(MCTemplatesGetState() . graphic);
	destroy(MCTemplatesGetState() . eps);
	destroy(MCTemplatesGetState() . scrollbar);
	destroy(MCTemplatesGetState() . player);
	destroy(MCTemplatesGetState() . image);
	destroy(MCTemplatesGetState() . field);
}

////////////////////////////////////////////////////////////////////////////////

void MCTemplatesReset(Reset_type p_type)
{
	switch (p_type)
	{
		case RT_TEMPLATE_AUDIO_CLIP:
			replace(MCTemplatesGetState() . audio_clip);
			break;
		case RT_TEMPLATE_BUTTON:
			replace(MCTemplatesGetState() . button);
			break;
		case RT_TEMPLATE_CARD:
			replace(MCTemplatesGetState() . card);
			break;
		case RT_TEMPLATE_EPS:
			replace(MCTemplatesGetState() . eps);
			break;
		case RT_TEMPLATE_FIELD:
			replace(MCTemplatesGetState() . field);
			break;
		case RT_TEMPLATE_GRAPHIC:
			replace(MCTemplatesGetState() . graphic);
			break;
		case RT_TEMPLATE_GROUP:
		{
			MCGroup *t_old_group = MCTemplatesGetState() . group;
			replace(MCTemplatesGetState() . group);
			MCdispatcher -> foreachstack(edit_new_group, t_old_group);
			break;
		}
		case RT_TEMPLATE_IMAGE:
			replace(MCTemplatesGetState() . image);
			break;
		case RT_TEMPLATE_PLAYER:
			replace(MCTemplatesGetState() . player);
			break;
		case RT_TEMPLATE_SCROLLBAR:
			replace(MCTemplatesGetState() . scrollbar);
			break;
		case RT_TEMPLATE_STACK:
			replace(MCTemplatesGetState() . stack);
			break;
		case RT_TEMPLATE_VIDEO_CLIP:
			replace(MCTemplatesGetState() . video_clip);
			break;
		default:
			break;
	}
}

////////////////////////////////////////////////////////////////////////////////
