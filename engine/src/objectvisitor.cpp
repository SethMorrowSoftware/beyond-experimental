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
   Seth Morrow (2026), Emily-Elizabeth Howard (2026) and Tom Perry (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "aclip.h"
#include "button.h"
#include "card.h"
#include "eps.h"
#include "field.h"
#include "graphic.h"
#include "group.h"
#include "image.h"
#include "object.h"
#include "player.h"
#include "scrolbar.h"
#include "stack.h"
#include "styledtext.h"
#include "vclip.h"
#include "widget.h"

////////////////////////////////////////////////////////////////////////////////

// What visits objects (OXTObject::visit) and says nothing of a kind of them: it goes on, and a
// control of that kind is a control to it, and every one an object

OXTObjectVisitor::~OXTObjectVisitor(void)
{
}

bool OXTObjectVisitor::OnObject(OXTObject *p_object)
{
	return true;
}

bool OXTObjectVisitor::OnControl(OXTControl *p_control)
{
	return OnObject(p_control);
}

bool OXTObjectVisitor::OnStack(OXTStack *p_stack)
{
	return OnObject(p_stack);
}

bool OXTObjectVisitor::OnAudioClip(OXTAudioClip *p_audio_clip)
{
	return OnObject(p_audio_clip);
}

bool OXTObjectVisitor::OnVideoClip(OXTVideoClip *p_video_clip)
{
	return OnObject(p_video_clip);
}

bool OXTObjectVisitor::OnCard(OXTCard *p_card)
{
	return OnObject(p_card);
}

bool OXTObjectVisitor::OnGroup(OXTGroup *p_group)
{
	return OnControl(p_group);
}

bool OXTObjectVisitor::OnField(OXTField *p_field)
{
	return OnControl(p_field);
}

bool OXTObjectVisitor::OnButton(OXTButton *p_button)
{
	return OnControl(p_button);
}

bool OXTObjectVisitor::OnImage(OXTImage *p_image)
{
	return OnControl(p_image);
}

bool OXTObjectVisitor::OnScrollbar(OXTScrollbar *p_scrollbar)
{
	return OnControl(p_scrollbar);
}

bool OXTObjectVisitor::OnPlayer(OXTPlayer *p_player)
{
	return OnControl(p_player);
}

bool OXTObjectVisitor::OnEps(OXTEPS *p_eps)
{
    return OnControl(p_eps);
}

bool OXTObjectVisitor::OnGraphic(OXTGraphic *p_graphic)
{
    return OnControl(p_graphic);
}

bool OXTObjectVisitor::OnStyledText(OXTStyledText *p_styled_text)
{
	return OnObject(p_styled_text);
}

bool OXTObjectVisitor::OnWidget(OXTWidget *p_widget)
{
	return OnControl(p_widget);
}

bool OXTObjectVisitor::OnParagraph(OXTParagraph *p_paragraph)
{
	return true;
}

bool OXTObjectVisitor::OnBlock(OXTBlock *p_block)
{
	return true;
}

////////////////////////////////////////////////////////////////////////////////
