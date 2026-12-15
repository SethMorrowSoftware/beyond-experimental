script "CoreStringSortByError"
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
QC 24321 (neville, openxtalk.org p=27608): when the function a "sort ...
by" calls fails, the sort ends in an error and leaves its target as it
was (a field is sorted even so, the failing line first), as it always
did, but the error used to be EMPTY: a try caught
nothing it could show. It now carries the FIRST failing key's error.
Everything else is as before: whether the sort ends in an error at all
(a failing key followed by keys that work has always let it go on), what
it leaves in its target, the key evaluated once for every item, and good
keys sorting the same.
*/

local sCalls

on TestSetup
   create field "sorted"
end TestSetup

on TestTeardown
   if there is a field "sorted" then delete field "sorted"
end TestTeardown

private function _BadKey pValue
   add 1 to sCalls
   if pValue is 2 then
      -- a runtime error: text is not a number
      return pValue + "x"
   end if
   return pValue
end _BadKey

private function _BadOrTryKey pValue
   -- fails for 2; for the others, a try inside the key catches an error
   if pValue is 2 then
      return pValue + "x"
   end if
   try
      throw "caught inside the key"
   catch tInner
   end try
   return 0
end _BadOrTryKey

private function _CatchThenFailKey pValue
   -- for 2: a try catches one error, then the key fails with another
   if pValue is 2 then
      try
         get "caught" + 1
      catch tInner
      end try
      return __NoSuchFunctionHere(pValue)
   end if
   return pValue
end _CatchThenFailKey

private function _CatchFailsKey pValue
   -- for 2: the catch fails, and the finally catches another error of its
   -- own; the catch's failure is the key's error
   if pValue is 2 then
      try
         get "first" + 1
      catch tFirst
         get __NoSuchHandlerInTheCatch(pValue)
      finally
         try
            get "third" + 1
         catch tThird
         end try
      end try
   end if
   return pValue
end _CatchFailsKey

private function _GoodKey pValue
   add 1 to sCalls
   return pValue
end _GoodKey

on TestSortContainerByFailingKeyReportsTheError
   local tList, tError
   put "3,1,2" into tList
   put 0 into sCalls
   try
      sort items of tList numeric by _BadKey(each)
   catch tError
   end try
   TestAssert "the error is not empty", tError is not empty
   TestAssert "the error names the function that failed", tError contains "_BadKey"
   TestAssert "the list is left as it was", tList is "3,1,2"
   TestAssert "the key is still evaluated for every item", sCalls is 3
end TestSortContainerByFailingKeyReportsTheError

on TestSortFieldByFailingKeyReportsTheError
   local tError
   put "3" & return & "1" & return & "2" into field "sorted"
   try
      sort lines of field "sorted" numeric by _BadKey(each)
   catch tError
   end try
   TestAssert "the error is not empty", tError is not empty
   TestAssert "the error names the function that failed", tError contains "_BadKey"
   -- a field is sorted even so, the failing line first, as before
   TestAssert "the field is sorted as before", \
         field "sorted" is "2" & return & "1" & return & "3"
end TestSortFieldByFailingKeyReportsTheError

on TestFailingKeyFirstAsBefore
   -- a key that fails before keys that do not: the sort has always gone on
   -- without an error, the failing item sorted by itself
   local tList, tError
   put "2,1,3" into tList
   put 0 into sCalls
   try
      sort items of tList numeric by _BadKey(each)
   catch tError
   end try
   TestAssert "no error, as before", tError is empty
   TestAssert "sorted as before", tList is "1,2,3"
   TestAssert "the key is evaluated for every item", sCalls is 3
end TestFailingKeyFirstAsBefore

on TestFailingKeyInAnExpressionReportsTheFirstError
   -- here the sort has always ended in an error, even with the failing key
   -- first and later keys running a try of their own; the error now says
   -- which function failed
   local tList, tError
   put "2,1,3" into tList
   try
      sort items of tList numeric by each + _BadOrTryKey(each)
   catch tError
   end try
   TestAssert "the error is not empty", tError is not empty
   TestAssert "the error names the function that failed", tError contains "_BadOrTryKey"
   TestAssert "the list is left as it was", tList is "2,1,3"
end TestFailingKeyInAnExpressionReportsTheFirstError

on TestAnErrorTheKeyCaughtIsNotReported
   -- the error a key's own try caught is handled: only the error the key
   -- then failed with is reported
   local tList, tError, tCaught
   put "3,1,2" into tList
   try
      sort items of tList numeric by _CatchThenFailKey(each)
   catch tError
   end try
   try
      get "caught" + 1
   catch tCaught
   end try
   TestAssert "the error names the function that failed", tError contains "_CatchThenFailKey"
   TestAssert "it starts with the error the key failed with, not the one it caught", \
         item 1 of line 1 of tError is not item 1 of line 1 of tCaught
   TestAssert "the list is left as it was", tList is "3,1,2"
end TestAnErrorTheKeyCaughtIsNotReported

on TestAFailurePendingAroundACaughtErrorIsReported
   local tList, tError
   put "3,1,2" into tList
   try
      sort items of tList numeric by _CatchFailsKey(each)
   catch tError
   end try
   TestAssert "the error names the handler the catch could not find", \
         tError contains "__NoSuchHandlerInTheCatch"
   TestAssert "the list is left as it was", tList is "3,1,2"
end TestAFailurePendingAroundACaughtErrorIsReported

on TestSortByGoodKeyAsBefore
   local tList, tError
   put "3,1,2" into tList
   put 0 into sCalls
   try
      sort items of tList numeric by _GoodKey(each)
   catch tError
   end try
   TestAssert "no error", tError is empty
   TestAssert "sorted", tList is "1,2,3"
   TestAssert "each item's key once", sCalls is 3

   put "3" & return & "1" & return & "2" into field "sorted"
   sort lines of field "sorted" descending numeric by _GoodKey(each)
   TestAssert "the field sorted", field "sorted" is "3" & return & "2" & return & "1"
end TestSortByGoodKeyAsBefore

on TestSortByTextKeyAsBefore
   -- a key that is not a number in a numeric sort is not an error
   local tList, tError
   put "b,a,c" into tList
   try
      sort items of tList numeric by each
   catch tError
   end try
   TestAssert "no error", tError is empty
   TestAssert "the list as before", tList is "b,a,c"
end TestSortByTextKeyAsBefore
