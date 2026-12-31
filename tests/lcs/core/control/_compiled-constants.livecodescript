script "CoreControl_CompiledConstants"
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
The cases of compiled-constants.livecodescript. A constant whose value is
an expression (tests/lcs/core/constants/expressions.livecodescript) or
multi-line text (tests/lcs/core/strings/multiline-text.livecodescript)
is a literal where a script names it, and its value can be a number,
text, true or false, or an array, where an old constant's was text. The
compiled tier takes a number or non-empty text as an operand, true or
false only where a condition is wanted, and leaves an expression with
any other literal to the tree (OXTExpressionCompiler::literal in
engine/src/operator.cpp). Each function c1 to c19 names constants of
every kind in one shape of expression; runConstants runs every shape
over every pair of 22 values, then sets scripts whose constants cannot
be worked out, and constants worked out while the caller's local
properties are not their defaults. constantCases() gives the lines;
started as a stack of its own, it writes them to the standard output.
The lines must be the same with the compiled tier on (OXT_COMPILE=1),
with it off, and with the fast paths off (OXT_FAST_PATHS=0).
*/

constant kSum = 1 + 2 * 3
constant kTen = "1" & "0"
constant kOctal = "0" & "10"
constant kHalf = 1 / 2
constant kQuarter = 1 / 4
constant kThird = 1 / 3
constant kBig = 2 ^ 53 + 1
constant kTrue = 1 < 2
constant kFalse = 2 < 1
constant kList = [1, 2, 3]
constant kKeyed = {"a": 1}
constant kText = "a" & return & "b"
constant kSpaced = " " & 3 & " "
constant kEmpty = "" & ""
constant kNegative = -(kSum)
constant kExponent = "1" & "e" & "2"
constant kHex = "0x" & "1F"
constant kMulti = """
   12
   """
constant kOld = 42
constant kOldText = "7"
constant kOldWord = return
constant kForced = (kSum)

local sOut

on startup
   write constantCases() to stdout
   quit 0
end startup

function constantCases
   put empty into sOut
   runConstants
   return sOut
end constantCases

on sayLine pLine
   put pLine & return after sOut
end sayLine

-- An error as a catch gets it, each line's code and place (its line
-- and column), without the rest of the line, which can name the stack's
-- file
function errorOf pErr
   local tLine, tOut
   repeat for each line tLine in pErr
      put "|" & item 1 to 3 of tLine after tOut
   end repeat
   return "ERR " & char 2 to -1 of tOut
end errorOf

-- A result as text, and, for a number, with every digit it has where
-- the numberFormat leaves some out, so that a result one bit off shows
function shown pValue
   local tText, tExact
   if pValue is an array then
      combine pValue using "," and ":"
      return "ARRAY " & pValue
   end if
   -- (joined with empty, a number becomes its text; and the comparison
   -- has a letter before both sides, so that it is made as text)
   put pValue & empty into tText
   replace return with "\n" in tText
   if pValue is a number then
      put format("%.17g", pValue) into tExact
      if ("s" & tExact) is not ("s" & tText) then
         return tText & "~" & tExact
      end if
   end if
   return tText
end shown

function c1 pA, pB
   return pA + kSum * pB
end c1

function c2 pA, pB
   return (pA - kHalf) / kQuarter + pB * kThird
end c2

function c3 pA, pB
   return pA * kTen + kOctal - pB
end c3

function c4 pA, pB
   return pA < kBig and kTrue or pB = kFalse
end c4

function c5 pA, pB
   return kFalse or pA = kSpaced and not (pB <> kSpaced)
end c5

function c6 pA, pB
   return pA + kEmpty - pB
end c6

function c7 pA, pB
   return pA + kList * pB
end c7

function c8 pA, pB
   return (kText = pA) or (pB <> kText) = kTrue
end c8

function c9 pA, pB
   return pA div kNegative + kExponent mod pB
end c9

function c10 pA, pB
   return pA * kHex - kMulti / pB
end c10

function c11 pA, pB
   return kOld + kOldText * pA - pB
end c11

function c12 pA, pB
   return pA + kOldWord * pB
