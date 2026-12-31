/* Copyright (C) 2026 OXT-Beyond contributors.
 
 This file is part of OXT-Beyond.
 
 OXT-Beyond is free software; you can redistribute it and/or modify it under
 the terms of the GNU General Public License v3 as published by the Free
 Software Foundation.
 
 OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
 WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 details.
 
 You should have received a copy of the GNU General Public License
 along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "gtest/gtest.h"

#include "prefix.h"

#if defined(_MACOSX)

#include <Cocoa/Cocoa.h>
#include <CoreServices/CoreServices.h>

#include "globdefs.h"
#include "imagebitmap.h"

#include "platform.h"
#include "platform-internal.h"

#include "mac-clipboard.h"
#include "mac-internal.h"

#include <functional>
#include <map>
#include <string>
#include <vector>

#pragma clang diagnostic ignored "-Wdeprecated-declarations"

////////////////////////////////////////////////////////////////////////////////

// The Mac's clipboard, and what is dragged there. Each test has a pasteboard of
// its own, on which it is the other program too; the one that people copy to is
// left alone.

namespace
{

// The forms of an item
typedef std::map<std::string, std::string> Item;

NSString *StringFrom(const std::string& p_text)
{
	return [NSString stringWithUTF8String:p_text.c_str()];
}

NSData *DataFrom(const std::string& p_bytes)
{
	return [NSData dataWithBytes:p_bytes.data() length:p_bytes.size()];
}

std::string TextOf(OXTStringRef p_string)
{
	if (p_string == nil)
		return "(nothing)";
	OXTAutoStringRefAsUTF8String t_text;
	return t_text.Lock(p_string) ? *t_text : "(no text)";
}

std::string BytesOf(OXTDataRef p_data)
{
	return p_data == nil ? "(nothing)" : std::string((const char *)OXTDataGetBytePtr(p_data), OXTDataGetLength(p_data));
}

class mac_clipboard : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		m_pool = [[NSAutoreleasePool alloc] init];
		m_board = [[NSPasteboard pasteboardWithUniqueName] retain];
	}

	void TearDown() override
	{
		[m_board releaseGlobally];
		[m_board release];
		[m_pool release];
		OXTFinalize();
	}

	// What another program has copied
	void Copies(const std::vector<Item>& p_items)
	{
		NSMutableArray *t_items = [NSMutableArray array];
		for (const Item& t_forms : p_items)
		{
			NSPasteboardItem *t_item = [[[NSPasteboardItem alloc] init] autorelease];
			for (const auto& t_form : t_forms)
				ASSERT_TRUE([t_item setData:DataFrom(t_form.second) forType:StringFrom(t_form.first)]) << t_form.first;
			[t_items addObject:t_item];
		}
		[m_board clearContents];
		ASSERT_TRUE([m_board writeObjects:t_items]);
	}

	// What the engine sees then, with the names that a script has for the forms
	std::vector<Item> Seen(void)
	{
		std::vector<Item> t_items;
		OXTAutoRefcounted<OXTMacRawClipboard> t_clipboard(new OXTMacRawClipboard(m_board));
		EXPECT_TRUE(t_clipboard->PullUpdates());
		for (uindex_t i = 0; i < t_clipboard->GetItemCount(); i++)
		{
			Item t_forms;
			OXTAutoRefcounted<OXTMacRawClipboardItem> t_item(t_clipboard->GetItemAtIndex(i));
			for (uindex_t j = 0; j < t_item->GetRepresentationCount(); j++)
			{
				const OXTRawClipboardItemRep *t_rep = t_item->FetchRepresentationAtIndex(j);
				OXTAutoStringRef t_type;
				OXTAutoDataRef t_data;
				t_type.Give(t_rep->CopyTypeString());
				t_data.Give(t_rep->CopyData());
				t_forms[TextOf(*t_type)] = BytesOf(*t_data);
			}
			t_items.push_back(t_forms);
		}
		return t_items;
	}

	// The engine copies this
	bool Gives(OXTMacRawClipboard *p_clipboard, const char *p_type, const char *p_bytes)
	{
		OXTAutoStringRef t_type;
		OXTAutoDataRef t_data;
		OXTAutoRefcounted<OXTMacRawClipboardItem> t_item(p_clipboard->CreateNewItem());
		return OXTStringCreateWithCString(p_type, &t_type) &&
			OXTDataCreateWithBytes((const byte_t *)p_bytes, strlen(p_bytes), &t_data) &&
			t_item->AddRepresentation(*t_type, *t_data) &&
			p_clipboard->AddItem(t_item) &&
			p_clipboard->PushUpdates();
	}

	NSAutoreleasePool *m_pool = nil;
	NSPasteboard *m_board = nil;
};

// The type that macOS makes for files whose names end so
std::string TypeForExtension(const char *p_extension, CFStringRef p_kind)
{
	NSString *t_type = (NSString *)UTTypeCreatePreferredIdentifierForTag(kUTTagClassFilenameExtension,
																		 (CFStringRef)StringFrom(p_extension), p_kind);
	std::string t_text = t_type.UTF8String;
	[t_type release];
	return t_text;
}

}

////////////////////////////////////////////////////////////////////////////////

TEST_F(mac_clipboard, forms_of_another_program)
{
	Copies({ { { "public.utf8-plain-text", "one" }, { "org.example.own", "own" } },
			 { { "public.utf8-plain-text", "two" } } });

	std::vector<Item> t_items = Seen();
	ASSERT_EQ(t_items.size(), 2u);
	EXPECT_EQ(t_items[0], (Item{ { "public.utf8-plain-text", "one" }, { "org.example.own", "own" } }));
	EXPECT_EQ(t_items[1], (Item{ { "public.utf8-plain-text", "two" } }));
}

// macOS makes up a name for a form that is known only by what older programs call
// it, or by the ending of a file's name. A script has that instead.
TEST_F(mac_clipboard, form_with_a_name_that_macos_made_up)
{
	std::string t_type = TypeForExtension("oxtown", kUTTypeData);
	ASSERT_EQ(t_type.substr(0, 4), "dyn.");
	Copies({ { { t_type, "own" } } });
	ASSERT_EQ(Seen().size(), 1u);
	EXPECT_EQ(Seen()[0], (Item{ { "public.filename-extension:oxtown", "own" } }));

	// Of another kind than the one that this name stands for otherwise
	std::string t_text_type = TypeForExtension("oxtown", kUTTypeText);
	ASSERT_NE(t_text_type, t_type);
	Copies({ { { t_text_type, "a text" } } });
	ASSERT_EQ(Seen().size(), 1u);
	EXPECT_EQ(Seen()[0], (Item{ { "public.filename-extension:oxtown", "a text" } }));
}

TEST_F(mac_clipboard, form_with_a_name_of_a_script)
{
	{
		OXTAutoRefcounted<OXTMacRawClipboard> t_clipboard(new OXTMacRawClipboard(m_board));
		ASSERT_TRUE(Gives(t_clipboard, "com.apple.nspboard-type:Of its own", "own"));
	}
	NSData *t_data = [m_board dataForType:@"Of its own"];
	ASSERT_NE(t_data, (NSData *)nil);
	EXPECT_TRUE([t_data isEqualToData:DataFrom("own")]);

	ASSERT_EQ(Seen().size(), 1u);
	EXPECT_EQ(Seen()[0], (Item{ { "com.apple.nspboard-type:Of its own", "own" } }));
}

// (A name of which macOS makes nothing is refused)
TEST_F(mac_clipboard, form_without_a_name)
{
	OXTAutoRefcounted<OXTMacRawClipboard> t_clipboard(new OXTMacRawClipboard(m_board));
	for (const char *t_name : { ":", ":own", "com.apple.nspboard-type:", "no.such-class:own" })
		Gives(t_clipboard, t_name, "own");
	EXPECT_TRUE(Gives(t_clipboard, "org.example.own", "own"));
}

TEST_F(mac_clipboard, name_of_a_form_is_let_go)
{
	OXTAutoStringRef t_type;
	ASSERT_TRUE(OXTStringFormat(&t_type, "org.example.%d", 1));
	uindex_t t_before = OXTValueGetRetainCount(*t_type);
	{
		OXTAutoRefcounted<OXTMacRawClipboard> t_clipboard(new OXTMacRawClipboard(m_board));
		OXTAutoRefcounted<OXTMacRawClipboardItem> t_item(t_clipboard->CreateNewItem());
		ASSERT_TRUE(t_item->AddRepresentation(*t_type, kOXTEmptyData));
	}
	EXPECT_EQ(OXTValueGetRetainCount(*t_type), t_before);
}

TEST_F(mac_clipboard, files_whose_names_look_encoded)
{
	NSString *t_folder = [NSTemporaryDirectory() stringByAppendingPathComponent:[[NSUUID UUID] UUIDString]];
	NSFileManager *t_files = [NSFileManager defaultManager];
	ASSERT_TRUE([t_files createDirectoryAtPath:t_folder withIntermediateDirectories:NO attributes:nil error:nil]);

	OXTAutoRefcounted<OXTMacRawClipboard> t_clipboard(new OXTMacRawClipboard(m_board));
	for (NSString *t_name in @[ @"plain.txt", @"one file.txt", @"a+b%20%.txt", @"%41#?;.txt", @"Gr\u00fc\u00dfe.txt" ])
	{
		// (The pasteboard leaves out what is not there)
		NSString *t_path = [t_folder stringByAppendingPathComponent:t_name];
		ASSERT_TRUE([t_files createFileAtPath:t_path contents:[NSData data] attributes:nil]);

		// Another program's
		[m_board clearContents];
		ASSERT_TRUE([m_board writeObjects:@[ [NSURL fileURLWithPath:t_path] ]]);
		ASSERT_EQ(Seen().size(), 1u);
		OXTAutoDataRef t_data;
		std::string t_bytes = Seen()[0]["public.file-url"];
		ASSERT_TRUE(OXTDataCreateWithBytes((const byte_t *)t_bytes.data(), t_bytes.size(), &t_data));
		OXTAutoStringRef t_file;
		t_file.Give(t_clipboard->DecodeTransferredFileList(*t_data));
		// (A file URL has an accent as a character of its own)
		EXPECT_STREQ([[NSString stringWithUTF8String:TextOf(*t_file).c_str()] precomposedStringWithCanonicalMapping].UTF8String,
				[t_path precomposedStringWithCanonicalMapping].UTF8String);

		// And the engine's
		OXTAutoStringRef t_string;
		ASSERT_TRUE(OXTStringCreateWithCFStringRef((CFStringRef)t_path, &t_string));
		OXTAutoDataRef t_url;
		t_url.Give(t_clipboard->EncodeFileListForTransfer(*t_string));
		EXPECT_TRUE([[[NSURL URLWithString:StringFrom(BytesOf(*t_url))] path] isEqualToString:t_path]) << BytesOf(*t_url);
	}
	[t_files removeItemAtPath:t_folder error:nil];
}

TEST_F(mac_clipboard, web_page_in_utf16)
{
	OXTAutoRefcounted<OXTMacRawClipboard> t_clipboard(new OXTMacRawClipboard(m_board));
	const std::string t_page = "<p>Gr\u00fc\u00dfe</p>";
	for (NSStringEncoding t_encoding : { NSUTF8StringEncoding, NSUTF16StringEncoding, NSUTF16LittleEndianStringEncoding })
	{
		NSData *t_bytes = [StringFrom(t_page) dataUsingEncoding:t_encoding];
		OXTAutoDataRef t_given, t_html;
		ASSERT_TRUE(OXTDataCreateWithBytes((const byte_t *)t_bytes.bytes, t_bytes.length, &t_given));
		t_html.Give(t_clipboard->DecodeTransferredHTML(*t_given));
		EXPECT_EQ(BytesOf(*t_html), t_page) << t_encoding;
	}
}

////////////////////////////////////////////////////////////////////////////////

#if !defined(MODE_SERVER)

TEST(mac_drag, what_another_program_did)
{
	auto t_action = OXTMacPlatformMapNSDragOperationToDragOperation;
	EXPECT_EQ(t_action(NSDragOperationNone), kOXTPlatformDragOperationNone);
	EXPECT_EQ(t_action(NSDragOperationCopy), kOXTPlatformDragOperationCopy);
	EXPECT_EQ(t_action(NSDragOperationMove), kOXTPlatformDragOperationMove);
	EXPECT_EQ(t_action(NSDragOperationLink), kOXTPlatformDragOperationLink);

	// Some say all that they could have done
	EXPECT_EQ(t_action(NSDragOperationEvery), kOXTPlatformDragOperationCopy);
	EXPECT_EQ(t_action(NSDragOperationMove | NSDragOperationGeneric), kOXTPlatformDragOperationMove);
	EXPECT_EQ(t_action(NSDragOperationGeneric), kOXTPlatformDragOperationCopy);
	EXPECT_EQ(t_action(NSDragOperationPrivate), kOXTPlatformDragOperationCopy);
	EXPECT_EQ(t_action(NSDragOperationDelete), kOXTPlatformDragOperationNone);
}

TEST(mac_drag, what_another_program_is_told)
{
	auto t_told = OXTMacPlatformDragOperationForSource;
	const NSDragOperation t_all = NSDragOperationCopy | NSDragOperationMove | NSDragOperationLink;
	EXPECT_EQ(t_told(kOXTPlatformDragOperationNone, t_all), NSDragOperationNone);
	EXPECT_EQ(t_told(kOXTPlatformDragOperationCopy, t_all), NSDragOperationCopy);
	EXPECT_EQ(t_told(kOXTPlatformDragOperationMove, t_all), NSDragOperationMove);
	EXPECT_EQ(t_told(kOXTPlatformDragOperationLink, t_all), NSDragOperationLink);

	// It lets only be copied what it has
	EXPECT_EQ(t_told(kOXTPlatformDragOperationNone, NSDragOperationCopy), NSDragOperationNone);
	EXPECT_EQ(t_told(kOXTPlatformDragOperationMove, NSDragOperationCopy), NSDragOperationCopy);
	EXPECT_EQ(t_told(kOXTPlatformDragOperationLink, NSDragOperationCopy), NSDragOperationCopy);
	EXPECT_EQ(t_told(kOXTPlatformDragOperationMove, NSDragOperationCopy | NSDragOperationGeneric), NSDragOperationCopy);

	// Or not even that: the script says what it does, as ever
	EXPECT_EQ(t_told(kOXTPlatformDragOperationMove, NSDragOperationGeneric), NSDragOperationMove);
	EXPECT_EQ(t_told(kOXTPlatformDragOperationCopy, NSDragOperationMove), NSDragOperationCopy);
}

#endif

#endif
