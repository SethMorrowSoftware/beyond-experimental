/*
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

#if !defined(__OXTS_SYSTEM_H_INSIDE__)
#	error "Only <foundation-system.h> can be included directly"
#endif

/* ================================================================
 * Loadable library handling
 * ================================================================ */

/* The OXTSLibrary library provides an API for handling loadable libraries in a
 * standardized fashion. */

/* ================================================================
 * Types
 * ================================================================ */

/* An opaque custom value ref type representing a loaded library. */
typedef struct __OXTSLibrary *OXTSLibraryRef;

/* The binding to the internal OXTTypeInfoRef for the OXTSLibraryRef type */
OXT_DLLEXPORT OXTTypeInfoRef
OXTSLibraryTypeInfo(void) ATTRIBUTE_PURE;

/* ================================================================
 * Construction and querying
 * ================================================================ */

/* Create an OXTSLibraryRef object by loading the library from the specified
 * path.
 *
 * If the path is absolute, then only an attempt to load that specific library
 * will be made. If the path is relative, however, an attempt to load the
 * library will use the system's default search order.
 *
 * On Mac, bundles, frameworks and dylibs are supported. In order to load a
 * bundle, an absolute path must be supplied. Otherwise, if the path ends in
 * <LEAF>.framework then the path will be modified to end in
 * <LEAF>.framework/<LEAF>. In the dylib and framework case, dlopen's default
 * search strategy is used.
 *
 * On Windows, dlls are supported. They are loaded using LoadLibraryEx with
 * the LOAD_WITH_ALTERED_SEARCH_PATH flag set.
 *
 * On Linux, shared objects (.so) are supported. They are loaded using dlopen's
 * search strategy.
 *
 * On Android, shared objects (.so) are supported. They are loaded using
 * dlopen's search strategy which requires that non-system libraries be loaded
 * using absolute paths (otherwise they can fail to load).
 *
 * On iOS, only statically linked and registered objects are supported. The
 * name is matched exactly with the name specified in the static registration
 * record. */
OXT_DLLEXPORT bool
OXTSLibraryCreateWithPath(OXTStringRef p_path,
                         OXTSLibraryRef& r_library);

/* Create an OXTSLibraryRef object by referencing the library currently loaded
 * at the specified address. */
OXT_DLLEXPORT bool
OXTSLibraryCreateWithAddress(void *p_address,
                            OXTSLibraryRef& r_library);

/* Copy the full native path to the specified library. If the library is of
 * static type, this returns the path of the loadable object which the library
 * is linked into. */
OXT_DLLEXPORT bool
OXTSLibraryCopyNativePath(OXTSLibraryRef p_library,
                         OXTStringRef& r_path);

/* Copy the full (non-native) path to the specified library. If the library is of
 * static type, this returns the path of the loadable object which the library
 * is linked into. */
OXT_DLLEXPORT bool
OXTSLibraryCopyPath(OXTSLibraryRef p_library,
                   OXTStringRef& r_path);

/* Lookup the symbol in the specified library. */
OXT_DLLEXPORT void *
OXTSLibraryLookupSymbol(OXTSLibraryRef p_library,
                       OXTStringRef p_symbol);

#if defined(__ANDROID__)
/* Sets the path to use as the base path for the paths of libraries.
 * This must be called after OXTSInitialize, with the value of the
 * Android application's context's nativeLibPath member. */
OXT_DLLEXPORT void
OXTSLibraryAndroidSetNativeLibPath(OXTStringRef p_path);
#endif

#ifdef __OXTS_INTERNAL_API__

bool
__OXTSLibraryThrowCreateWithNativePathFailed(OXTStringRef p_native_path,
                                            OXTStringRef p_reason);
bool
__OXTSLibraryThrowCreateWithAddressFailed(void *p_address);
bool
__OXTSLibraryThrowResolvePathFailed(void);

#endif

/* ================================================================
 * Static binding (iOS only)
 * ================================================================ */


/* ================================================================
 * Static binding (web)
 * ================================================================ */

/* OXT-Beyond: a browser loads no libraries, so the web engine links into
 * itself the libraries it would load by name (the externals it runs) and
 * registers each one, with the symbols that are looked up in it, before it
 * starts (engine/src/em-externals.cpp). As on iOS, a registered library is
 * found by the name of its file without the folder and the extension:
 * "<folder>/revxml.so" finds the library registered as "revxml". */

#ifdef __EMSCRIPTEN__

struct OXTSLibraryStaticExport
{
    const char *symbol;
    void *address;
};

struct OXTSLibraryStaticInfo
{
    /* The next registered library (set by OXTSLibraryRegisterStatic) */
    OXTSLibraryStaticInfo *__next;
    const char *name;
    /* The symbols, ended by an entry whose symbol is nullptr */
    const OXTSLibraryStaticExport *exports;
};

/* Register the given statically linked library and its symbols. The record
 * passed as p_info must exist until the foundation library is shut down. */
OXT_DLLEXPORT void
OXTSLibraryRegisterStatic(OXTSLibraryStaticInfo& p_info);

/* Register symbols of the engine itself: those that LCB code binds to with
 * "<builtin>" or with no library ("c:>name"), which a desktop engine finds
 * in its own executable and a browser's cannot look up by name. The library
 * that a handle made with an address stands for (the engine) has them. The
 * record's name is not used. */
OXT_DLLEXPORT void
OXTSLibraryRegisterStaticMain(OXTSLibraryStaticInfo& p_info);

#endif

/* ================================================================
 * Library API initialization
 * ================================================================ */

#ifdef __OXTS_INTERNAL_API__
bool
__OXTSLibraryInitialize(void);
void
__OXTSLibraryFinalize(void);
#endif

/* ================================================================
 * C++ API
 * ================================================================ */

#ifdef __cplusplus

typedef OXTAutoValueRefBase<OXTSLibraryRef> OXTSAutoLibraryRef;

#endif