end c12

function c13 pA, pB
   return not kTrue or pA > kThird and pB < kForced
end c13

function c14 pA, pB
   return kKeyed + pA - pB
end c14

-- A handler's constants, of the script's
function c15 pA, pB
   constant kHere = kSum * 2, kThere = kHalf - 1
   return pA * kHere + kThere - pB
end c15

-- Constants in conditions, and in loops that run them many times
function c16 pA, pB
   local tI, tN
   put 0 into tN
   if pA > kSum and kTrue then
      put "over" into tN
   else if pA = kSum or pB = kSum then
      put "at" into tN
   else
      put 0 into tI
      repeat while tI < kSum and tN < kTen
         add 1 to tI
         add kHalf to tN
      end repeat
      repeat until tI <= kHalf or kFalse
         subtract kSum - 6 from tI
      end repeat
   end if
   return tN & "," & tI
end c16

-- do and value, with a constant of their own, and the script's
function c17 pA, pB
   local tR
   do "constant kDone = 2 * 3" & return & "put kDone * pA - pB into tR"
   return tR & "," & value("pA * 2 + pB")
end c17

-- The local properties that change what an expression gives, with
-- constants of every kind in it
function c18 pA, pB
   local tR
   set the convertOctals to true
   put pA + kOctal into tR
   set the convertOctals to false
   put "," & (pA + kOctal) after tR
   set the numberFormat to "0.00"
   put "," & (pA * kThird + pB) & "," & (kQuarter + 0) after tR
   set the numberFormat to "0.######"
   set the caseSensitive to true
   put "," & (pA = kText) & "," & (pB is kOldText) after tR
   return tR
end c18

-- Parameters where true or false is wanted, beside constants that are
function c19 pA, pB
   return (pA and kTrue) or (kFalse and not pB) or (not pA and pB = kSum)
end c19

-- The values each parameter takes in turn
private function constantValues
   local tValues, tArray
   put 7 * 1 into tValues[1]
   put "7" into tValues[2]
   put -2.5 * 1 into tValues[3]
   put "0" into tValues[4]
   put "1e2" into tValues[5]
   put "0x10" into tValues[6]
   put " 3 " into tValues[7]
   put "010" into tValues[8]
   put "abc" into tValues[9]
   put empty into tValues[10]
   put "true" into tValues[11]
   put 1e300 * 1 into tValues[12]
   put "9007199254740993" into tValues[13]
   put (1 < 2) into tValues[14]
   put (2 < 1) into tValues[15]
   put 1 into tArray[1]
   put tArray into tValues[16]
   put "a" & return & "b" into tValues[17]
   put "A" & return & "B" into tValues[18]
   put 2 ^ 31 into tValues[19]
   put 0.1 + 0.2 into tValues[20]
   put "5x" into tValues[21]
   put "False" into tValues[22]
   return tValues
end constantValues

function shapeOf pShape, pA, pB
   local tR
   try
      switch pShape
         case 1
            put c1(pA, pB) into tR
            break
         case 2
            put c2(pA, pB) into tR
            break
         case 3
            put c3(pA, pB) into tR
            break
         case 4
            put c4(pA, pB) into tR
            break
         case 5
            put c5(pA, pB) into tR
            break
         case 6
            put c6(pA, pB) into tR
            break
         case 7
            put c7(pA, pB) into tR
            break
         case 8
            put c8(pA, pB) into tR
            break
         case 9
            put c9(pA, pB) into tR
            break
         case 10
            put c10(pA, pB) into tR
            break
         case 11
            put c11(pA, pB) into tR
            break
         case 12
            put c12(pA, pB) into tR
            break
         case 13
            put c13(pA, pB) into tR
            break
         case 14
            put c14(pA, pB) into tR
            break
         case 15
            put c15(pA, pB) into tR
            break
         case 16
            put c16(pA, pB) into tR
            break
         case 17
            put c17(pA, pB) into tR
            break
         case 18
            put c18(pA, pB) into tR
            break
         case 19
            put c19(pA, pB) into tR
            break
      end switch
   catch tE
      set the numberFormat to "0.######"
      set the convertOctals to false
      set the caseSensitive to false
      return errorOf(tE)
   end try
   return shown(tR)
