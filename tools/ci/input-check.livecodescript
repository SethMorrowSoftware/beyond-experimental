script "InputCheck"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- The part of tools/ci/input_check.py that runs in the engine: a window with
-- fields, buttons and a menu, and a note of each message that a key, the mouse or
-- the focus sends. clipboard-exchange-check.livecodescript does the steps of the
-- check, and uses this as a library.

constant kMessages = "rawKeyDown,rawKeyUp,keyDown,keyUp,returnKey,enterKey,returnInField,enterInField,tabKey,arrowKey,functionKey,controlKeyDown,controlKeyUp,optionKeyDown,optionKeyUp,commandKeyDown,commandKeyUp,escapeKey,backspaceKey,deleteKey,cutKey,copyKey,pasteKey,undoKey,helpKey,mouseDown,mouseUp,mouseRelease,mouseDoubleDown,mouseDoubleUp,mouseEnter,mouseMove,mouseLeave,dragStart,dragEnd,dragEnter,dragLeave,dragDrop,openField,closeField,exitField,focusIn,focusOut,textChanged,menuPick,suspendStack,resumeStack,suspend,resume"

-- What has come, and when the last of it did
local sGot, sLast

-- Whether the two scripts of inputCheckTurns go on
local sTurns

on inputCheckStart
   local tScript, tMessage
   close stack "Exchange"
   create stack "Input"
   set the rect of stack "Input" to 100,100,500,400
   set the title of stack "Input" to "Input"
   set the defaultStack to "Input"
   set the name of card 1 of stack "Input" to "card"
   create field "one"
   set the rect of field "one" to 10,10,190,40
   create field "two"
   set the rect of field "two" to 10,50,190,150
   set the text of field "two" to "Some words that can be clicked." & return & "And a second line."
   create button "push"
   set the rect of button "push" to 210,10,290,40
   create button "other"
   set the rect of button "other" to 300,10,390,40
   create graphic "drawn"
   set the style of graphic "drawn" to "rectangle"
   set the rect of graphic "drawn" to 210,60,390,150
   set the opaque of graphic "drawn" to true
   create button "menu"
   set the style of button "menu" to "menu"
   set the menuMode of button "menu" to "pulldown"
   set the text of button "menu" to "One" & return & "Two" & return & "Three/T"
   set the rect of button "menu" to 210,160,290,190

   -- (a front script, which sees each message before the control has it)
   create invisible stack "Messages"
   repeat for each item tMessage in kMessages
      put "on " & tMessage & " p1, p2" & return & \
            "inputCheckNote " & quote & tMessage & quote & ", the short name of the target, p1, p2" & return & \
            "pass " & tMessage & return & "end " & tMessage & return after tScript
   end repeat
   set the script of stack "Messages" to tScript
   insert the script of stack "Messages" into front
   set the defaultStack to "Input"
   go stack "Input"
   put the milliseconds into sLast
end inputCheckStart

-- A line for a message: its name and parameters, who gets it, the modifier keys
-- that are down, and for the mouse where it is and whether it is down
on inputCheckNote pMessage, pTarget, p1, p2
   local tKeys, tLine
   put pMessage & "(" & shown(p1) into tLine
   if p2 is not empty then put "," & shown(p2) after tLine
   put ")" && pTarget after tLine
   if the shiftKey is down then put " shift" after tKeys
   if the controlKey is down then put " control" after tKeys
   if the altKey is down then put " alt" after tKeys
   if the commandKey is down then put " command" after tKeys
   if the capsLockKey is down then put " capsLock" after tKeys
   if tKeys is not empty then put " [" & char 2 to -1 of tKeys & "]" after tLine
   if pMessage begins with "mouse" or pMessage begins with "drag" then
      put " at" && the mouseLoc after tLine
      if the clickLoc is not the mouseLoc then put ", clicked at" && the clickLoc after tLine
      if the mouse is down then put ", down" after tLine
   end if
   put tLine & return after sGot
   put the milliseconds into sLast
end inputCheckNote

-- A line that a step of the check writes among the messages
on inputCheckSay pText
   if pText is empty then put "(nothing)" into pText
   put shown(pText) & return after sGot
end inputCheckSay

-- Waits until nothing has come for a moment
on inputCheckSettle
   put the milliseconds into sLast
   repeat until the milliseconds - sLast > 150
      wait 10 milliseconds with messages
   end repeat
end inputCheckSettle

-- What has come since the last time, once nothing comes any more
function inputCheckGot
   local tGot
   inputCheckSettle
   put sGot into tGot
   put empty into sGot
   if tGot is not empty then delete the last char of tGot
   return tGot
end inputCheckGot

