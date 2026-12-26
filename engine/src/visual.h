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

//
// Visual effect class declarations
//
#ifndef	VISUAL_H
#define	VISUAL_H

#include "statemnt.h"

class MCVisualEffect : public MCStatement
{
	struct KeyValue
	{
		KeyValue *next;
		const char *key;
		bool has_id;
		MCExpression *value;
	};

	MCExpression *nameexp;
	MCExpression *soundexp;
	KeyValue *parameters;
	
	Visual_effects effect;
	Visual_effects direction;
	Visual_effects speed;
	Visual_effects image;
public:
	MCVisualEffect()
	{
		nameexp = soundexp = NULL;
		parameters = NULL;
		image = VE_CARD;
		effect = direction = VE_UNDEFINED;
		speed = VE_NORMAL;
	}
	virtual ~MCVisualEffect();
	virtual Parse_stat parse(MCScriptPoint &);
    virtual void exec_ctxt(MCExecContext &ctxt);
};

struct MCEffectArgument
{
	MCEffectArgument *next;
	MCStringRef key;
	MCStringRef value;
};

class MCEffectList
{
public:
	MCEffectList *next;
	MCStringRef name;
	MCStringRef sound;
	MCEffectArgument *arguments;
	
	Visual_effects type;
	Visual_effects direction;
	Visual_effects speed;
	Visual_effects image;
	
	MCEffectList()
	{
		arguments = NULL;
		next = NULL;
		name = sound = NULL;
		type = direction = speed = image = VE_UNDEFINED;
	}
	~MCEffectList();
};

// OXT-Beyond: the visual effects that a script has asked for and that no change of
// the screen has shown yet. They wait, in the order in which they were asked for,
// until a card or a stack takes the place of another in a window, or the screen is
// unlocked. Then they are shown one after the other (MCStack::effectrect), or
// forgotten where nobody would see them.

void MCEffectsInitialize(void);
void MCEffectsFinalize(void);

// p_effect waits behind the others, and is deleted with them
void MCEffectsAdd(MCEffectList *p_effect);

bool MCEffectsAreWaiting(void);

// The first effect, with the others behind it, for the caller to show and delete.
// None waits from then on.
MCEffectList *MCEffectsTake(void);

void MCEffectsForget(void);

// The part of the card in which "unlock screen" shows them, as the last "lock screen
// for visual effect" said
void MCEffectsSetRect(const MCRectangle& p_rect);
MCRectangle MCEffectsGetRect(void);

#endif
