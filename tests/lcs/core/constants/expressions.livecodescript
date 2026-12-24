script "CoreConstantExpressions"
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

-- Constant expressions (the idea from bwmilby on the OpenXTalk forum,
-- 2026-11-27): a constant's value may be an expression, worked out once,
-- when the script compiles, from literals, other constants, the operators
-- and the functions that read nothing but their parameters. A value of
-- one token, or a sign and a number, is read as every engine read it, so
-- "constant k = return" is still the text "return": only a value of more
-- tokens, an error before, is read as an expression. The tests at the end
-- hold the old meanings.

constant kMsg = "a" & return & "b"
constant kSum = 1 + 2 * 3
constant kTwice = kSum * 2
constant kList = [1, "two", kSum]
constant kKeyed = {"a": 1, "b": kMsg}
constant kItem = item 2 of "x,y,z"
constant kFormat = format("%05.1f", 3.14159)
constant kA = 1 + 1, kB = max(3, 4, 2), kC = "c"
constant kLong = "one" & return & \
      "two"
constant kChar = numToChar(65) & numToChar(66)
constant kUpper = toUpper("abc")
constant kLength = length("hello")
constant kTrue = 1 < 2
constant kSpaced = "a" && "b"
constant kTabbed = "name" & tab & "value"
constant kNested = kMsg & return & kTabbed
constant kRounded = round(2.567, 2)
constant kReplaced = replaceText("a-b-c", "-", "+")
constant kOffset = offset("c", "abcd")

-- The old meanings, which these must keep
constant kOldWord = return
constant kOldName = kSum
constant kOldNumber = 42
constant kOldNegative = -5
constant kOldPositive = +5
constant kOldString = "plain"
constant kOldPi = pi

-- An expression where one is wanted: in parentheses
constant kForcedReturn = (return)
constant kForcedName = (kSum)
constant kNegativePi = -pi

on TestText
   TestAssert "text joined with return", kMsg is "a" & return & "b"
   TestAssert "two lines", the number of lines of kMsg is 2
   TestAssert "a continued line", kLong is "one" & return & "two"
   TestAssert "with tab", kTabbed is "name" & tab & "value"
   TestAssert "of other constants", kNested is "a" & return & "b" & return & "name" & tab & "value"
   TestAssert "&&", kSpaced is "a b"
end TestText

on TestNumbers
   TestAssert "arithmetic", kSum is 7
   TestAssert "of a script constant", kTwice is 14
   TestAssert "a number to add to", kSum + 1 is 8
   TestAssert "minus pi", kNegativePi is -pi
   TestAssert "a comparison", kTrue is true
end TestNumbers

on TestArrays
   local tList, tKeyed
   TestAssert "a sequence", kList is an array
   TestAssert "its number of elements", the number of elements of kList is 3
   -- An element is read from a variable that holds the array
   put kList into tList
   TestAssert "its third element", tList[3] is 7
   put kKeyed into tKeyed
   TestAssert "keys and values", tKeyed["b"] is kMsg
   put "changed" into tList[1]
   put kList into tList
   TestAssert "a copy changes, the constant does not", tList[1] is 1
end TestArrays

on TestFunctions
   TestAssert "format", kFormat is "003.1"
   TestAssert "max", kB is 4
   TestAssert "numToChar", kChar is "AB"
   TestAssert "toUpper", kUpper is "ABC"
   TestAssert "length", kLength is 5
   TestAssert "round", kRounded is 2.57
   TestAssert "replaceText", kReplaced is "a+b+c"
   TestAssert "offset", kOffset is 3
   TestAssert "a chunk of text", kItem is "y"
end TestFunctions

on TestSeveralOnALine
   TestAssert "the first", kA is 2
   TestAssert "the second", kB is 4
   TestAssert "the third", kC is "c"
end TestSeveralOnALine

on TestInAHandler
   constant kHere = kMsg & tab & "x", kThere = kSum - 1
   TestAssert "a handler's constant of a script's", kHere is "a" & return & "b" & tab & "x"
   TestAssert "a second on its line", kThere is 6
end TestInAHandler

on TestOldMeaningsKept
   TestAssert "one word is its text", kOldWord is "return"
   TestAssert "a constant's name is its text", kOldName is "kSum"
   TestAssert "a number", kOldNumber is 42
   TestAssert "a negative number", kOldNegative is -5
   TestAssert "a positive number", kOldPositive is 5
   TestAssert "a string", kOldString is "plain"
   TestAssert "pi as one word is its text", kOldPi is "pi"
   TestAssert "(return) is its value", kForcedReturn is return
   TestAssert "(kSum) is its value", kForcedName is 7
end TestOldMeaningsKept

on TestOldMeaningsInAHandler
   constant kWord = tab, kNumber = 3
   TestAssert "one word in a handler is its text", kWord is "tab"
   TestAssert "a number in a handler", kNumber is 3
end TestOldMeaningsInAHandler

-- Worked out with the local properties at their defaults, whatever they
-- are where the script compiles
on TestDefaultLocalProperties
   local tValue
   set the itemDelimiter to "|"
   put __Value("constant k = item 2 of " & quote & "a|b,c" & quote) into tValue
   TestAssert "the itemDelimiter is comma", tValue is "c"
   set the itemDelimiter to comma
   set the numberFormat to "0.00"
   put __Value("constant k = 1 / 4 & " & quote & quote) into tValue
   set the numberFormat to "0.######"
   TestAssert "the numberFormat is its default", tValue is "0.25"
   set the caseSensitive to true
   put __Value("constant k = " & quote & "ABC" & quote & " contains " & quote & "b" & quote) into tValue
   set the caseSensitive to false
   TestAssert "caseSensitive is false", tValue is true
