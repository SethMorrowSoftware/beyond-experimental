script "CoreControlFastPaths"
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
The compile step gives some statements a shorter road while their guards
hold (OXTfastpaths in engine/src/globals.h): the counter of repeat with,
add, subtract, multiply and divide into a local, reads of a local, and a
handler call's locals and the number it returns. The shorter road must
reach the result the old one does. These tests pin the cases where the
road matters: a counter that its loop changes, empties or gives text, a
counter that is not a local of the handler, a loop that calls its own
handler or adds locals with do, numberFormat, numbers given as text,
arrays, errors, watched variables, and what a caller makes of a returned
number and of the result. They pass on an engine without the compile step
too; run them with OXT_FAST_PATHS=0 in the environment to take the old
road on one with it.
*/

local sCounter
local sWatchLog

on TestRepeatWithLocalCounter
   local tSum, tOut
   repeat with i = 1 to 10
      add i to tSum
   end repeat
   TestAssert "sum of 1 to 10", tSum is 55
   TestAssert "the counter after the loop", i is 10

   repeat with i = 0 to 1 step 0.25
      put i & comma after tOut
   end repeat
   TestAssert "a fractional step", tOut is "0,0.25,0.5,0.75,1,"

   put empty into tOut
   repeat with i = 5 down to 1
      put i & comma after tOut
   end repeat
   TestAssert "down to", tOut is "5,4,3,2,1,"

   put empty into tOut
   repeat with i = 10 to 1 step -3
      put i & comma after tOut
   end repeat
   TestAssert "a negative step", tOut is "10,7,4,1,"

   put empty into tOut
   repeat with i = 3 to 1
      put i & comma after tOut
   end repeat
   TestAssert "a start past the end runs no pass", tOut is empty and i is 2

   put empty into tOut
   repeat with i = "1" to "3"
      put i & comma after tOut
   end repeat
   TestAssert "bounds given as text", tOut is "1,2,3,"

   put empty into tOut
   repeat with i = -2 to 2 step 0.5
      put i & comma after tOut
   end repeat
   TestAssert "from a negative to a positive number", \
         tOut is "-2,-1.5,-1,-0.5,0,0.5,1,1.5,2,"

   put empty into tOut
   repeat with i = 0.1 to 0.5 step 0.1
      put i & comma after tOut
   end repeat
   TestAssert "a step of 0.1 adds up as it did", tOut is "0.1,0.2,0.3,0.4,0.5,"

   put empty into tOut
   repeat with i = 2^53 - 2 to 2^53
      put i & comma after tOut
   end repeat
   TestAssert "whole numbers up to 2^53", \
         tOut is "9007199254740990,9007199254740991,9007199254740992,"

   local tArray, tKeys
   repeat with i = 1 to 3
      put i into tArray[i]
   end repeat
   put the keys of tArray into tKeys
   sort lines of tKeys numeric
   TestAssert "the counter as a key", tKeys is "1" & return & "2" & return & "3"
end TestRepeatWithLocalCounter

