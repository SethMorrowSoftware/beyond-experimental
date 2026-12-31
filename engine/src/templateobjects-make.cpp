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

static void create(OXTStack*& r_stack)
{
	r_stack = static_cast<OXTStack *>(OXTObjectGetHost() -> CreateObject(OT_STACK));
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
static bool edit_new_group(OXTStack *p_stack, void *p_old_group)
{
	if (p_stack -> getediting() == p_old_group)
		p_stack -> setediting(OXTTemplatesGetState() . group);
	return true;
}

////////////////////////////////////////////////////////////////////////////////

void OXTTemplatesOpen(void)
{
	create(OXTTemplatesGetState() . stack);
	create(OXTTemplatesGetState() . audio_clip);
	OXTTemplatesGetState() . audio_clip -> init();
	create(OXTTemplatesGetState() . video_clip);
	create(OXTTemplatesGetState() . group);
	create(OXTTemplatesGetState() . card);
	create(OXTTemplatesGetState() . button);
	create(OXTTemplatesGetState() . graphic);
	create(OXTTemplatesGetState() . scrollbar);
	create(OXTTemplatesGetState() . player);
	create(OXTTemplatesGetState() . image);
	create(OXTTemplatesGetState() . field);
}

void OXTTemplatesOpenWithScreen(void)
{
	create(OXTTemplatesGetState() . eps);
}

void OXTTemplatesClose(void)
{
	destroy(OXTTemplatesGetState() . stack);
	destroy(OXTTemplatesGetState() . audio_clip);
	destroy(OXTTemplatesGetState() . video_clip);
	destroy(OXTTemplatesGetState() . group);
	destroy(OXTTemplatesGetState() . card);
	destroy(OXTTemplatesGetState() . button);
	destroy(OXTTemplatesGetState() . graphic);
	destroy(OXTTemplatesGetState() . eps);
	destroy(OXTTemplatesGetState() . scrollbar);
	destroy(OXTTemplatesGetState() . player);
	destroy(OXTTemplatesGetState() . image);
	destroy(OXTTemplatesGetState() . field);
}

////////////////////////////////////////////////////////////////////////////////

void OXTTemplatesReset(Reset_type p_type)
{
	switch (p_type)
	{
		case RT_TEMPLATE_AUDIO_CLIP:
			replace(OXTTemplatesGetState() . audio_clip);
			break;
		case RT_TEMPLATE_BUTTON:
			replace(OXTTemplatesGetState() . button);
			break;
		case RT_TEMPLATE_CARD:
			replace(OXTTemplatesGetState() . card);
			break;
		case RT_TEMPLATE_EPS:
			replace(OXTTemplatesGetState() . eps);
			break;
		case RT_TEMPLATE_FIELD:
			replace(OXTTemplatesGetState() . field);
			break;
		case RT_TEMPLATE_GRAPHIC:
			replace(OXTTemplatesGetState() . graphic);
			break;
		case RT_TEMPLATE_GROUP:
		{
			OXTGroup *t_old_group = OXTTemplatesGetState() . group;
			replace(OXTTemplatesGetState() . group);
			OXTdispatcher -> foreachstack(edit_new_group, t_old_group);
			break;
		}
		case RT_TEMPLATE_IMAGE:
			replace(OXTTemplatesGetState() . image);
			break;
		case RT_TEMPLATE_PLAYER:
			replace(OXTTemplatesGetState() . player);
			break;
		case RT_TEMPLATE_SCROLLBAR:
			replace(OXTTemplatesGetState() . scrollbar);
			break;
		case RT_TEMPLATE_STACK:
			replace(OXTTemplatesGetState() . stack);
			break;
		case RT_TEMPLATE_VIDEO_CLIP:
			replace(OXTTemplatesGetState() . video_clip);
			break;
		default:
			break;
	}
}

////////////////////////////////////////////////////////////////////////////////
