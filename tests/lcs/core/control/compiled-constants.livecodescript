script "CoreControlCompiledConstants"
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
A constant whose value is an expression, or multi-line text, is a
literal of any kind where a script names it: a number, text, true or
false, or an array. The compiled tier (OXT_COMPILE) takes some kinds as
an operand and leaves the others to the tree, and must give what the
tree gives either way. These tests run the cases of
_compiled-constants.livecodescript in three engines of their own: with
the fast paths off, which is the engine as it was before them; with the
fast paths on and the tier off; and with the tier on. The three must
write the same lines, and the lines that hold what the constants are,
and the errors of scripts whose constants cannot be worked out, must be
what they are in this engine.
*/

on TestCompiledConstantsMatchTree
   local tStack, tOptions, tCompile, tFastPaths, tTree, tFast, tCompiled
   put the effective filename of me into tStack
   set the itemDelimiter to slash
   put "_compiled-constants.livecodescript" into item -1 of tStack
   if the environment contains "command line" then
      put "-ui" into tOptions
   end if

   if the environment is "server" then
      throw "SKIP the server engine runs no stack of its own as a test"
   end if

   put $OXT_COMPILE into tCompile
   put $OXT_FAST_PATHS into tFastPaths
   -- The engine as it was: no fast path, no tier
   put "0" into $OXT_FAST_PATHS
   put "0" into $OXT_COMPILE
   put casesIn(tOptions, tStack) into tTree
   -- The fast paths, without the tier
   put "1" into $OXT_FAST_PATHS
   put casesIn(tOptions, tStack) into tFast
   -- The tier on
   put "1" into $OXT_COMPILE
   put casesIn(tOptions, tStack) into tCompiled
   put tCompile into $OXT_COMPILE
   put tFastPaths into $OXT_FAST_PATHS

   -- 19 shapes over 22 values, the kinds, ten scripts and their errors,
   -- and the constants of a script set at run time
   TestAssert "the cases run to their end", \
         the number of lines of tTree is 19 * 22 + 12 and \
         the last line of tTree begins with "script "
   -- (with a letter before both sides, so that they are compared as text)
   set the caseSensitive to true
   TestAssert "the fast paths give what the engine gave before them", \
         ("s" & tFast) is ("s" & tTree)
   if ("s" & tFast) is not ("s" & tTree) then
      TestDiagnostic "the fast paths:" && firstDifference(tTree, tFast)
   end if
   TestAssert "the compiled tier gives what the engine gave before it", \
         ("s" & tCompiled) is ("s" & tTree)
   if ("s" & tCompiled) is not ("s" & tTree) then
      TestDiagnostic "the compiled tier:" && firstDifference(tTree, tCompiled)
   end if
   set the caseSensitive to false
end TestCompiledConstantsMatchTree

-- What the constants are, the errors of scripts whose constants cannot be
-- worked out, and constants worked out at the local properties'
-- defaults, in this engine
on TestCompiledConstantsInThisEngine
   local tStack, tCases, tLine
   put the effective filename of me into tStack
   set the itemDelimiter to slash
   put "_compiled-constants.livecodescript" into item -1 of tStack
   set the itemDelimiter to comma
   start using stack tStack
   put constantCases() into tCases
   stop using stack tStack

   put lineAfter(tCases, "kinds ") into tLine
   TestAssert "a sum is a number", word 1 of tLine is "number:7"
   TestAssert "text joined is its text", word 2 of tLine is "number:10"
   TestAssert "a comparison is true", word 3 of tLine is "truth:true"
   TestAssert "a sequence is an array", word 4 of tLine is "array"
   TestAssert "multi-line text is its text", word 5 of tLine is "number:12"
   TestAssert "an old number is a number", word 6 of tLine is "number:42"
   TestAssert "an old word is its text", word 7 of tLine is "text:return"

   TestAssert "a variable is not static", \
         line 1 of lineAfter(tCases, "compile ") is "590,2,14"
   TestAssert "the compile errors", errorLines(tCases) is \
         "590,2,14|590,1,14|590,1,14|590,1,14|591,1,10,=|591,1,10,=|399,1,14,1|56,1,10|57,1,1|399,1,14,oo"

   -- item 2 of "1|2,3" is 3, 1 / 4 is 0.25 as text, and "010" + 0 is 10,
   -- whatever the itemDelimiter, numberFormat, caseSensitive and
   -- convertOctals were where the script was set
   TestAssert "worked out at the defaults, and named in expressions", \
         lineAfter(tCases, "script ") is \
         ",140.25,290.25,440.25,590.25,740.25,890.25,20.25,20.25,-9.45"

   TestAssert "a shape", line 1 of tCases begins with "1:1 56;56;-10.5;7;707;119;28;77;ERR 595,"
end TestCompiledConstantsInThisEngine

-- The rest of the first line of pCases that begins with pStart
private function lineAfter pCases, pStart
   local tLine
   repeat for each line tLine in pCases
      if tLine begins with pStart then
         return char (the number of chars of pStart + 1) to -1 of tLine
      end if
   end repeat
   return "no line begins" && quote & pStart & quote
end lineAfter

private function errorLines pCases
   local tLine, tOut
   repeat for each line tLine in pCases
      if tLine begins with "compile " then
         put "|" & char 9 to -1 of tLine after tOut
      end if
   end repeat
   return char 2 to -1 of tOut
end errorLines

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
   set the caseSensitive to true
   repeat with tLine = 1 to max(the number of lines of pExpected, \
         the number of lines of pGot)
      if ("s" & line tLine of pExpected) is not ("s" & line tLine of pGot) then
         return "line" && tLine & ": wanted" && quote & line tLine of \
               pExpected & quote & ", got" && quote & line tLine of pGot & quote
      end if
   end repeat
   return "the same lines, but not the same text"
end firstDifference
