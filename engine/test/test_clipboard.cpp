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

#include "clipboard.h"
#include "globals.h"

#include <map>
#include <string>
#include <vector>

////////////////////////////////////////////////////////////////////////////////

// What all platforms have in common of the clipboard (clipboard.h): when it is
// fetched from the system, when it is given to it, and what becomes of what was
// there. The system's clipboard is one of this test's, which another program can
// change, or keep to itself for a while.

namespace
{

// The data in each of its forms
typedef std::map<std::string, std::string> Forms;

// The system's clipboard, or what is dragged
struct System
{
	std::vector<Forms> items;
	// What put them there, if it was a clipboard of this program
	const void *owner = nullptr;
	// Whether another program lets nobody else use it now
	bool is_kept = false;

	// How often it has been fetched, and how often replaced from here
	int pulls = 0;
	int pushes = 0;

	void other_program_copies(const std::vector<Forms>& p_items)
	{
		items = p_items;
		owner = nullptr;
	}
};

std::string text_of(OXTStringRef p_string)
{
	OXTAutoStringRefAsUTF8String t_utf8;
	EXPECT_TRUE(t_utf8.Lock(p_string));
	return std::string(*t_utf8, t_utf8.Size());
}

std::string text_of(OXTDataRef p_data)
{
	return std::string((const char *)OXTDataGetBytePtr(p_data), OXTDataGetLength(p_data));
}

OXTDataRef data_of(const std::string& p_text)
{
	OXTDataRef t_data = nil;
	EXPECT_TRUE(OXTDataCreateWithBytes((const byte_t *)p_text.data(), (uindex_t)p_text.size(), t_data));
	return t_data;
}

class TestRawClipboard;

class TestRep : public OXTRawClipboardItemRep
{
public:
	TestRep(const std::string& p_type, const std::string& p_data)
		: type(p_type), data(p_data)
	{
	}

	OXTStringRef CopyTypeString() const override
	{
		OXTStringRef t_type = nil;
		EXPECT_TRUE(OXTStringCreateWithCString(type.c_str(), t_type));
		return t_type;
	}

	OXTDataRef CopyData() const override
	{
		return data_of(data);
	}

	std::string type;
	std::string data;
};

class TestItem : public OXTRawClipboardItem
{
public:
	TestItem(TestRawClipboard *p_clipboard)
		: clipboard(p_clipboard)
	{
		alive++;
	}

	~TestItem() override
	{
		for (TestRep *t_rep : reps)
			delete t_rep;
		alive--;
	}

	uindex_t GetRepresentationCount() const override
	{
		return (uindex_t)reps.size();
	}

	const TestRep *FetchRepresentationAtIndex(uindex_t p_index) const override
	{
		return p_index < reps.size() ? reps[p_index] : nullptr;
	}

	bool AddRepresentation(OXTStringRef p_type, OXTDataRef p_bytes) override;

	bool AddRepresentation(OXTStringRef, render_callback_t, void *) override
	{
		return false;
	}

	TestRawClipboard *clipboard;
	std::vector<TestRep *> reps;

	static int alive;
};

int TestItem::alive = 0;

// A system's clipboard has one item in all forms, or can have several
class TestRawClipboard : public OXTRawClipboard
{
public:
	TestRawClipboard(System& p_system, bool p_has_several_items = false)
		: system(p_system), has_several_items(p_has_several_items)
	{
		alive++;
	}

	~TestRawClipboard() override
	{
		drop_items();
		alive--;
	}

	uindex_t GetItemCount() const override
	{
		return (uindex_t)items.size();
	}

	const TestItem *GetItemAtIndex(uindex_t p_index) const override
	{
		return const_cast<TestRawClipboard *>(this)->GetItemAtIndex(p_index);
	}

	TestItem *GetItemAtIndex(uindex_t p_index) override
	{
		if (p_index >= items.size())
			return nullptr;
		items[p_index]->Retain();
		return items[p_index];
	}

