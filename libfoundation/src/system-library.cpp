/*                                                                     -*-c++-*-
Copyright (C) 2017 LiveCode Ltd.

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

#include "system-private.h"

#include <foundation-auto.h>

/* ---------------------------------------------------------------- */

/* The OXTSLibraryRef custom typeinfo. */
OXTTypeInfoRef kOXTSLibraryTypeInfo = nullptr;

/* The OXTSLibraryCouldNotLoadError error. */
OXTErrorRef kOXTSLibraryCouldNotLoadError = nullptr;

/* The native lib path on Android. */
#if defined(__ANDROID__)
static OXTStringRef sOXTSLibraryAndroidNativeLibPath = nullptr;
#endif

/* ================================================================
 * Types
 * ================================================================ */

#if defined(__WINDOWS__)
#include "system-library-w32.hpp"
#elif defined(__MAC__)
#include "system-library-mac.hpp"
#elif defined(__LINUX__)
#include "system-library-linux.hpp"
#elif defined(__ANDROID__)
#include "system-library-android.hpp"
#elif defined(__EMSCRIPTEN__)
#include "system-library-emscripten.hpp"
#endif

class __OXTSLibraryImpl
{
public:
    __OXTSLibraryImpl(void)
    {
    }
    
    ~__OXTSLibraryImpl(void)
    {
    }
    
    bool operator == (const __OXTSLibraryImpl& p_other) const
    {
        OXTAssert(IsDefined());
        return m_handle.IsEqualTo(p_other.m_handle);
    }
    
    //////////
    
    bool IsDefined(void) const
    {
        return m_handle.IsDefined();
    }
    
    hash_t Hash(void) const
    {
        return m_handle.Hash();
    }
    
    bool CreateWithNativePath(OXTStringRef p_native_path)
    {
        OXTAssert(!IsDefined());
        return m_handle.CreateWithNativePath(p_native_path);
    }
    
    bool CreateWithAddress(void *p_address)
    {
        OXTAssert(!IsDefined());
        return m_handle.CreateWithAddress(p_address);
    }
    
    bool CopyNativePath(OXTStringRef& r_native_path) const
    {
        OXTAssert(IsDefined());
        return m_handle.CopyNativePath(r_native_path);
    }
    
    void *LookupSymbol(OXTStringRef p_symbol) const
    {
        OXTAssert(IsDefined());
        return m_handle.LookupSymbol(p_symbol);
    }
    
private:
    __OXTSLibraryHandle m_handle;
};

static inline __OXTSLibraryImpl&
__OXTSLibraryGetImpl(OXTSLibraryRef p_library)
{
    return *(__OXTSLibraryImpl *)OXTValueGetExtraBytesPtr(p_library);
}

static inline __OXTSLibraryImpl&
__OXTSLibraryGetImpl(OXTValueRef p_value)
{
    OXTAssert(OXTValueGetTypeInfo(p_value) == kOXTSLibraryTypeInfo);
    
    return *(__OXTSLibraryImpl *)OXTValueGetExtraBytesPtr(p_value);
}

static void
__OXTSLibraryDestroy(OXTValueRef p_value)
{
    __OXTSLibraryGetImpl(p_value).~__OXTSLibraryImpl();
}

static bool
__OXTSLibraryCopy(OXTValueRef p_value,
                 bool p_release,
                 OXTValueRef& r_copied_value)
{
    if (p_release)
        r_copied_value = p_value;
    else
        r_copied_value = OXTValueRetain(p_value);
    return true;
}

static bool
__OXTSLibraryEqual(OXTValueRef p_left,
                  OXTValueRef p_right)
{
    return __OXTSLibraryGetImpl(p_left) == __OXTSLibraryGetImpl(p_right);
}

static hash_t
__OXTSLibraryHash(OXTValueRef p_value)
{
    return __OXTSLibraryGetImpl(p_value).Hash();
}

static bool
__OXTSLibraryDescribe(OXTValueRef p_value,
                     OXTStringRef& r_description)
{
    return false;
}

static OXTValueCustomCallbacks
__kOXTSLibraryCallbacks =
{
    false,
    __OXTSLibraryDestroy,
    __OXTSLibraryCopy,
    __OXTSLibraryEqual,
    __OXTSLibraryHash,
    __OXTSLibraryDescribe,
    nullptr,
    nullptr,
};

bool
__OXTSLibraryInitialize(void)
{
    if (!OXTNamedCustomTypeInfoCreate(OXTNAME("livecode.system.Library"),
                                     kOXTNullTypeInfo,
                                     &__kOXTSLibraryCallbacks,
                                     kOXTSLibraryTypeInfo))
    {
        return false;
    }
    
    #if defined(__ANDROID__)
    sOXTSLibraryAndroidNativeLibPath = nullptr;
    #endif
    
    return true;
}

void
__OXTSLibraryFinalize(void)
{
#if defined(__ANDROID__)
    OXTValueRelease(sOXTSLibraryAndroidNativeLibPath);
    sOXTSLibraryAndroidNativeLibPath = nil;
#endif
    
    OXTValueRelease(kOXTSLibraryTypeInfo);
}

