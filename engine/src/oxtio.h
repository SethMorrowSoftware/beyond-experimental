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

#ifndef __OXT_OXTIO__
#define __OXT_OXTIO__

#define PATH_SEPARATOR '/'

#if defined(_WINDOWS_DESKTOP) || defined(_WINDOWS_SERVER)
#define PATH_MAX 260
#elif !defined(PATH_MAX)
#define PATH_MAX 1024
#endif

#if defined(_WINDOWS_DESKTOP)
#define IO_APPEND_MODE "ab"
#define IO_READ_MODE "rb"
#define IO_WRITE_MODE "wb"
#define IO_UPDATE_MODE "r+b"
#define ENV_SEPARATOR ';'
#elif defined(_MAC_DESKTOP)
#define IO_APPEND_MODE 	"ab"
#define IO_READ_MODE	"rb"
#define IO_WRITE_MODE	"wb"
#define IO_UPDATE_MODE 	"r+b"
#define IO_CREATE_MODE "wb+"
#define ENV_SEPARATOR 	':'
#elif defined(_LINUX_DESKTOP) || defined(_SERVER) || defined(_MOBILE) || defined(__EMSCRIPTEN__)
#define IO_APPEND_MODE "a"
#define IO_READ_MODE "r"
#define IO_WRITE_MODE "w"
#define IO_UPDATE_MODE "r+"
#define IO_CREATE_MODE "w+"
#define ENV_SEPARATOR ':'
#endif

enum OXTOpenFileMode
{
    kOXTOpenFileModeRead,
    kOXTOpenFileModeWrite,
    kOXTOpenFileModeUpdate,
    kOXTOpenFileModeAppend,
    kOXTOpenFileModeCreate,
};

enum OXTFileEncodingType
{
    kOXTFileEncodingText,
    kOXTFileEncodingNative,
    kOXTFileEncodingUTF8,
    kOXTFileEncodingUTF16,
    kOXTFileEncodingUTF16LE,
    kOXTFileEncodingUTF16BE,
    kOXTFileEncodingUTF32,
    kOXTFileEncodingUTF32LE,
    kOXTFileEncodingUTF32BE,
    kOXTFileEncodingBinary
};

////////////////////////////////////////////////////////////////////////////////

extern void IO_set_stream(IO_handle stream, char *newptr);
extern bool IO_findprocess(OXTNameRef p_name, uindex_t& r_index);
extern void IO_cleanprocesses();
extern bool IO_findsocket(OXTNameRef p_name, uindex_t& r_index);
extern real8 IO_cleansockets(real8 ctime);
extern void IO_freeobject(OXTObject *o);
extern IO_stat IO_read(void *ptr, uint4 byte_size, IO_handle stream);
extern IO_stat IO_write(const void *ptr, uint4 s, uint4 n, IO_handle stream);
extern IO_stat IO_read_to_eof(IO_handle stream, OXTDataRef& r_data);
extern IO_stat IO_fgets(char *ptr, uint4 length, IO_handle stream);

extern IO_stat IO_read_real8(real8 *dest, IO_handle stream);
extern IO_stat IO_read_real4(real4 *dest, IO_handle stream);
extern IO_stat IO_read_uint4(uint4 *dest, IO_handle stream);
extern IO_stat IO_read_int4(int4 *dest, IO_handle stream);
extern IO_stat IO_read_uint2(uint2 *dest, IO_handle stream);
extern IO_stat IO_read_int2(int2 *dest, IO_handle stream);
extern IO_stat IO_read_uint1(uint1 *dest, IO_handle stream);
extern IO_stat IO_read_int1(int1 *dest, IO_handle stream);

extern IO_stat IO_write_real8(real8 dest, IO_handle stream);
extern IO_stat IO_write_real4(real4 dest, IO_handle stream);
extern IO_stat IO_write_uint4(uint4 dest, IO_handle stream);
extern IO_stat IO_write_int4(int4 dest, IO_handle stream);
extern IO_stat IO_write_uint2(uint2 dest, IO_handle stream);
extern IO_stat IO_write_int2(int2 dest, IO_handle stream);
extern IO_stat IO_write_uint1(uint1 dest, IO_handle stream);
extern IO_stat IO_write_int1(int1 dest, IO_handle stream);

