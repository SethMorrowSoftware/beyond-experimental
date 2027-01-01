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
#include "foundation-auto.h"
#include "foundation-filters.h"

void OXTEncodingEvalEncodedOfValue(OXTValueRef p_target, OXTDataRef& r_output)
{
    
}

void OXTEncodingEvalDecodedOfValue(OXTDataRef p_target, OXTValueRef& r_output)
{
    
}

void OXTEncodingExecCompress(OXTDataRef& x_target)
{
    OXTAutoDataRef t_compressed;
    if (OXTFiltersCompress(x_target, &t_compressed))
    {
        OXTValueAssign(x_target, *t_compressed);
        return;
    }
    
    //    ctxt . Throw();
}

void OXTEncodingExecDecompress(OXTDataRef& x_target)
{
    OXTAutoDataRef t_decompressed;
    if (OXTFiltersDecompress(x_target, &t_decompressed))
    {
        OXTValueAssign(x_target, *t_decompressed);
        return;
    }
    
    //    ctxt . Throw();
}

void OXTEncodingExecEncodeUsingBase64(OXTDataRef p_target, OXTStringRef& r_output)
{
    if (OXTFiltersBase64Encode(p_target, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingExecDecodeUsingBase64(OXTStringRef p_target, OXTDataRef& r_output)
{
    if (OXTFiltersBase64Decode(p_target, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingExecEncodeUsingBinary(OXTStringRef p_target, OXTStringRef p_format, OXTDataRef& r_output)
{
    //  TODO: Move binary encode/decode to foundation
    //  Does this take a list?
    //    ctxt . Throw();
}

void OXTEncodingExecDecodeUsingBinary(OXTDataRef p_target, OXTStringRef p_format, OXTStringRef& r_output)
{
    //  TODO: Move binary encode/decode to foundation
    //  Does this take a list?
    //    ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////////////////////////

void OXTEncodingExecEncodeUsingUTF8(OXTStringRef p_target, OXTDataRef& r_output)
{
    if (OXTStringEncode(p_target, kOXTStringEncodingUTF8, false, r_output))
        return;
    
//    ctxt . Throw();
}

void OXTEncodingExecDecodeUsingUTF8(OXTDataRef p_target, OXTStringRef& r_output)
{
    if (OXTStringDecode(p_target, kOXTStringEncodingUTF8, false, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingExecEncodeUsingUTF16(OXTStringRef p_target, OXTDataRef& r_output)
{
    if (OXTStringEncode(p_target, kOXTStringEncodingUTF16, false, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingExecDecodeUsingUTF16(OXTDataRef p_target, OXTStringRef& r_output)
{
    if (OXTStringDecode(p_target, kOXTStringEncodingUTF16, false, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingExecEncodeUsingUTF32(OXTStringRef p_target, OXTDataRef& r_output)
{
    if (OXTStringEncode(p_target, kOXTStringEncodingUTF32, false, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingExecDecodeUsingUTF32(OXTDataRef p_target, OXTStringRef& r_output)
{
    if (OXTStringDecode(p_target, kOXTStringEncodingUTF32, false, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingExecEncodeUsingASCII(OXTStringRef p_target, OXTDataRef& r_output)
{
    if (OXTStringEncode(p_target, kOXTStringEncodingASCII, false, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingExecDecodeUsingASCII(OXTDataRef p_target, OXTStringRef& r_output)
{
    if (OXTStringDecode(p_target, kOXTStringEncodingASCII, false, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingEvalURLEncoded(OXTStringRef p_target, OXTStringRef& r_output)
{
    if (OXTFiltersUrlEncode(p_target, r_output))
        return;
    
    //    ctxt . Throw();
}

void OXTEncodingEvalURLDecoded(OXTStringRef p_target, OXTStringRef& r_output)
{
    if (OXTFiltersUrlDecode(p_target, r_output))
        return;
    
    //    ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_encoding_Initialize(void)
{
    return true;
}

extern "C" void com_livecode_encoding_Finalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////
