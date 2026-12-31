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

#ifndef __OXT_FOUNDATION_LEGACY__
#define __OXT_FOUNDATION_LEGACY__

#ifndef __OXT_FOUNDATION__
#include "foundation.h"
#endif

////////////////////////////////////////////////////////////////////////////////

class OXTString;

typedef OXTStringOptions     OXTCompareOptions;
#define kOXTCompareExact     kOXTStringOptionCompareExact
#define kOXTCompareCaseless  kOXTStringOptionCompareCaseless

////////////////////////////////////////////////////////////////////////////////

int UTF8ToUnicode(const char * lpSrcStr, int cchSrc, uint16_t * lpDestStr, int cchDest);
int UnicodeToUTF8(const uint16_t *lpSrcStr, int cchSrc, char *lpDestStr, int cchDest);

////////////////////////////////////////////////////////////////////////////////

bool OXTCStringClone(const char *s, char*& r_s);
bool OXTCStringCloneSubstring(const char *p_string, uint32_t p_length, char*& r_new_string);
bool OXTCStringAppend(char *& x_string, const char *p_suffix);
bool OXTCStringFormat(char*& r_string, const char *format, ...);
bool OXTCStringFormatV(char*& r_string, const char *format, va_list args);
bool OXTCStringAppendFormat(char*& x_string, const char *format, ...);

void OXTCStringFree(char *s);

bool OXTCStringEqual(const char *x, const char *y);
bool OXTCStringEqualCaseless(const char *x, const char *y);
bool OXTCStringEqualSubstring(const char *x, const char *y, index_t length);
bool OXTCStringEqualSubstringCaseless(const char *x, const char *y, index_t length);

bool OXTCStringBeginsWith(const char *string, const char *prefix);
bool OXTCStringEndsWith(const char *string, const char *suffix);
bool OXTCStringBeginsWithCaseless(const char *string, const char *prefix);
bool OXTCStringEndsWithCaseless(const char *string, const char *suffix);

uint32_t OXTCStringLength(const char *s);

bool OXTCStringSplit(const char *string, char p_separator, char**& r_elements, uint32_t& r_element_count);
bool OXTCStringCombine(const char * const *p_elements, uint32_t p_element_count, char p_separator, char*& r_string);

void OXTCStringArrayFree(char **cstrings, uint32_t count);

bool OXTCStringToNative(const char *string, char*& r_new_string);
bool OXTCStringFromNative(const char *string, char*& r_new_string);

bool OXTCStringToUnicode(const char *string, unichar_t*& r_unicode_string);
bool OXTCStringFromUnicode(const unichar_t* unicode_string, char*& r_string);

bool OXTCStringFromUnicodeSubstring(const unichar_t *p_chars, uint32_t p_char_count, char*& r_string);
bool OXTCStringFromNativeSubstring(const char *p_string, uint32_t p_length, char*& r_cstring);

bool OXTCStringTokenize(const char *string, char**& r_elements, uint32_t& r_element_count);

bool OXTCStringFirstIndexOf(const char *p_string, char p_search, uint32_t &r_index);
bool OXTCStringFirstIndexOf(const char *p_string, const char *p_search, uint32_t &r_index);
bool OXTCStringLastIndexOf(const char *p_string, char p_search, uint32_t &r_index);
bool OXTCStringLastIndexOf(const char *p_string, const char *p_search, uint32_t &r_index);
bool OXTCStringContains(const char *p_haystack, const char *p_needle);

bool OXTCStringIsEmpty(const char *);
bool OXTCStringIsInteger(const char *);

#endif
