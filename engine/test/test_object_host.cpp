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

#include "button.h"
#include "currentstacks.h"
#include "exec.h"
#include "image.h"
#include "lockmessages.h"
#include "native-layer.h"
#include "object-host.h"
#include "parentscript.h"
#include "toolstate.h"

// What the base of all objects asks of the rest of the engine (object-host.h), and what it does
// with the answers. The engine's own answers are in the script tests (tests/lcs/core/engine/
// behaviors-by-text.livecodescript); here a test gives its own.

namespace
{

// A layer that keeps a view and does nothing with it. It counts itself
class TestLayer : public MCNativeLayer
{
public:
	static int count;

	TestLayer(MCObject *p_object, void *p_view)
		: m_view(p_view)
	{
		m_object = p_object;
		count += 1;
	}

	~TestLayer(void) override
	{
		count -= 1;
	}

	bool GetNativeView(void *&r_view) override
	{
		r_view = m_view;
		return true;
	}

protected:
	void doAttach(void) override {}
	void doDetach(void) override {}
	bool doPaint(MCGContextRef p_context) override { return false; }
	void doSetVisible(bool p_visible) override {}
	void doSetGeometry(const MCRectangle& p_rect) override {}
	void doSetViewportGeometry(const MCRectangle& p_rect) override {}
	void doRelayer(void) override {}

private:
	void *m_view;
};

int TestLayer::count = 0;

class TestHost : public MCObjectHost
{
public:
	MCObject *object = nil;
	MCObject *image = nil;
	MCAutoStringRef asked;
	MCStack *asked_from = nil;
	int patterns = 0;
	MCObject *layer_for = nil;
	bool layers = true;
	MCObject *made = nil;
	int mark = 0;
	int menubars = 0;
	MCStack *menubar_of = nil;

	bool FindObject(MCExecContext& ctxt, MCStringRef p_text, MCObject*& r_object) override
	{
		asked . Reset();
		asked = p_text;
		if (object == nil)
			return false;
		r_object = object;
		return true;
	}

	MCStack *FindStack(MCStack *p_from, MCNameRef p_name) override
	{
		return nil;
	}

	MCObject *FindImage(MCStack *p_from, MCNameRef p_name) override
	{
		asked_from = p_from;
		asked . Reset();
		asked = MCNameGetString(p_name);
		return image;
	}

	MCObject *CreateObject(uint1 p_type) override
	{
		mark = p_type;
		return made;
	}

	bool CreatePattern(MCImage *p_image, MCPatternRef& r_pattern) override
	{
		patterns += 1;
		r_pattern = nil;
		return false;
	}

	void WaitForPlayers(double p_seconds) override
	{
	}

	MCNativeLayer *CreateNativeLayer(MCObject *p_object, void *p_view) override
	{
		layer_for = p_object;
		return layers ? new TestLayer(p_object, p_view) : nil;
	}

	void UpdateMenubar(MCStack *p_stack) override
	{
		menubars += 1;
		menubar_of = p_stack;
	}
};

class object_host : public EngineWithObjects
{
protected:
	void SetUp() override
	{
		EngineWithObjects::SetUp();
		// (no script is told of what is made here)
		MCMessagesLocked t_locked;
		m_stack = make_stack();
		m_stack -> setparent(MCdispatcher);
		m_stack -> setname_cstring("Host");
		m_stack -> appendcard(make_card(m_stack, "a"));
		MCdispatcher -> appendstack(m_stack);
		m_button = make_button(1001);
		m_behavior = make_button(1002);
		MCObjectSetHost(&m_host);
	}

	void TearDown() override
	{
		MCEngineConnectObjects();
		EngineWithObjects::TearDown();
	}

	MCButton *make_button(uint32_t p_id)
	{
		MCButton *t_button = new MCButton;
		t_button -> setparent(m_stack -> getcards());
		t_button -> setid(p_id);
		m_stack -> appendcontrol(t_button);
		m_stack -> getcards() -> newcontrol(t_button, False);
		return t_button;
	}

