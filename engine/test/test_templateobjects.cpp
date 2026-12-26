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

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "aclip.h"
#include "button.h"
#include "card.h"
#include "cardlst.h"
#include "dispatch.h"
#include "eps.h"
#include "field.h"
#include "globals.h"
#include "graphic.h"
#include "group.h"
#include "image.h"
#include "mcerror.h"
#include "messagepath.h"
#include "osspec.h"
#include "player.h"
#include "scrolbar.h"
#include "stack.h"
#include "system.h"
#include "templateobjects.h"
#include "uidc.h"
#include "undolst.h"
#include "vclip.h"

#include <vector>

// The template objects (templateobjects.cpp): one of each type, made at the start and made
// new by the reset command. What copies them is in the script tests
// (tests/lcs/core/interface/template-objects.livecodescript).

namespace
{

struct Template
{
	Reset_type reset;
	Chunk_term type;
	MCObject *(*get)(void);
};

template<typename T, T *(*Get)(void)>
static MCObject *get(void)
{
	return Get();
}

static const Template kTemplates[] =
{
	{ RT_TEMPLATE_STACK, CT_STACK, get<MCStack, MCTemplatesGetStack> },
	{ RT_TEMPLATE_CARD, CT_CARD, get<MCCard, MCTemplatesGetCard> },
	{ RT_TEMPLATE_GROUP, CT_GROUP, get<MCGroup, MCTemplatesGetGroup> },
	{ RT_TEMPLATE_BUTTON, CT_BUTTON, get<MCButton, MCTemplatesGetButton> },
	{ RT_TEMPLATE_FIELD, CT_FIELD, get<MCField, MCTemplatesGetField> },
	{ RT_TEMPLATE_IMAGE, CT_IMAGE, get<MCImage, MCTemplatesGetImage> },
	{ RT_TEMPLATE_GRAPHIC, CT_GRAPHIC, get<MCGraphic, MCTemplatesGetGraphic> },
	{ RT_TEMPLATE_SCROLLBAR, CT_SCROLLBAR, get<MCScrollbar, MCTemplatesGetScrollbar> },
	{ RT_TEMPLATE_PLAYER, CT_PLAYER, get<MCPlayer, MCTemplatesGetPlayer> },
	{ RT_TEMPLATE_EPS, CT_EPS, get<MCEPS, MCTemplatesGetEPS> },
	{ RT_TEMPLATE_AUDIO_CLIP, CT_AUDIO_CLIP, get<MCAudioClip, MCTemplatesGetAudioClip> },
	{ RT_TEMPLATE_VIDEO_CLIP, CT_VIDEO_CLIP, get<MCVideoClip, MCTemplatesGetVideoClip> },
};

class templateobjects : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		if (MCsystem == nil)
			MCS_preinit();
		X_clear_globals();
		MCundos = new MCUndolist;
		MCeerror = new MCError;
		MCperror = new MCError;
		MCscreen = new MCUIDC;
		MCrecent = new MCCardlist;
		MCcstack = new MCCardlist;
		MCDeletedObjectsSetup();
		MCdispatcher = new MCDispatch;
		open();
	}

	void TearDown() override
	{
		MCTemplatesClose();
		delete MCdispatcher;
		MCdispatcher = nil;
		MCDeletedObjectsTeardown();
		delete MCcstack;
		MCcstack = nil;
		delete MCrecent;
		MCrecent = nil;
		delete MCscreen;
		MCscreen = nil;
		delete MCperror;
		MCperror = nil;
		delete MCeerror;
		MCeerror = nil;
		delete MCundos;
		MCundos = nil;
		MCFinalize();
	}

	void open(void)
	{
		MCTemplatesInitialize();
		MCTemplatesOpen();
		MCTemplatesOpenWithScreen();
	}

	static bool is_in_front(MCObject *p_object)
	{
		MCObjectList *t_first = MCMessagePathGetScripts(true);
		MCObjectList *t_script = t_first;
		if (t_script != nil)
			do
			{
				if (!t_script -> getremoved() && t_script -> getobject() == p_object)
					return true;
				t_script = t_script -> next();
			}
			while (t_script != t_first);
		return false;
	}

	std::vector<MCObject *> all(void)
	{
		std::vector<MCObject *> t_all;
		for (const Template& t_template : kTemplates)
			t_all . push_back(t_template . get());
		return t_all;
	}
};

} // namespace

