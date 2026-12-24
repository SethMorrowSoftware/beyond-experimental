script "CoreControlFastPathsMatrix"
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
The fast paths (OXT_FAST_PATHS) must give what the engine gave before
them, for every value an expression can meet. This test runs the cases
of _fast-paths-matrix.livecodescript (24 shapes of expression over every
pair of 26 values, about 81,000 results, then long runs in which errors
and numbers take turns, numbers returned to a caller with its own
numberFormat, and recursion) in two engines of their own: with the fast
paths off, which is the engine as it was before them, and with them on,
as OXT-Beyond ships. The two must write the same lines, to the last digit
of every number.
*/

on TestFastPathsMatrixMatchesTree
   local tStack, tOptions, tFastPaths, tTree, tFast
   put the effective filename of me into tStack
   set the itemDelimiter to slash
   put "_fast-paths-matrix.livecodescript" into item -1 of tStack
   if the environment contains "command line" then
      put "-ui" into tOptions
   end if

   if the environment is "server" then
      throw "SKIP the server engine runs no stack of its own as a test"
   end if

   put $OXT_FAST_PATHS into tFastPaths
   -- The engine as it was: no fast path
   put "0" into $OXT_FAST_PATHS
   put matrixIn(tOptions, tStack) into tTree
   -- As OXT-Beyond ships: the fast paths on
   put "1" into $OXT_FAST_PATHS
   put matrixIn(tOptions, tStack) into tFast
   put tFastPaths into $OXT_FAST_PATHS

   TestAssert "the cases run to their end", \
         the number of lines of tTree > 16000 and the last line of tTree begins with "fib "
   -- (with a letter before both sides, so that they are compared as text)
   set the caseSensitive to true
   TestAssert "the fast paths give what the engine gave before them", \
         ("s" & tFast) is ("s" & tTree)
   if ("s" & tFast) is not ("s" & tTree) then
      TestDiagnostic "the fast paths:" && firstDifference(tTree, tFast)
   end if
   set the caseSensitive to false
end TestFastPathsMatrixMatchesTree

-- The lines the cases write in an engine of their own
private function matrixIn pOptions, pStack
   TestRunStack pOptions, pStack, empty
   if the result is not empty then
      return "the engine failed:" && the result
   end if
   -- (a Windows shell ends its lines with CR LF)
   replace numToChar(13) & numToChar(10) with return in it
   return it
end matrixIn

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