on TestRepeatBodyChangesCounter
   local tOut, tGuard
   repeat with i = 1 to 10
      if i = 3 then put 7 into i
      put i & comma after tOut
   end repeat
   TestAssert "a number put into the counter", tOut is "1,2,7,8,9,10,"

   put empty into tOut
   repeat with i = 1 to 10
      if i = 2 then put "5" into i
      put i & comma after tOut
   end repeat
   TestAssert "numeric text put into the counter", tOut is "1,5,6,7,8,9,10,"

   put empty into tOut
   repeat with i = 1 to 10
      if i = 2 then put " 6 " into i
      put i & comma after tOut
   end repeat
   TestAssert "padded text put into the counter keeps its text for that pass", \
         tOut is "1, 6 ,7,8,9,10,"

   put empty into tOut
   repeat with i = 1 to 3
      if i = 2 then put empty into i
      add 1 to tGuard
      if tGuard > 6 then exit repeat
      put i & comma after tOut
   end repeat
   TestAssert "an emptied counter counts from 0 again", tOut is "1,,1,,1,,"

   put empty into tOut
   put 0 into tGuard
   repeat with i = 1 to 3
      if i = 2 then delete variable i
      add 1 to tGuard
      if tGuard > 6 then exit repeat
      put i & comma after tOut
   end repeat
   TestAssert "a deleted counter counts from 0 again", tOut is "1,,1,,1,,"

   put empty into tOut
   local tError
   try
      repeat with i = 1 to 5
         if i = 2 then put "abc" into i
         put i & comma after tOut
      end repeat
   catch tError
   end try
   TestAssert "text that is not a number in the counter is an error", \
         TestErrorMatches(tError, "EE_REPEAT_BADWITHVAR")
   TestAssert "the pass that gave it the text ran", tOut is "1,abc," and i is "abc"

   put empty into tOut
   put empty into tError
   try
      repeat with i = 1 to 5
         if i = 2 then put "x" into i[1]
         put i & comma after tOut
      end repeat
   catch tError
   end try
   TestAssert "a counter made an array is an error", \
         TestErrorMatches(tError, "EE_REPEAT_BADWITHVAR")

   put empty into tOut
   repeat with i = 1 to 6
      if i mod 2 = 0 then next repeat
      put i & comma after tOut
   end repeat
   TestAssert "next repeat", tOut is "1,3,5,"

   put empty into tOut
   repeat with i = 1 to 6
      if i = 4 then exit repeat
      put i & comma after tOut
   end repeat
   TestAssert "exit repeat leaves the counter", tOut is "1,2,3," and i is 4

   put empty into tOut
   repeat with i = 1 to 3
      repeat with j = 1 to i
         put i & j & comma after tOut
      end repeat
   end repeat
   TestAssert "nested loops", tOut is "11,21,22,31,32,33,"

   local tEnd
   put empty into tOut
   put 3 into tEnd
   repeat with i = 1 to tEnd
      put 10 into tEnd
      put i & comma after tOut
   end repeat
   TestAssert "the end is worked out once", tOut is "1,2,3,"

   put empty into tOut
   repeat with i = 1 to 3
      get i
      put it & comma after tOut
   end repeat
   TestAssert "get the counter", tOut is "1,2,3,"

   put empty into tOut
   repeat with it = 1 to 3
      put it & comma after tOut
   end repeat
   TestAssert "it as the counter", tOut is "1,2,3,"
end TestRepeatBodyChangesCounter

on TestRepeatDoAddsLocals
   -- A local that do adds while the handler runs moves its locals
   local tOut
   repeat with i = 1 to 3
      do "local tNew" & i & "; put i * 10 into tNew" & i
      put i & comma after tOut
   end repeat
   TestAssert "the counter runs on after do adds locals", tOut is "1,2,3,"
   do "put tNew1 & tNew2 & tNew3 into tOut"
   TestAssert "the locals do added", tOut is "102030"
end TestRepeatDoAddsLocals

private function _Recurse pDepth
   local tOut
   repeat with i = 1 to 3
      put pDepth & ":" & i & comma after tOut
      if pDepth > 0 and i = 2 then put _Recurse(pDepth - 1) after tOut
   end repeat
   return tOut & "(" & i & ")"
end _Recurse

private function _ParamCounter pN
   local tOut
   repeat with pN = 1 to 3
      put pN & comma after tOut
   end repeat
   return tOut & pN
end _ParamCounter

private command _ByRefCounter @pRef
   local tOut
   repeat with pRef = 1 to 3
      put pRef after tOut
   end repeat
   put pRef & "/" & tOut into pRef
end _ByRefCounter

on TestRepeatCounterKinds
   TestAssert "a loop that calls its own handler keeps its counter", \
         _Recurse(2) is "2:1,2:2,1:1,1:2,0:1,0:2,0:3,(3)1:3,(3)2:3,(3)"

   global gFastPathsCounter
   local tOut
   repeat with gFastPathsCounter = 1 to 3
      put gFastPathsCounter & comma after tOut
   end repeat
   TestAssert "a global counter", tOut is "1,2,3," and gFastPathsCounter is 3

   put empty into tOut
   repeat with sCounter = 1 to 3
      put sCounter & comma after tOut
   end repeat
   TestAssert "a script local counter", tOut is "1,2,3," and sCounter is 3

   TestAssert "a parameter counter", _ParamCounter(7) is "1,2,3,3"

   local tRef
   put 1 into tRef
   _ByRefCounter tRef
   TestAssert "a counter passed by reference", tRef is "3/123"