	void Clear() override
	{
		drop_items();
		is_changed = true;
		is_external = false;
	}

	bool IsOwned() const override
	{
		return system.owner == this;
	}

	bool IsExternalData() const override
	{
		return is_external;
	}

	TestItem *CreateNewItem() override
	{
		return new TestItem(this);
	}

	bool AddItem(OXTRawClipboardItem *p_item) override
	{
		p_item->Retain();
		items.push_back(static_cast<TestItem *>(p_item));
		is_changed = true;
		return true;
	}

	bool PushUpdates() override
	{
		if (!is_changed)
			return true;
		if (system.is_kept)
			return false;

		system.pushes++;
		system.items.clear();
		for (const TestItem *t_item : items)
		{
			Forms t_forms;
			for (const TestRep *t_rep : t_item->reps)
				t_forms[t_rep->type] = t_rep->data;
			system.items.push_back(t_forms);
		}
		system.owner = this;
		is_changed = false;
		return true;
	}

	bool PullUpdates() override
	{
		if (IsOwned())
			return true;

		drop_items();
		is_changed = false;
		is_external = false;
		system.pulls++;
		if (system.is_kept)
			return false;

		for (const Forms& t_forms : system.items)
		{
			items.push_back(new TestItem(this));
			for (const auto& t_form : t_forms)
				items.back()->reps.push_back(new TestRep(t_form.first, t_form.second));
		}
		is_external = true;
		return true;
	}

	bool FlushData() override
	{
		return true;
	}

	uindex_t GetMaximumItemCount() const override
	{
		return has_several_items ? UINDEX_MAX : 1;
	}

	OXTStringRef GetKnownTypeString(OXTRawClipboardKnownType p_type) const override
	{
		switch (p_type)
		{
			case kOXTRawClipboardKnownTypeUTF8:
				return OXTSTR("text");
			case kOXTRawClipboardKnownTypeHTML:
				return OXTSTR("html");
			case kOXTRawClipboardKnownTypeRTF:
				return OXTSTR("rtf");
			case kOXTRawClipboardKnownTypePNG:
				return OXTSTR("png");
			case kOXTRawClipboardKnownTypeWinDIBv5:
				return OXTSTR("bitmap");
			case kOXTRawClipboardKnownTypeLiveCodeObjects:
				return OXTSTR("objects");
			case kOXTRawClipboardKnownTypeFileURL:
				return has_several_items ? OXTSTR("file") : nil;
			case kOXTRawClipboardKnownTypeFileURLList:
				return has_several_items ? nil : OXTSTR("files");
			default:
				return nil;
		}
	}

	OXTDataRef EncodeFileListForTransfer(OXTStringRef p_paths) const override
	{
		return data_of(text_of(p_paths));
	}

	OXTStringRef DecodeTransferredFileList(OXTDataRef p_data) const override
	{
		OXTStringRef t_paths = nil;
		EXPECT_TRUE(OXTStringDecode(p_data, kOXTStringEncodingUTF8, false, t_paths));
		return t_paths;
	}

	OXTDataRef EncodeHTMLFragmentForTransfer(OXTDataRef p_html) const override
	{
		return OXTValueRetain(p_html);
	}

	OXTDataRef DecodeTransferredHTML(OXTDataRef p_html) const override
	{
		return OXTValueRetain(p_html);
	}

	OXTDataRef EncodeBMPForTransfer(OXTDataRef p_bmp) const override
	{
		if (!takes_bitmaps)
			return nil;
		return OXTRawClipboard::EncodeBMPForTransfer(p_bmp);
	}

	System& system;
	bool has_several_items;
	bool takes_bitmaps = true;
	bool is_changed = false;
	bool is_external = false;
	std::vector<TestItem *> items;

