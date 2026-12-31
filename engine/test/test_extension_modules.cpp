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


/* Compiled modules of LiveCode Builder (libscript) that its compiler would not make: whose types
 * lead to themselves, and whose parts have numbers that nothing has. What a damaged file does is
 * tested in tests/lcs/core/engine-lcb/damaged.livecodescript. */

#include "gtest/gtest.h"

#include "prefix.h"

#include "foundation-auto.h"

#include <libscript/script.h>
#include <libscript/script-auto.h>

#include <functional>
#include <string>
#include <utility>

// A module that is built, and then read as from a file. Whatever refers to another part does so by
// its number, which may be that of one that comes later.
class Module
{
public:
	Module(void)
	{
		OXTScriptBeginModule(kOXTScriptModuleKindLibrary, OXTNAME("com.livecode.tests.module"), m_builder);
	}

	uindex_t optional(uindex_t p_type)
	{
		uindex_t t_type = UINDEX_MAX;
		OXTScriptAddOptionalTypeToModule(m_builder, p_type, t_type);
		return t_type;
	}

	// A record with one field, or with none
	uindex_t record(uindex_t p_type = UINDEX_MAX)
	{
		uindex_t t_type = UINDEX_MAX;
		OXTScriptBeginRecordTypeInModule(m_builder);
		if (p_type != UINDEX_MAX)
			OXTScriptContinueRecordTypeInModule(m_builder, OXTNAME("mField"), p_type);
		OXTScriptEndRecordTypeInModule(m_builder, t_type);
		return t_type;
	}

	uindex_t handler(uindex_t p_parameter, uindex_t p_return,
					 OXTScriptHandlerTypeParameterMode p_mode = kOXTScriptHandlerTypeParameterModeIn)
	{
		uindex_t t_type = UINDEX_MAX;
		OXTScriptBeginHandlerTypeInModule(m_builder, p_return);
		OXTScriptContinueHandlerTypeInModule(m_builder, p_mode, OXTNAME("pParameter"), p_parameter);
		OXTScriptEndHandlerTypeInModule(m_builder, t_type);
		return t_type;
	}

	// The type that a definition has
	uindex_t defined(uindex_t p_definition)
	{
		uindex_t t_type = UINDEX_MAX;
		OXTScriptAddDefinedTypeToModule(m_builder, p_definition, t_type);
		return t_type;
	}

	uindex_t definition(OXTScriptDefinitionKind p_kind)
	{
		uindex_t t_definition = UINDEX_MAX;
		OXTScriptAddDefinitionToModule(m_builder, p_kind, t_definition);
		return t_definition;
	}

	uindex_t type_definition(void)
	{
		return definition(kOXTScriptDefinitionKindType);
	}

	void define_type(uindex_t p_definition, uindex_t p_type)
	{
		OXTScriptAddTypeToModule(m_builder, OXTNAME("Type"), p_type, p_definition);
	}

	OXTScriptModuleBuilderRef builder(void)
	{
		return m_builder;
	}

	bool load(OXTAutoScriptModuleRef& r_module)
	{
		OXTAutoValueRefBase<OXTStreamRef> t_stream;
		OXTAutoDataRef t_data;
		void *t_bytes = nil;
		size_t t_size = 0;
		if (!OXTMemoryOutputStreamCreate(&t_stream) ||
			!OXTScriptEndModule(m_builder, *t_stream) ||
			!OXTMemoryOutputStreamFinish(*t_stream, t_bytes, t_size))
		{
			ADD_FAILURE() << "the module could not be built";
			return false;
		}
		bool t_made = OXTDataCreateWithBytes(static_cast<const byte_t *>(t_bytes), uindex_t(t_size), &t_data);
		OXTMemoryDeallocate(t_bytes);
		return t_made && OXTScriptCreateModuleFromData(*t_data, &r_module);
	}

private:
	OXTScriptModuleBuilderRef m_builder;
};