-- Another window of the engine, beside the first
on inputCheckSecond
   create stack "Second"
   set the rect of stack "Second" to 520,100,640,200
   set the title of stack "Second" to "Second"
   go stack "Second"
   set the defaultStack to "Input"
end inputCheckSecond

on inputCheckNoSecond
   delete stack "Second"
   set the defaultStack to "Input"
end inputCheckNoSecond

-- Another stack, which a mouseDown handler shows in the window of the first
on inputCheckThird
   create invisible stack "Third"
   set the rect of stack "Third" to the rect of stack "Input"
   set the name of card 1 of stack "Third" to "third"
   set the defaultStack to "Input"
   set the script of button "push" to "on mouseDown" & return & \
         "go stack " & quote & "Third" & quote & " in window " & quote & "Input" & quote & return & "end mouseDown"
end inputCheckThird

on inputCheckNoThird
   go stack "Input" in window "Third"
   set the script of button "push" of stack "Input" to empty
   delete stack "Third"
   set the defaultStack to "Input"
end inputCheckNoThird

-- The keys that are down, where asking for them can fail
on inputCheckKeys
   try
      inputCheckSay the keysDown
   catch tError
      inputCheckSay "the keysDown is an error"
   end try
end inputCheckKeys

-- Scripts that are busy while something is typed or clicked: one that does not look,
-- one that waits without messages, one that has it thrown away, one that looks for
-- itself what the mouse and the keys do, as those with "repeat while the mouse is
-- down", and one that waits for the mouse

on inputCheckBusy
   local tEnd
   inputCheckSay "busy"
   put the milliseconds + 1500 into tEnd
   repeat until the milliseconds > tEnd
   end repeat
   inputCheckSay "no longer busy"
end inputCheckBusy

-- Two scripts that send themselves the next message each time, as animations do, and take
-- longer than they leave in between
on inputCheckTurns
   put true into sTurns
   send "inputCheckTurn 1" to me in 1 millisecond
   send "inputCheckTurn 2" to me in 1 millisecond
end inputCheckTurns

on inputCheckTurn pWhich
   local tEnd
   if not sTurns then exit inputCheckTurn
   put the milliseconds + 20 into tEnd
   repeat until the milliseconds > tEnd
   end repeat
   send "inputCheckTurn" && pWhich to me in 1 millisecond
end inputCheckTurn

on inputCheckNoTurns
   put false into sTurns
   inputCheckSay "no more turns"
end inputCheckNoTurns

on inputCheckHold
   inputCheckSay "waits"
   wait 1500 milliseconds
   inputCheckSay "waits no longer"
end inputCheckHold

on inputCheckFlush
   local tEnd
   inputCheckSay "busy"
   put the milliseconds + 1500 into tEnd
   repeat until the milliseconds > tEnd
   end repeat
   get flushEvents("all")
   inputCheckSay "no longer busy"
end inputCheckFlush

on inputCheckLook
   local tEnd, tNow, tBefore, tSaid
   -- (the mouseLoc is a place in that one)
   set the defaultStack to "Input"
   inputCheckSay "looks"
   put the milliseconds + 1500 into tEnd
   repeat until the milliseconds > tEnd
      put "the mouse is" && the mouse && "at" && the mouseLoc & ", its buttons" && \
            mouse(1) && mouse(2) && mouse(3) & ", the keys" && the keysDown & ", Shift" && the shiftKey into tNow
      -- (something can change between the first and the last of these)
      if tNow is tBefore and tNow is not tSaid then
         inputCheckSay tNow
         put tNow into tSaid
         -- (it looks until nothing changes any more: how long it takes until
         -- all is done is a matter of how busy the computer is)
         put the milliseconds + 1500 into tEnd
      end if
      put tNow into tBefore
   end repeat
   inputCheckSay "looks no longer"
end inputCheckLook

on inputCheckWait
   local tEnd
   set the defaultStack to "Input"
   inputCheckSay "waits"
   put the milliseconds + 3000 into tEnd
   wait until the mouse is down or the milliseconds > tEnd
   inputCheckSay "the mouse is" && the mouse && "at" && the mouseLoc
   wait until the mouse is up or the milliseconds > tEnd
   inputCheckSay "the mouse is" && the mouse
   wait until the mouseClick or the milliseconds > tEnd
   inputCheckSay "the mouseClick is no longer looked for, and it was" && (the milliseconds <= tEnd)
end inputCheckWait

private function shown pText
   local tShown, tChar
   repeat for each codeunit tChar in pText
      if codepointToNum(tChar) < 32 or codepointToNum(tChar) > 126 then
         put "<" & codepointToNum(tChar) & ">" after tShown
      else
         put tChar after tShown
      end if
   end repeat
   return tShown
end shown
