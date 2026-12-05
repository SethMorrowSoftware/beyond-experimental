script "CoreControl_CompiledExpressions"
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
The cases of compiled-expressions.livecodescript: arithmetic, comparisons,
and, or, not and conditions on a handler's locals, parameters, literals,
constants, script locals, globals and array elements, holding numbers,
text, empty, true and false, NANs and infinities, with every error they
can give. compiledCases() gives a line for each; started as a stack of its
own, it writes them to the standard output. The lines must be the same
with the compiled tier on (OXT_COMPILE=1) and off.
*/

global gNum
local sOut

on startup
   write compiledCases() to stdout
   quit 0
end startup

function compiledCases
   put empty into sOut
   runAll
   return sOut
end compiledCases



on sayLine pLine
   put pLine & return after sOut
end sayLine

-- the error, with its codes and places, as a catch gets it
function errorOf pErr
   replace return with "|" in pErr
   return "ERR " & pErr
end errorOf

on arith pA, pB
   local tR
   try
      put pA + pB into tR
      sayLine "plus" && tR
   catch tE
      sayLine "plus" && errorOf(tE)
   end try
   try
      put pA - pB into tR
      sayLine "minus" && tR
   catch tE
      sayLine "minus" && errorOf(tE)
   end try
   try
      put pA * pB into tR
      sayLine "times" && tR
   catch tE
      sayLine "times" && errorOf(tE)
   end try
   try
      put pA / pB into tR
      sayLine "over" && tR
   catch tE
      sayLine "over" && errorOf(tE)
   end try
   try
      put pA div pB into tR
      sayLine "div" && tR
   catch tE
      sayLine "div" && errorOf(tE)
   end try
   try
      put pA mod pB into tR
      sayLine "mod" && tR
   catch tE
      sayLine "mod" && errorOf(tE)
   end try
   try
      put pA wrap pB into tR
      sayLine "wrap" && tR
   catch tE
      sayLine "wrap" && errorOf(tE)
   end try
   try
      put -pA into tR
      sayLine "neg" && tR
   catch tE
      sayLine "neg" && errorOf(tE)
   end try
   try
      put (pA + 1) * (pB - 2) / 3 into tR
      sayLine "nested" && tR
   catch tE
      sayLine "nested" && errorOf(tE)
   end try
end arith

on compare pA, pB
   local tR
   try
      put (pA = pB) & "," & (pA <> pB) & "," & (pA < pB) & "," & (pA > pB) & "," & (pA <= pB) & "," & (pA >= pB) into tR
      sayLine "cmp" && tR
   catch tE
      sayLine "cmp" && errorOf(tE)
   end try
   try
      put (pA = pA) & "," & (pA < pA) & "," & (pA >= pA) into tR
      sayLine "self" && tR
   catch tE
      sayLine "self" && errorOf(tE)
   end try
   try
      put (pA + 0 = pB) & "," & (pA * 1 < pB * 1) into tR
      sayLine "cmpcalc" && tR
   catch tE
      sayLine "cmpcalc" && errorOf(tE)
   end try
end compare

on logic pA, pB
   local tR
   try
      put (pA > 1 and pB < 10) & "," & (pA > 1 or pB < 10) & "," & (not (pA > 1)) into tR
      sayLine "logic" && tR
   catch tE
      sayLine "logic" && errorOf(tE)
   end try
   try
      if pA > 1 and pB < 10 then
         sayLine "if-and yes"
      else
         sayLine "if-and no"
      end if
   catch tE
      sayLine "if-and" && errorOf(tE)
   end try
end logic

on truths pA, pB
   local tR
   try
      put (pA and pB) & "," & (pA or pB) & "," & (not pA) into tR
      sayLine "truth" && tR
   catch tE
      sayLine "truth" && errorOf(tE)
   end try
end truths

function byRef @pRef, pAdd
   return pRef + pAdd
end byRef

function fact pN
   if pN <= 1 then
      return 1
   end if
   return pN * fact(pN - 1)
end fact

function itParam it
   return it * 2 + 1
end itParam

constant kTen = 10
constant kNeg = -5
local sScriptLocal = 7