class extension_modules : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
	}

	void TearDown() override
	{
		OXTScriptSetCallStackCallback(nil);
		OXTFinalize();
	}

	// What the last error says, which is forgotten
	static std::string error(void)
	{
		OXTAutoErrorRef t_error;
		if (!OXTErrorCatch(&t_error))
			return "none";
		OXTAutoStringRefAsUTF8String t_message;
		if (!t_message.Lock(OXTErrorGetMessage(*t_error)))
			return "one without a message";
		return *t_message;
	}
};

////////////////////////////////////////////////////////////////////////////////

TEST_F(extension_modules, a_type_can_come_before_what_it_is_made_of)
{
	Module t_module;
	uindex_t t_first = t_module.type_definition();
	uindex_t t_second = t_module.type_definition();
	uindex_t t_third = t_module.type_definition();
	t_module.define_type(t_first, t_module.optional(t_module.defined(t_second)));
	t_module.define_type(t_second, t_module.record(t_module.defined(t_third)));
	t_module.define_type(t_third, t_module.record());

	OXTAutoScriptModuleRef t_loaded;
	ASSERT_TRUE(t_module.load(t_loaded)) << error();
	EXPECT_TRUE(OXTScriptEnsureModuleIsUsable(*t_loaded)) << error();
}

// Each is an error, which it still is when it is tried again.
TEST_F(extension_modules, a_type_that_leads_to_itself)
{
	static const std::function<uindex_t(Module&, uindex_t)> kWays[] =
	{
		[](Module& x_module, uindex_t p_type) { return p_type; },
		[](Module& x_module, uindex_t p_type) { return x_module.optional(p_type); },
		[](Module& x_module, uindex_t p_type) { return x_module.record(p_type); },
		[](Module& x_module, uindex_t p_type) { return x_module.handler(p_type, x_module.record()); },
		[](Module& x_module, uindex_t p_type) { return x_module.handler(x_module.record(), p_type); },
	};
	for (const auto& t_way : kWays)
	{
		for (bool t_through_another : { false, true })
		{
			SCOPED_TRACE(::testing::Message() << "way " << (&t_way - kWays) << ", through another " << t_through_another);
			Module t_module;
			uindex_t t_first = t_module.type_definition();
			uindex_t t_second = t_module.type_definition();
			uindex_t t_type = t_way(t_module, t_module.defined(t_first));
			t_module.define_type(t_first, t_through_another ? t_module.defined(t_second) : t_type);
			t_module.define_type(t_second, t_through_another ? t_type : t_module.record());

			OXTAutoScriptModuleRef t_loaded;
			ASSERT_TRUE(t_module.load(t_loaded)) << error();
			for (int i = 0; i < 2; i++)
			{
				EXPECT_FALSE(OXTScriptEnsureModuleIsUsable(*t_loaded));
				EXPECT_NE(error().find("a type refers to itself"), std::string::npos);
			}
		}
	}
}

// Types that are made of each other are made one inside the other, for which there has to be room
// on the stack.
static const char *s_start_of_stack;

static bool is_stack_nearly_full(void *p_here)
{
	return s_start_of_stack - static_cast<const char *>(p_here) > 256 * 1024;
}

TEST_F(extension_modules, types_that_are_too_deep)
{
	Module t_module;
	static const uindex_t kDepth = 20000;
	// (Each is made of the one after it)
	for (uindex_t i = 0; i < kDepth; i++)
		ASSERT_EQ(i, t_module.optional(i + 1));
	ASSERT_EQ(kDepth, t_module.record());

	OXTAutoScriptModuleRef t_loaded;
	ASSERT_TRUE(t_module.load(t_loaded)) << error();
	char t_here;
	s_start_of_stack = &t_here;
	OXTScriptSetCallStackCallback(is_stack_nearly_full);
	EXPECT_FALSE(OXTScriptEnsureModuleIsUsable(*t_loaded));
	EXPECT_NE(error(), "none");
}

////////////////////////////////////////////////////////////////////////////////