	static int alive;

private:
	void drop_items()
	{
		for (TestItem *t_item : items)
			t_item->Release();
		items.clear();
	}
};

int TestRawClipboard::alive = 0;

bool TestItem::AddRepresentation(OXTStringRef p_type, OXTDataRef p_bytes)
{
	if (clipboard->IsExternalData())
		return false;

	clipboard->is_changed = true;
	for (TestRep *t_rep : reps)
		if (t_rep->type == text_of(p_type))
		{
			t_rep->data = text_of(p_bytes);
			return true;
		}
	reps.push_back(new TestRep(text_of(p_type), text_of(p_bytes)));
	return true;
}

////////////////////////////////////////////////////////////////////////////////

class clipboard : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		m_raw = new TestRawClipboard(m_system);
		m_clipboard = OXTClipboard::Create(m_raw);
	}

	void TearDown() override
	{
		m_clipboard->Release();
		EXPECT_EQ(0, TestItem::alive);
		EXPECT_EQ(0, TestRawClipboard::alive);
		OXTFinalize();
	}

	// Another one in place of the clipboard
	void use(TestRawClipboard *p_raw, bool p_is_dragboard = false)
	{
		m_clipboard->Release();
		m_raw = p_raw;
		m_clipboard = OXTClipboard::Create(m_raw, p_is_dragboard);
	}

	void other_program_copies(const std::string& p_text)
	{
		m_system.other_program_copies({ { { "text", p_text } } });
	}

	bool add_text(const std::string& p_text, bool p_keep_styles = false)
	{
		OXTAutoStringRef t_text;
		EXPECT_TRUE(OXTStringCreateWithCString(p_text.c_str(), &t_text));
		return m_clipboard->AddText(*t_text, p_keep_styles);
	}

	bool add_html(const std::string& p_html)
	{
		OXTAutoStringRef t_html;
		EXPECT_TRUE(OXTStringCreateWithCString(p_html.c_str(), &t_html));
		return m_clipboard->AddHTML(*t_html);
	}

	// What a script finds: "-" if there is no text
	std::string text()
	{
		OXTAutoStringRef t_text;
		return m_clipboard->CopyAsText(&t_text) ? text_of(*t_text) : "-";
	}

	std::string files()
	{
		OXTAutoStringRef t_files;
		return m_clipboard->CopyAsFileList(&t_files) ? text_of(*t_files) : "-";
	}

	// What other programs find
	Forms given()
	{
		return m_system.items.empty() ? Forms() : m_system.items[0];
	}

	System m_system;
	TestRawClipboard *m_raw;
	OXTClipboard *m_clipboard;
};

TEST_F(clipboard, what_another_program_has_copied_is_there)
{
	other_program_copies("one");
	EXPECT_EQ("one", text());
	other_program_copies("two");
	EXPECT_EQ("two", text());
	EXPECT_EQ(0, m_system.pushes);
}

TEST_F(clipboard, while_it_is_locked_it_stays_as_it_was)
{
	other_program_copies("one");
	{
		OXTClipboard::AutoLock t_lock(m_clipboard);
		EXPECT_TRUE(t_lock.IsCurrent());
		other_program_copies("two");
		EXPECT_EQ("one", text());
		EXPECT_EQ(1, m_system.pulls);
	}
	EXPECT_FALSE(m_clipboard->IsLocked());
	EXPECT_EQ("two", text());
}

// It stayed locked for good after that, and no program saw what the other copied
TEST_F(clipboard, one_that_another_program_keeps_comes_back)
{
	other_program_copies("one");
	EXPECT_EQ("one", text());
	m_system.is_kept = true;
	{
		OXTClipboard::AutoLock t_lock(m_clipboard);
		EXPECT_FALSE(t_lock.IsCurrent());
		EXPECT_EQ("-", text());
	}
	EXPECT_FALSE(m_clipboard->IsLocked());

	m_system.is_kept = false;
	EXPECT_EQ("one", text());
	EXPECT_TRUE(add_text("two"));
	EXPECT_EQ(Forms({ { "text", "two" } }), given());
}

