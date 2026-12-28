script "CoreExecutionSeveralObjects"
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
Commands that take one object "and" another: delete, copy, cut, select, group, disable,
grab. Where the list of them ends, and what the compiler says when it is wrong.
*/

on TestSetup
   create invisible stack "Several"
   set the defaultStack to "Several"
   local tName
   repeat for each item tName in "a,b,c,d"
      create button tName
   end repeat
end TestSetup

on TestTeardown
   if there is a stack "Several" then delete stack "Several"
   if there is a stack "Compiled" then delete stack "Compiled"
end TestTeardown

-- The short names of the buttons that are left
private function _Buttons
   local tNames, tNumber
   repeat with tNumber = 1 to the number of buttons in card 1 of stack "Several"
      put the short name of button tNumber of card 1 of stack "Several" after tNames
   end repeat
   return tNames
end _Buttons

on TestDelete
   set the defaultStack to "Several"
   delete button "a" and button "c"
   TestAssertIs "two of four", _Buttons(), "bd"
   delete button "b"
   TestAssertIs "one", _Buttons(), "d"
end TestDelete

on TestTheListEndsAtElse
   set the defaultStack to "Several"
   if the number of buttons is 4 then delete button "a" and button "b" else delete button "c" and button "d"
   TestAssertIs "then", _Buttons(), "cd"
   if the number of buttons is 4 then delete button "a" and button "b" else delete button "c" and button "d"
   TestAssertIs "else", _Buttons(), empty
end TestTheListEndsAtElse

-- (select: interface/selected-objects.livecodescript)
on TestGroup
   set the defaultStack to "Several"
   group button "a" and button "c" and button "d"
   TestAssertIs "three are in a group", the number of buttons in group 1, 3
end TestGroup

on TestDisable
   set the defaultStack to "Several"
   -- Only the first of them, as in every engine before
   disable button "a" and button "b"
   TestAssertIs "the first", the enabled of button "a", false
   TestAssertIs "the second", the enabled of button "b", true
   enable button "a"
   TestAssertIs "and back", the enabled of button "a", true
end TestDisable

on TestCopy
   set the defaultStack to "Several"
   create card
   copy button "a" of card 1 and button "b" of card 1 to card 2
   TestAssertIs "on the card that they were copied to", the number of buttons in card 2, 2
   TestAssertIs "and where they were", _Buttons(), "abcd"
end TestCopy

-- What is wrong with a statement: number, line, column and word of each error
private function _ErrorsOf pStatement
   local tErrors, tLine, tShort
   lock messages
   create invisible stack "Compiled"
   set the script of stack "Compiled" to "on x" & return & pStatement & return & "end x"
   put the result into tErrors
   delete stack "Compiled"
   unlock messages
   repeat for each line tLine in tErrors
      if tShort is not empty then put space after tShort
      put tLine after tShort
   end repeat
   return tShort
end _ErrorsOf

on TestWhatDoesNotCompile
   TestAssertIs "select, nothing after and", _ErrorsOf("select button 1 and"), \
         "391,2,15 366,2,15 166,2,15 165,2,15"
   TestAssertIs "select, half an object after and", _ErrorsOf("select button 1 and button"), \
         "114,2,17 43,2,17 391,2,17 366,2,17 166,2,17 165,2,17"
   TestAssertIs "select, no and", _ErrorsOf("select button 1 button 2"), \
         "37,2,15,button 391,2,15,button 366,2,15,button 166,2,15,button 165,2,15,button"
   TestAssertIs "disable, nothing after and", _ErrorsOf("disable button 1 and"), \
         "391,2,16 79,2,16 166,2,16 165,2,16"
   TestAssertIs "disable nothing", _ErrorsOf("disable"), "79,2,1 166,2,1 165,2,1"
   TestAssertIs "grab nothing", _ErrorsOf("grab"), "162,2,1 166,2,1 165,2,1"
   -- (these try a list, and take the words as parameters if it is none)
   TestAssertIs "copy, nothing after and", _ErrorsOf("copy button 1 and"), \
         "114,2,13 265,2,6 394,2,13 395,2,13 166,2,13 165,2,13"
   TestAssertIs "group, and twice", _ErrorsOf("group button 1 and and button 2"), \
         "112,2,16,and 265,2,7 394,2,16,and 395,2,16,and 166,2,16,and 165,2,16,and"
end TestWhatDoesNotCompile

on TestWhatCompiles
   local tStatement
   repeat for each line tStatement in "select button 1 and button 2" & return & \
         "select text of field 1 and field 2" & return & \
         "group button 1 and field 2 and graphic 3" & return & "group" & return & "group and" & return & \
         "delete" & return & "delete button 1,2" & return & \
         "copy" & return & "copy button 1 and card 2" & return & "copy button 1 and button 2 to card 2" & return & \
         "cut button 1 and card 2" & return & "disable button 1 and button 2" & return & "grab button 1 and button 2" & return & \
         "if true then select button 1 and button 2 else beep"
      TestAssertIs tStatement, _ErrorsOf(tStatement), empty
   end repeat
end TestWhatCompiles