end TestRepeatCounterKinds

on TestRepeatNumberFormat
   local tOut
   set the numberFormat to "0.00"
   repeat with i = 1 to 3
      put i & comma after tOut
   end repeat
   TestAssert "the counter as text follows the numberFormat", tOut is "1.00,2.00,3.00,"

   put empty into tOut
   repeat with i = 1 to 3
      set the numberFormat to "#." & char 1 to i of "000"
      put i / 7 & comma after tOut
   end repeat
   TestAssert "the numberFormat set in the loop", tOut is "0.1,0.29,0.429,"
end TestRepeatNumberFormat

on TestArithmeticIntoLocals
   local x, y
   put 1 into x
   add 2 to x
   TestAssert "add", x is 3
   subtract 5 from x
   TestAssert "subtract", x is -2
   multiply x by -4
   TestAssert "multiply", x is 8
   divide x by 3
   TestAssert "divide", x is 8 / 3
   put 10 into x
   divide x by 4
   TestAssert "divide to a fraction", x is 2.5
   add 0.1 to x
   add 0.2 to x
   TestAssert "fractions add as they did", x is 2.5 + 0.1 + 0.2

   local tEmpty
   add 1 to tEmpty
   TestAssert "add to an empty local", tEmpty is 1
   subtract 1 from y
   TestAssert "subtract from an empty local", y is -1

   put "5" into y
   add 1 to y
   TestAssert "add to numeric text", y is 6
   put " 7 " into y
   multiply y by 2
   TestAssert "multiply padded text", y is 14
   put "1e3" into y
   add 1 to y
   TestAssert "add to 1e3", y is 1001
   put 3 into y
   add "4" to y
   TestAssert "add numeric text", y is 7
   add " 1 " to y
   TestAssert "add padded text", y is 8
   add empty to y
   TestAssert "add empty", y is 8

   put 2^53 into y
   add 1 to y
   TestAssert "add past 2^53", y is 2^53

   put 5 into x
   put x into y
   add 1 to y
   TestAssert "a copy changes alone", x is 5 and y is 6

   put 1 into it
   add 1 to it
   TestAssert "add to it", it is 2

   put 0 into y
   multiply y by -1
   TestAssert "minus zero shows as 0", y & empty is "0" and y = 0

   set the numberFormat to "0.00"
   put 1 into y
   divide y by 3
   TestAssert "a result as text follows the numberFormat", y & empty is "0.33"
   set the numberFormat to "0.######"
   TestAssert "a result keeps its precision", y * 3 is 1
end TestArithmeticIntoLocals

on TestArithmeticArrays
   local tArray, tArray2, y
   put 1 into tArray[1]
   put 2 into tArray[2]
   add 10 to tArray
   TestAssert "add to an array", tArray[1] is 11 and tArray[2] is 12
   put 5 into tArray2[1]
   put 6 into tArray2[2]
   add tArray2 to tArray
   TestAssert "add an array to an array", tArray[1] is 16 and tArray[2] is 18
   put 1 into y
   add 2 to y[1]
   TestAssert "add to an element", y[1] is 2 and y is an array
end TestArithmeticArrays

-- The commands that throw are reached by dispatch (TestAssertThrow), so
-- they are not private
command _AddToText
   local y
   put "abc" into y
   add 1 to y
end _AddToText

command _AddText
   local y
   put 1 into y
   add "abc" to y
end _AddText

command _AddArrayToNumber
   local tArray, y
   put 1 into tArray[1]
   put 1 into y
   add tArray to y
end _AddArrayToNumber

command _DivideByZero
   local y
   put 1 into y
   divide y by 0
end _DivideByZero

command _AddPastLargest
   local y
   put 1e308 into y
   add 1e308 to y
end _AddPastLargest

command _MultiplyPastLargest
   local y
   put 1e308 into y
   multiply y by 10
end _MultiplyPastLargest

command _SubtractPastLargest
   local y
   put -1e308 into y
   subtract 1e308 from y
end _SubtractPastLargest

