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

#ifndef __OXT_TEMPLATE_OBJECTS__
#define __OXT_TEMPLATE_OBJECTS__

#include "objdefs.h"
#include "parsedef.h"

// The template objects: one object of each type that is on no stack, which a script calls
// the templateButton, the templateStack and so on (templateobjects.cpp). What a script
// creates is a copy of the one of its type, and so is much of what the engine makes itself:
// the cards of a new stack, the scrollbars of a field, the image that a picture is imported
// into.
//
// All of it is on the thread that scripts run on. A script can have one made new at any
// time, even in a handler of that object, so ask for it each time.

////////////////////////////////////////////////////////////////////////////////

void OXTTemplatesInitialize(void);

// Makes them. The templateEPS has its size from the screen, so it comes when that is open
void OXTTemplatesOpen(void);
void OXTTemplatesOpenWithScreen(void);

// After the stacks have closed and before the screen does
void OXTTemplatesClose(void);

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTTemplatesGetStack(void);
OXTCard *OXTTemplatesGetCard(void);
OXTGroup *OXTTemplatesGetGroup(void);
OXTButton *OXTTemplatesGetButton(void);
OXTField *OXTTemplatesGetField(void);
OXTImage *OXTTemplatesGetImage(void);
OXTGraphic *OXTTemplatesGetGraphic(void);
OXTScrollbar *OXTTemplatesGetScrollbar(void);
OXTPlayer *OXTTemplatesGetPlayer(void);
OXTEPS *OXTTemplatesGetEPS(void);
OXTAudioClip *OXTTemplatesGetAudioClip(void);
OXTVideoClip *OXTTemplatesGetVideoClip(void);

// The reset command: has a new one made in place of what scripts have changed. Nothing for
// what is not the type of a template object
void OXTTemplatesReset(Reset_type p_type);

////////////////////////////////////////////////////////////////////////////////

// Which object is the template of each type now. Only what makes and deletes them
// (templateobjects-make.cpp) asks for all of it: everything else asks for one, above
struct OXTTemplatesState
{
	OXTStack *stack = nil;
	OXTCard *card = nil;
	OXTGroup *group = nil;
	OXTButton *button = nil;
	OXTField *field = nil;
	OXTImage *image = nil;
	OXTGraphic *graphic = nil;
	OXTScrollbar *scrollbar = nil;
	OXTPlayer *player = nil;
	OXTEPS *eps = nil;
	OXTAudioClip *audio_clip = nil;
	OXTVideoClip *video_clip = nil;
};

OXTTemplatesState& OXTTemplatesGetState(void);

////////////////////////////////////////////////////////////////////////////////

#endif
