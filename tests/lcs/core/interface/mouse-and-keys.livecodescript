script "CoreInterfaceMouseAndKeys"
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

-- What scripts hear of the mouse and of the modifier keys: the stack that the
-- mouse is in (the mouseStack), the stack and the place clicked last (the
-- clickStack and the clickLoc) and the keys that are down. The commands
-- click, drag and type tell the objects of a mouse and of keys that are not
-- there: what the handlers see meanwhile, and what is so again after them.
--
-- The stack "Mouse" has the button "one" and the field "two". Its script
-- writes down each message with what the functions say at that time.

constant kStack = "Mouse"
constant kOther = "Mouse other"
constant kMenu = "Mouse menu"

global gMouseLog

on TestSetup
   TestSkipIfNot "ui"
   put empty into gMouseLog
   lock messages
   _MakeStack kOther, "350,50,650,250"
   _MakeStack kStack, "20,50,320,250"
   set the defaultStack to kStack
   choose browse tool
   unlock messages
end TestSetup

on TestTeardown
   lock messages
   set the dragSpeed to 0
   if there is a stack kOther then delete stack kOther
   if there is a stack kStack then delete stack kStack
   if there is a stack kMenu then delete stack kMenu
   unlock messages
end TestTeardown

private command _MakeStack pName, pRect
   create stack pName
   set the defaultStack to pName
   set the rect of stack pName to pRect
   create button "one"
   set the rect of button "one" to 20,20,120,60
   create field "two"
   set the rect of field "two" to 20,80,200,140
   set the text of field "two" to "alpha beta"
   set the lockText of field "two" to true
   set the script of stack pName to _StackScript()
end _MakeStack

-- For each message a line: its name, the object that got it, and with the word
-- of the uNote of the stack what the functions say
private function _StackScript
   local tScript, tMessage
   put "global gMouseLog" into tScript
   repeat for each item tMessage in "mouseDown,mouseUp,mouseRelease,mouseMove,mouseEnter,mouseLeave,rawKeyDown,rawKeyUp"
      put return & "on" && tMessage && "pOne, pTwo" & return & \
            "_Note" && quote & tMessage & quote & return & \
            "pass" && tMessage & return & \
            "end" && tMessage after tScript
   end repeat
   put return & "command _Note pMessage" & return & \
         "put pMessage && the short name of the target & _Now(the uNote of me) & return after gMouseLog" & return & \
         "if pMessage is the uDoAt of me then" & return & \
         "set the uDoAt of me to empty" & return & \
         "do the uDo of me" & return & \
         "end if" & return & \
         "end _Note" & return after tScript
   put "function _Now pWhat" & return & \
         "local tNow, tKey" & return & \
         "switch pWhat" & return & \
         "case" && quote & "click" & quote & return & \
         "return" && quote & ":" & quote && "&& the clickLoc && the clickStack" & return & \
         "case" && quote & "mouse" & quote & return & \
         "return" && quote & ":" & quote && "&& the mouseStack && the mouseControl" & return & \
         "case" && quote & "keys" & quote & return & \
         "put" && quote & ":" & quote && "into tNow" & return & \
         "repeat for each item tKey in" && quote & "shiftKey,optionKey,commandKey" & quote & return & \
         "if value(tKey &" && quote & "()" & quote & ") is" && quote & "down" & quote && "then put space & tKey after tNow" & return & \
         "end repeat" & return & \
         "return tNow" & return & \
         "end switch" & return & \
         "end _Now" after tScript
   return tScript
end _StackScript

-- What was written down since the last time, on one line. With pMessages only
-- the lines of those messages.
private function _Log pMessages
   local tLog, tLine
   repeat for each line tLine in gMouseLog
      if pMessages is empty or word 1 of tLine is among the items of pMessages then
         put tLine & "; " after tLog
      end if
   end repeat
   put empty into gMouseLog
   replace quote with empty in tLog
   return char 1 to -3 of tLog
end _Log

private command _Check pDescription, pMessages, pExpected
   TestAssertIs pDescription, _Log(pMessages), pExpected
end _Check

-- In a handler of the stack's script for pMessage, once
private command _DoAt pMessage, pWhat
   set the uDo of stack kStack to pWhat
   set the uDoAt of stack kStack to pMessage
