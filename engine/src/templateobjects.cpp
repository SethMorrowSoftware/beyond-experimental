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
#include "player.h"
#include "scrolbar.h"
#include "stack.h"
#include "stacksecurity.h"
#include "templateobjects.h"
#include "vclip.h"

////////////////////////////////////////////////////////////////////////////////

struct MCTemplatesState
{
	MCStack *stack = nil;
	MCCard *card = nil;
	MCGroup *group = nil;
	MCButton *button = nil;
	MCField *field = nil;
	MCImage *image = nil;
	MCGraphic *graphic = nil;
	MCScrollbar *scrollbar = nil;
	MCPlayer *player = nil;
	MCEPS *eps = nil;
	MCAudioClip *audio_clip = nil;
	MCVideoClip *video_clip = nil;
};

static MCTemplatesState s_templates;

////////////////////////////////////////////////////////////////////////////////

static void create(MCStack*& r_stack)
{
	/* UNCHECKED */ MCStackSecurityCreateStack(r_stack);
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
		p_stack -> setediting(s_templates . group);
	return true;
}

////////////////////////////////////////////////////////////////////////////////

void MCTemplatesInitialize(void)
{
	s_templates = MCTemplatesState();
}

void MCTemplatesOpen(void)
{
	create(s_templates . stack);
	create(s_templates . audio_clip);
	s_templates . audio_clip -> init();
	create(s_templates . video_clip);
	create(s_templates . group);
	create(s_templates . card);
	create(s_templates . button);
	create(s_templates . graphic);
	create(s_templates . scrollbar);
	create(s_templates . player);
	create(s_templates . image);
	create(s_templates . field);
}

void MCTemplatesOpenWithScreen(void)
{
	create(s_templates . eps);
}

void MCTemplatesClose(void)
{
	destroy(s_templates . stack);
	destroy(s_templates . audio_clip);
	destroy(s_templates . video_clip);
	destroy(s_templates . group);
	destroy(s_templates . card);
	destroy(s_templates . button);
	destroy(s_templates . graphic);
	destroy(s_templates . eps);
	destroy(s_templates . scrollbar);
	destroy(s_templates . player);
	destroy(s_templates . image);
	destroy(s_templates . field);
}

////////////////////////////////////////////////////////////////////////////////

MCStack *MCTemplatesGetStack(void)
{
	return s_templates . stack;
}

MCCard *MCTemplatesGetCard(void)
{
	return s_templates . card;
}

MCGroup *MCTemplatesGetGroup(void)
{
	return s_templates . group;
}

MCButton *MCTemplatesGetButton(void)
{
	return s_templates . button;
}

MCField *MCTemplatesGetField(void)
{
	return s_templates . field;
}

MCImage *MCTemplatesGetImage(void)
{
	return s_templates . image;
}

MCGraphic *MCTemplatesGetGraphic(void)
{
	return s_templates . graphic;
}

MCScrollbar *MCTemplatesGetScrollbar(void)
{
	return s_templates . scrollbar;
}

MCPlayer *MCTemplatesGetPlayer(void)
{
	return s_templates . player;
}

MCEPS *MCTemplatesGetEPS(void)
{
	return s_templates . eps;
}

MCAudioClip *MCTemplatesGetAudioClip(void)
{
	return s_templates . audio_clip;
}

MCVideoClip *MCTemplatesGetVideoClip(void)
{
	return s_templates . video_clip;
}

////////////////////////////////////////////////////////////////////////////////

void MCTemplatesReset(Reset_type p_type)
{
	switch (p_type)
	{
		case RT_TEMPLATE_AUDIO_CLIP:
			replace(s_templates . audio_clip);
			break;
		case RT_TEMPLATE_BUTTON:
			replace(s_templates . button);
			break;
		case RT_TEMPLATE_CARD:
			replace(s_templates . card);
			break;
		case RT_TEMPLATE_EPS:
			replace(s_templates . eps);
			break;
		case RT_TEMPLATE_FIELD:
			replace(s_templates . field);
			break;
		case RT_TEMPLATE_GRAPHIC:
			replace(s_templates . graphic);
			break;
		case RT_TEMPLATE_GROUP:
		{
			MCGroup *t_old_group = s_templates . group;
			replace(s_templates . group);
			MCdispatcher -> foreachstack(edit_new_group, t_old_group);
			break;
		}
		case RT_TEMPLATE_IMAGE:
			replace(s_templates . image);
			break;
		case RT_TEMPLATE_PLAYER:
			replace(s_templates . player);
			break;
		case RT_TEMPLATE_SCROLLBAR:
			replace(s_templates . scrollbar);
			break;
		case RT_TEMPLATE_STACK:
			replace(s_templates . stack);
			break;
		case RT_TEMPLATE_VIDEO_CLIP:
			replace(s_templates . video_clip);
			break;
		default:
			break;
	}
}

////////////////////////////////////////////////////////////////////////////////
