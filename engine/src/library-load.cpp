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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "diagnostics.h"
#include "dispatch.h"
#include "osspec.h"
#include "startup.h"
#include "system.h"

#include "util.h"

////////////////////////////////////////////////////////////////////////////////

/* Why a library didn't load. When several extensions are tried, the reason
 * from a file that is there but didn't load (a missing dependency, the wrong
 * architecture) says more than the others not being there, so it is kept. */
struct MCULibraryLoadFailure
{
    MCAutoStringRef reason;
    bool file_exists = false;
};

static bool
MCU_path_has_extension(MCStringRef p_path)
{
    uindex_t t_sep;
    if (!MCStringLastIndexOfChar(p_path,
                                 '/',
                                 UINDEX_MAX,
                                 kMCStringOptionCompareExact,
                                 t_sep))
    {
        t_sep = 0;
    }
    
    uindex_t t_ext;
    return MCStringFirstIndexOfChar(p_path,
                                    '.',
                                    t_sep,
                                    kMCStringOptionCompareExact,
                                    t_ext);
}

#if defined(_LINUX_DESKTOP)
// Why the engine cannot use a library that it has just loaded for a stack or an
// extension, or nullptr. GTK 2 and GTK 3 have
// types of the same names, and a program has one of each name: the first widget
// that a library makes with GTK 2 beside this engine's GTK 3 waits for its type
// for ever, and the engine with it. So the engine that uses GTK 3 takes no
// library that needs GTK 2, itself or for another one. (An engine without
// windows has not started its GTK. GTK 3 knows GTK 2 by the same function.)
static MCStringRef MCLinuxLibraryUnfit(MCSLibraryRef p_library)
{
#ifdef _LINUX_GTK3
	if (MCStartupHasUI() && MCSLibraryLookupSymbol(p_library, MCSTR("gtk_progress_get_type")) != nullptr)
		return MCSTR("it uses GTK 2, which cannot be in one program with this engine's GTK 3");
#endif
	return nullptr;
}
#endif

static bool
__MCU_library_load_verbatim(MCStringRef p_path,
                            MCSLibraryRef& r_library,
                            MCULibraryLoadFailure& x_failure)
{
    if (!MCSLibraryCreateWithPath(p_path,
                                  r_library))
    {
        MCAutoErrorRef t_error;
        MCErrorCatch(&t_error);
        MCLog("MCU_library_load failed for %@", p_path);
        
        if (!x_failure.file_exists)
        {
            x_failure.file_exists = MCS_exists(p_path, true) ||
                                    MCS_exists(p_path, false);
            x_failure.reason.Reset(t_error.IsSet() ?
                                   MCErrorGetMessage(*t_error) :
                                   nullptr);
        }
        
        return false;
    }
    
#if defined(_LINUX_DESKTOP)
    // OXT-Beyond: a library that the engine cannot use beside its own is not
    // used
    MCStringRef t_unfit = MCLinuxLibraryUnfit(r_library);
    if (t_unfit != nullptr)
    {
        MCValueRelease(r_library);
        r_library = nullptr;
        x_failure.file_exists = true;
        x_failure.reason.Reset(t_unfit);
        // (a stack's externals that cannot be loaded are left out without a word)
        MCDiagnosticsWriteEngineLine("%@ was not loaded: %@", p_path, t_unfit);
        return false;
    }
#endif
    
    return true;
}

static bool
__MCU_library_load_adding_extension(MCStringRef p_path,
                                    const char *p_extension,
                                    MCSLibraryRef& r_library,
                                    MCULibraryLoadFailure& x_failure)
{
    MCAutoStringRef t_library_path;
    if (!MCStringFormat(&t_library_path,
                        "%@.%s",
                        p_path,
                        p_extension))
    {
        return false;
    }
    return __MCU_library_load_verbatim(*t_library_path,
                                       r_library,
                                       x_failure);
}

