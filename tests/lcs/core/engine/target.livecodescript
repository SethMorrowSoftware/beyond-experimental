script "CoreEngineTarget"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2016 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

on TestSetup
   create button "script"
   set the script of button "script" to "on doSomething; delete the target; pass doSomething; end doSomething"

   create button "test"
end TestSetup

on TestDeleteTargetInFrontScript
   insert the script of button "script" into front
   dispatch "doSomething" to button "test"
   TestAssert "Delete target in frontscript", there is no button "test"
   TestAssert "Delete target in frontscript blocks message", it is "handled"
   remove the script of button "script" from front
end TestDeleteTargetInFrontScript

on TestDeleteTargetInBackScript
   insert the script of button "script" into back
   dispatch "doSomething" to button "test"
   TestAssert "Delete target in backscript", there is no button "test"
   TestAssert "Delete target in backscript blocks message", it is "handled"
   remove the script of button "script" from back
end TestDeleteTargetInBackScript

on TestDeleteTargetInBehavior
   set the behavior of button "test" to the long id of button "script"
   TestAssertThrow "Delete target in behavior", "__TestDeleteTarget", \
      the long id me, "EE_OBJECT_CANTREMOVE"
   set the behavior of button "test" to empty
end TestDeleteTargetInBehavior

on TestDeleteTargetInOwner
   set the script of the owner of btn "test" to "on doSomething; delete the target; pass doSomething; end doSomething"
   dispatch "doSomething" to button "test"
   TestAssert "Delete target in owner", there is no button "test"
   TestAssert "Delete target in owner blocks message", it is "handled"
end TestDeleteTargetInOwner

-- What each of these runs has the button as its target, and the handler that says it has
-- its own again afterwards
local sTargets

on NoteTheTarget
   put the target & comma after sTargets
end NoteTheTarget

function NotedTarget
   put the target & comma after sTargets
end NotedTarget

on __HaveOtherTargets
   local tStatement, tOwn, tExpected
   put the target into tOwn
   repeat for each line tStatement in \
         "send 'NoteTheTarget' to button 'test'" & return & \
         "dispatch 'NoteTheTarget' to button 'test'" & return & \
         "dispatch function 'NotedTarget' to button 'test'" & return & \
         "get the notedProperty of button 'test'" & return & \
         "set the notedProperty of button 'test' to 1" & return & \
         "set the name of button 'test' to 'other'; set the name of button 'other' to 'test'" & return & \
         "send 'SendMore' to button 'test'"
      replace "'" with quote in tStatement
      put empty into sTargets
      do tStatement
      put "button" && quote & "test" & quote & comma into tExpected
      if tStatement contains "SendMore" then
         put "button" && quote & "script" & quote & comma before tExpected
         put "button" && quote & "script" & quote & comma after tExpected
         put "button" && quote & "test" & quote & comma before tExpected
         put "button" && quote & "test" & quote & comma after tExpected
      else if tStatement contains "other" then
         put "button" && quote & "other" & quote & comma before tExpected
      end if
      TestAssertIs tStatement, sTargets, tExpected
      TestAssertIs "   and the target is this handler's again", the target, tOwn
   end repeat
end __HaveOtherTargets

on TestTheTargetIsBackAfterwards
   local tScript
   -- (The script of the card says it, so that it is not the object that the message is for)
   put "getProp notedProperty; NoteTheTarget; pass notedProperty; end notedProperty" & return after tScript
   put "setProp notedProperty pValue; NoteTheTarget; pass notedProperty; end notedProperty" & return after tScript
   put "on nameChanged; NoteTheTarget; end nameChanged" & return after tScript
   put "on SendMore; NoteTheTarget; send 'SendBack' to button 'script'; NoteTheTarget; end SendMore" & return after tScript
   put "on SendBack; NoteTheTarget; dispatch 'NoteTheTarget' to button 'test'; NoteTheTarget; end SendBack" & return after tScript
   replace "'" with quote in tScript
   set the script of the owner of button "test" to tScript
   set the script of button "script" to empty
   insert the script of me into back
   dispatch "__HaveOtherTargets" to me
   remove the script of me from back
   set the script of the owner of button "test" to empty
end TestTheTargetIsBackAfterwards

on DeleteTheTarget
   delete button "test"
   put the target & comma after sTargets
end DeleteTheTarget

on __DeleteAnotherTarget
   local tOwn, tHow
   put the target into tOwn
   repeat for each item tHow in "send,dispatch"
      put empty into sTargets
      if there is no button "test" then create button "test"
      do tHow && quote & "DeleteTheTarget" & quote && "to button" && quote & "test" & quote
      TestAssertIs tHow && "and the target is deleted: there is none then", sTargets, comma
      TestAssertIs "   and it is this handler's again", the target, tOwn
   end repeat
end __DeleteAnotherTarget

on TestADeletedTarget
   insert the script of me into back
   dispatch "__DeleteAnotherTarget" to me
   remove the script of me from back
end TestADeletedTarget

/**/

on __TestDeleteTarget
   send "doSomething" to button "test"
end __TestDeleteTarget
