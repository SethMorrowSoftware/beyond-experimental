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

#include <foundation.h>
#include <foundation-auto.h>
#include <foundation-stdlib.h>

#include "foundation-private.h"
#include "foundation-hash.h"
#include "foundation-string-hash.h"

#if defined(__WINDOWS__)
#   include <Windows.h>
#endif

////////////////////////////////////////////////////////////////////////////////

#ifdef __LINUX__
const char *__OXTSysCharset;
#endif

////////////////////////////////////////////////////////////////////////////////

bool OXTInitialize(void)
{
    if (!__OXTUnicodeInitialize())
        return false;
    
    if (!__OXTValueInitialize())
		return false;
    
	if (!__OXTStringInitialize())
		return false;
    
	if (!__OXTNameInitialize())
		return false;
    
    if (!__OXTErrorInitialize())
        return false;
    
    if (!__OXTTypeInfoInitialize())
        return false;
    
    if (!__OXTForeignValueInitialize())
        return false;
    
    if (!__OXTNumberInitialize())
        return false;
    
	if (!__OXTArrayInitialize())
		return false;
    
	if (!__OXTListInitialize())
		return false;
    
	if (!__OXTSetInitialize())
		return false;
    
    if (!__OXTDataInitialize())
        return false;
    
    if (!__OXTRecordInitialize())
        return false;
    
    if (!__OXTLocaleInitialize())
        return false;

    if (!__OXTProperListInitialize())
        return false;
    
    if (!__OXTStreamInitialize())
        return false;
    
    if (!__OXTJavaInitialize())
        return false;
    
    if (!__OXTObjcInitialize())
        return false;

	return true;
}

void OXTFinalize(void)
{
    __OXTStreamFinalize();
    __OXTProperListFinalize();
	__OXTLocaleFinalize();
    __OXTRecordFinalize();
    __OXTDataFinalize();
    __OXTSetFinalize();
	__OXTListFinalize();
	__OXTArrayFinalize();
    __OXTNumberFinalize();
    __OXTForeignValueFinalize();
    __OXTTypeInfoFinalize();
    __OXTErrorFinalize();
	__OXTNameFinalize();
	__OXTStringFinalize();
    __OXTUnicodeFinalize();
    __OXTJavaFinalize();
    __OXTObjcFinalize();

    // Finalize values last
	__OXTValueFinalize();
}

////////////////////////////////////////////////////////////////////////////////

bool OXTMemoryIsWatched(void)
{
#if defined(__SANITIZE_ADDRESS__) || __has_feature(address_sanitizer)
	return true;
#elif defined(__linux__)
	// memcheck has the program load a library with its own malloc and free
	const char *t_preload = getenv("LD_PRELOAD");
	return t_preload != nil && strstr(t_preload, "vgpreload_memcheck") != nil;
#else
	return false;
#endif
}

//////////

OXT_DLLEXPORT_DEF
bool OXTMemoryAllocate(size_t p_size, void*& r_block)
{
	void *t_block;
	t_block = malloc(p_size != 0 ? p_size : 4);
	if (t_block != nil)
	{
		r_block = t_block;
		return true;
	}
	return OXTErrorThrowOutOfMemory();
}

OXT_DLLEXPORT_DEF
bool OXTMemoryAllocateCopy(const void *p_block, size_t p_block_size, void*& r_block)
{
	if (OXTMemoryAllocate(p_block_size, r_block))
	{
		OXTMemoryCopy(r_block, p_block, p_block_size);
		return true;
	}
	return OXTErrorThrowOutOfMemory();
}

OXT_DLLEXPORT_DEF
bool OXTMemoryReallocate(void *p_block, size_t p_new_size, void*& r_new_block)
{
	void *t_new_block;
	t_new_block = realloc(p_block, p_new_size != 0 ? p_new_size : 4);
	if (t_new_block != nil)
	{
		r_new_block = t_new_block;
		return true;
	}
	return OXTErrorThrowOutOfMemory();
}

OXT_DLLEXPORT_DEF
void OXTMemoryDeallocate(void *p_block)
{
	free(p_block);
}