static bool
__MCU_library_map_path(MCStringRef p_path,
                       MCStringRef& r_mapped_library_path)
{
    // If the path does not begin with './', then we are done.
    if (!MCStringBeginsWithCString(p_path,
                                   reinterpret_cast<const char_t *>("./"),
                                   kMCStringOptionCompareExact))
    {
        r_mapped_library_path = MCValueRetain(p_path);
        return true;
    }
    
    // Extract the base path (i.e. remove the ./)
    MCAutoStringRef t_base_path;
    if (!MCStringCopySubstring(p_path,
                               MCRangeMake(2, UINDEX_MAX),
                               &t_base_path))
    {
        return false;
    }
    
    // Apply any mappings which are present.
    MCAutoStringRef t_mapped_path;
    if (MCdispatcher == nullptr ||
        !MCdispatcher->fetchlibrarymapping(*t_base_path,
                                           &t_mapped_path))
    {
        // If there is no mapping, restore the original path including ./
        // if it was there.
        t_mapped_path = p_path;
    }
    
    // If the mapped path does not begin with './', then we just resolve.
    MCAutoStringRef t_unresolved_library_path;
    if (MCStringBeginsWithCString(*t_mapped_path,
                                  reinterpret_cast<const char_t *>("./"),
                                  kMCStringOptionCompareExact))
    {
        
        // Concatenate the mapped path onto the app code path
        if (!MCStringFormat(&t_unresolved_library_path,
                            "%@/%@",
                            MCStartupGetCodePath(),
                            *t_mapped_path))
        {
            return false;
        }
    }
    else
    {
        t_unresolved_library_path = *t_mapped_path;
    }
    
    // resolve the oath to ensure that all '.' and '..' type components are
    // removed. (otherwise things might go awry if we have a //?/ type path on
    // Windows).
    if (!MCS_resolvepath(*t_unresolved_library_path,
                         r_mapped_library_path))
    {
        return false;
    }
    
    return true;
}

MCSLibraryRef MCU_library_load(MCStringRef p_path,
                              MCStringRef *r_reason)
{
    if (r_reason != nullptr)
        *r_reason = nullptr;
    
    // If the path is not absolute, apply the internal mapping to the name.
    // This uses any mapping section in the standalone capsule, and ensures
    // that revsecurity and revpdfprinter map correctly.
    MCAutoStringRef t_library_path;
    if (!__MCU_library_map_path(p_path,
                                &t_library_path))
    {
        MCAutoErrorRef t_error;
        MCErrorCatch(&t_error);
        return nullptr;
    }

    MCLog("MCU_library_load %@ -> %@",
        p_path,
        *t_library_path);
    
    // If the path already has an extension, we don't need to add one. Otherwise
    // we try the various appropriate extensions per-platform.
    MCSAutoLibraryRef t_library;
    MCULibraryLoadFailure t_failure;
    if (MCU_path_has_extension(*t_library_path))
    {
        __MCU_library_load_verbatim(*t_library_path,
                                    &t_library,
                                    t_failure);
    }
    else
    {
#if defined(__MAC__)
        __MCU_library_load_adding_extension(*t_library_path,
                                            "framework",
                                            &t_library,
                                            t_failure);
        if (!t_library.IsSet())
            __MCU_library_load_adding_extension(*t_library_path,
                                                "bundle",
                                                &t_library,
                                                t_failure);
        if (!t_library.IsSet())
            __MCU_library_load_adding_extension(*t_library_path,
                                                "dylib",
                                                &t_library,
                                                t_failure);
#elif defined(__WINDOWS__)
        __MCU_library_load_adding_extension(*t_library_path,
                                            "dll",
                                            &t_library,
                                            t_failure);
#elif defined(__LINUX__) || defined(__ANDROID__) || defined(__EMSCRIPTEN__)
        __MCU_library_load_adding_extension(*t_library_path,
                                            "so",
                                            &t_library,
                                            t_failure);
#else
#       error MCU_library_load not implemented for this platform
#endif
    }
    
    if (!t_library.IsSet() &&
        r_reason != nullptr)
    {
        *r_reason = t_failure.reason.Take();
    }
    
    return t_library.Take();
}