on TestArithmeticErrors
   TestAssertThrow "add to text", "_AddToText", the long id of me, "EE_ADD_BADDEST"
   TestAssertThrow "add text", "_AddText", the long id of me, "EE_ADD_BADSOURCE"
   TestAssertThrow "add an array to a number", "_AddArrayToNumber", the long id of me, "EE_ADD_MISMATCH"
   TestAssertThrow "divide by zero", "_DivideByZero", the long id of me, "EE_MATH_ZERO"
   TestAssertThrow "add past the largest number", "_AddPastLargest", the long id of me, "EE_MATH_RANGE"
   TestAssertThrow "multiply past the largest number", "_MultiplyPastLargest", the long id of me, "EE_MATH_RANGE"
   TestAssertThrow "subtract past the largest number", "_SubtractPastLargest", the long id of me, "EE_MATH_RANGE"

   -- The variable keeps its value when the statement fails
   local y, tError
   put 1e308 into y
   try
      add 1e308 to y
   catch tError
   end try
   TestAssert "a failed add leaves the variable", y is 1e308
   put 7 into y
   try
      divide y by 0
   catch tError
   end try
   TestAssert "a failed divide leaves the variable", y is 7
end TestArithmeticErrors

on TestTextAsNumbers
   -- ConvertToReal: text read as a number, as in arithmetic
   TestAssert "literals", 2 + 3 is 5 and 1.5 * 2 is 3 and 10 / 4 is 2.5 and 1e3 + 1 is 1001
   TestAssert "hexadecimal text", "0x1F" + 0 is 31
   TestAssert "padded text", " 12 " + 0 is 12
   TestAssert "a number with no digits after the point", "5." + 1 is 6
   TestAssert "a number with no digits before the point", ".5" + 1 is 1.5
   TestAssert "empty is 0", empty + 1 is 1
   TestAssert "an exponent with a sign", "1.5e+2" + 0 is 150
   local tError
   repeat for each item tText in "abc,12abc,0x,1e,-,--1,.,+"
      put empty into tError
      try
         get tText + 0
      catch tError
      end try
      TestAssert "text that is not a number:" && tText, \
            TestErrorMatches(tError, "EE_PLUS_BADLEFT")
   end repeat

   -- Text that failed to convert fails again, every time
   local tBad, tCount
   put "abc" into tBad
   repeat 3 times
      try
         add 1 to tBad
      catch tError
         add 1 to tCount
      end try
   end repeat
   TestAssert "text that failed fails again", tCount is 3

   -- Octal text, read as decimal again once convertOctals is false
   local tOct
   set the convertOctals to true
   TestAssert "octal text", "010" + 0 is 8 and "017" + 0 is 15
   put "077" into tOct
   add 1 to tOct
   TestAssert "add to octal text", tOct is 64
   set the convertOctals to false
   put "077" into tOct
   add 1 to tOct
   TestAssert "add to the same text, octals off", tOct is 78

   -- Data that holds a number, and data that does not
   TestAssert "data that holds a number", textEncode("123", "utf-8") + 1 is 124
   put empty into tError
   try
      get numToByte(65) + 1
   catch tError
   end try
   TestAssert "data that holds no number", tError is not empty
   TestAssert "text compared as numbers", "10" > "9" and "1e2" = 100 and " 1" = 1
   TestAssert "functions of text", sum(1, "2", " 3 ") is 6 and max("10", "9") is 10
end TestTextAsNumbers

on updateVariable pLine, pName, pValue
   put pName & "=" & pValue & return after sWatchLog
   set the traceReturn to true
end updateVariable

private function _WatchedLoop
   local tW
   repeat with i = 1 to 3
      add i to tW
   end repeat
   return tW & "/" & i
end _WatchedLoop

on TestWatchedVariables
   -- While a variable is watched, a write that the debugger is told about
   -- is still told about, and the loop counts as it does without
   local tWatches
   put the long id of me & ",_WatchedLoop,tW" & return & \
         the long id of me & ",_WatchedLoop,i" into tWatches
   put empty into sWatchLog
   set the watchedVariables to tWatches
   local tResult
   put _WatchedLoop() into tResult
   set the watchedVariables to empty
   TestAssert "a watched loop counts as before", tResult is "6/3"
   TestDiagnostic sWatchLog
   TestAssert "every write to a watched variable was reported", \
         sWatchLog is "i=0" & return & "i=1" & return & "tW=1" & return & \
         "i=2" & return & "tW=3" & return & "i=3" & return & "tW=6" & return
   TestAssert "the same loop unwatched", _WatchedLoop() is "6/3"