// OXT-Beyond: The bytes left in the file that a stream reads, past its read
//   head; UINT64_MAX when the stream cannot say (a custom stream, which
//   gives no size, or one with no place).
extern uint64_t IO_bytes_left(IO_handle stream);

// OXT-Beyond: Whether a string or data of p_length bytes, the length a file
//   gives, is longer than what is left of the file, so that a read of it
//   would fail. A file the engine wrote has every byte of it, so this is
//   damage: it is refused before a buffer of that length (up to 4 GiB,
//   which a reader may also fill with zeros) is made for a read that could
//   not fill it. Only a length over kIOLongRead is checked.
static const uint32_t kIOLongRead = 65536;
extern bool IO_too_long_to_read(uint32_t p_length, IO_handle stream);

// MW-2012-03-04: [[ StackFile5500 ]] Read/Write an unsigned integer using either
//   2 or 4 bytes: 2 if the value is < 16384; otherwise 4.
extern IO_stat IO_read_uint2or4(uint4 *dest, IO_handle stream);
extern IO_stat IO_write_uint2or4(uint4 dest, IO_handle stream);

// OXT-Beyond: whose characters the native text of a stack file, or of a copied object, is.
//   A byte before it says so, as CHARSET is this system's: a Mac's, or those of Windows and
//   Linux. What is read then is translated where it is the other's
extern void IO_set_charset(uint1 p_charset);
extern bool IO_is_other_charset(void);
//   Translates it if it is
extern void IO_translate_text(char *x_text, uint32_t p_length);
extern OXTStringEncoding OXTS_file_to_string_encoding(OXTFileEncodingType p_encoding);

extern IO_stat IO_read_mccolor(OXTColor& r_color, IO_handle stream);
extern IO_stat IO_write_mccolor(const OXTColor& color, IO_handle stream);

// These methods read/write a legacy string (as native).
extern IO_stat IO_read_string_legacy_full(char *&r_string, uint32_t &r_length, IO_handle p_stream, uint8_t p_size, bool p_includes_null, bool p_translate);
extern IO_stat IO_write_string_legacy_full(const OXTString &string, IO_handle stream, uint1 size, bool p_write_null);
extern IO_stat IO_read_cstring_legacy(char*& r_string, IO_handle stream, uint1 size);
extern IO_stat IO_write_cstring_legacy(const char* string, IO_handle stream, uint1 size);
// Read and immediately discard a legacy string
extern IO_stat IO_discard_cstring_legacy(IO_handle string, uint1 size);

// These methods are used by 5.5 -> 7.0 props which saved their value out in UTF-8.
extern IO_stat IO_read_stringref_legacy_utf8(OXTStringRef& r_string, IO_handle stream, uint1 size = 2);
extern IO_stat IO_write_stringref_legacy_utf8(OXTStringRef p_string, IO_handle stream, uint1 size = 2);

// These methods read/write string values in the pre-7.0 format way.
extern IO_stat IO_read_nameref_legacy(OXTNameRef& r_name, IO_handle stream, bool as_unicode, uint1 size = 2);
extern IO_stat IO_read_stringref_legacy(OXTStringRef& r_string, IO_handle stream, bool as_unicode, uint1 size = 2);
extern IO_stat IO_write_nameref_legacy(OXTNameRef name, IO_handle stream, bool as_unicode, uint1 size = 2);
extern IO_stat IO_write_stringref_legacy(OXTStringRef string, IO_handle stream, bool as_unicode, uint1 size = 2);
// OXT-Beyond: Returns whether these strings, which are written alike, are kept
//   by IO_write_stringref_legacy() as unicode ones only: one of them has a
//   character that is not native, which becomes a '?' in a native one. It is
//   false too if one of them is so long that its end would be lost as UTF-16.
extern bool IO_needs_unicode_legacy(const OXTStringRef *strings, uindex_t count);

// These methods read/write string values in either the pre-7.0 format way (native)
// or the new way depending on the 'support_unicode' option.
extern IO_stat IO_read_nameref_new(OXTNameRef& r_name, IO_handle stream, bool support_unicode, uint1 size = 2);
extern IO_stat IO_read_stringref_new(OXTStringRef& r_name, IO_handle stream, bool support_unicode, uint1 size = 2);
extern IO_stat IO_write_nameref_new(OXTNameRef name, IO_handle stream, bool support_unicode, uint1 size = 2);
extern IO_stat IO_write_stringref_new(OXTStringRef name, IO_handle stream, bool support_unicode, uint1 size = 2);