end TestDefaultLocalProperties

on TestNotStatic
   -- 590: a constant's value must be worked out when the script compiles
   TestAssert "a variable", item 1 of __CompileError("local sX" & return & "constant k = sX & 1") is 590
   TestAssert "a property", item 1 of __CompileError("constant k = the itemDelimiter & 1") is 590
   TestAssert "the date", item 1 of __CompileError("constant k = the date & 1") is 590
   TestAssert "a handler", item 1 of __CompileError("constant k = probeHelper(1) & 1" & return & "function probeHelper p" & return & "return p" & return & "end probeHelper") is 590
   TestAssert "value", item 1 of __CompileError("constant k = value(" & quote & "1+1" & quote & ") + 0") is 590
   TestAssert "random", item 1 of __CompileError("constant k = random(10) + 0") is 590
   TestAssert "any item", item 1 of __CompileError("constant k = any item of " & quote & "a,b" & quote & " & 1") is 590
   TestAssert "merge", item 1 of __CompileError("constant k = merge(" & quote & "[[1]]" & quote & ") & 1") is 590
   TestAssert "a word that is no constant", item 1 of __CompileError("constant k = undeclaredWord & 1") is 590
   TestAssert "the constant itself", item 1 of __CompileError("constant k = k & 1") is 590
   TestAssert "on its line", item 2 of __CompileError("constant k1 = 1" & return & "constant k = the date & 1") is 2
end TestNotStatic

on TestNotStaticBoards
   -- 590: the clipboard and the drag board are read when the expression
   -- runs, and "is among the keys of" keeps them out of its operands
   local tBoard, tNot
   repeat for each item tBoard in "clipboardData,rawClipboardData,fullClipboardData,dragData,rawDragData,fullDragData"
      repeat for each word tNot in "is isNot"
         if tNot is "isNot" then
            put "is not" into tNot
         end if
         TestAssert tNot && "among the keys of the" && tBoard, \
               item 1 of __CompileError("constant k = " & quote & "text" & quote && tNot && "among the keys of the" && tBoard) is 590
      end repeat
   end repeat
   -- and the same words about an array that is written out stay a value
   TestAssert "among the keys of a literal array", \
         __CompileError("constant kHas = " & quote & "a" & quote & " is among the keys of {" & quote & "a" & quote & ": 1}") is empty
end TestNotStaticBoards

on TestBadValue
   -- 591: a constant's value that cannot be worked out
   TestAssert "a division by zero", item 1 of __CompileError("constant k = 1 / 0") is 591
   TestAssert "an operand that is no number", item 1 of __CompileError("constant k = " & quote & "x" & quote & " + 1") is 591
end TestBadValue

on TestUnreadableValueAsBefore
   -- 399: not a separator. A value that is no expression gives the error
   -- it gave before, at the same place
   local tError
   put __CompileError("constant k = (1 + 2") into tError
   TestAssert "an expression left open", item 1 of tError is 399
   TestAssert "where it was", item 3 of tError is 14
   TestAssert "a number with letters after it", item 1 of __CompileError("constant k = 100foo") is 399
end TestUnreadableValueAsBefore

on TestOldErrorsKept
   -- 56: constant: error in value string, and 57: missing value string
   TestAssert "nothing after =", item 1 of __CompileError("constant k =") is 56
   TestAssert "no =", item 1 of __CompileError("constant k") is 57
   TestAssert "a sign alone", item 1 of __CompileError("constant k = -") is 56
end TestOldErrorsKept

on TestExplicitVariables
   local tValue, tError
   set the explicitVariables to true
   put __Value("constant k = " & quote & "a" & quote & " & return") into tValue
   put __CompileError("constant k = return") into tError
   set the explicitVariables to false
   TestAssert "an expression compiles", tValue is "a" & return
   TestAssert "one word is refused as before", item 1 of tError is 56
end TestExplicitVariables

on TestScriptLevelNameStillFree
   TestAssert "a local after a constant of its name compiles", \
         __CompileError("constant kZ = 1" & return & "local kZ") is empty
end TestScriptLevelNameStillFree

on TestDoAndValue
   local tValue
   do "constant kDone = 2 * 3" & return & "put kDone into tValue"
   TestAssert "do", tValue is 6
end TestDoAndValue

-- The error the script pScript gives as it compiles (the first line of
-- the result: the code, line and column), or empty
private function __CompileError pScript
   local tButton, tError
   lock messages
   create button "OXTConstantProbe"
   put it into tButton
   set the script of tButton to pScript
   put line 1 of the result into tError
   delete tButton
   unlock messages
   return tError
end __CompileError

-- The value of the constant k that the script pScript declares (it
-- declares no handler), or its compile error
private function __Value pScript
   local tButton, tValue
   lock messages
   create button "OXTConstantProbe"
   put it into tButton
   set the script of tButton to pScript & return & "function probeValue" & return & "return k" & return & "end probeValue"
   if the result is empty then
      dispatch function "probeValue" to tButton
      put the result into tValue
   else
      put "error:" && line 1 of the result into tValue
   end if
   delete tButton
   unlock messages
   return tValue
end __Value
