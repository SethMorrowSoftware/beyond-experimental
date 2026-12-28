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

#ifndef __MC_TEMPLATE_OBJECTS__
#define __MC_TEMPLATE_OBJECTS__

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

void MCTemplatesInitialize(void);

// Makes them. The templateEPS has its size from the screen, so it comes when that is open
void MCTemplatesOpen(void);
void MCTemplatesOpenWithScreen(void);

// After the stacks have closed and before the screen does
void MCTemplatesClose(void);

////////////////////////////////////////////////////////////////////////////////

MCStack *MCTemplatesGetStack(void);
MCCard *MCTemplatesGetCard(void);
MCGroup *MCTemplatesGetGroup(void);
MCButton *MCTemplatesGetButton(void);
MCField *MCTemplatesGetField(void);
MCImage *MCTemplatesGetImage(void);
MCGraphic *MCTemplatesGetGraphic(void);
MCScrollbar *MCTemplatesGetScrollbar(void);
MCPlayer *MCTemplatesGetPlayer(void);
MCEPS *MCTemplatesGetEPS(void);
MCAudioClip *MCTemplatesGetAudioClip(void);
MCVideoClip *MCTemplatesGetVideoClip(void);

// The reset command: has a new one made in place of what scripts have changed. Nothing for
// what is not the type of a template object
void MCTemplatesReset(Reset_type p_type);

////////////////////////////////////////////////////////////////////////////////

// Which object is the template of each type now. Only what makes and deletes them
// (templateobjects-make.cpp) asks for all of it: everything else asks for one, above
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

MCTemplatesState& MCTemplatesGetState(void);

////////////////////////////////////////////////////////////////////////////////

#endif
