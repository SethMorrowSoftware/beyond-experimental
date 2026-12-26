script "CoreEngineScriptSettings"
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
The settings for the scripts themselves: the explicitVariables and the
preserveVariables, which say how they are read, and the allowInterrupts, which
says whether a person can stop one with Control-period.
*/

constant kStack = "ScriptSettingsTest"

local sExplicit, sPreserve, sAllow

on TestSetup
   put the explicitVariables into sExplicit
   put the preserveVariables into sPreserve
   put the allowInterrupts into sAllow
   create stack kStack
   create button "scripted" in card 1 of stack kStack
end TestSetup

on TestTeardown
   set the explicitVariables to sExplicit
   set the preserveVariables to sPreserve
   set the allowInterrupts to sAllow
   if there is a stack kStack then
      delete stack kStack
   end if
end TestTeardown

private function _Object
   return the long id of button "scripted" of card 1 of stack kStack
end _Object

-- What a handler with these lines returns, or "refused" when it is no script
private function _Run
   local tScript, tIndex
   put "function lines" & return into tScript
   repeat with tIndex = 1 to the paramCount
      put param(tIndex) & return after tScript
   end repeat
   set the script of _Object() to tScript & "end lines"
   if the result is not empty then
      return "refused"
   end if
   dispatch function "lines" to _Object()
   return the result
end _Run

on TestScriptSettingsBegin
   TestAssert "the explicitVariables begins false", not sExplicit
   TestAssert "the preserveVariables begins false", not sPreserve
   -- (an app's user cannot stop its scripts unless they say so)
   if the environment begins with "standalone" then
      TestAssert "the allowInterrupts begins false in an app", not sAllow
   end if
end TestScriptSettingsBegin

on TestExplicitVariables
   set the explicitVariables to false
   TestAssertIs "a name that was not declared is a variable", _Run("put 5 into tNew", "return tNew + 1"), 6
   TestAssertIs "a word that is no variable is a string", _Run("return some_word"), "some_word"
   TestAssertIs "a local's value can be a word", _Run("local tWord = some_word", "return tWord"), "some_word"
   TestAssertIs "a global can have the name of a local", _Run("local tSame", "global tSame", "return 1"), 1

   set the explicitVariables to true
   TestAssert "the explicitVariables is true now", the explicitVariables
   TestAssertIs "then a name has to be declared", _Run("put 5 into tNew", "return tNew + 1"), "refused"
   TestAssertIs "   and can be", _Run("local tNew", "put 5 into tNew", "return tNew + 1"), 6
   TestAssertIs "a string needs its quotes", _Run("return some_word"), "refused"
   TestAssertIs "   for a local's value too", _Run("local tWord = some_word", "return tWord"), "refused"
   TestAssertIs "   but not a number", _Run("local tNumber = 17", "return tNumber"), 17
   TestAssertIs "a global cannot have the name of a local", _Run("local tSame", "global tSame", "return 1"), "refused"
end TestExplicitVariables

on TestExplicitVariablesInDo
   local tScript
   set the explicitVariables to true
   do "put 7 into tDoNew" & return & "put tDoNew + 1 into it"
   TestAssertIs "do takes names that were not declared", it, 8
   TestAssert "   and the explicitVariables is still true", the explicitVariables
   put "this is" && quote & "no" into tScript
   try
      do tScript
      put empty into tScript
   catch tScript
   end try
   TestAssert "a do that fails", tScript is not empty
   TestAssert "   leaves the explicitVariables true", the explicitVariables
   set the explicitVariables to false
   do "put 1 into it"
   TestAssert "   and false", not the explicitVariables
end TestExplicitVariablesInDo

-- What the script local is after the script was set again
private function _KeptLocal pPreserve
   local tScript, tKept
   put "local sKept, sOther" & return & \
         "on keep pValue" & return & "put pValue into sKept" & return & "end keep" & return & \
         "function kept" & return & "return sKept" & return & "end kept" into tScript
   set the script of _Object() to empty
   set the script of _Object() to tScript
   dispatch "keep" to _Object() with "a value"
   set the preserveVariables to pPreserve
   set the script of _Object() to tScript & return & "on another" & return & "end another"
   dispatch function "kept" to _Object()
   put the result into tKept
   set the preserveVariables to false
   return tKept
end _KeptLocal

on TestPreserveVariables
   TestAssertIs "script locals begin again when the script is set", _KeptLocal(false), empty
   TestAssertIs "   and keep their values with the preserveVariables", _KeptLocal(true), "a value"
end TestPreserveVariables

-- Each object that a behavior is set for has script locals of its own in it
on TestPreserveVariablesOfABehavior
   local tScript, tWhich, tKept
   set the defaultStack to kStack
   create button "Behavior"
   create button "One"
   create button "Two"
   put "on keep pValue" & return & "put pValue into sKept" & return & "end keep" & return & \
         "function kept" & return & "return sKept" & return & "end kept" into tScript
   set the script of button "Behavior" to "local sKept, sGoes" & return & tScript
   repeat for each item tWhich in "One,Two"
      set the behavior of button tWhich to the long id of button "Behavior"
      dispatch "keep" to button tWhich with "of" && tWhich
   end repeat
   -- (one local comes before it, and one goes)
   set the preserveVariables to true
   set the script of button "Behavior" to "local sComes, sKept" & return & tScript
   set the preserveVariables to false
   repeat for each item tWhich in "One,Two"
      dispatch function "kept" to button tWhich
      put the result into tKept
      TestAssertIs tWhich & ": its locals in the behavior keep their values with the preserveVariables", \
            tKept, "of" && tWhich
   end repeat
   set the script of button "Behavior" to "local sKept" & return & tScript
   repeat for each item tWhich in "One,Two"
      dispatch function "kept" to button tWhich
      put the result into tKept
      TestAssertIs tWhich & ":    and begin again without", tKept, empty
   end repeat
end TestPreserveVariablesOfABehavior

on TestAllowInterrupts
   set the allowInterrupts to true
   TestAssert "the allowInterrupts can be true", the allowInterrupts
   set the allowInterrupts to false
   TestAssert "   and false", not the allowInterrupts
   TestAssert "nobody has pressed the keys", not interrupt()
   TestAssert "   nor so", not the interrupt
end TestAllowInterrupts
