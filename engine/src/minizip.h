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


#ifndef __OXT_MINIZIP__
#define __OXT_MINIZIP__

////////////////////////////////////////////////////////////////////////////////

enum OXTMiniZipError
{
	kOXTMiniZipErrorNone,

	kOXTMiniZipErrorNoMemory,

	kOXTMiniZipErrorNoArchive,
	kOXTMiniZipErrorNoFooter,
	kOXTMiniZipErrorMissingHeaders,
	kOXTMiniZipErrorHeaderNotFound,
	kOXTMiniZipErrorIncompleteHeader,
	kOXTMiniZipErrorMalformedHeader,

	kOXTMiniZipErrorItemNotFound,
	kOXTMiniZipErrorItemMismatch,
	kOXTMiniZipErrorIncompleteItem,

	kOXTMiniZipErrorChecksumFailed,
	kOXTMiniZipErrorInflateFailed,
};

bool OXTMiniZipThrow(OXTMiniZipError status);
OXTMiniZipError OXTMiniZipCatch(void);

const char *OXTMiniZipErrorToString(OXTMiniZipError p_error);

////////////////////////////////////////////////////////////////////////////////

typedef struct OXTMiniZip *OXTMiniZipRef;

typedef bool (*OXTMiniZipListItemsCallback)(void *r_list, OXTStringRef name);
typedef bool (*OXTMiniZipExtractItemCallback)(void *context, const void *data, uint32_t data_length, uint32_t data_offset, uint32_t data_total);

struct OXTMiniZipItemInfo
{
	uint32_t checksum;
	uint32_t compressed_size;
	uint32_t uncompressed_size;
	uint32_t compression;
};

bool OXTMiniZipOpen(const void *p_data, uint32_t p_data_length, OXTMiniZipRef& r_minizip);
void OXTMiniZipClose(OXTMiniZipRef self);

bool OXTMiniZipListItems(OXTMiniZipRef self, OXTMiniZipListItemsCallback callback, void *context);
bool OXTMiniZipDescribeItem(OXTMiniZipRef self, OXTStringRef p_item, OXTMiniZipItemInfo& r_infO);
bool OXTMiniZipExtractItem(OXTMiniZipRef self, OXTStringRef p_item, OXTMiniZipExtractItemCallback callback, void *context);
bool OXTMiniZipExtractItemToMemory(OXTMiniZipRef self, OXTStringRef p_item, void*& r_bytes, uint32_t& r_byte_count);

////////////////////////////////////////////////////////////////////////////////

#endif
