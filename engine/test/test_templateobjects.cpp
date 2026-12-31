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

#include "engine_with_objects.h"

#include "aclip.h"
#include "button.h"
#include "eps.h"
#include "field.h"
#include "graphic.h"
#include "group.h"
#include "image.h"
#include "messagepath.h"
#include "player.h"
#include "scrolbar.h"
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
	OXTObject *(*get)(void);
};

template<typename T, T *(*Get)(void)>
static OXTObject *get(void)
{
	return Get();
}

static const Template kTemplates[] =
{
	{ RT_TEMPLATE_STACK, CT_STACK, get<OXTStack, OXTTemplatesGetStack> },
	{ RT_TEMPLATE_CARD, CT_CARD, get<OXTCard, OXTTemplatesGetCard> },
	{ RT_TEMPLATE_GROUP, CT_GROUP, get<OXTGroup, OXTTemplatesGetGroup> },
	{ RT_TEMPLATE_BUTTON, CT_BUTTON, get<OXTButton, OXTTemplatesGetButton> },
	{ RT_TEMPLATE_FIELD, CT_FIELD, get<OXTField, OXTTemplatesGetField> },
	{ RT_TEMPLATE_IMAGE, CT_IMAGE, get<OXTImage, OXTTemplatesGetImage> },
	{ RT_TEMPLATE_GRAPHIC, CT_GRAPHIC, get<OXTGraphic, OXTTemplatesGetGraphic> },
	{ RT_TEMPLATE_SCROLLBAR, CT_SCROLLBAR, get<OXTScrollbar, OXTTemplatesGetScrollbar> },
	{ RT_TEMPLATE_PLAYER, CT_PLAYER, get<OXTPlayer, OXTTemplatesGetPlayer> },
	{ RT_TEMPLATE_EPS, CT_EPS, get<OXTEPS, OXTTemplatesGetEPS> },
	{ RT_TEMPLATE_AUDIO_CLIP, CT_AUDIO_CLIP, get<OXTAudioClip, OXTTemplatesGetAudioClip> },
	{ RT_TEMPLATE_VIDEO_CLIP, CT_VIDEO_CLIP, get<OXTVideoClip, OXTTemplatesGetVideoClip> },
};

class templateobjects : public EngineWithObjects
{
protected:
	void SetUp() override
	{
		EngineWithObjects::SetUp();
		OXTTemplatesOpenWithScreen();
	}

	static bool is_in_front(OXTObject *p_object)
	{
		OXTObjectList *t_first = OXTMessagePathGetScripts(true);
		OXTObjectList *t_script = t_first;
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

	std::vector<OXTObject *> all(void)
	{
		std::vector<OXTObject *> t_all;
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
		OXTObject *t_object = t_template . get();
		ASSERT_NE(nullptr, t_object) << t_template . type;
		EXPECT_EQ(t_template . type, t_object -> gettype());
		EXPECT_EQ(nullptr, t_object -> getparent()) << t_template . type;
	}
}

TEST_F(templateobjects, none_before_the_start_and_after_the_end)
{
	OXTTemplatesClose();
	for (const Template& t_template : kTemplates)
		EXPECT_EQ(nullptr, t_template . get()) << t_template . type;

	// The one that needs the screen comes by itself
	OXTTemplatesInitialize();
	OXTTemplatesOpen();
	for (const Template& t_template : kTemplates)
		EXPECT_EQ(t_template . type == CT_EPS, t_template . get() == nullptr) << t_template . type;
	OXTTemplatesOpenWithScreen();
	EXPECT_NE(nullptr, OXTTemplatesGetEPS());
}

TEST_F(templateobjects, a_reset_makes_that_one_new)
{
	for (size_t i = 0; i < sizeof(kTemplates) / sizeof(kTemplates[0]); i++)
	{
		std::vector<OXTObject *> t_before = all();
		OXTObjectHandle t_old = t_before[i] -> GetHandle();
		OXTTemplatesReset(kTemplates[i] . reset);
		std::vector<OXTObject *> t_after = all();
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
	std::vector<OXTObject *> t_before = all();
	OXTTemplatesReset(RT_CURSORS);
	OXTTemplatesReset(RT_PRINTING);
	OXTTemplatesReset(RT_UNDEFINED);
	EXPECT_EQ(t_before, all());
}

TEST_F(templateobjects, one_that_is_in_use_is_kept)
{
	OXTNewAutoNameRef t_name;
	ASSERT_TRUE(OXTNameCreateWithNativeChars((const char_t *)"changed", 7, &t_name));
	OXTButton *t_button = OXTTemplatesGetButton();
	t_button -> setname(*t_name);
	{
		OXTObjectKeeper t_keeper(t_button);
		OXTTemplatesReset(RT_TEMPLATE_BUTTON);
		OXTDeletedObjectsDoDrain();
		EXPECT_TRUE(t_button -> isdeleted());
		EXPECT_TRUE(t_button -> hasname(*t_name));
		EXPECT_FALSE(OXTTemplatesGetButton() -> hasname(*t_name));
	}
}

TEST_F(templateobjects, one_whose_script_is_inserted_is_out_of_the_way)
{
	OXTButton *t_old = OXTTemplatesGetButton();
	OXTMessagePathInsertScript(t_old, true);
	EXPECT_TRUE(is_in_front(t_old));
	OXTObjectKeeper t_keeper(t_old);
	OXTTemplatesReset(RT_TEMPLATE_BUTTON);
	EXPECT_FALSE(is_in_front(t_old));
	EXPECT_FALSE(is_in_front(OXTTemplatesGetButton()));
}

TEST_F(templateobjects, a_stack_goes_on_editing_the_new_group)
{
	OXTStack *t_stack = OXTTemplatesGetStack();
	OXTdispatcher -> appendstack(t_stack);
	t_stack -> setediting(OXTTemplatesGetGroup());
	OXTTemplatesReset(RT_TEMPLATE_GROUP);
	EXPECT_EQ(OXTTemplatesGetGroup(), t_stack -> getediting());

	// ...but not one that edits a group of its own
	OXTGroup t_group;
	t_stack -> setediting(&t_group);
	OXTTemplatesReset(RT_TEMPLATE_GROUP);
	EXPECT_EQ(&t_group, t_stack -> getediting());
	t_stack -> setediting(nil);
	OXTdispatcher -> removestack(t_stack);
}