on runAll
   local tValues, tA, tB, tC, tD, tR, tArray, tCount, tI
   -- numbers held as numbers, as text, as text read once already
   put 7 into tA
   put 3 into tB
   arith tA, tB
   compare tA, tB
   logic tA, tB
   put "12" into tA
   put "4" into tB
   arith tA, tB
   compare tA, tB
   put 2.5 into tA
   put -0.5 into tB
   arith tA, tB
   compare tA, tB
   put "abc" into tA
   arith tA, 2
   compare tA, "abd"
   logic tA, 3
   put empty into tA
   arith tA, 2
   compare tA, 0
   compare tA, empty
   put 0 into tA
   arith 5, tA
   arith tA, tA
   compare tA, -0
   put 1e308 into tA
   arith tA, tA
   arith tA, 1e-308
   put 9007199254740993 into tA
   arith tA, 2
   arith -tA, 7
   put -7 into tA
   arith tA, 3
   arith tA, -3
   arith 7, -3
   put true into tA
   arith tA, 1
   compare tA, true
   truths true, false
   truths true, true
   truths false, false
   truths "true", false
   truths "TRUE", "false"
   truths 1, true
   put infinity into tA
   put pi into tB
   arith tA, tB
   arith tB, tB
   compare tA, tB
   put tA - tA into tC
   sayLine "nan" && tC
   arith tC, 1
   compare tC, tC
   compare tC, 1
   compare 0.1 + 0.2, 0.3
   compare 1/3, 0.333333333333333
   compare "1.0", 1
   compare "1e2", 100
   compare " 5", 5
   compare "0x10", 16
   compare "007", 7
   arith "0x10", 1
   arith " 5", 1

   -- an array
   put 1 into tArray[1]
   put 2 into tArray[2]
   try
      put tArray + 1 into tR
      sayLine "array plus" && tR[1] & "," & tR[2]
   catch tE
      sayLine "array plus" && errorOf(tE)
   end try
   try
      put tArray * tArray into tR
      sayLine "array times" && tR[1] & "," & tR[2]
   catch tE
      sayLine "array times" && errorOf(tE)
   end try
   try
      put tArray < 3 into tR
      sayLine "array cmp" && tR
   catch tE
      sayLine "array cmp" && errorOf(tE)
   end try
   arith tArray[1], tArray[2]
   compare tArray[1], tArray[2]

   -- constants, script locals, globals
   put 3 into tA
   sayLine "const" && (tA + kTen) & "," & (tA * kNeg) & "," & (kTen > tA) & "," & (kNeg < tA)
   sayLine "slocal" && (tA + sScriptLocal) & "," & (sScriptLocal > tA)
   put 11 into gNum
   sayLine "global" && (tA + gNum) & "," & (gNum mod tA)

   -- parameters
   put 5 into tA
   sayLine "byref" && byRef(tA, 2) & "," & tA
   put 1 into tArray["k"]
   sayLine "byref element" && byRef(tArray["k"], 3)
   sayLine "byref global" && byRef(gNum, 4)
   sayLine "fact" && fact(10) & "," & fact(20) & "," & fact(1)
   sayLine "it" && itParam(20)

   -- numberFormat
   set the numberFormat to "0.00"
   put 2 into tA
   put 3 into tB
   sayLine "nf" && (tA / tB) & "," & (tA + tB) & "," & (tA / tB = 0.67) & "," & (tA / tB > 0.66)
   put tA / tB into tC
   sayLine "nf put" && tC & "," & (tC * 3)
   set the numberFormat to "0.######"

   -- a value that changes kind between runs of one expression
   put empty into tR
   repeat with tI = 1 to 12
      switch tI mod 4
         case 0
            put tI into tA
            break
         case 1
            put "x" & tI into tA
            break
         case 2
            put empty into tA
            break
         case 3
            put (tI > 5) into tA
            break
      end switch
      try
         put (tA + 1) & ";" after tR
      catch tE
         put "E;" after tR
      end try
      try
         put (tA > 5) & ";" after tR
      catch tE
         put "E;" after tR
      end try
   end repeat
   sayLine "kinds" && tR

   -- more than 255 runs given up, then numbers
   put empty into tR
   put 0 into tCount
   repeat with tI = 1 to 600
      if tI <= 300 then
         put "n" & tI into tA
      else
         put tI into tA
      end if
      try
         put tA * 2 into tB
         add tB to tCount
      catch tE
         add 1 to tCount
      end try
      if tA > 550 then
         put tI & "," after tR
      end if
   end repeat
   sayLine "giveup" && tCount && tR

   -- convertOctals
   put "010" into tA
   set the convertOctals to true
   sayLine "octal" && (tA + 1) & "," & (tA > 9)
   set the convertOctals to false
   sayLine "octal off" && (tA + 1) & "," & (tA > 9)
   put "017" into tB
   sayLine "octal later" && (tB + 1)
   set the convertOctals to true
   sayLine "octal on later" && (tB + 1)
   set the convertOctals to false

   -- do, adding a local and using it
   put 4 into tA
   do "local tDone = 6" & return & "put tDone * tA + 1 into tD"
   sayLine "do" && tD
   do "put (tA > 3 and tA < 5) into tD"
   sayLine "do cmp" && tD

   -- a long expression, and a deep one
   put 1 into tA
   put tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA+tA into tR
   sayLine "long" && tR
   put (tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+(tA+tA)))))))))))))))))) into tR
   sayLine "deep" && tR

   -- short circuits
   put 0 into tA
   try
      if tA <> 0 and 10 / tA > 1 then
         sayLine "sc and yes"
      else
         sayLine "sc and no"
      end if
   catch tE
      sayLine "sc and" && errorOf(tE)
   end try
   try
      if tA = 0 or 10 / tA > 1 then
         sayLine "sc or yes"
      else
         sayLine "sc or no"
      end if
   catch tE
      sayLine "sc or" && errorOf(tE)
   end try
   try
      if tA = 0 and 10 / tA > 1 then
         sayLine "sc err yes"
      else
         sayLine "sc err no"
      end if
   catch tE
      sayLine "sc err" && errorOf(tE)
   end try

   -- errors in nested expressions and conditions
   put 1e300 into tA
   try
      put (tA * tA) + 1 into tR
   catch tE
      sayLine "nested err" && errorOf(tE)
   end try
   try
      if tA * tA > 1 then
         sayLine "if err yes"
      end if
   catch tE
      sayLine "if err" && errorOf(tE)
   end try
   try
      repeat while tA * tA > 1
         exit repeat
      end repeat
   catch tE
      sayLine "while err" && errorOf(tE)
   end try
   put 0 into tB
   try
      put 1 + (tA div tB) into tR
   catch tE
      sayLine "div err" && errorOf(tE)
   end try
   try
      put not (tA / tB > 1) into tR
   catch tE
      sayLine "not err" && errorOf(tE)
   end try

   -- literals that are empty text
   put 4 into tA
   try
      put tA + "" into tR
      sayLine "empty plus" && tR
   catch tE
      sayLine "empty plus" && errorOf(tE)
   end try
   sayLine "empty cmp" && (tA = "") & "," & (tA > empty) & "," & ("" < tA) & "," & (empty = empty)

   -- an environment variable, which is a global
   put "5" into $OXT_COMPILED_TEST
   sayLine "env" && ($OXT_COMPILED_TEST + 1) & "," & ($OXT_COMPILED_TEST > 4)

   -- conditions that are true or false already, and text that says so
   put empty into tR
   repeat for each item tB in "true,TRUE,True, true,false,FALSE,1,0,yes,,abc"
      if tB then
         put "y" after tR
      else
         put "n" after tR
      end if
      if not tB then
         put "!" after tR
      end if
   end repeat
   put (1 < 2) into tA
   put (2 < 1) into tB
   if tA then put "A" after tR
   if tB then put "B" after tR
   if tA and not tB then put "C" after tR
   if tA or tB then put "D" after tR
   repeat while tB
      put "W" after tR
      exit repeat
   end repeat
   repeat until tA
      put "U" after tR
      exit repeat
   end repeat
   put 1 into tArray[1]
   if tArray then put "E" after tR
   sayLine "conditions" && tR

   -- a loop as a script would write it
   put 0 into tC
   put 0 into tCount
   repeat with tI = 1 to 2000
      put tI mod 7 into tR
      if tR = 3 or tR = 5 then
         add 1 to tCount
      end if
      put tC + tI * 2 - tR into tC
   end repeat
   sayLine "loop" && tC && tCount

   -- -0
   put 0 into tA
   put -tA into tB
   sayLine "negzero" && tB & "," & (tB = 0) & "," & (1 / 1e308 * -1e-10) & "," & (0 * -1)
end runAll