end shapeOf

on runConstants
   local tValues, tShape, tA, tB, tLine
   put constantValues() into tValues
   repeat with tShape = 1 to 19
      repeat with tA = 1 to 22
         put empty into tLine
         repeat with tB = 1 to 22
            put shapeOf(tShape, tValues[tA], tValues[tB]) & ";" after tLine
         end repeat
         sayLine tShape & ":" & tA && tLine
      end repeat
   end repeat
   -- The constants themselves, as text and as their kinds
   sayLine "kinds" && kindOf(kSum) && kindOf(kTen) && kindOf(kTrue) && \
         kindOf(kList) && kindOf(kMulti) && kindOf(kOld) && kindOf(kOldWord)
   badScripts
   scriptConstants
end runConstants

private function kindOf pValue
   if pValue is an array then
      return "array"
   end if
   if pValue is a number then
      return "number:" & pValue
   end if
   if pValue is true or pValue is false then
      return "truth:" & pValue
   end if
   replace return with "\n" in pValue
   return "text:" & pValue
end kindOf

-- Scripts whose constants cannot be worked out give the errors they gave
-- (590 and 591, and the old 56, 57 and 399)
on badScripts
   local tScript, tLine
   put "local sX" & return & "constant k = sX & 1" & return & \
         "constant k = the itemDelimiter & 1" & return & \
         "constant k = random(10) + 0" & return & \
         "constant k = k & 1" & return & \
         "constant k = 1 / 0" & return & \
         "constant k = " & quote & "x" & quote & " + 1" & return & \
         "constant k = (1 + 2" & return & \
         "constant k =" & return & \
         "constant k" & return & \
         "constant k = 100foo" into tScript
   repeat for each line tLine in tScript
      if tLine is "local sX" then
         next repeat
      end if
      if tLine begins with "constant k = sX" then
         put "local sX" & return before tLine
      end if
      sayLine "compile" && compileError(tLine)
   end repeat
end badScripts

private function compileError pScript
   local tButton, tError
   lock messages
   create button "OXTCompiledConstantProbe"
   put it into tButton
   set the script of tButton to pScript
   put line 1 of the result into tError
   delete tButton
   unlock messages
   if tError is empty then
      return "none"
   end if
   return tError
end compileError

-- Constants worked out as a script is set, with the caller's local
-- properties not their defaults, then named in expressions the tier
-- works on, many times
on scriptConstants
   local tButton, tLine, tI
   lock messages
   create button "OXTCompiledConstantScript"
   put it into tButton
   set the itemDelimiter to "|"
   set the numberFormat to "0.00"
   set the caseSensitive to true
   set the convertOctals to true
   set the script of tButton to \
         "constant kItem = item 2 of " & quote & "1|2,3" & quote & return & \
         "constant kQuarterText = 1 / 4 & " & quote & quote & return & \
         "constant kCase = " & quote & "ABC" & quote & " contains " & quote & "b" & quote & return & \
         "constant kOctalSum = " & quote & "010" & quote & " + 0" & return & \
         "function probe p" & return & \
         "if kCase then" & return & \
         "return kItem * p + kQuarterText - kOctalSum" & return & \
         "end if" & return & \
         "return p - kQuarterText" & return & \
         "end probe"
   set the itemDelimiter to comma
   set the caseSensitive to false
   set the convertOctals to false
   put "script" && line 1 of the result into tLine
   repeat with tI = 1 to 300
      dispatch function "probe" to tButton with tI
      if tI mod 50 is 0 then
         put "," & the result after tLine
      end if
   end repeat
   dispatch function "probe" to tButton with "010"
   put "," & the result after tLine
   set the convertOctals to true
   dispatch function "probe" to tButton with "010"
   put "," & the result after tLine
   set the convertOctals to false
   set the numberFormat to "0.######"
   dispatch function "probe" to tButton with 0.1
   put "," & the result after tLine
   delete tButton
   unlock messages
   sayLine tLine
end scriptConstants
