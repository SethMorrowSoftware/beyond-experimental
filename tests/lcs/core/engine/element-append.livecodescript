script "CoreEngineElementAppend"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/*
"put x after tArray[k]" and "put x before tArray[k]" now add to the
element's string or data where it is, instead of copying all of it first
(OXTVariable::modify_string and modify_data): a buffer built in an element
from many pieces took the square of its length. These tests hold every
kind of element to what it gave before: text and data, before and after,
nested keys, an element that is not there yet, a number, an array, a
variable that is not an array, and every way the same value can be held
somewhere else (a copy of the array, of the element, of a nested array, a
parameter by value or by reference, a global, a script local), which must
never see the change.
*/

global gElementAppendGlobal
local sElementAppendLocal

private command _AppendByReference @xArray, pKey, pText
   put pText after xArray[pKey]
end _AppendByReference

private function _AppendByValue pArray, pKey, pText
   put pText after pArray[pKey]
   return pArray[pKey]
end _AppendByValue

on TestTextAfterAndBefore
   local tArray
   put "b" into tArray["k"]
   put "c" after tArray["k"]
   put "a" before tArray["k"]
   TestAssert "after and before an element", tArray["k"] is "abc"
   put "z" after tArray["new"]
   TestAssert "after an element that was not there", tArray["new"] is "z"
   put "y" before tArray["new2"]
   TestAssert "before an element that was not there", tArray["new2"] is "y"
   TestAssert "the keys", the number of elements of tArray is 3
   put "2" after tArray[1]["x"][3]
   put "1" before tArray[1]["x"][3]
   TestAssert "after and before a nested element", tArray[1]["x"][3] is "12"
   put empty into tArray["e"]
   put "q" after tArray["e"]
   TestAssert "after an empty element", tArray["e"] is "q"
   put "w" after tArray["e"]["deeper"]
   TestAssert "after a key below text makes an array", \
         tArray["e"]["deeper"] is "w" and tArray["e"] is an array
end TestTextAfterAndBefore

on TestNotText
   local tArray, tVar
   put 5 into tArray[1]
   put 3 after tArray[1]
   TestAssert "after a number", tArray[1] is "53"
   add 1 to tArray[1]
   TestAssert "the result is a number", tArray[1] is 54
   put 0.5 into tArray[2]
   put "x" before tArray[2]
   TestAssert "before a number", tArray[2] is "x0.5"
   put true into tArray[3]
   put "!" after tArray[3]
   TestAssert "after a boolean", tArray[3] is "true!"
   put "v" into tArray[4]["inner"]
   put "x" after tArray[4]
   TestAssert "after an element that holds an array", tArray[4] is "x"
   put "abc" into tVar
   put "x" after tVar[1]
   TestAssert "after an element of a variable that is not an array", \
         tVar is an array and tVar[1] is "x" and the number of elements of tVar is 1
end TestNotText

on TestUnicode
   local tArray, tLocal
   put "a" into tArray[1]
   put numToCodepoint(9786) after tArray[1]
   put numToCodepoint(233) before tArray[1]
   TestAssert "characters that are not native", \
         codepointToNum(codepoint 1 of tArray[1]) is 233 and \
         codepoint 2 of tArray[1] is "a" and \
         codepointToNum(codepoint 3 of tArray[1]) is 9786 and \
         the number of codepoints of tArray[1] is 3
   -- Outside the basic plane: what the same puts give in a variable
   put numToCodepoint(128512) into tArray[2]
   put "b" after tArray[2]
   put numToCodepoint(128512) into tLocal
   put "b" after tLocal
   TestAssert "after a character outside the basic plane, as in a variable", \
         textEncode(tArray[2], "UTF-8") is textEncode(tLocal, "UTF-8") and \
         the number of codepoints of tArray[2] is the number of codepoints of tLocal
end TestUnicode

on TestData
   local tArray, tLocal
   put base64Decode("AAEC") into tArray[1]
   put base64Decode("AwQ=") after tArray[1]
   TestAssert "data after data", base64Encode(tArray[1]) is "AAECAwQ="
   put base64Decode("/w==") before tArray[1]
   TestAssert "data before data", base64Encode(tArray[1]) is "/wABAgME"
   TestAssert "the number of bytes", the number of bytes of tArray[1] is 6
   repeat with i = 0 to 255
      put numToByte(i) after tArray[2]
      put numToByte(i) after tLocal
   end repeat
   TestAssert "every byte, as in a variable", tArray[2] is tLocal and \
         the number of bytes of tArray[2] is 256 and \
         byteToNum(byte 1 of tArray[2]) is 0 and byteToNum(byte 256 of tArray[2]) is 255
   put "x" after tArray[1]
   TestAssert "text after data", the number of chars of tArray[1] is 7 and \
         char 7 of tArray[1] is "x" and char 2 of tArray[1] is numToChar(0)