	TestHost m_host;
	MCStack *m_stack = nil;
	MCButton *m_button = nil;
	MCButton *m_behavior = nil;
};

}

TEST_F(object_host, a_behavior_is_the_object_that_the_text_names)
{
	m_host . object = m_behavior;
	MCExecContext ctxt(m_button, nil, nil);
	m_button -> SetParentScript(ctxt, MCSTR("that one"));
	EXPECT_FALSE(ctxt . HasError());
	EXPECT_TRUE(MCStringIsEqualTo(*m_host . asked, MCSTR("that one"), kMCStringOptionCompareExact));
	ASSERT_NE(nullptr, m_button -> getparentscript());
	EXPECT_EQ(m_behavior, m_button -> getparentscript() -> GetObject());

	// Empty takes it away, without asking for an object
	m_host . asked . Reset();
	m_button -> SetParentScript(ctxt, kMCEmptyString);
	EXPECT_FALSE(ctxt . HasError());
	EXPECT_EQ(nullptr, m_button -> getparentscript());
	EXPECT_EQ(nullptr, *m_host . asked);
}

TEST_F(object_host, a_text_that_names_nothing_is_an_error_where_there_is_a_behavior)
{
	// (Without one nothing is said, as ever)
	MCExecContext t_quiet(m_button, nil, nil);
	m_button -> SetParentScript(t_quiet, MCSTR("nothing"));
	EXPECT_FALSE(t_quiet . HasError());

	m_host . object = m_behavior;
	MCExecContext t_set(m_button, nil, nil);
	m_button -> SetParentScript(t_set, MCSTR("that one"));
	ASSERT_NE(nullptr, m_button -> getparentscript());

	m_host . object = nil;
	MCExecContext t_bad(m_button, nil, nil);
	m_button -> SetParentScript(t_bad, MCSTR("nothing"));
	EXPECT_TRUE(t_bad . HasError());
	EXPECT_NE(nullptr, m_button -> getparentscript()) << "the behavior stays";

	m_button -> SetParentScript(t_set, kMCEmptyString);
}

TEST_F(object_host, an_image_that_is_not_near_is_asked_for)
{
	EXPECT_EQ(nullptr, m_button -> resolveimagename(MCSTR("Leaf")));
	EXPECT_EQ(m_stack, m_host . asked_from);
	EXPECT_TRUE(MCStringIsEqualTo(*m_host . asked, MCSTR("Leaf"), kMCStringOptionCompareExact));

	MCImage *t_image = new MCImage;
	m_host . image = t_image;
	EXPECT_EQ(t_image, m_button -> resolveimagename(MCSTR("Leaf")));
	m_host . image = nil;
	delete t_image;
}

TEST_F(object_host, a_view_of_the_systems_own_is_kept_by_the_layer_it_is_given)
{
	int t_first, t_second;
	void *t_view = nil;
	EXPECT_FALSE(m_button -> GetNativeView(t_view));

	EXPECT_TRUE(m_button -> SetNativeView(&t_first));
	EXPECT_EQ(m_button, m_host . layer_for);
	EXPECT_TRUE(m_button -> GetNativeView(t_view));
	EXPECT_EQ(&t_first, t_view);
	EXPECT_EQ(1, TestLayer::count);

	// Another takes its place
	EXPECT_TRUE(m_button -> SetNativeView(&t_second));
	EXPECT_TRUE(m_button -> GetNativeView(t_view));
	EXPECT_EQ(&t_second, t_view);
	EXPECT_EQ(1, TestLayer::count);

	// Where there cannot be a layer the one before stays
	m_host . layers = false;
	EXPECT_FALSE(m_button -> SetNativeView(&t_first));
	EXPECT_TRUE(m_button -> GetNativeView(t_view));
	EXPECT_EQ(&t_second, t_view);

	// None is asked for to take it away
	m_host . layer_for = nil;
	EXPECT_TRUE(m_button -> SetNativeView(nil));
	EXPECT_EQ(nullptr, m_host . layer_for);
	EXPECT_FALSE(m_button -> GetNativeView(t_view));
	EXPECT_EQ(0, TestLayer::count);
}

