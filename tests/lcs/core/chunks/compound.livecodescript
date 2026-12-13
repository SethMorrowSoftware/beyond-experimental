script "CoreChunksCompound"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2016 LiveCode Ltd.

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

on TestBug17112
	local tLines
	put "a" & return & "b" into tLines
	TestAssert "char range of line end overrun", char 1 to 100 of line 1 of tLines is "a"
end TestBug17112

on TestBug17391
   local tVar
   put "a" & return & "b" into tVar
   TestAssert "char range of line start overrun", char 3 to -1 of line 1 of tVar is ""
end TestBug17391

on TestPutIntoItemOfLineAdd
	local tLines
	put "a" & return & "1" into tLines
	put "b" into item 2 of line 1 of tLines
	TestAssert "force item of line addition expression", tLines is ("a,b" & return & "1")
	
	put "a" & return & "1" into tLines
	put "b" into item 3 to 4 of line 1 of tLines
	TestAssert "force item of line addition range", tLines is ("a,,b" & return & "1")
	
	put "a" & return & "1" into tLines
	put "b" into the third item of line 1 of tLines
	TestAssert "force item of line addition ordinal", tLines is ("a,,b" & return & "1")
end TestPutIntoItemOfLineAdd

on TestPutIntoItemOfLineReplace
	local tLines
	put "a,b" & return & "1" into tLines
	put "c" into item 2 of line 1 of tLines
	TestAssert "item of line replacement expression", tLines is ("a,c" & return & "1")
	
	put "a,b,c,d" & return & "1" into tLines
	put "e" into item 3 to 4 of line 1 of tLines
	TestAssert "item of line replacement range", tLines is ("a,b,e" & return & "1")
	
	put "a,b,c" & return & "1" into tLines
	put "d" into the middle item of line 1 of tLines
	TestAssert "item of line replacement ordinal", tLines is ("a,d,c" & return & "1")
end TestPutIntoItemOfLineReplace

-- OXT-Beyond: byte N of a chunk of text is byte N of that chunk's own
-- text (neville, openxtalk.org p=27546; LiveCode bug 22651). A character
-- of more than one code unit, or one the native encoding does not have,
-- is fewer bytes than code units, and the outer chunk's code unit offsets
-- were used as byte offsets of the whole text: byte 1 of codepoint 2 of
-- char 2 below was "z", the text's last letter.
private function _UnicodeChunkText
   -- "a", the flag of Scotland (seven codepoints, one character), "e" and
   -- a combining acute accent (one character), "z"
   return "a" & numToCodepoint(0x1F3F4) & numToCodepoint(0xE0067) & \
         numToCodepoint(0xE0062) & numToCodepoint(0xE0073) & \
         numToCodepoint(0xE0063) & numToCodepoint(0xE0074) & \
         numToCodepoint(0xE007F) & "e" & numToCodepoint(0x301) & "z"
end _UnicodeChunkText

on TestBytesOfAChunkOfUnicodeText
   local tText, tChunk
   put _UnicodeChunkText() into tText
   TestAssert "byte of char after a flag", byte 1 of char 4 of tText is "z"
   TestAssert "byte range of char after a flag", byte 1 to -1 of char 4 of tText is "z"
   TestAssert "last byte of char after a flag", the last byte of char 4 of tText is "z"
   TestAssert "byte of the first char", byte 1 of char 1 of tText is "a"
   put codepoint 2 of char 2 of tText into tChunk
   TestAssert "byte of codepoint of char is the byte of the codepoint", \
         byte 1 of codepoint 2 of char 2 of tText is byte 1 of tChunk
   TestAssert "byte of codepoint of char is not the text's last letter", \
         byte 1 of codepoint 2 of char 2 of tText is not "z"
   put item 2 of ("x," & tText) into tChunk
   TestAssert "bytes of an item are the item's bytes", \
         byte 1 to -1 of item 2 of ("x," & tText) is byte 1 to -1 of tChunk
end TestBytesOfAChunkOfUnicodeText

on TestBytesOfAChunkOfNativeText
   local tText
   -- one byte to a character, as before
   put "ab cd" & numToChar(233) & " ef" into tText
   TestAssert "byte of word of native text", byte 2 of word 2 of tText is "d"
   TestAssert "byte range of word of native text", byte 2 to 3 of word 2 of tText is ("d" & numToChar(233))
   TestAssert "byte of the whole text", byte 6 of tText is numToChar(233)
   TestAssert "byte of line of native text", byte 1 of line 2 of ("q" & return & "rs") is "r"
end TestBytesOfAChunkOfNativeText
