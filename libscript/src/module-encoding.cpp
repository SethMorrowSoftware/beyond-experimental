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

#ifdef _TEST
extern void log(const char *module, const char *test, bool result);
#define log_result(test, result) log("ENCODING MODULE", test, result)
void OXTEncodingRunTests()
{
/*
 void OXTEncodingEvalEncodedOfValue(OXTValueRef p_target, OXTDataRef& r_output)
 void OXTEncodingEvalDecodedOfValue(OXTDataRef p_target, OXTValueRef& r_output)
 void OXTEncodingExecEncodeUsingBase64(OXTDataRef p_target, OXTStringRef& r_output)
 void OXTEncodingExecDecodeUsingBase64(OXTStringRef p_target, OXTDataRef& r_output)
 void OXTEncodingExecEncodeUsingBinary(OXTStringRef p_target, OXTStringRef p_format, OXTDataRef& r_output)
 void OXTEncodingExecDecodeUsingBinary(OXTDataRef p_target, OXTStringRef p_format, OXTStringRef& r_output)
 void OXTEncodingExecEncodeUsingUTF8(OXTStringRef p_target, OXTDataRef& r_output)
 void OXTEncodingExecDecodeUsingUTF8(OXTDataRef p_target, OXTStringRef& r_output)
 void OXTEncodingExecEncodeUsingUTF16(OXTStringRef p_target, OXTDataRef& r_output)
 void OXTEncodingExecDecodeUsingUTF16(OXTDataRef p_target, OXTStringRef& r_output)
 void OXTEncodingExecEncodeUsingUTF32(OXTStringRef p_target, OXTDataRef& r_output)
 void OXTEncodingExecDecodeUsingUTF32(OXTDataRef p_target, OXTStringRef& r_output)
 void OXTEncodingExecEncodeUsingASCII(OXTStringRef p_target, OXTDataRef& r_output)
 void OXTEncodingExecDecodeUsingASCII(OXTDataRef p_target, OXTStringRef& r_output)
 */
 
/*
void OXTEncodingExecCompress(OXTDataRef& x_target)
void OXTEncodingExecDecompress(OXTDataRef& x_target)
*/
    OXTAutoDataRef t_data;
    OXTDataCreateWithBytes((const byte_t *)"hello world", 11, &t_data);
    
    OXTDataRef t_to_compress;
    OXTDataMutableCopy(*t_data, t_to_compress);
    OXTEncodingExecCompress(t_to_compress);

    log_result("compress changes data", !OXTDataIsEqualTo(*t_data, t_to_compress));
    
    OXTEncodingExecDecompress(t_to_compress);
    
    log_result("compress/decompress round trip", OXTDataIsEqualTo(*t_data, t_to_compress));
    
    OXTValueRelease(t_to_compress);
    
    OXTDataRef t_empty;
    OXTDataMutableCopy(kOXTEmptyData, t_empty);
    
    OXTEncodingExecCompress(t_empty);
    OXTEncodingExecDecompress(t_empty);
    
    log_result("compress/decompress empty", OXTDataIsEqualTo(t_empty, kOXTEmptyData));
    
    OXTValueRelease(t_empty);
 /*
    void OXTEncodingEvalURLEncoded(OXTStringRef p_target, OXTStringRef& r_output)
    void OXTEncodingEvalURLDecoded(OXTStringRef p_target, OXTStringRef& r_output)
*/
    OXTStringRef t_test_a, t_test_b;
    OXTStringRef t_test_c, t_test_d;
    
    t_test_a = OXTSTR(" ");
    t_test_b = OXTSTR("+");
    
    t_test_c = OXTSTR("?");
    t_test_d = OXTSTR("%3F");
    
    OXTAutoStringRef t_encoded, t_decoded;
    OXTAutoStringRef t_encoded2, t_decoded2;
    
    OXTEncodingEvalURLEncoded(t_test_a, &t_encoded);
    
    log_result("url encode space", OXTStringIsEqualTo(*t_encoded, t_test_b, kOXTStringOptionCompareCaseless));
    
    OXTEncodingEvalURLEncoded(t_test_c, &t_encoded2);
    
    log_result("url encode ?", OXTStringIsEqualTo(*t_encoded2, t_test_d, kOXTStringOptionCompareCaseless));
    
    OXTEncodingEvalURLDecoded(t_test_b, &t_decoded);
    
    log_result("url decode +", OXTStringIsEqualTo(*t_decoded, t_test_a, kOXTStringOptionCompareCaseless));
    
    OXTEncodingEvalURLDecoded(t_test_d, &t_decoded2);
    
    log_result("url decode %3F", OXTStringIsEqualTo(*t_decoded2, t_test_c, kOXTStringOptionCompareCaseless));
    
}
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_encoding_Initialize(void)
{
    return true;
}

extern "C" void com_livecode_encoding_Finalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////
