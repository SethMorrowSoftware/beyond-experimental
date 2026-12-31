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

/* ================================================================
 * Emscripten Handle Class
 * ================================================================ */

/* The __OXTSLibraryHandleEmscripten class stands for one of two things. A
 * handle made with an address notionally represents the main executable,
 * in which it finds the symbols registered with OXTSLibraryRegisterStaticMain
 * (a browser cannot look a function up by name). A handle made with a
 * native path is one of
 * the libraries that the web engine links into itself (a browser loads
 * none) and registers with OXTSLibraryRegisterStatic: as in
 * system-library-static.hpp, the library is found by the name of its file
 * without the folder and the extension, so "<folder>/revxml.so" finds the
 * library registered as "revxml", and its symbols are those it registered.
 * OXT-Beyond: the registry is new; before it, a handle made with a path
 * was never made, and the main executable had no symbols. */

#include <link.h>
#include <sys/stat.h>
#include <unistd.h>

class __OXTSLibraryHandleEmscripten
{
public:
    __OXTSLibraryHandleEmscripten(void)
    {
    }
    
    ~__OXTSLibraryHandleEmscripten(void)
    {
        OXTValueRelease(m_native_path);
    }
    
    bool IsDefined(void) const
    {
        return m_defined;
    }
    
    bool IsEqualTo(const __OXTSLibraryHandleEmscripten& p_other) const
    {
        return m_static != nullptr &&
               m_static == p_other.m_static;
    }
    
    hash_t Hash(void) const
    {
        return OXTHashPointer(m_static);
    }
    
    bool CreateWithNativePath(OXTStringRef p_native_path)
    {
        /* The leaf name: the path without the folder and the extension */
        uindex_t t_last_separator = 0;
        if (OXTStringLastIndexOfChar(p_native_path,
                                    '/',
                                    UINDEX_MAX,
                                    kOXTStringOptionCompareExact,
                                    t_last_separator))
        {
            t_last_separator += 1;
        }
        
        uindex_t t_first_extension = 0;
        if (!OXTStringFirstIndexOfChar(p_native_path,
                                      '.',
                                      t_last_separator,
                                      kOXTStringOptionCompareExact,
                                      t_first_extension))
        {
            t_first_extension = UINDEX_MAX;
        }
        
        OXTAutoStringRef t_leaf_name;
        if (!OXTStringCopySubstring(p_native_path,
                                   OXTRangeMakeMinMax(t_last_separator,
                                                     t_first_extension),
                                   &t_leaf_name))
        {
            return false;
        }
        
        for(const OXTSLibraryStaticInfo *t_info = s_chain;
            t_info != nullptr;
            t_info = t_info->__next)
        {
            if (OXTStringIsEqualToCString(*t_leaf_name,
                                         t_info->name,
                                         kOXTStringOptionCompareCaseless))
            {
                m_static = t_info;
                m_native_path = OXTValueRetain(p_native_path);
                m_defined = true;
                return true;
            }
        }
        
        /* Said in plain words: the library is not missing from a folder,
         * the page cannot load one at all (only those linked into the
         * engine and registered above exist here). */
        return __OXTSLibraryThrowCreateWithNativePathFailed(p_native_path,
                                                           OXTSTR("not linked into this web engine (a browser loads no native library)"));
    }
    
    bool CreateWithAddress(void *p_address)
    {
        m_defined = true;
        m_main = true;
        return true;
    }
    
    void *LookupSymbol(OXTStringRef p_symbol) const
    {
        if (m_main)
        {
            for(const OXTSLibraryStaticInfo *t_info = s_main_chain;
                t_info != nullptr;
                t_info = t_info->__next)
            {
                void *t_address = LookupSymbolIn(t_info, p_symbol);
                if (t_address != nullptr)
                {
                    return t_address;
                }
            }
            return nullptr;
        }
        
        if (m_static == nullptr)
        {
            return nullptr;
        }
        
        return LookupSymbolIn(m_static, p_symbol);
    }
    
    bool CopyNativePath(OXTStringRef& r_native_path) const
    {
        if (m_native_path != nullptr)
        {
            r_native_path = OXTValueRetain(m_native_path);
            return true;
        }
        
        return OXTStringCreateWithCString("<main>", r_native_path);
    }
    
    static void Register(OXTSLibraryStaticInfo& p_info)
    {
        AddToChain(s_chain, p_info);
    }
    
    static void RegisterMain(OXTSLibraryStaticInfo& p_info)
    {
        AddToChain(s_main_chain, p_info);
    }

private:
    static void AddToChain(OXTSLibraryStaticInfo *& x_chain,
                           OXTSLibraryStaticInfo& p_info)
    {
        /* A library registered twice would make the chain a loop */
        for(const OXTSLibraryStaticInfo *t_info = x_chain;
            t_info != nullptr;
            t_info = t_info->__next)
        {
            if (t_info == &p_info)
            {
                return;
            }
        }
        
        p_info.__next = x_chain;
        x_chain = &p_info;
    }
    
    static void *LookupSymbolIn(const OXTSLibraryStaticInfo *p_info,
                                OXTStringRef p_symbol)
    {
        for(size_t i = 0; p_info->exports[i].symbol != nullptr; i++)
        {
            if (OXTStringIsEqualToCString(p_symbol,
                                         p_info->exports[i].symbol,
                                         kOXTStringOptionCompareExact))
            {
                return p_info->exports[i].address;
            }
        }
        
        return nullptr;
    }
    
    bool m_defined = false;
    /* Made with an address: the main executable (the engine) */
    bool m_main = false;
    /* The registered library, if it is one */
    const OXTSLibraryStaticInfo *m_static = nullptr;
    /* The path it was found by */
    OXTStringRef m_native_path = nullptr;
    
    static OXTSLibraryStaticInfo *s_chain;
    /* The symbols of the main executable */
    static OXTSLibraryStaticInfo *s_main_chain;
};

OXTSLibraryStaticInfo *__OXTSLibraryHandleEmscripten::s_chain = nullptr;
OXTSLibraryStaticInfo *__OXTSLibraryHandleEmscripten::s_main_chain = nullptr;

typedef class __OXTSLibraryHandleEmscripten __OXTSLibraryHandle;