end _DoAt

-- The place clicked last, and the name of the stack
private function _Click
   local tClick
   put the clickLoc && the clickStack into tClick
   replace quote with empty in tClick
   return tClick
end _Click

-- The keys that are down, by both kinds of functions
private function _Keys
   return the shiftKey && the optionKey && the commandKey && \
         the eventShiftKey && the eventOptionKey && the eventCommandKey
end _Keys

on TestClickTellsTheObjectsOfTheMouse
   set the defaultStack to kStack
   click at 60,40
   _Check "a button", empty, \
         "mouseEnter one; mouseMove one; mouseDown one; mouseUp one; mouseMove one"
   click button 3 at 100,110
   _Check "a field, with another button of the mouse", empty, \
         "mouseLeave one; mouseEnter two; mouseMove two; mouseDown two; mouseUp two; mouseMove two"
end TestClickTellsTheObjectsOfTheMouse

on TestClickLocIsThePlaceClickedLast
   set the defaultStack to kStack
   click at 100,110
   get _Log()
   set the uNote of stack kStack to "click"
   click at 60,40
   -- (the mouseDown had the place of the click before, where that of a real one has its own)
   _Check "the new place is known when the button goes down", "mouseDown,mouseUp", \
         "mouseDown one: 60,40 stack Mouse; mouseUp one: 60,40 stack Mouse"
   TestAssertIs "and after the click", _Click(), "60,40 stack Mouse"
   TestAssertIs "the clickH and the clickV", the clickH & "," & the clickV, "60,40"

   set the defaultStack to kOther
   TestAssertIs "it is that stack's place, whatever the defaultStack is", _Click(), "60,40 stack Mouse"
   click at 5,6
   TestAssertIs "a click in another stack", _Click(), "5,6 stack Mouse other"
   set the defaultStack to kStack
   click at -7,-8
   TestAssertIs "outside of the stack's window", _Click(), "-7,-8 stack Mouse"

   set the dragSpeed to 0
   drag from 60,40 to 70,50
   type "a"
   TestAssertIs "drag and type leave it", _Click(), "-7,-8 stack Mouse"
end TestClickLocIsThePlaceClickedLast

-- While it lasts the clickLoc is where the button went down. It was still the place of
-- the click before the drag, as it is after it
on TestClickLocDuringADrag
   local tSpeed
   repeat for each item tSpeed in "0,2000"
      set the dragSpeed to tSpeed
      set the defaultStack to kOther
      click at 5,6
      set the defaultStack to kStack
      get _Log()
      set the uNote of stack kStack to "click"
      drag from 60,40 to 70,50
      _Check "the button goes down and up, dragSpeed" && tSpeed, "mouseDown,mouseUp", \
            "mouseDown one: 60,40 stack Mouse; mouseUp one: 60,40 stack Mouse"
      TestAssertIs "and after the drag", _Click(), "5,6 stack Mouse other"

      _DoAt "mouseDown", "click at 100,110"
      drag from 60,40 to 70,50
      TestAssertIs "a click in its middle stays", _Click(), "100,110 stack Mouse"
   end repeat
   set the dragSpeed to 0
end TestClickLocDuringADrag

on TestClickStackUntilItIsClosed
   set the defaultStack to kStack
   click at 60,40
   close stack kOther
   TestAssertIs "another stack closes", _Click(), "60,40 stack Mouse"
   close stack kStack
   TestAssertIs "the stack closes: the place stays", _Click(), "60,40 "
   open stack kStack
   TestAssertIs "and it opens again", _Click(), "60,40 "

   set the defaultStack to kStack
   click at 60,40
   set the defaultStack to the short name of me
   delete stack kStack
   TestAssertIs "the stack is deleted", _Click(), "60,40 "
end TestClickStackUntilItIsClosed

