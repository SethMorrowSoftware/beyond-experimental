script "CoreChunksCharEmoji"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/*
The chars of text are Unicode's extended grapheme clusters: a ZWJ emoji
sequence (a family, a rainbow flag, a woman technologist) is one char,
and regional indicators pair into flags, two by two. LiveCode's rules made
a ZWJ sequence several chars and joined any run of flags into one char
(neville, openxtalk.org p=27557). The global legacyCharBreaks, false by
default, brings the old rules back. The rules themselves are tested in
C++ (libfoundation/test/test_graphemes.cpp); this is what a script sees.
*/

private function _Family
   return numToCodepoint(0x1F468) & numToCodepoint(0x200D) & \
         numToCodepoint(0x1F469) & numToCodepoint(0x200D) & numToCodepoint(0x1F467)
end _Family

private function _Flags
   -- the flags of the United Kingdom and of France
   return numToCodepoint(0x1F1EC) & numToCodepoint(0x1F1E7) & \
         numToCodepoint(0x1F1EB) & numToCodepoint(0x1F1F7)
end _Flags

private function _Scotland
   return numToCodepoint(0x1F3F4) & numToCodepoint(0xE0067) & \
         numToCodepoint(0xE0062) & numToCodepoint(0xE0073) & \
         numToCodepoint(0xE0063) & numToCodepoint(0xE0074) & numToCodepoint(0xE007F)
end _Scotland

on TestZwjSequenceIsOneChar
   set the legacyCharBreaks to false
   local tText
   put "a" & _Family() & "z" into tText
   TestAssert "a family is one char", the number of chars of _Family() is 1
   TestAssert "a, the family and z are three chars", the number of chars of tText is 3
   TestAssert "char 2 is the family", char 2 of tText is _Family()
   TestAssert "char 3 is z", char 3 of tText is "z"
   TestAssert "the offset of z", offset("z", tText) is 3
   TestAssert "the family is still five codepoints", \
         the number of codepoints of _Family() is 5

   local tCount
   repeat for each char tChar in tText
      add 1 to tCount
   end repeat
   TestAssert "repeat for each char sees three", tCount is 3

   local tRainbow
   put numToCodepoint(0x1F3F3) & numToCodepoint(0xFE0F) & \
         numToCodepoint(0x200D) & numToCodepoint(0x1F308) into tRainbow
   TestAssert "a rainbow flag is one char", the number of chars of tRainbow is 1
end TestZwjSequenceIsOneChar

on TestFlagsPairUp
   set the legacyCharBreaks to false
   TestAssert "two flags are two chars", the number of chars of _Flags() is 2
   TestAssert "char 2 is the second flag", \
         char 2 of _Flags() is (numToCodepoint(0x1F1EB) & numToCodepoint(0x1F1F7))
   TestAssert "three flags are three chars", \
         the number of chars of (_Flags() & char 1 of _Flags()) is 3
end TestFlagsPairUp

on TestCharsAsBefore
   set the legacyCharBreaks to false
   -- what the rules did not change
   TestAssert "the Scotland flag is one char", the number of chars of _Scotland() is 1
   TestAssert "a with the Scotland flag and z is three chars", \
         the number of chars of ("a" & _Scotland() & "z") is 3
   TestAssert "a letter and its accent are one char", \
         the number of chars of ("e" & numToCodepoint(0x301)) is 1
   TestAssert "a thumb and its skin tone are one char", \
         the number of chars of (numToCodepoint(0x1F44D) & numToCodepoint(0x1F3FD)) is 1
   TestAssert "plain text", the number of chars of "hello" is 5
end TestCharsAsBefore

on TestLegacyCharBreaks
   TestAssert "the legacyCharBreaks is false by default", \
         the legacyCharBreaks is false
   set the legacyCharBreaks to true
   TestAssert "it can be set to true", the legacyCharBreaks is true
   TestAssert "the old rules: a family is five chars", \
         the number of chars of _Family() is 5
   TestAssert "the old rules: two flags are one char", \
         the number of chars of _Flags() is 1
   TestAssert "the old rules: the Scotland flag is one char", \
         the number of chars of _Scotland() is 1
   set the legacyCharBreaks to "false"
   TestAssert "it takes a string false", the legacyCharBreaks is false
   TestAssert "and the current rules are back", \
         the number of chars of _Family() is 1

   local tError
   try
      set the legacyCharBreaks to "sometimes"
   catch tError
   end try
   TestAssert "a value that is not a boolean is refused", tError is not empty
   TestAssert "and the property is as it was", the legacyCharBreaks is false
end TestLegacyCharBreaks

-- The name is no keyword: a custom property, a variable and a handler of
-- that name are as they were
on TestLegacyCharBreaksNameAsBefore
   local tButton
   create button "OXTLegacyCharBreaksProbe"
   put it into tButton
   set the legacyCharBreaks of tButton to "mine"
   TestAssert "the legacyCharBreaks of an object is its custom property", \
         the legacyCharBreaks of tButton is "mine"
   TestAssert "and the global one is apart from it", \
         the legacyCharBreaks is false
   delete tButton

   local legacyCharBreaks
   put 41 into legacyCharBreaks
   add 1 to legacyCharBreaks
   TestAssert "a variable of that name is a variable", legacyCharBreaks is 42
   TestAssert "a handler of that name is a handler", \
         _CallLegacyCharBreaks() is "called"
end TestLegacyCharBreaksNameAsBefore

private function _CallLegacyCharBreaks
   return legacyCharBreaks("called")
end _CallLegacyCharBreaks

private function legacyCharBreaks pValue
   return pValue
end legacyCharBreaks