TEST_F(templateobjects, one_of_each_type_that_is_on_nothing)
{
	for (const Template& t_template : kTemplates)
	{
		MCObject *t_object = t_template . get();
		ASSERT_NE(nullptr, t_object) << t_template . type;
		EXPECT_EQ(t_template . type, t_object -> gettype());
		EXPECT_EQ(nullptr, t_object -> getparent()) << t_template . type;
	}
}

TEST_F(templateobjects, none_before_the_start_and_after_the_end)
{
	MCTemplatesClose();
	for (const Template& t_template : kTemplates)
		EXPECT_EQ(nullptr, t_template . get()) << t_template . type;

	// The one that needs the screen comes by itself
	MCTemplatesInitialize();
	MCTemplatesOpen();
	for (const Template& t_template : kTemplates)
		EXPECT_EQ(t_template . type == CT_EPS, t_template . get() == nullptr) << t_template . type;
	MCTemplatesOpenWithScreen();
	EXPECT_NE(nullptr, MCTemplatesGetEPS());
}

TEST_F(templateobjects, a_reset_makes_that_one_new)
{
	for (size_t i = 0; i < sizeof(kTemplates) / sizeof(kTemplates[0]); i++)
	{
		std::vector<MCObject *> t_before = all();
		MCObjectHandle t_old = t_before[i] -> GetHandle();
		MCTemplatesReset(kTemplates[i] . reset);
		std::vector<MCObject *> t_after = all();
		for (size_t j = 0; j < t_before . size(); j++)
			EXPECT_EQ(i != j, t_before[j] == t_after[j]) << kTemplates[j] . type << " at the reset of " << kTemplates[i] . type;
		EXPECT_EQ(kTemplates[i] . type, t_after[i] -> gettype());
		EXPECT_EQ(nullptr, t_after[i] -> getparent());

		// What knew the old one does not find it any more
		EXPECT_FALSE(t_old . IsValid()) << kTemplates[i] . type;
	}
}

TEST_F(templateobjects, a_reset_of_something_else_does_nothing)
{
	std::vector<MCObject *> t_before = all();
	MCTemplatesReset(RT_CURSORS);
	MCTemplatesReset(RT_PRINTING);
	MCTemplatesReset(RT_UNDEFINED);
	EXPECT_EQ(t_before, all());
}

TEST_F(templateobjects, one_that_is_in_use_is_kept)
{
	MCNewAutoNameRef t_name;
	ASSERT_TRUE(MCNameCreateWithNativeChars((const char_t *)"changed", 7, &t_name));
	MCButton *t_button = MCTemplatesGetButton();
	t_button -> setname(*t_name);
	{
		MCObjectKeeper t_keeper(t_button);
		MCTemplatesReset(RT_TEMPLATE_BUTTON);
		MCDeletedObjectsDoDrain();
		EXPECT_TRUE(t_button -> isdeleted());
		EXPECT_TRUE(t_button -> hasname(*t_name));
		EXPECT_FALSE(MCTemplatesGetButton() -> hasname(*t_name));
	}
}

TEST_F(templateobjects, one_whose_script_is_inserted_is_out_of_the_way)
{
	MCButton *t_old = MCTemplatesGetButton();
	MCMessagePathInsertScript(t_old, true);
	EXPECT_TRUE(is_in_front(t_old));
	MCObjectKeeper t_keeper(t_old);
	MCTemplatesReset(RT_TEMPLATE_BUTTON);
	EXPECT_FALSE(is_in_front(t_old));
	EXPECT_FALSE(is_in_front(MCTemplatesGetButton()));
}

TEST_F(templateobjects, a_stack_goes_on_editing_the_new_group)
{
	MCStack *t_stack = MCTemplatesGetStack();
	MCdispatcher -> appendstack(t_stack);
	t_stack -> setediting(MCTemplatesGetGroup());
	MCTemplatesReset(RT_TEMPLATE_GROUP);
	EXPECT_EQ(MCTemplatesGetGroup(), t_stack -> getediting());

	// ...but not one that edits a group of its own
	MCGroup t_group;
	t_stack -> setediting(&t_group);
	MCTemplatesReset(RT_TEMPLATE_GROUP);
	EXPECT_EQ(&t_group, t_stack -> getediting());
	t_stack -> setediting(nil);
	MCdispatcher -> removestack(t_stack);
}
