script "CoreControlCompiledExpressions"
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
The compiled tier (OXTcompiledexpressions in engine/src/operator.h, on when
the environment variable OXT_COMPILE is set, and not to 0, as the engine
starts) works arithmetic, comparisons, and, or and not out from a short
program in place of the expression's tree, where the operands are a
handler's locals, parameters and literals. A program must give what the
tree gives, or give up and leave the expression to the tree. These tests
run the cases of _compiled-expressions.livecodescript in this engine and
in two engines of their own, one with the tier on and one with it off,
and want the same lines from all three. They also pin what a condition
that is true or false already gives, which the engine now reads as it is
(OXTExecContext::EvalExprAsNonStrictBool).
*/

on TestCompiledMatchesTree
   local tStack, tOptions, tInThis, tOn, tOff, tCompile, tFastPaths
   put the effective filename of me into tStack
   set the itemDelimiter to slash
   put "_compiled-expressions.livecodescript" into item -1 of tStack
   if the environment contains "command line" then
      put "-ui" into tOptions
   end if

   -- The cases in this engine, as it was started
   start using stack tStack
   put compiledCases() into tInThis
   stop using stack tStack
   TestAssert "the cases run", the number of lines of tInThis > 250

   if the environment is "server" then
      throw "SKIP the server engine runs no stack of its own as a test"
   end if

   -- In an engine with the tier on (and the fast paths, without which it
   -- is off), and in one with it off
   put $OXT_COMPILE into tCompile
   put $OXT_FAST_PATHS into tFastPaths
   put "1" into $OXT_COMPILE
   put "1" into $OXT_FAST_PATHS
   put casesIn(tOptions, tStack) into tOn
   put "0" into $OXT_COMPILE
   put tFastPaths into $OXT_FAST_PATHS
   put casesIn(tOptions, tStack) into tOff
   put tCompile into $OXT_COMPILE

   TestAssert "the tier on gives what this engine gives", tOn is tInThis
   if tOn is not tInThis then
      TestDiagnostic "the tier on:" && firstDifference(tInThis, tOn)
   end if
   TestAssert "the tier off gives what this engine gives", tOff is tInThis
   if tOff is not tInThis then
      TestDiagnostic "the tier off:" && firstDifference(tInThis, tOff)
   end if
end TestCompiledMatchesTree

-- The lines the cases write in an engine of their own
private function casesIn pOptions, pStack
   TestRunStack pOptions, pStack, empty
   if the result is not empty then
      return "the engine failed:" && the result
   end if
   -- (a Windows shell ends its lines with CR LF)
   replace numToChar(13) & numToChar(10) with return in it
   return it
end casesIn

private function firstDifference pExpected, pGot
   local tLine
   repeat with tLine = 1 to max(the number of lines of pExpected, \
         the number of lines of pGot)
      if line tLine of pExpected is not line tLine of pGot then
         return "line" && tLine & ": wanted" && quote & line tLine of \
               pExpected & quote & ", got" && quote & line tLine of pGot & quote
      end if
   end repeat
   return "the same lines, but not the same text"
end firstDifference

on TestConditionTrueOrFalse
   local tFlag, tOut, tTrue, tFalse, tArray
   -- Only "true" itself, in any case, is true; nothing throws
   repeat for each item tFlag in "true,TRUE,True, true,false,FALSE,1,0,yes,,abc"
      if tFlag then
         put "y" after tOut
      else
         put "n" after tOut
      end if
      if not tFlag then
         put "!" after tOut
      end if
   end repeat
   TestAssert "text as a condition", tOut is "yyyn!n!n!n!n!n!n!n!"

   -- A comparison's true or false, kept in a variable
   put (1 < 2) into tTrue
   put (2 < 1) into tFalse
   put empty into tOut
   if tTrue then put "A" after tOut
   if tFalse then put "B" after tOut
   if tTrue and not tFalse then put "C" after tOut
   if tTrue or tFalse then put "D" after tOut
   repeat while tFalse
      put "W" after tOut
      exit repeat
   end repeat
   repeat until tTrue
      put "U" after tOut
      exit repeat
   end repeat
   put 1 into tArray[1]
   if tArray then put "E" after tOut
   TestAssert "true and false as conditions", tOut is "ACD"

   -- The literals, and the constants
   put empty into tOut
   if true then put "T" after tOut
   if false then put "F" after tOut
   if not false then put "N" after tOut
   TestAssert "true and false literals", tOut is "TN"

   -- A condition that cannot be worked out still says why
   local tError
   try
      if 1 / 0 > 1 then
         put "X" after tOut
      end if
   catch tError
   end try
   TestAssert "an error in a condition", item 1 of line 1 of tError is not empty
end TestConditionTrueOrFalse