//////////

bool __OXTMemoryGrow(void*& x_block, size_t p_size, uindex_t p_needed, uindex_t p_added, bool p_is_growing, uindex_t& r_count)
{
	// The number of elements goes into an uindex_t, and their size in bytes
	// into a size_t.
	uint64_t t_limit;
	t_limit = OXTMin(uint64_t(UINDEX_MAX), uint64_t(SIZE_MAX / p_size));
	if (p_needed > t_limit)
		return OXTErrorThrowOutOfMemory();

	uint64_t t_count;
	if (p_is_growing && p_added <= p_needed / 8)
	{
		t_count = (uint64_t(p_needed) + p_needed / 8 + 63) & ~uint64_t(63);
		if (t_count <= t_limit)
		{
			void *t_block;
			t_block = realloc(x_block, size_t(t_count * p_size));
			if (t_block != nil)
			{
				x_block = t_block;
				r_count = uindex_t(t_count);
				return true;
			}
			// No memory for the share: there can still be some for what is
			// needed now.
		}
	}

	t_count = OXTMin((uint64_t(p_needed) + 63) & ~uint64_t(63), t_limit);
	if (!OXTMemoryReallocate(x_block, size_t(t_count * p_size), x_block))
		return false;
	r_count = uindex_t(t_count);
	return true;
}

bool __OXTMemoryKeepsRoom(uindex_t p_count, uindex_t p_capacity)
{
	return p_count >= 16384 &&
	       p_capacity >= p_count &&
	       p_capacity - p_count <= p_count / 8 + 64;
}

//////////

OXT_DLLEXPORT_DEF
bool OXTMemoryNew(size_t p_size, void*& r_record)
{
	if (OXTMemoryAllocate(p_size, r_record))
	{
		OXTMemoryClear(r_record, p_size);
		return true;
	}
	return false;
}

OXT_DLLEXPORT_DEF
void OXTMemoryDelete(void *p_record)
{
	OXTMemoryDeallocate(p_record);
}

//////////

bool OXTMemoryNewArray(uindex_t p_count, size_t p_size, void*& r_array)
{
	if (OXTMemoryAllocate(p_count * p_size, r_array))
	{
		OXTMemoryClear(r_array, p_count * p_size);
		return true;
	}
	return false;
}

bool OXTMemoryNewArray(uindex_t p_count, size_t p_size, void*& r_array, uindex_t& r_count)
{
	if (OXTMemoryAllocate(p_count * p_size, r_array))
	{
		OXTMemoryClear(r_array, p_count * p_size);
		r_count = p_count;
		return true;
	}
	return false;
}

bool OXTMemoryResizeArray(uindex_t p_new_count, size_t p_size, void*& x_array, uindex_t& x_count)
{
	if (OXTMemoryReallocate(x_array, p_new_count * p_size, x_array))
	{
		if (p_new_count > x_count)
			OXTMemoryClear(static_cast<char *>(x_array) + x_count * p_size, (p_new_count - x_count) * p_size);
		x_count = p_new_count;
		return true;
	}
	return false;
}

bool OXTMemoryExtendArray(uindex_t p_new_count, size_t p_size, void*& x_array, uindex_t& x_count, uindex_t& x_room)
{
	// (An array of no elements is one too, and has a pointer.)
	if (x_array == nil || p_new_count > x_room)
	{
		uindex_t t_room;
		t_room = p_new_count;
		if (p_new_count > x_count && p_new_count - x_count < x_count / 2 &&
			x_count / 2 <= UINDEX_MAX - x_count &&
			x_count + x_count / 2 <= SIZE_MAX / p_size)
			t_room = x_count + x_count / 2;

		uindex_t t_count;
		t_count = x_count;
		if (!OXTMemoryResizeArray(t_room, p_size, x_array, t_count))
		{
			// What was asked for can still fit.
			if (t_room == p_new_count)
				return false;
			OXTErrorReset();
			t_room = p_new_count;
			if (!OXTMemoryResizeArray(t_room, p_size, x_array, t_count))
				return false;
		}
		x_room = t_room;
	}
	x_count = p_new_count;
	return true;
}

