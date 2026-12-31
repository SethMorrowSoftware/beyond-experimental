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

#ifndef __TEST__
#define __TEST__

//////////

struct OXTLowLevelTest
{
    const char *name;
    const char *file;
    int line;
    void (*handler)(void);
};

int OXTCountLowLevelTests(void);
void OXTExecuteLowLevelTest(int index);

#if defined(_WINDOWS)
#define TEST_DEFINE_SECTION(Name) \
__declspec(allocate(".test")) volatile OXTLowLevelTest *Name##_Ptr = &Name;
#elif defined(_LINUX) || defined(TARGET_SUBPLATFORM_ANDROID)
#define TEST_DEFINE_SECTION(Name) \
__attribute__((section(".test"))) volatile OXTLowLevelTest *Name##_Ptr = &Name;
#elif defined(_MACOSX)
#define TEST_DEFINE_SECTION(Name) \
__attribute__((section("__TEST,__test"))) volatile OXTLowLevelTest *Name##_Ptr = &Name;
#endif

#define TEST_DEFINE(Name, Handler) \
static OXTLowLevelTest kOXTLowLevelTest_##Name = { #Name, __FILE__, __LINE__, Handler }; \
TEST_DEFINE_SECTION(kOXTLowLevelTest_##Name)

//////////

struct OXTHighLevelTest;

int OXTCountHighLevelTests(void);
void OXTExecuteHighLevelTest(int index);

void OXTTestDoAbort(const char *message, const char *file, int line, bool p_is_high_level = false);
void OXTTestDoAssertTrue(const char *message, bool value, const char *file, int line, bool p_is_high_level = false);
void OXTTestDoAssertFalse(const char *message, bool value, const char *file, int line, bool p_is_high_level = false);

#define OXTTestAbort(message) OXTTestDoAbort(message, __FILE__, __LINE__)
#define OXTTestAssertTrue(message, value) OXTTestDoAssertTrue(message, value, __FILE__, __LINE__)
#define OXTTestAssertFalse(message, value) OXTTestDoAssertFalse(message, value, __FILE__, __LINE__)

//////////

#endif
