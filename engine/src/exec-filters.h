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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_FILTERS__
#define __OXT_EXEC_FILTERS__

// Base64, URLs, compressed data, checksums and the like.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTFiltersEvalBase64Encode(OXTExecContext& ctxt, OXTDataRef p_source, OXTStringRef& r_result);
void OXTFiltersEvalBase64Decode(OXTExecContext& ctxt, OXTStringRef p_source, OXTDataRef& r_result);
void OXTFiltersEvalBinaryEncode(OXTExecContext& ctxt, OXTStringRef p_format, OXTValueRef *p_params, uindex_t p_param_count, OXTDataRef& r_string);
void OXTFiltersEvalBinaryDecode(OXTExecContext& ctxt, OXTStringRef p_format, OXTDataRef p_data, OXTValueRef *r_results, uindex_t p_result_count, integer_t& r_done);
void OXTFiltersEvalCompress(OXTExecContext& ctxt, OXTDataRef p_source, OXTDataRef& r_result);
void OXTFiltersEvalDecompress(OXTExecContext& ctxt, OXTDataRef p_source, OXTDataRef& r_result);
void OXTFiltersEvalIsoToMac(OXTExecContext& ctxt, OXTDataRef p_source, OXTDataRef& r_result);
void OXTFiltersEvalMacToIso(OXTExecContext& ctxt, OXTDataRef p_source, OXTDataRef& r_result);
void OXTFiltersEvalUrlEncode(OXTExecContext& ctxt, OXTStringRef p_source, OXTStringRef& r_result);
void OXTFiltersEvalUrlDecode(OXTExecContext& ctxt, OXTStringRef p_source, OXTStringRef& r_result);
void OXTFiltersEvalUniEncodeFromNative(OXTExecContext& ctxt, OXTStringRef p_input, OXTDataRef &r_output);
void OXTFiltersEvalUniDecodeToNative(OXTExecContext& ctxt, OXTDataRef p_input, OXTStringRef &r_output);
void OXTFiltersEvalUniEncodeFromEncoding(OXTExecContext& ctxt, OXTDataRef p_src, OXTNameRef p_lang, OXTDataRef& r_dest);
void OXTFiltersEvalUniDecodeToEncoding(OXTExecContext& ctxt, OXTDataRef p_src, OXTNameRef p_lang, OXTDataRef& r_dest);
void OXTFiltersEvalMessageDigest(OXTExecContext& ctxt, OXTDataRef p_data, OXTNameRef p_digest_name, OXTDataRef &r_digest);
void OXTFiltersEvalMD5Digest(OXTExecContext& ctxt, OXTDataRef p_src, OXTDataRef& r_digest);
void OXTFiltersEvalSHA1Digest(OXTExecContext& ctxt, OXTDataRef p_src, OXTDataRef& r_digest);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_FILTERS__
