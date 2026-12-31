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

static OXTTemplatesState s_templates;

void OXTTemplatesInitialize(void)
{
	s_templates = OXTTemplatesState();
}

OXTTemplatesState& OXTTemplatesGetState(void)
{
	return s_templates;
}

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTTemplatesGetStack(void)
{
	return s_templates . stack;
}

OXTCard *OXTTemplatesGetCard(void)
{
	return s_templates . card;
}

OXTGroup *OXTTemplatesGetGroup(void)
{
	return s_templates . group;
}

OXTButton *OXTTemplatesGetButton(void)
{
	return s_templates . button;
}

OXTField *OXTTemplatesGetField(void)
{
	return s_templates . field;
}

OXTImage *OXTTemplatesGetImage(void)
{
	return s_templates . image;
}

OXTGraphic *OXTTemplatesGetGraphic(void)
{
	return s_templates . graphic;
}

OXTScrollbar *OXTTemplatesGetScrollbar(void)
{
	return s_templates . scrollbar;
}

OXTPlayer *OXTTemplatesGetPlayer(void)
{
	return s_templates . player;
}

OXTEPS *OXTTemplatesGetEPS(void)
{
	return s_templates . eps;
}

OXTAudioClip *OXTTemplatesGetAudioClip(void)
{
	return s_templates . audio_clip;
}

OXTVideoClip *OXTTemplatesGetVideoClip(void)
{
	return s_templates . video_clip;
}

////////////////////////////////////////////////////////////////////////////////