TEST_F(clipboard, what_does_not_get_there_is_known_and_does_not_come_later)
{
	other_program_copies("one");
	m_system.is_kept = true;
	{
		OXTClipboard::AutoLock t_lock(m_clipboard, true);
		m_clipboard->Clear();
		EXPECT_TRUE(add_text("two"));
		EXPECT_FALSE(t_lock.Unlock());
	}

	m_system.is_kept = false;
	EXPECT_EQ("one", text());
	EXPECT_EQ(0, m_system.pushes);
	EXPECT_EQ(Forms({ { "text", "one" } }), given());
}

TEST_F(clipboard, all_changes_while_it_is_locked_are_one)
{
	other_program_copies("one");
	{
		OXTClipboard::AutoLock t_lock(m_clipboard, true);
		m_clipboard->Clear();
		EXPECT_TRUE(add_text("two"));
		EXPECT_EQ(0, m_system.pushes);
		EXPECT_TRUE(t_lock.Unlock());
		EXPECT_FALSE(m_clipboard->IsLocked());
	}
	EXPECT_EQ(1, m_system.pushes);
	EXPECT_EQ(Forms({ { "text", "two" } }), given());
}

TEST_F(clipboard, clearing_it_asks_no_other_program)
{
	other_program_copies("one");
	m_clipboard->Clear();
	EXPECT_EQ(0, m_system.pulls);
	EXPECT_EQ(1, m_system.pushes);
	EXPECT_EQ(Forms(), given());
	EXPECT_TRUE(m_clipboard->IsEmpty());
}

TEST_F(clipboard, reading_what_was_copied_here_changes_nothing)
{
	EXPECT_TRUE(add_text("one"));
	EXPECT_EQ("one", text());
	EXPECT_TRUE(m_clipboard->HasText());
	EXPECT_EQ(1, m_system.pushes);
}

// (as "set the rawClipboardData[…]" does, which the clipboard did not notice)
TEST_F(clipboard, a_form_that_is_added_to_what_is_there_gets_to_other_programs)
{
	EXPECT_TRUE(add_text("one"));
	{
		OXTClipboard::AutoLock t_lock(m_clipboard);
		OXTAutoDataRef t_data;
		t_data.Give(data_of("{one}"));
		OXTAutoRefcounted<OXTRawClipboardItem> t_item = m_clipboard->GetRawClipboard()->GetItemAtIndex(0);
		EXPECT_TRUE(t_item->AddRepresentation(OXTSTR("own"), *t_data));
	}
	EXPECT_EQ(2, m_system.pushes);
	EXPECT_EQ(Forms({ { "text", "one" }, { "own", "{one}" } }), given());
}

TEST_F(clipboard, what_is_added_to_what_another_program_copied_replaces_it)
{
	m_system.other_program_copies({ { { "text", "one" }, { "other", "1" } } });
	EXPECT_TRUE(add_text("two"));
	EXPECT_EQ(Forms({ { "text", "two" } }), given());
}

TEST_F(clipboard, text_takes_the_place_of_text_with_styles)
{
	EXPECT_TRUE(add_html("<b>one</b>"));
	EXPECT_TRUE(add_text("two"));
	EXPECT_EQ(Forms({ { "text", "two" } }), given());
}

TEST_F(clipboard, text_can_be_added_to_what_has_styles)
{
	EXPECT_TRUE(add_html("<b>one</b>"));
	EXPECT_TRUE(add_text("one", true));
	EXPECT_EQ(Forms({ { "text", "one" }, { "html", "<b>one</b>" } }), given());
}

TEST_F(clipboard, private_data_stays_until_another_program_copies)
{
	OXTAutoDataRef t_data;
	t_data.Give(data_of("mine"));
	{
		OXTClipboard::AutoLock t_lock(m_clipboard);
		EXPECT_TRUE(m_clipboard->AddPrivateData(*t_data));
	}
	{
		OXTClipboard::AutoLock t_lock(m_clipboard);
		EXPECT_TRUE(m_clipboard->HasPrivateData());
	}
	// (other programs find nothing in it)
	EXPECT_EQ(Forms(), given());

	other_program_copies("one");
	{
		OXTClipboard::AutoLock t_lock(m_clipboard);
		EXPECT_FALSE(m_clipboard->HasPrivateData());
	}
}

