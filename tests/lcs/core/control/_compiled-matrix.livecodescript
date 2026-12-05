script "CoreControl_CompiledMatrix"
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
The cases of compiled-matrix.livecodescript. Each function m1 to m24 is
one shape of expression that the fast paths and the compiled tier work
on: every arithmetic operator, comparison, and, or and not, unary minus
and groupings, over parameters, locals, literals and constants, and
around them conditions, repeat loops, handler calls, a parameter passed
by reference, "it", do and value. runMatrix runs every shape over every
pair of 26 values (numbers, text that reads as a number in several ways,
text that does not, empty, true and false, very large and very small
numbers, negative zero, an array) with five third values, so that one
expression meets every kind of value in turn and the tier's programs give
runs up, and are left to the tree, as they would in a real script. Then
come longer runs that take programs past their 255 misses, the
numberFormat at the caller, and recursion. matrixCases() gives the
lines; started as a stack of its own, it writes them to the standard
output. The lines must be the same with the compiled tier on
(OXT_COMPILE=1), with it off, and with the fast paths off
(OXT_FAST_PATHS=0), which is the engine as it was before them.
*/

local sOut

on startup
   write matrixCases() to stdout
   quit 0
end startup

function matrixCases
   put empty into sOut
   runMatrix
   return sOut
end matrixCases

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
   if pValue is a number then
      put format("%.17g", pValue) into tExact
      if ("s" & tExact) is not ("s" & tText) then
         return tText & "~" & tExact
      end if
   end if
   return tText
end shown

---------- The shapes

function m1 pA, pB, pC
   return pA + pB * pC
end m1

function m2 pA, pB, pC
   return (pA - pB) / pC
end m2

function m3 pA, pB, pC
   return pA div pC + pB mod pC
end m3

function m4 pA, pB, pC
   return pA wrap pC - -pB
end m4

function m5 pA, pB, pC
   return pA < pB and pB <= pC
end m5

function m6 pA, pB, pC
   return pA = pB or not (pB <> pC)
end m6

function m7 pA, pB, pC
   return (pA > pB) = (pB >= pC)
end m7

function m8 pA, pB, pC
   return pA * 2 + 0.5 < pB - pC / 4
end m8

function m9 pA, pB, pC
   local tX, tY
   put pA into tX
   put pB * 3 into tY
   return (tX + tY) * (tX - pC)
end m9

function m10 pA, pB, pC
   return not pA or pB and not pC
end m10

function m11 pA, pB, pC
   return "10" + pA * "0.5" - "1e1" / pB + pC
end m11

-- One value on both sides of a comparison
function m12 pA, pB, pC
   return (pA = pA) & "," & (pB < pB) & "," & (pC >= pC)
end m12

constant kSeven = 7
constant kHalfText = "0.5"
constant kNegFive = -5

function m13 pA, pB, pC
   return pA * kSeven + kNegFive < pB / kHalfText or pC = kSeven
end m13

-- More instructions than one program holds (48): the tier compiles the
-- largest parts that fit, and the tree the rest
function m14 pA, pB, pC
   return pA + pB - pC + pA * pB - pC / 2 + pA - pB + pC * pA - pB + pC + pA * 2 - pB + pC - pA + pB * pC - pA + pB - pC + 1 - pA + pB * 3 - pC + pA - pB
end m14

-- Deeper than a program's stack (16)
function m15 pA, pB, pC
   return pA - (pB - (pC - (pA - (pB - (pC - (pA - (pB - (pC - (pA - (pB - (pC - (pA - (pB - (pC - (pA - (pB - pC))))))))))))))))
end m15

-- Conditions of if, repeat while and repeat until
function m16 pA, pB, pC
   local tCount
   put 0 into tCount
   if pA > pB then
      add 1 to tCount
   end if
   repeat while tCount < 3 and pC <> 0
      add 1 to tCount
   end repeat
   repeat until tCount >= 5 or pA = pB
      add 1 to tCount
   end repeat
   return tCount
end m16

-- Numbers into and out of handler calls
function m17 pA, pB, pC
   return mHalf(pA) + mHalf(pB) * pC
end m17

function mHalf pX
   return pX / 2
end mHalf

-- Text read as a number with the convertOctals this handler sets
function m18 pA, pB, pC
   set the convertOctals to true
   return pA + pB - pC
end m18

-- Text that is no number compared as text, with the caseSensitive set
function m19 pA, pB, pC
   set the caseSensitive to true
   return (pA = pB) & "," & (pA < pB) & "," & (pC <> pA)
end m19

-- A number made text in the handler, with its numberFormat
function m20 pA, pB, pC
   set the numberFormat to "0.000"
   return (pA + pB) / pC & ""
end m20

-- A parameter passed by reference
function m21 pA, pB, pC
   return mByRef(pA, pB) - pC
end m21

function mByRef @xA, pB
   return xA * pB + xA
end mByRef

-- "it" as a local, and as a parameter
function m22 pA, pB, pC
   get pA * 2
   return it + pB - itTwice(pC)
end m22

function itTwice it
   return it + it
end itTwice

-- Expressions read while the handler runs
function m23 pA, pB, pC
   local tR
   do "put pA * pB - pC into tR"
   return tR & "," & value("pA < pB or pC = 1")
end m23