void OXTMemoryDeleteArray(void *p_array)
{
	OXTMemoryDeallocate(p_array);
}

////////////////////////////////////////////////////////////////////////////////

/* Securely clear the memory located at dst, using volatile to try to
 * ensure that the compiler doesn't optimise it out. */
OXT_DLLEXPORT
void OXTMemoryClearSecure(byte_t* dst,
                         size_t size)
{
#if defined(__WINDOWS__)
    SecureZeroMemory(dst, size);
#else
    OXTMemoryClear(dst, size);
    /* Add a barrier to prevent the compiler from optimizing the above
     * OXTMemoryClear() call away.  Without this, both clang and GCC
     * will optimise out the memory clear.*/
    __asm__ __volatile__ ( "" : : "r"(dst) : "memory" );
#endif
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
hash_t OXTHashBool(bool b)
{
    return hash_t(b);
}

OXT_DLLEXPORT_DEF
hash_t OXTHashInteger(integer_t i)
{
	return OXTHashInt(i);
}

OXT_DLLEXPORT_DEF
hash_t
OXTHashUInteger (uinteger_t i)
{
	return OXTHashInt(i);
}

OXT_DLLEXPORT_DEF
hash_t
OXTHashSize (ssize_t i)
{
	return OXTHashInt(i);
}

OXT_DLLEXPORT_DEF
hash_t
OXTHashUSize (size_t i)
{
	return OXTHashInt(i);
}

OXT_DLLEXPORT_DEF
hash_t
OXTHashInt64(int64_t i)
{
	return OXTHashInt(i);
}

hash_t
OXTHashUInt64(uint64_t i)
{
	return OXTHashInt(i);
}
OXT_DLLEXPORT_DEF
hash_t OXTHashPointer(const void *p)
{
	return OXTHashInt(reinterpret_cast<uintptr_t>(p));
}

OXT_DLLEXPORT_DEF
hash_t OXTHashDouble(double d)
{
    return OXTHashFloatingPoint(d);
}

OXT_DLLEXPORT_DEF
hash_t OXTHashBytes(const void *p_bytes, size_t length)
{
    OXTHashBytesContext t_context;
    t_context.consume(reinterpret_cast<const byte_t *>(p_bytes), length);
    return t_context;
}

OXT_DLLEXPORT_DEF
hash_t OXTHashBytes(OXTSpan<const byte_t> p_bytes)
{
    return OXTHashBytes(p_bytes.data(), p_bytes.size());
}

OXT_DLLEXPORT_DEF
hash_t OXTHashBytesStream(hash_t p_start, const void *p_bytes, size_t length)
{
    OXTHashBytesContext t_context(p_start);
    t_context.consume(reinterpret_cast<const byte_t *>(p_bytes), length);
    return t_context;
}

OXT_DLLEXPORT_DEF
hash_t OXTHashBytesStream(hash_t p_start, OXTSpan<const byte_t> p_bytes)
{
    return OXTHashBytesStream(p_start, p_bytes.data(), p_bytes.size());
}

template <typename CodeUnit>
static hash_t hash_chars(CodeUnit *p_chars, size_t char_count)
{
    OXTHashCharsContext t_context;
    while (char_count-- > 0) t_context.consume(*p_chars++);
    return t_context;
}

OXT_DLLEXPORT_DEF
hash_t OXTHashNativeChars(const char_t *chars, size_t char_count)
{
    return hash_chars(chars, char_count);
}

OXT_DLLEXPORT_DEF
hash_t OXTHashNativeChars(OXTSpan<const char_t> p_chars)
{
    return hash_chars(p_chars.data(), p_chars.size());
}

OXT_DLLEXPORT
hash_t OXTHashChars(const unichar_t *chars, size_t char_count)
{
    return hash_chars(chars, char_count);
}

OXT_DLLEXPORT_DEF
hash_t OXTHashChars(OXTSpan<const unichar_t> p_chars)
{
    return hash_chars(p_chars.data(), p_chars.size());
}

////////////////////////////////////////////////////////////////////////////////
