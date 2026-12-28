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

#include "templateobjects.h"

////////////////////////////////////////////////////////////////////////////////

// Which object is the template of each type

static MCTemplatesState s_templates;

void MCTemplatesInitialize(void)
{
	s_templates = MCTemplatesState();
}

MCTemplatesState& MCTemplatesGetState(void)
{
	return s_templates;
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