on TestMouseStackDuringAClick
   local tBefore, tControl
   set the defaultStack to kStack
   put the mouseStack into tBefore
   put the mouseControl into tControl
   set the uNote of stack kStack to "mouse"
   click at 60,40
   _Check "the mouse is in the stack and in the button", "mouseDown,mouseUp", \
         "mouseDown one: Mouse control 1; mouseUp one: Mouse control 1"
   click at 100,110
   _Check "or in the field", "mouseDown,mouseUp", \
         "mouseDown two: Mouse control 2; mouseUp two: Mouse control 2"
   TestAssertIs "afterwards it is where it was", the mouseStack & comma & the mouseControl, \
         tBefore & comma & tControl

   set the dragSpeed to 0
   drag from 60,40 to 70,50
   _Check "a drag does not say that the mouse is in the stack", "mouseDown,mouseUp", \
         replaceText("mouseDown one: X; mouseUp one: X", "X", tBefore && tControl)
   TestAssertIs "after the drag", the mouseStack & comma & the mouseControl, \
         tBefore & comma & tControl
end TestMouseStackDuringAClick

-- What a script hears of the keys that are held. A phone has no such keys, and the engine
-- says there that none is held, whatever a script has added to a click
private function _Held pKeys
   if the platform is among the items of "android,iphone" then
      return empty
   end if
   return space & pKeys
end _Held

on TestKeysOfAClick
   local tBefore
   set the defaultStack to kStack
   set the uNote of stack kStack to "keys"
   put _Keys() into tBefore
   click at 60,40 with shiftKey
   _Check "one key", "mouseDown,mouseUp", "mouseDown one:" & _Held("shiftKey") & "; mouseUp one:" & _Held("shiftKey")
   click button 2 at 60,40 with commandKey, optionKey
   _Check "two", "mouseDown,mouseUp", \
         "mouseDown one:" & _Held("optionKey commandKey") & "; mouseUp one:" & _Held("optionKey commandKey")
   click at 60,40
   _Check "none", "mouseDown,mouseUp", "mouseDown one:; mouseUp one:"
   TestAssertIs "after the clicks", _Keys(), tBefore
end TestKeysOfAClick

on TestKeysOfADragAndOfType
   local tBefore, tSpeed
   set the defaultStack to kStack
   set the uNote of stack kStack to "keys"
   put _Keys() into tBefore
   repeat for each item tSpeed in "0,5000"
      set the dragSpeed to tSpeed
      drag from 60,40 to 70,50 with optionKey
      _Check "a drag with one key, the dragSpeed" && tSpeed, "mouseDown,mouseUp", \
            "mouseDown one:" & _Held("optionKey") & "; mouseUp one:" & _Held("optionKey")
      drag button 2 from 60,40 to 70,50
      _Check "with none, the dragSpeed" && tSpeed, "mouseDown,mouseUp", \
            "mouseDown one:; mouseUp one:"
      TestAssertIs "after the drags, the dragSpeed" && tSpeed, _Keys(), tBefore
   end repeat

   focus on button "one"
   type "a" with shiftKey, commandKey
   _Check "type with two", empty, \
         "rawKeyDown one:" & _Held("shiftKey commandKey") & "; rawKeyUp one:" & _Held("shiftKey commandKey")
   type "a"
   _Check "with none", empty, "rawKeyDown one:; rawKeyUp one:"
   TestAssertIs "after typing", _Keys(), tBefore
end TestKeysOfADragAndOfType

on TestDragTellsTheObjectsOfTheMouse
   local tSpeed
   set the defaultStack to kStack
   repeat for each item tSpeed in "0,5000"
      set the dragSpeed to tSpeed
      drag from 60,40 to 70,50
      _Check "in a button, the dragSpeed" && tSpeed, "mouseDown,mouseUp,mouseRelease", \
            "mouseDown one; mouseUp one"
      drag from 60,40 to 250,150
      _Check "out of it, the dragSpeed" && tSpeed, "mouseDown,mouseUp,mouseRelease", \
            "mouseDown one; mouseRelease one"
   end repeat
end TestDragTellsTheObjectsOfTheMouse

