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

#include <windows.h>

/* ================================================================
 * HMODULE Handle Class
 * ================================================================ */

/* The __OXTSLibraryHandleWin32 class uses the standard Win32 HMODULE
 * manipulation functions to provide the handle functionality.
 */

class __OXTSLibraryHandleWin32
{
public:
    __OXTSLibraryHandleWin32(void)
        : m_handle(nullptr)
    {
    }
    
    ~__OXTSLibraryHandleWin32(void)
    {
        if (m_handle == nullptr)
            return;
        FreeLibrary(m_handle);
    }
    
    bool IsDefined(void) const
    {
        return m_handle != nullptr;
    }
    
    bool IsEqualTo(const __OXTSLibraryHandleWin32& p_other) const
    {
        return m_handle == p_other.m_handle;
    }
    
    bool Hash(void) const
    {
        return OXTHashPointer(static_cast<void *>(m_handle));
    }
    
    bool CreateWithNativePath(OXTStringRef p_native_path)
    {
        OXTAutoStringRefAsWString t_wstring_path;
        if (!t_wstring_path.Lock(p_native_path))
        {
            return false;
        }

        m_handle = LoadLibraryExW(*t_wstring_path,
                                  NULL,
                                  LOAD_WITH_ALTERED_SEARCH_PATH);
        
        if (m_handle == NULL)
        {
            /* The system's description of the failure says why: the file
             * is missing, is for another architecture, or needs a DLL that
             * isn't there. */
            DWORD t_error_code = GetLastError();
            OXTAutoStringRef t_reason;
            if (!CopyErrorDescription(t_error_code,
                                      &t_reason))
            {
                return false;
            }
            
            return __OXTSLibraryThrowCreateWithNativePathFailed(p_native_path,
                                                               *t_reason);
        }

        return true;
    }
    
    bool CreateWithAddress(void *p_address)
    {
        if (!GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                               (LPCTSTR)p_address,
                               &m_handle))
        {
            /* TODO: Use GetLastError() */
            m_handle = nullptr;
            return __OXTSLibraryThrowCreateWithAddressFailed(p_address);
        }
        
        return true;
    }
    
    bool CopyNativePath(OXTStringRef & r_native_path) const
    {
        OXTAutoArray<wchar_t> t_native_path;
        
        for (uindex_t i = 1; i < (UINDEX_MAX-1) / MAX_PATH; ++i)
        {
            if (!t_native_path.Extend(i*MAX_PATH + 1))
            {
                return false;
            }
            
            // Make sure the last char in the buffer is NUL so that we can detect
            // failure on Windows XP
            t_native_path[t_native_path.Size() - 1] = '\0';
            
            // On Windows XP, the returned path will be truncated if the buffer is
            // too small and a NUL byte *will not* be added.
            DWORD t_result_size = GetModuleFileNameW(m_handle,
                                                     t_native_path.Ptr(),
                                                     t_native_path.Size());
            DWORD t_error_code = GetLastError();
            
            // A too small buffer is indicated by a 0 return value and:
            //   on XP: the buffer being filled without terminating NUL
            //   others: GetLastError() returning ERROR_INSUFFICIENT_BUFFER
            if (t_result_size == 0 &&
                (t_error_code == ERROR_SUCCESS &&
                 t_native_path[t_native_path.Size() - 1] != '\0') ||
                t_error_code == ERROR_INSUFFICIENT_BUFFER)
            {
                continue; /* Try again with a bigger buffer */
            }
            
            // If we get an error other than insufficient buffer, then we return
            // it.
            if (t_error_code != ERROR_SUCCESS)
            {
                /* TODO[2017-02-21]: Use last error */
                break;
            }
            
            // Make sure the string is NUL terminated, we already know MAX_PATH-1
            // is NUL, on non-Windows XP char t_native_path_size will be NUL, on
            // WindowsXP t_native_path_size will be the length of the filename
            // without NUL.
            OXTAssert(t_result_size < t_native_path.Size());
            t_native_path[t_result_size] = '\0';
            
            return OXTStringCreateWithWString(t_native_path.Ptr(), r_native_path);
        }
        
        /* TODO[20170221] Oh dear, the path is too long to fit into a UINDEX_MAX!?! */
        return __OXTSLibraryThrowResolvePathFailed();
    }

    void *LookupSymbol(OXTStringRef p_symbol) const
    {
        OXTAutoStringRefAsCString t_cstring_symbol;
        if (!t_cstring_symbol.Lock(p_symbol))
        {
            /* MASKS_OOM */
            return nullptr;
        }
        
        return GetProcAddress(m_handle,
                              *t_cstring_symbol);
    }
    
protected:
    HMODULE m_handle;

private:
    /* Copies the system's text for a GetLastError() code, without the line
     * break FormatMessage ends it with. */
    static bool
    CopyErrorDescription(DWORD p_error_code,
                         OXTStringRef& r_description)
    {
        LPWSTR t_message = nullptr;
        DWORD t_length =
                FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER |
                               FORMAT_MESSAGE_FROM_SYSTEM |
                               FORMAT_MESSAGE_IGNORE_INSERTS,
                               nullptr,
                               p_error_code,
                               0,
                               reinterpret_cast<LPWSTR>(&t_message),
                               0,
                               nullptr);

        while (t_length > 0 &&
               (t_message[t_length - 1] == L'\r' ||
                t_message[t_length - 1] == L'\n' ||
                t_message[t_length - 1] == L' ' ||
                t_message[t_length - 1] == L'.'))
        {
            t_length -= 1;
        }

        bool t_success;
        if (t_length > 0)
        {
            t_success = OXTStringCreateWithChars(reinterpret_cast<const unichar_t *>(t_message),
                                                t_length,
                                                r_description);
        }
        else
        {
            t_success = OXTStringFormat(r_description,
                                       "error %u",
                                       static_cast<unsigned int>(p_error_code));
        }

        if (t_message != nullptr)
        {
            LocalFree(t_message);
        }

        return t_success;
    }
};

typedef class __OXTSLibraryHandleWin32 __OXTSLibraryHandle;