// A number that nothing has: the module is not loaded.
TEST_F(extension_modules, numbers_that_nothing_has)
{
	static const uindex_t kNone = 1000;
	static const std::pair<const char *, std::function<void(Module&)>> kMistakes[] =
	{
		{ "a type of a definition", [](Module& x_module) { x_module.defined(kNone); } },
		{ "a type of a definition that is none", [](Module& x_module) {
			uindex_t t_variable = x_module.definition(kOXTScriptDefinitionKindVariable);
			OXTScriptAddVariableToModule(x_module.builder(), OXTNAME("sVariable"), x_module.record(), t_variable);
			x_module.defined(t_variable);
		} },
		{ "an optional type", [](Module& x_module) { x_module.optional(kNone); } },
		{ "a record's field", [](Module& x_module) { x_module.record(kNone); } },
		{ "a handler's parameter", [](Module& x_module) { x_module.handler(kNone, x_module.record()); } },
		{ "a handler's result", [](Module& x_module) { x_module.handler(x_module.record(), kNone); } },
		{ "a mode of a parameter", [](Module& x_module) {
			x_module.handler(x_module.record(), x_module.record(), OXTScriptHandlerTypeParameterMode(kOXTScriptHandlerTypeParameterMode__Last));
		} },
		{ "the type of a type", [](Module& x_module) { x_module.define_type(x_module.type_definition(), kNone); } },
		{ "a constant's value", [](Module& x_module) {
			OXTScriptAddConstantToModule(x_module.builder(), OXTNAME("kConstant"), kNone, x_module.definition(kOXTScriptDefinitionKindConstant));
		} },
		{ "a variable's type", [](Module& x_module) {
			OXTScriptAddVariableToModule(x_module.builder(), OXTNAME("sVariable"), kNone, x_module.definition(kOXTScriptDefinitionKindVariable));
		} },
		{ "a foreign handler's type", [](Module& x_module) {
			OXTScriptAddForeignHandlerToModule(x_module.builder(), OXTNAME("Foreign"), kNone, OXTSTR("abs"), x_module.definition(kOXTScriptDefinitionKindForeignHandler));
		} },
		{ "a foreign handler's type that is none of a handler", [](Module& x_module) {
			OXTScriptAddForeignHandlerToModule(x_module.builder(), OXTNAME("Foreign"), x_module.record(), OXTSTR("abs"), x_module.definition(kOXTScriptDefinitionKindForeignHandler));
		} },
		{ "a property's getter", [](Module& x_module) {
			OXTScriptAddPropertyToModule(x_module.builder(), OXTNAME("property"), kNone, UINDEX_MAX, x_module.definition(kOXTScriptDefinitionKindProperty));
		} },
		{ "a property's setter", [](Module& x_module) {
			OXTScriptAddPropertyToModule(x_module.builder(), OXTNAME("property"), UINDEX_MAX, kNone, x_module.definition(kOXTScriptDefinitionKindProperty));
		} },
		{ "an event's type", [](Module& x_module) {
			OXTScriptAddEventToModule(x_module.builder(), OXTNAME("event"), kNone, x_module.definition(kOXTScriptDefinitionKindEvent));
		} },
		{ "a group's handler", [](Module& x_module) {
			uindex_t t_group;
			OXTScriptBeginDefinitionGroupInModule(x_module.builder());
			OXTScriptAddHandlerToDefinitionGroupInModule(x_module.builder(), kNone);
			OXTScriptEndDefinitionGroupInModule(x_module.builder(), t_group);
		} },
		{ "the module of what is imported", [](Module& x_module) {
			uindex_t t_import;
			OXTScriptAddImportToModule(x_module.builder(), kNone, OXTNAME("Imported"), kOXTScriptDefinitionKindHandler, x_module.record(), t_import);
		} },
	};
	for (const auto& t_mistake : kMistakes)
	{
		SCOPED_TRACE(t_mistake.first);
		Module t_module;
		// (Something of each that is good)
		t_module.define_type(t_module.type_definition(), t_module.record());
		t_mistake.second(t_module);

		OXTAutoScriptModuleRef t_loaded;
		EXPECT_FALSE(t_module.load(t_loaded));
		EXPECT_EQ(error(), "error reading module");
	}
}