TEST_F(object_host, only_a_control_goes_to_a_layer)
{
	MCCard *t_card = m_stack -> getcards();
	EXPECT_FALSE(static_cast<MCObject *>(m_stack) -> setlayer(t_card, 1));
	EXPECT_FALSE(static_cast<MCObject *>(t_card) -> setlayer(t_card, 1));

	// (and that one while its card is open)
	EXPECT_FALSE(static_cast<MCObject *>(m_button) -> setlayer(t_card, 1));
}

TEST_F(object_host, an_object_that_is_read_is_of_the_kind_that_its_mark_says)
{
	m_button -> setname_cstring("written");
	MCAutoDataRef t_data;
	MCObject::pickle(m_button, 0, &t_data);
	ASSERT_NE(nullptr, *t_data);

	m_host . made = new MCButton;
	MCObject *t_read = MCObject::unpickle(*t_data, m_stack);
	EXPECT_EQ(OT_BUTTON, m_host . mark);
	EXPECT_EQ(m_host . made, t_read);
	EXPECT_TRUE(t_read != nil && t_read -> hasname(MCNAME("written")));
	delete t_read;

	// Nothing is read where there is no such kind
	m_host . made = nil;
	EXPECT_EQ(nullptr, MCObject::unpickle(*t_data, m_stack));
}

namespace
{

// How often each stack was told that the tool is another one
struct Told
{
	int times = 0;
	MCStack *stack = nil;
};

void count_tools(void *p_context, MCStack *p_stack, MCStackAttachmentEvent p_event)
{
	Told& t_told = *static_cast<Told *>(p_context);
	if (p_event == kMCStackAttachmentEventToolChanged)
		t_told . times += 1;
	t_told . stack = p_stack;
}

} // namespace

TEST_F(object_host, another_tool_is_told_to_every_stack_and_may_change_the_menu_bar)
{
	MCMessagesLocked t_locked;
	MCStack *t_other = make_stack();
	t_other -> setparent(MCdispatcher);
	t_other -> setname_cstring("Other");
	t_other -> appendcard(make_card(t_other, "b"));
	MCdispatcher -> appendstack(t_other);

	// (On macOS and Windows the template player hears of it as well, and its stack is this one)
	MCDefaultStackSet(m_stack);

	Told t_first, t_second;
	EXPECT_TRUE(m_stack -> attach(&t_first, count_tools));
	EXPECT_TRUE(m_stack -> attach(&t_first, count_tools)) << "once is enough";
	EXPECT_TRUE(t_other -> attach(&t_second, count_tools));

	// No stack is on top, so there is no menu bar to change
	MCExecContext ctxt(m_stack, nil, nil);
	MCTopStackSet(nil);
	MCToolsChoose(ctxt, kMCEmptyString, T_POINTER);
	EXPECT_EQ(T_POINTER, MCToolsGetCurrent());
	EXPECT_EQ(0, m_host . menubars);
	EXPECT_EQ(1, t_first . times);
	EXPECT_EQ(m_stack, t_first . stack);
	EXPECT_EQ(1, t_second . times);
	EXPECT_EQ(t_other, t_second . stack);

	// The same tool again is no change
	MCToolsChoose(ctxt, kMCEmptyString, T_POINTER);
	EXPECT_EQ(1, t_first . times);

	MCTopStackSet(t_other);
	m_stack -> detach(&t_first, count_tools);
	MCToolsChoose(ctxt, kMCEmptyString, T_BROWSE);
	EXPECT_EQ(T_BROWSE, MCToolsGetCurrent());
	EXPECT_EQ(1, m_host . menubars);
	EXPECT_EQ(t_other, m_host . menubar_of);
	EXPECT_EQ(1, t_first . times);
	EXPECT_EQ(2, t_second . times);

	MCTopStackSet(nil);
	MCDefaultStackSet(nil);
	t_other -> detach(&t_second, count_tools);
}
