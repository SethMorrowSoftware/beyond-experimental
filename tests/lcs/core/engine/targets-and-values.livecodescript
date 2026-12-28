script "CoreEngineTargetsAndValues"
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
Objects that a script names in other ways than by their names: by what an
expression gives, by the target, by "the error object"; and small commands
and settings of the engine that nothing else here runs.
*/

on TestSetup
   create stack "TargetsAndValues"
   set the defaultStack to "TargetsAndValues"
   create field "F"
   put "its text" into field "F"
   create button "B"
end TestSetup

on TestTearDown
   if there is a stack "TargetsAndValues" then
      delete stack "TargetsAndValues"
   end if
end TestTearDown

on TestTarget
   -- "target" is what is in a field, and the name of anything else
   set the defaultStack to "TargetsAndValues"
   set the script of button "B" to "on askForIt" & return & "noteIt target" & return & "end askForIt" & return & \
         "on noteIt pWhat" & return & "set the cNoted of me to pWhat" & return & "end noteIt"
   send "askForIt" to button "B"
   TestAssertIs "of a button", the cNoted of button "B", the name of button "B"
   set the script of field "F" to the script of button "B"
   send "askForIt" to field "F"
   TestAssertIs "of a field", the cNoted of field "F", "its text"
end TestTarget

on TestObjectsFromExpressions
   local tId, tName, tError
   set the defaultStack to "TargetsAndValues"
   put the long id of field "F" into tId
   put the name of button "B" into tName
   TestAssertIs "a long id in a variable", the short name of tId, "F"
   TestAssertIs "an expression", the short name of (the long id of button "B"), "B"
   TestAssertIs "a name made of parts", the short name of ("but" & "ton 1"), "B"
   TestAssertIs "an owner of it", the short name of the owner of (the owner of tId), "TargetsAndValues"
   TestAssert "there is such an object", there is a tName
   try
      get the short name of ("field" && quote & "nobody" & quote)
   catch tError
   end try
   TestAssert "none is an error", TestErrorMatches(tError, "EE_CHUNK_BADOBJECTEXP") or TestErrorMatches(tError, "EE_CHUNK_NOOBJECT")
end TestObjectsFromExpressions

on TestSmallCommands
   local tError
   set the defaultStack to "TargetsAndValues"
   -- (these do nothing: there is nothing to do again, a stack is never
   -- larger than it need be, and only a test engine listens to assert)
   try
      redo
      compact stack "TargetsAndValues"
      assert true
      assert false
   catch tError
   end try
   TestAssertIs "redo, compact and assert", tError, empty
   TestAssertIs "the effective stackLimit", the effective stackLimit, the stackLimit
end TestSmallCommands

on TestIsAmongParts
   TestAssert "the chars", "b" is among the chars of "abc" and "d" is not among the chars of "abc"
   TestAssert "the codepoints", "b" is among the codepoints of "abc" and "d" is not among the codepoints of "abc"
   TestAssert "the codeunits", "b" is among the codeunits of "abc" and "d" is not among the codeunits of "abc"
   TestAssert "the bytes", "b" is among the bytes of "abc" and "d" is not among the bytes of "abc"
   TestAssert "nothing is among none", empty is not among the chars of "abc"
end TestIsAmongParts

on TestPatternOfAnObjectByItsOldName
   -- "penPattern" sets the foregroundPattern of an object, and reads empty
   set the defaultStack to "TargetsAndValues"
   create image "I"
   set the penPattern of field "F" to the id of image "I"
   TestAssertIs "set", the foregroundPattern of field "F", the id of image "I"
   TestAssertIs "read", the penPattern of field "F", empty
   set the penPattern of field "F" to empty
   TestAssertIs "taken away", the foregroundPattern of field "F", empty
end TestPatternOfAnObjectByItsOldName