static bool
__OXTSLibraryCreate(OXTSLibraryRef& r_library)
{
    OXTSLibraryRef t_library;
    if (!OXTValueCreateCustom(kOXTSLibraryTypeInfo,
                             sizeof(__OXTSLibraryImpl),
                             t_library))
    {
        return false;
    }
    
    new (OXTValueGetExtraBytesPtr(t_library)) __OXTSLibraryImpl();
    
    r_library = t_library;
    
    return true;
}

/* ================================================================
 * Errors
 * ================================================================ */

/* Thrown if the attempt to load the library on the given path failed. The
 * reason is the system's description of the failure (from dlerror() or
 * GetLastError()), or nullptr if there is none. */
bool
__OXTSLibraryThrowCreateWithNativePathFailed(OXTStringRef p_native_path,
                                            OXTStringRef p_reason)
{
    if (p_reason == nullptr ||
        OXTStringIsEmpty(p_reason))
    {
        return OXTErrorThrowGenericWithMessage(OXTSTR("%{path}: not found"),
                                              "path", p_native_path,
                                              nullptr);
    }
    
    /* dlerror() names the file itself, GetLastError() doesn't. */
    if (OXTStringContains(p_reason,
                         p_native_path,
                         kOXTStringOptionCompareExact))
    {
        return OXTErrorThrowGeneric(p_reason);
    }
    
    return OXTErrorThrowGenericWithMessage(OXTSTR("%{path}: %{reason}"),
                                          "path", p_native_path,
                                          "reason", p_reason,
                                          nullptr);
}

/* Thrown if the attempt to load the library at the given address failed. */
bool
__OXTSLibraryThrowCreateWithAddressFailed(void *p_address)
{
    return false;
}

/* Thrown if the attempt to compute a library's path failed */
bool
__OXTSLibraryThrowResolvePathFailed(void)
{
    return false;
}

/* ================================================================
 * Public API
 * ================================================================ */

OXT_DLLEXPORT_DEF bool
OXTSLibraryCreateWithPath(OXTStringRef p_path,
                         OXTSLibraryRef& r_library)
{
    OXTAutoStringRef t_native_path;
    if (!__OXTSFilePathToNative(p_path,
                               &t_native_path))
    {
        return false;
    }
    
    OXTSAutoLibraryRef t_new_library;
    if (!__OXTSLibraryCreate(&t_new_library))
    {
        return false;
    }
    
    if (!__OXTSLibraryGetImpl(*t_new_library).CreateWithNativePath(*t_native_path))
    {
        return false;
    }
    
    r_library = t_new_library.Take();
    
    return true;
}

OXT_DLLEXPORT_DEF bool
OXTSLibraryCreateWithAddress(void *p_address,
                            OXTSLibraryRef& r_library)
{
    OXTSAutoLibraryRef t_new_library;
    if (!__OXTSLibraryCreate(&t_new_library))
    {
        return false;
    }
    
    if (!__OXTSLibraryGetImpl(*t_new_library).CreateWithAddress(p_address))
    {
        return false;
    }
    
    r_library = t_new_library.Take();
    
    return true;
}

OXT_DLLEXPORT_DEF bool
OXTSLibraryCopyNativePath(OXTSLibraryRef p_library,
                         OXTStringRef& r_path)
{
    return __OXTSLibraryGetImpl(p_library).CopyNativePath(r_path);
}

OXT_DLLEXPORT_DEF bool
OXTSLibraryCopyPath(OXTSLibraryRef p_library,
                   OXTStringRef& r_path)
{
    OXTAutoStringRef t_native_path;
    if (!__OXTSLibraryGetImpl(p_library).CopyNativePath(&t_native_path))
    {
        return false;
    }
    
    return __OXTSFilePathFromNative(*t_native_path,
                                   r_path);
}

OXT_DLLEXPORT_DEF void *
OXTSLibraryLookupSymbol(OXTSLibraryRef p_library,
                       OXTStringRef p_symbol)
{
    // (The system would stop at a NUL, and find what comes before it)
    uindex_t t_nul_offset;
    if (OXTStringFirstIndexOfChar(p_symbol, '\0', 0, kOXTStringOptionCompareExact, t_nul_offset))
        return nil;
    
    return __OXTSLibraryGetImpl(p_library).LookupSymbol(p_symbol);
}

#if defined(__ANDROID__)
OXT_DLLEXPORT_DEF void
OXTSLibraryAndroidSetNativeLibPath(OXTStringRef p_path)
{
    OXTValueAssign(sOXTSLibraryAndroidNativeLibPath,
                  p_path);
}
#endif

#if defined(__EMSCRIPTEN__)
/* OXT-Beyond: the libraries the web engine links into itself
 * (system-library-emscripten.hpp) */
OXT_DLLEXPORT_DEF void
OXTSLibraryRegisterStatic(OXTSLibraryStaticInfo& p_info)
{
    __OXTSLibraryHandleEmscripten::Register(p_info);
}

OXT_DLLEXPORT_DEF void
OXTSLibraryRegisterStaticMain(OXTSLibraryStaticInfo& p_info)
{
    __OXTSLibraryHandleEmscripten::RegisterMain(p_info);
}
#endif
