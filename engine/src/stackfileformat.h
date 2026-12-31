/* Copyright (C) 2016 LiveCode Ltd.
 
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

#ifndef __OXT_STACKFILEFORMAT_H__
#define __OXT_STACKFILEFORMAT_H__

#define kOXTStackFileFormatVersion_1_0 (1000)
#define kOXTStackFileFormatVersion_1_3 (1300)
#define kOXTStackFileFormatVersion_1_4 (1400)
#define kOXTStackFileFormatVersion_2_0 (2000)
#define kOXTStackFileFormatVersion_2_3 (2300)
#define kOXTStackFileFormatVersion_2_4 (2400)
#define kOXTStackFileFormatVersion_2_7 (2700)
#define kOXTStackFileFormatVersion_5_5 (5500)
#define kOXTStackFileFormatVersion_7_0 (7000)
#define kOXTStackFileFormatVersion_8_0 (8000)
#define kOXTStackFileFormatVersion_8_1 (8100)

#define kOXTStackFileFormatMinimumExportVersion kOXTStackFileFormatVersion_2_4
#define kOXTStackFileFormatCurrentVersion kOXTStackFileFormatVersion_8_1


#define kOXTStackFileVersionStringPrefix "REVO"
#define kOXTStackFileVersionStringPrefixLength 4

#define kOXTStackFileVersionString_2_7 "REVO2700"
#define kOXTStackFileVersionString_5_5 "REVO5500"
#define kOXTStackFileVersionString_7_0 "REVO7000"
#define kOXTStackFileVersionString_8_0 "REVO8000"
#define kOXTStackFileVersionString_8_1 "REVO8100"
#define kOXTStackFileVersionStringLength 8

#define kOXTStackFileMetaCardVersionString "#!/bin/sh\n# MetaCard 2.4 stack\n# The following is not ASCII text,\n# so now would be a good time to q out of more\f\nexec mc $0 \"$@\"\n"
#define kOXTStackFileMetaCardVersionStringLength 255
#define kOXTStackFileMetaCardSignature "# MetaCard "
#define kOXTStackFileMetaCardSignatureLength 11

// parse the version number following the version string prefix
extern bool OXTStackFileParseVersionNumber(const char *p_buffer, uint32_t &r_version);

// map the given version number to one of the supported output format versions
extern uint32_t OXTStackFileMapToSupportedVersion(uint32_t p_version);

// return the version header string to use for a given version
extern void OXTStackFileGetHeaderForVersion(uint32_t p_version, const char *&r_header, uint32_t &r_size);


#endif // __OXT_STACKFILEFORMAT_H__
