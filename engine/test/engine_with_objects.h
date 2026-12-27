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

#ifndef ENGINE_WITH_OBJECTS_H
#define ENGINE_WITH_OBJECTS_H

// (After gtest.h and prefix.h, as every file of the engine's)

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "cardlst.h"
#include "dispatch.h"
#include "globals.h"
#include "mcerror.h"
#include "osspec.h"
#include "stack.h"
#include "system.h"
#include "templateobjects.h"
#include "uidc.h"
#include "undolst.h"

// For tests that make stacks, cards and controls: the parts of a running engine that an
// object asks for when it is made and when it goes. There is no screen, and no script runs.
class EngineWithObjects : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		if (MCsystem == nil)
			MCS_preinit();
		X_clear_globals();
		MCUndoInitialize();
		MCeerror = new MCError;
		MCperror = new MCError;
		MCScreenReplace(new MCUIDC);
		MCDeletedObjectsSetup();
		MCDispatcherOpen();
		MCTemplatesOpen();
	}

	void TearDown() override
	{
		// (a message starts the engine's timer, whose signal ends a program that
		// does not wait for it)
		MCS_alarm(0.0);
		MCTemplatesClose();
		delete MCdispatcher;
		MCDispatcherInitialize();
		MCDeletedObjectsTeardown();
		MCRecentCardsFinalize();
		delete MCscreen;
		MCScreenReplace(nil);
		delete MCperror;
		MCperror = nil;
		delete MCeerror;
		MCeerror = nil;
		MCUndoFinalize();
		MCFinalize();
	}

	static MCStack *make_stack(void)
	{
		return new MCStack;
	}

	// With a name of one letter
	static MCCard *make_card(MCStack *p_stack, const char *p_name)
	{
		MCCard *t_card = new MCCard;
		t_card -> setparent(p_stack);
		MCNewAutoNameRef t_name;
		/* UNCHECKED */ MCNameCreateWithNativeChars((const char_t *)p_name, 1, &t_name);
		t_card -> setname(*t_name);
		return t_card;
	}

	// As the delete command does
	static void remove(MCObject *p_object)
	{
		p_object -> removereferences();
		p_object -> scheduledelete(false);
	}
};

#endif
