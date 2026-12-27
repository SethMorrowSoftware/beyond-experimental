script "CoreInterfaceSharedGroupInAStatement"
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

-- A group that several cards share stays when one of the cards goes. So when a function in a
-- statement deletes the card, the object that the statement is about ("button f() of group x
-- of card 1") can be there and be on no card that the statement knows.

local sDo, sCalls

private command _Setup
   _TearDown
   create stack "SharedInAStatement"
   set the defaultStack to "SharedInAStatement"
   set the name of card 1 to "One"
   create button "Button"
   select button "Button"
   group
   set the name of it to "Group"
   set the backgroundBehavior of group "Group" to true
   create field "Field" in group "Group"
   create button "Last"
   create card "Two"
   go card 1
   choose browse tool
   put 0 into sCalls
end _Setup

private command _TearDown
   choose browse tool
   set the relayerGroupedControls to false
   if there is a stack "SharedInAStatement" then
      delete stack "SharedInAStatement"
   end if
end _TearDown

-- Gives what it is given, and does sDo at the first call
function Given pValue
   add 1 to sCalls
   if sCalls is 1 then
      do sDo
   end if
   return pValue
end Given

-- What a statement ends in: its error, or "none"
private function _ErrorOf pStatement, pDo
   local tError
   _Setup
   replace "@" with "group 'Group' of card 'One' of stack 'SharedInAStatement'" in pStatement
   replace "'" with quote in pStatement
   replace "'" with quote in pDo
   put pDo into sDo
   try
      do pStatement
   catch tError
      return tError
   end try
   return "none"
end _ErrorOf

private command _CheckError pStatement, pDo, pError
   local tError, tMatches
   put _ErrorOf(pStatement, pDo) into tError
   if pError is "none" then
      TestAssertIs pStatement, line 1 of tError, "none"
   else
      put tError is not "none" and TestErrorMatches(tError, pError) into tMatches
      TestAssert pStatement && "is the error" && pError, tMatches
      if not tMatches then
         TestDiagnostic line 1 of tError
      end if
   end if
end _CheckError

private command _CheckAll pDo, pWhichError
   local tStatement, tStatements
   -- What each ends in when the card is there, and when it is not
   put "none EE_CHUNK_NOCARD get the number of button Given('Button') of @" & return after tStatements
   put "none EE_CHUNK_NOCARD get the layer of button Given('Button') of @" & return after tStatements
   put "EE_OBJECT_BADRELAYER EE_OBJECT_BADRELAYER set the layer of button Given('Button') of @ to 2" & return after tStatements
   put "none EE_OBJECT_BADRELAYER set the relayerGroupedControls to true; set the layer of button Given('Button') of @ to 2" & return after tStatements
   put "none none select field 'Field' of @; set the disabled of field Given('Field') of @ to true" & return after tStatements
   put "none EE_RELAYER_NOTARGET relayer button 'Button' of @ before layer Given(4)" & return after tStatements
   put "none EE_RELAYER_NOTARGET relayer button Given('Button') of @ before layer 1" & return after tStatements
   put "none EE_RELAYER_CARDNOTSAME relayer button Given('Button') of @ to front of owner" & return after tStatements
   put "none none set the loc of button Given('Button') of @ to 20,20" & return after tStatements
   put "none none get the short name of the owner of button Given('Button') of @" & return after tStatements
   repeat for each line tStatement in tStatements
      _CheckError word 3 to -1 of tStatement, pDo, word pWhichError of tStatement
      TestAssertIs "the group is there", there is a group "Group" of card "Two" of stack "SharedInAStatement", true
   end repeat
   _TearDown
end _CheckAll

on TestStatementsAboutASharedGroup
   _CheckAll "get 1", 1
end TestStatementsAboutASharedGroup

on TestAFunctionDeletesTheCardOfASharedGroup
   _CheckAll "delete card 'One' of stack 'SharedInAStatement'", 2
end TestAFunctionDeletesTheCardOfASharedGroup

on TestAFunctionUngroupsWhatIsRelayered
   _CheckError "relayer @ after button Given('Last') of card 'One' of stack 'SharedInAStatement'", \
         "ungroup group 'Group' of card 'One' of stack 'SharedInAStatement'", "EE_RELAYER_SOURCENOTCONTROL"
   TestAssertIs "the controls stay", the number of controls of card "One" of stack "SharedInAStatement", 3
   TestAssertIs "there is no group", the number of groups of card "One" of stack "SharedInAStatement", 0
   _TearDown
end TestAFunctionUngroupsWhatIsRelayered