-- A repeat with's counter in arithmetic
function m24 pA, pB, pC
   local tSum, i
   put 0 into tSum
   repeat with i = 1 to 3
      add pA * i - pB to tSum
   end repeat
   return tSum / pC
end m24

function mFib pN
   if pN < 2 then
      return pN
   end if
   return mFib(pN - 1) + mFib(pN - 2)
end mFib

---------- The values, and the runs

private function matrixValues
   local tV, tArray
   put 7 * 1 into tV[1]
   put "7" into tV[2]
   put -2.5 * 1 into tV[3]
   put "-2.5" into tV[4]
   put 0 * 1 into tV[5]
   put "0" into tV[6]
   put "1e2" into tV[7]
   put "0x10" into tV[8]
   put " 3 " into tV[9]
   put "010" into tV[10]
   put "abc" into tV[11]
   put empty into tV[12]
   put "true" into tV[13]
   put "FALSE" into tV[14]
   put 1e300 * 1 into tV[15]
   put 1e-300 * 1 into tV[16]
   put 0 * -1 into tV[17]
   put "9007199254740993" into tV[18]
   put "5." into tV[19]
   put ".5" into tV[20]
   put "1,000" into tV[21]
   put "NaN" into tV[22]
   put 2 ^ 31 into tV[23]
   put 1 into tArray[1]
   put tArray into tV[24]
   put (1 < 2) into tV[25]
   put (2 < 1) into tV[26]
   return tV
end matrixValues

function shapeOf pShape, pA, pB, pC
   local tR
   try
      switch pShape
         case 1
            put m1(pA, pB, pC) into tR
            break
         case 2
            put m2(pA, pB, pC) into tR
            break
         case 3
            put m3(pA, pB, pC) into tR
            break
         case 4
            put m4(pA, pB, pC) into tR
            break
         case 5
            put m5(pA, pB, pC) into tR
            break
         case 6
            put m6(pA, pB, pC) into tR
            break
         case 7
            put m7(pA, pB, pC) into tR
            break
         case 8
            put m8(pA, pB, pC) into tR
            break
         case 9
            put m9(pA, pB, pC) into tR
            break
         case 10
            put m10(pA, pB, pC) into tR
            break
         case 11
            put m11(pA, pB, pC) into tR
            break
         case 12
            put m12(pA, pB, pC) into tR
            break
         case 13
            put m13(pA, pB, pC) into tR
            break
         case 14
            put m14(pA, pB, pC) into tR
            break
         case 15
            put m15(pA, pB, pC) into tR
            break
         case 16
            put m16(pA, pB, pC) into tR
            break
         case 17
            put m17(pA, pB, pC) into tR
            break
         case 18
            put m18(pA, pB, pC) into tR
            break
         case 19
            put m19(pA, pB, pC) into tR
            break
         case 20
            put m20(pA, pB, pC) into tR
            break
         case 21
            put m21(pA, pB, pC) into tR
            break
         case 22
            put m22(pA, pB, pC) into tR
            break
         case 23
            put m23(pA, pB, pC) into tR
            break
         case 24
            put m24(pA, pB, pC) into tR
            break
      end switch
   catch tE
      return errorOf(tE)
   end try
   return shown(tR)
end shapeOf

on runMatrix
   local tV, tShape, tA, tB, tC, tLine
   put matrixValues() into tV
   repeat with tShape = 1 to 24
      repeat with tA = 1 to 26
         repeat with tB = 1 to 26
            put empty into tLine
            repeat for each item tC in "1,4,11,12,16"
               put shapeOf(tShape, tV[tA], tV[tB], tV[tC]) & ";" after tLine
            end repeat
            sayLine tShape & ":" & tA & "," & tB && tLine
         end repeat
      end repeat
   end repeat
   missRuns
   callerFormat
   sayLine "fib" && mFib(18)
end runMatrix

-- More than 255 runs in a row that a program gives up, then numbers: the
-- operators are left to their trees for good, and must still be right
on missRuns
   local i, tTotal, tR
   repeat with i = 1 to 300
      try
         put m1("abc", i, 2) into tR
      catch tE
      end try
      try
         put m5("x" & i, i, 2) into tR
      catch tE
      end try
   end repeat
   put 0 into tTotal
   repeat with i = 1 to 300
      add m1(i, 2, 3) to tTotal
      if m5(i, i + 1, i + 2) then
         add 1 to tTotal
      end if
   end repeat
   sayLine "miss" && shown(tTotal)
   -- and runs that give up in turns with runs that do not
   put 0 into tTotal
   repeat with i = 1 to 600
      try
         if i mod 2 is 0 then
            add m9(i, 1, 2) to tTotal
         else
            add m9("y", 1, 2) to tTotal
         end if
      catch tE
         add 1 to tTotal
      end try
   end repeat
   sayLine "turns" && shown(tTotal)
end missRuns

-- Numbers returned to a caller whose numberFormat is not the default
on callerFormat
   set the numberFormat to "0.00"
   sayLine "caller" && m1(1, 2, 3) && m2(7, 2, 3) && mHalf(5) && m17(1, 2, 3)
   set the numberFormat to "0.####################"
   sayLine "caller" && m2(1, 0.1, 3) && (0.1 + 0.2) && m11(1, 3, 0.1)
   set the numberFormat to "0.######"
end callerFormat