// The drag board is always locked, and cleared before each drag. That counted as a
// change of what another program dragged, which lost its data with that.
TEST_F(clipboard, what_another_program_drags_is_not_taken_from_it)
{
	use(new TestRawClipboard(m_system), true);
	m_clipboard->Lock(true);
	m_clipboard->Clear();

	other_program_copies("one");
	EXPECT_TRUE(m_clipboard->PullUpdates());
	EXPECT_EQ("one", text());
	EXPECT_TRUE(m_clipboard->PushUpdates());
	m_clipboard->ReleaseData();
	EXPECT_EQ("-", text());
	EXPECT_EQ(0, m_system.pushes);
	EXPECT_EQ(nullptr, m_system.owner);

	// and it is there again when the drag comes back
	EXPECT_TRUE(m_clipboard->PullUpdates());
	EXPECT_EQ("one", text());
}

TEST_F(clipboard, files_are_a_list_in_one_item)
{
	EXPECT_EQ("-", files());
	m_system.other_program_copies({ { { "files", "/a\n/b" } } });
	EXPECT_TRUE(m_clipboard->HasFileList());
	EXPECT_EQ("/a\n/b", files());
	EXPECT_EQ("/a\n/b", text());
}

TEST_F(clipboard, or_an_item_each)
{
	use(new TestRawClipboard(m_system, true));
	EXPECT_TRUE(m_clipboard->AddFileList(OXTSTR("/a\n/b")));
	ASSERT_EQ(2u, m_system.items.size());
	EXPECT_EQ(Forms({ { "file", "/a" }, { "text", "/a\n/b" } }), m_system.items[0]);
	EXPECT_EQ(Forms({ { "file", "/b" } }), m_system.items[1]);
	EXPECT_EQ("/a\n/b", files());
}

// There were none at all then
TEST_F(clipboard, an_item_that_is_no_file_is_left_out_of_them)
{
	use(new TestRawClipboard(m_system, true));
	m_system.other_program_copies({ { { "file", "/a" } }, { { "text", "words" } }, { { "file", "/b" } } });
	EXPECT_EQ("/a\n/b", files());

	m_system.other_program_copies({ { { "png", "1" } }, { { "html", "2" } } });
	EXPECT_EQ("-", files());
	EXPECT_EQ("-", text());
}

TEST_F(clipboard, a_bitmap_that_the_system_does_not_take_is_not_added)
{
	OXTAutoDataRef t_data;
	t_data.Give(data_of("BM"));
	EXPECT_TRUE(m_clipboard->AddBMP(*t_data));
	EXPECT_EQ(Forms({ { "bitmap", "BM" } }), given());

	m_clipboard->Clear();
	m_raw->takes_bitmaps = false;
	EXPECT_FALSE(m_clipboard->AddBMP(*t_data));
	EXPECT_EQ(Forms(), given());
	EXPECT_EQ(1u, OXTValueGetRetainCount(*t_data));
}

// A drag comes with a board of its own on a Mac
TEST_F(clipboard, another_one_of_the_system_can_take_its_place)
{
	other_program_copies("one");
	EXPECT_EQ("one", text());

	System t_other;
	t_other.other_program_copies({ { { "text", "two" } } });
	{
		OXTAutoRefcounted<OXTRawClipboard> t_raw = new TestRawClipboard(t_other);
		m_clipboard->Rebind(t_raw);
	}
	EXPECT_EQ(1, TestRawClipboard::alive);
	EXPECT_EQ("two", text());
	EXPECT_EQ(0, t_other.pushes);

	// (the clipboard goes before it does)
	use(new TestRawClipboard(m_system));
}

}

////////////////////////////////////////////////////////////////////////////////