// These methods read/write a valueref - they are only supported in 7.0+ formats.
extern IO_stat IO_read_valueref_new(OXTValueRef& r_value, IO_handle stream);
extern IO_stat IO_write_valueref_new(OXTValueRef value, IO_handle stream);

////////////////////////////////////////////////////////////////////////////////

struct OXTFakeOpenCallbacks
{
	IO_stat (*read)(void *state, void *buffer, uint32_t size, uint32_t& r_filled);
	int64_t (*tell)(void *state);
	IO_stat (*seek_set)(void *state, int64_t offset);
	IO_stat (*seek_cur)(void *state, int64_t offset);
};
extern IO_handle OXTS_fakeopencustom(struct OXTFakeOpenCallbacks *callbacks, void *state);

extern IO_handle OXTS_fakeopen(const void *p_data, uindex_t p_size);
extern IO_handle OXTS_fakeopenwrite(void);
///* LEGACY */ extern IO_stat OXTS_fakeclosewrite(IO_handle &stream, char*& r_buffer, uint4& r_length);
extern IO_stat OXTS_closetakingbuffer(IO_handle& p_stream, void*& r_buffer, size_t& r_length);
extern IO_stat OXTS_closetakingbuffer_uint32(IO_handle& p_stream, void*& r_buffer, uint32_t& r_length);

extern IO_handle OXTS_deploy_open(OXTStringRef path, intenum_t p_mode);
/* LEGACY */ extern IO_handle OXTS_open(const char *path, const char *mode, Boolean map, Boolean driver, uint4 offset);
extern IO_handle OXTS_open(OXTStringRef path, intenum_t mode, Boolean map, Boolean driver, uint4 offset);
extern void OXTS_close(IO_handle &stream);
extern OXTFileEncodingType OXTS_resolve_BOM_from_bytes(byte_t *p_bytes, uindex_t p_size, uint32_t &r_size);
extern OXTFileEncodingType OXTS_resolve_BOM(IO_handle &x_stream, uint32_t &r_size);

///* LEGACY */ extern IO_stat OXTS_read(void *ptr, uint4 size, uint4 &n, IO_handle stream);
extern IO_stat OXTS_readfixed(void *p_ptr, uint32_t p_byte_size, IO_handle p_stream);
extern IO_stat OXTS_readall(void *p_ptr, uint32_t p_max_bytes, IO_handle p_stream, uint32_t& r_bytes_read);
extern IO_stat OXTS_write(const void *ptr, uint4 size, uint4 n, IO_handle stream);
extern IO_stat OXTS_writeat(const void *buffer, uint32_t size, uint32_t pos, IO_handle stream);


// MW-2008-08-15: Put the given character back at the head of the stream.
extern IO_stat OXTS_putback(char p_char, IO_handle stream);

extern IO_stat OXTS_trunc(IO_handle stream);
extern IO_stat OXTS_flush(IO_handle stream);
extern IO_stat OXTS_endwriting(IO_handle stream);
extern IO_stat OXTS_sync(IO_handle stream);
extern Boolean OXTS_eof(IO_handle stream);

// MW-2008-03-18: [[ Bug 5078 ]] Update file handling to use 64-bit offsets
extern IO_stat OXTS_seek_cur(IO_handle stream, int64_t offset);
extern IO_stat OXTS_seek_set(IO_handle stream, int64_t offset);
extern IO_stat OXTS_seek_end(IO_handle stream, int64_t offset);
extern int64_t OXTS_tell(IO_handle stream);
extern int64_t OXTS_fsize(IO_handle stream);

///////////////////////////////////////////////////////////////////////////////

// These are the definitions of the common fake IO methods called by the
// platform dependent methods. Their implementation can be found in oxtio.cpp.

int64_t OXTS_fake_fsize(IO_handle stream);
int64_t OXTS_fake_tell(IO_handle stream);
IO_stat OXTS_fake_seek_cur(IO_handle stream, int64_t offset);
IO_stat OXTS_fake_seek_set(IO_handle stream, int64_t offset);
IO_stat OXTS_fake_read(void *ptr, uint4 size, uint4 &n, IO_handle stream);

///////////////////////////////////////////////////////////////////////////////

#endif