-- A handler of the messages of a click clicks, drags and types itself. After
-- that the outer click goes on where it was.
on TestClickInAHandlerOfAClick
   set the defaultStack to kStack
   set the uNote of stack kStack to "mouse"
   _DoAt "mouseUp", "click at 100,110"
   click at 60,40
   _Check "a click: the mouse comes back to the button", "mouseDown,mouseUp,mouseEnter", \
         "mouseEnter one: Mouse control 1; mouseDown one: Mouse control 1; " & \
         "mouseUp one: Mouse control 1; " & \
         "mouseEnter two: Mouse control 2; mouseDown two: Mouse control 2; " & \
         "mouseUp two: Mouse control 2; mouseEnter one: Mouse control 1"
   TestAssertIs "the place is that of the inner click", _Click(), "100,110 stack Mouse"

   set the uNote of stack kStack to empty
   _DoAt "mouseDown", "type " & quote & "z" & quote & " with optionKey" & return & \
         "set the uKeys of me to the eventOptionKey && the eventShiftKey"
   click at 60,40 with shiftKey
   TestAssertIs "type: the keys of the click are down again", \
         the uKeys of stack kStack, "up down"
   TestAssertIs "and up after the click", the eventOptionKey && the eventShiftKey, "up up"

   _DoAt "mouseDown", "click button 2 at 100,110 with optionKey" & return & \
         "set the uKeys of me to the eventOptionKey && the eventShiftKey"
   click at 60,40 with shiftKey
   TestAssertIs "a click: the same", the uKeys of stack kStack, "up down"

   _DoAt "mouseDown", "drag from 100,110 to 110,120 with optionKey" & return & \
         "set the uKeys of me to the eventOptionKey && the eventShiftKey"
   click at 60,40 with shiftKey
   TestAssertIs "a drag: the same", the uKeys of stack kStack, "up down"
   TestAssertIs "and up after the click", the eventOptionKey && the eventShiftKey, "up up"
end TestClickInAHandlerOfAClick

on TestStackClosesDuringAClick
   local tMessage, tAct
   repeat for each item tAct in "close,delete"
      repeat for each item tMessage in "mouseEnter,mouseMove,mouseDown,mouseUp"
         if there is no stack kStack then _MakeStack kStack, "20,50,320,250"
         open stack kStack
         set the defaultStack to kOther
         click at 250,150
         set the defaultStack to kStack
         click at 250,150
         _DoAt tMessage, "set the defaultStack to" && quote & kOther & quote & return & \
               tAct && "stack" && quote & kStack & quote
         click at 60,40
         TestAssert tAct && "at" && tMessage & ": the mouse is not in it", \
               the mouseStack is not kStack
         TestAssert tAct && "at" && tMessage & ": the keys are up", \
               the eventShiftKey is "up"
         set the defaultStack to kOther
         get _Log()
         click at 60,40
         _Check tAct && "at" && tMessage & ": the other stack can be clicked", \
               "mouseDown,mouseUp", "mouseDown one; mouseUp one"
         TestAssertIs tAct && "at" && tMessage & ": and says so", \
               _Click(), "60,40 stack Mouse other"
      end repeat
   end repeat
end TestStackClosesDuringAClick

-- The menu of a button opens where the mouse is, or at the place that popup
-- names: from then on the mouse is there for the engine
on TestPopupAtAPlace
   local tPlace, tMenuPlace, tFirst, tScreen
   -- (A stack that is a menu covers all of a phone's screen: it is beside nothing, and a click
   -- is always in it)
   TestSkipIf "mobile"
   create stack kMenu
   set the rect of stack kMenu to 400,300,460,340
   close stack kMenu
   set the defaultStack to kStack
   set the style of button "one" to "menu"
   set the menuMode of button "one" to "popup"
   set the menuName of button "one" to kMenu
   repeat for each line tPlace in "50,60" & return & "130,90"
      popup button "one" at tPlace
      TestAssert "the menu is open" && tPlace, the openStacks contains kMenu
      put the topLeft of stack kMenu into tMenuPlace
      click at 250,150
      TestAssert "a click elsewhere closes it" && tPlace, not (the openStacks contains kMenu)
      put globalLoc(tPlace) into tScreen
      put item 1 of tMenuPlace - item 1 of tScreen, item 2 of tMenuPlace - item 2 of tScreen into tMenuPlace
      if tFirst is empty then put tMenuPlace into tFirst
      TestAssertIs "it opens beside the place" && tPlace, tMenuPlace, tFirst
   end repeat
end TestPopupAtAPlace