end TestWatchedVariables

-- The call protocol: a function that returns a number hands the number back
-- as it is, and the caller makes text of it, in its own numberFormat, when
-- it needs text, as it did when the number was made a value first

private function _AddOne p
   return p + 1
end _AddOne

private function _Third
   return 1 / 3
end _Third

private function _ThirdInTwoPlaces
   set the numberFormat to "0.00"
   return 2 / 3
end _ThirdInTwoPlaces

private function _NegativeZero
   return 0 * -1
end _NegativeZero

private function _Factorial pN
   if pN <= 1 then return 1
   return pN * _Factorial(pN - 1)
end _Factorial

private function _TextNumber
   return "007"
end _TextNumber

private function _Nothing
end _Nothing

private function _ItParam it
   return it * 2
end _ItParam

private function _Locals
   local tInit = 5
   local tDeclared
   return tInit & "," & tDeclared & "," & tUndeclared
end _Locals

private command _NumberResult
   return 3 * 3
end _NumberResult

private function _NumberResultThenNothing
   _NumberResult
end _NumberResultThenNothing

private function _ForValue
   return 6 * 7 for value
end _ForValue

private function _ForError
   return 6 * 7 for error
end _ForError

on TestReturnNumbers
   local tValue, tArray
   TestAssert "a returned sum", _AddOne(41) is 42
   TestAssert "a returned fraction", _AddOne(0.5) is 1.5
   TestAssert "a recursive product", _Factorial(10) is 3628800
   TestAssert "is a number", _AddOne(1) is a number
   TestAssert "is an integer", _AddOne(1) is an integer and not (_AddOne(0.5) is an integer)
   TestAssert "a sum of returned numbers", _AddOne(1) + _AddOne(2) * _AddOne(3) is 14
   TestAssert "compared as a number", _AddOne(1) = "2.0" and _AddOne(1) < "10"
   TestAssert "compared as text", _AddOne(1) < "2-"
   TestAssert "negative zero", _NegativeZero() = 0 and (_NegativeZero() & empty) is "0"

   set the numberFormat to "0.000000000"
   TestAssert "text of a fraction, the caller's numberFormat", (_Third() & empty) is "0.333333333"
   TestAssert "the callee's numberFormat stays the callee's", \
         (_ThirdInTwoPlaces() & empty) is "0.666666667"
   put _Third() into tValue
   TestAssert "a stored fraction keeps its digits", (tValue * 3 & empty) is "1.000000000"
   TestAssert "text of a whole number", (_AddOne(41) & empty) is "42.000000000"
   put 1 into tArray[_AddOne(1)]
   TestAssert "a returned number as a key", the keys of tArray is "2"
   _NumberResult
   TestAssert "a command's numeric result", (the result & empty) is "9.000000000"
   set the numberFormat to "0.######"

   TestAssert "returned text stays text", _TextNumber() is "007" and _TextNumber() + 1 is 8
   TestAssert "nothing returned", _Nothing() is empty
   TestAssert "the result of the last command", _NumberResultThenNothing() is 9
   TestAssert "return for value", _ForValue() is 42 and the result is empty
   TestAssert "return for error", _ForError() is empty and the result is 42
   TestAssert "a parameter named it", _ItParam(21) is 42
   TestAssert "locals start as before", _Locals() is "5,,tUndeclared"
   TestAssert "value()", value("_AddOne(9)") is 10
end TestReturnNumbers

private function _Overflow
   return 10 ^ 300 * 10 ^ 300
end _Overflow

private function _DivideByZeroInReturn
   local tZero
   put 0 into tZero
   return 1 / tZero
end _DivideByZeroInReturn

command _CallOverflow
   get _Overflow()
end _CallOverflow

command _CallDivideByZero
   get _DivideByZeroInReturn()
end _CallDivideByZero

on TestReturnErrors
   TestAssertThrow "a return past the largest number", "_CallOverflow", the long id of me, "EE_MATH_RANGE,EE_RETURN_BADEXP"
   TestAssertThrow "a return that divides by zero", "_CallDivideByZero", the long id of me, "EE_MATH_ZERO,EE_RETURN_BADEXP"
end TestReturnErrors