void MCU_library_unload(MCSLibraryRef p_module)
{
    if (p_module != nullptr)
        MCValueRelease(p_module);
}

void *MCU_library_lookup(MCSLibraryRef p_module,
                         MCStringRef p_symbol)
{
    return MCSLibraryLookupSymbol(p_module,
                                  p_symbol);
}

//////////

void *MCSupportLibraryLoad(const char *p_name_cstr)
{
    MCAutoStringRef t_name;
    if (!MCStringCreateWithBytes(reinterpret_cast<const byte_t *>(p_name_cstr),
                                 strlen(p_name_cstr),
                                 kMCStringEncodingUTF8,
                                 false,
                                 &t_name))
    {
        return nullptr;
    }

    MCSAutoLibraryRef t_module;
    &t_module = MCU_library_load(*t_name);
    if (!t_module.IsSet())
    {
        // try a relative path
        MCAutoStringRef t_relative_filename;
        if (MCStringFormat(&t_relative_filename, "./%@", *t_name))
        {
            &t_module = MCU_library_load(*t_relative_filename);
        }
    }
    
    if (!t_module.IsSet())
    {
        return nullptr;
    }
    
    return t_module.Take();
}

void MCSupportLibraryUnload(void *p_handle)
{
    MCU_library_unload(static_cast<MCSLibraryRef>(p_handle));
}

char *MCSupportLibraryCopyNativePath(void *p_handle)
{
    MCAutoStringRef t_path;
    if (!MCSLibraryCopyPath(static_cast<MCSLibraryRef>(p_handle),
                            &t_path))
    {
        return nullptr;
    }

    MCAutoStringRef t_native_path;
    if (!MCS_pathtonative(*t_path,
                          &t_native_path))
    {
        return nullptr;
    }

    char *t_path_str;
    if (!MCStringConvertToUTF8String(*t_native_path,
                                     t_path_str))
    {
        return nullptr;
    }

    return t_path_str;
}

void *MCSupportLibraryLookupSymbol(void *p_handle,
                                   const char *p_symbol_cstr)
{
    MCAutoStringRef t_symbol;
    if (!MCStringCreateWithBytes(reinterpret_cast<const byte_t *>(p_symbol_cstr),
                                 strlen(p_symbol_cstr),
                                 kMCStringEncodingUTF8,
                                 false,
                                 &t_symbol))
    {
        return nullptr;
    }
 
    return MCU_library_lookup(static_cast<MCSLibraryRef>(p_handle),
                              *t_symbol);
}

////////////////////////////////////////////////////////////////////////////////

// AL-2015-02-10: [[ Standalone Inclusions ]] Add functions to fetch relative paths present
//  in the resource mapping array of MCdispatcher.
// (dispatch.h; only the paths of libraries are looked up in it)
void MCDispatch::addlibrarymapping(MCStringRef p_mapping)
{
    MCAutoStringRef t_name, t_target;
    MCNewAutoNameRef t_name_as_nameRef;

    if (!MCStringDivideAtChar(p_mapping, ':', kMCStringOptionCompareExact, &t_name, &t_target)
            || !MCNameCreate(*t_name, &t_name_as_nameRef))
        return;

    MCArrayStoreValue(m_library_mapping, false, *t_name_as_nameRef, *t_target);
}

// SN-2015-04-07: [[ Bug 15164 ]] Change p_name to be a StringRef.
bool MCDispatch::fetchlibrarymapping(MCStringRef p_name, MCStringRef& r_path)
{
    MCNewAutoNameRef t_name;
    MCStringRef t_value;

    if (!MCNameCreate(p_name, &t_name))
        return false;

    // m_library_mapping only stores strings (function above)
    if (!MCArrayFetchValue(m_library_mapping, false, *t_name, (MCValueRef&)t_value))
        return false;

    if (MCStringIsEmpty(t_value))
        return false;

    r_path = MCValueRetain(t_value);
    return true;
}

bool MCDispatch::haslibrarymapping(MCStringRef p_name)
{
    MCAutoStringRef t_mapping;
    return fetchlibrarymapping(p_name, &t_mapping);
}
