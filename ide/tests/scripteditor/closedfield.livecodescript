script "ScriptEditorClosedField"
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

-- OXT-Beyond: "_internal script replace", with which the Script Editor puts a
-- script into its field, colors what it has put there. The engine crashed as
-- it did that in a field whose window is closed (TokenizeField in
-- engine/src/ide.cpp).

constant kStack = "ScriptEditorClosedFieldProbe"

local sDefaultStack

on TestSetup
   put the defaultStack into sDefaultStack
   create stack kStack
   set the defaultStack to kStack
   create field "Script"
   set the defaultStack to sDefaultStack
end TestSetup

on TestTeardown
   delete stack kStack
   set the defaultStack to sDefaultStack
end TestTeardown

private function TestScript pWord
   return "on mouseUp" & return & "   put" && quote & pWord & quote & return & "end mouseUp"
end TestScript

private command TestReplace pText
   local tLength
   put the length of field "Script" of stack kStack into tLength
   _internal script replace char 1 to tLength of field "Script" of stack kStack with pText
end TestReplace

on TestReplaceInAnOpenField
   TestAssert "the window is open", the mode of stack kStack is not 0
   TestReplace TestScript("one")
   TestAssert "the text is there", field "Script" of stack kStack is TestScript("one")
   TestReplace TestScript("two")
   TestAssert "and is replaced", field "Script" of stack kStack is TestScript("two")
end TestReplaceInAnOpenField

on TestReplaceInAClosedField
   TestReplace TestScript("one")
   close stack kStack
   TestAssert "the window is closed", the mode of stack kStack is 0
   TestReplace TestScript("two")
   TestAssert "the text is replaced", field "Script" of stack kStack is TestScript("two")
   go stack kStack
   TestAssert "and is there when the window opens", field "Script" of stack kStack is TestScript("two")
end TestReplaceInAClosedField