end TestData

on TestCopiesNeverChange
   local tArray, tCopy, tElement, tNested, tSame
   put "one" into tArray[1]
   put "two" into tArray["n"]["k"]
   put tArray into tCopy
   put tArray[1] into tElement
   put tArray["n"] into tNested
   put "!" after tArray[1]
   put "?" before tArray["n"]["k"]
   TestAssert "the array changed", tArray[1] is "one!" and tArray["n"]["k"] is "?two"
   TestAssert "a copy of the array did not", tCopy[1] is "one" and tCopy["n"]["k"] is "two"
   TestAssert "a copy of the element did not", tElement is "one"
   TestAssert "a copy of a nested array did not", tNested["k"] is "two"
   put "!" after tCopy[1]
   TestAssert "a copy changed after", tCopy[1] is "one!" and tArray[1] is "one!" and tElement is "one"
   put tArray[1] after tArray[1]
   TestAssert "an element after itself", tArray[1] is "one!one!"
   put tArray[1] into tSame
   put tSame before tArray[1]
   TestAssert "an element before its own copy", tArray[1] is "one!one!one!one!" and tSame is "one!one!"
   put base64Decode("AAE=") into tArray["d"]
   put tArray["d"] into tElement
   put base64Decode("Ag==") after tArray["d"]
   TestAssert "a copy of data did not change", \
         base64Encode(tElement) is "AAE=" and base64Encode(tArray["d"]) is "AAEC"
end TestCopiesNeverChange

on TestParametersGlobalsAndLocals
   local tArray, tResult
   put "a" into tArray["k"]
   _AppendByReference tArray, "k", "b"
   TestAssert "a parameter by reference", tArray["k"] is "ab"
   put _AppendByValue(tArray, "k", "c") into tResult
   TestAssert "a parameter by value changed its own", tResult is "abc"
   TestAssert "but not the caller's", tArray["k"] is "ab"
   put empty into gElementAppendGlobal
   put "g" into gElementAppendGlobal["k"]
   put "h" after gElementAppendGlobal["k"]
   TestAssert "a global", gElementAppendGlobal["k"] is "gh"
   put empty into sElementAppendLocal
   put "s" into sElementAppendLocal["k"]["j"]
   put "t" after sElementAppendLocal["k"]["j"]
   TestAssert "a script local", sElementAppendLocal["k"]["j"] is "st"
   put empty into gElementAppendGlobal
   put empty into sElementAppendLocal
end TestParametersGlobalsAndLocals

on TestCaseOfKeys
   local tArray
   put "a" into tArray["Key"]
   put "b" after tArray["KEY"]
   TestAssert "keys ignore case by default", tArray["key"] is "ab" and \
         the number of elements of tArray is 1
   set the caseSensitive to true
   put "c" after tArray["KEY"]
   set the caseSensitive to false
   TestAssert "a key that differs in case, with caseSensitive", \
         the number of elements of tArray is 2
end TestCaseOfKeys

on TestBuildingALongElement
   local tPiece, tLocal, tArray, tStart, tTook, tTookLocal
   repeat 512 times
      put "abcdefghijklmnopqrstuvwxyz012345abcdefghijklmnopqrstuvwxyz012345" after tPiece
   end repeat
   -- 32 KB pieces, 1,024 of them: 32 MB in an element. Each one copied the
   -- whole element before (16 GB in all, seconds); now it grows in place,
   -- as a variable does. So it is timed against the same pieces put after a
   -- variable: how fast a variable grows depends on the machine and its
   -- memory allocator (on an Android emulator it took over 3 seconds), but
   -- an element now takes about what a variable takes, where before it
   -- took a hundred times as long.
   put the milliseconds into tStart
   repeat 1024 times
      put tPiece after tLocal
   end repeat
   put the milliseconds - tStart into tTookLocal
   put the milliseconds into tStart
   repeat 1024 times
      put tPiece after tArray["buffer"]
   end repeat
   put the milliseconds - tStart into tTook
   TestAssert "the element is what a variable is", \
         the number of chars of tArray["buffer"] is 32 * 1024 * 1024 and \
         tArray["buffer"] is tLocal
   TestDiagnostic "A buffer of 1,024 pieces took" && tTook && "ms in an element and" && tTookLocal && "ms in a variable"
   TestAssert "a buffer of 1,024 pieces grows in an element about as fast as in a variable", \
         tTook < 3 * tTookLocal + 1000
end TestBuildingALongElement
