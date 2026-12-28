script "CoreInterfaceMouseMessages"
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

-- Which objects get the messages of the mouse, in which order, as it goes from
-- one to the next: on the card, in a group and in a group in a group, with the
-- browse and the pointer tool. And what a handler of these messages can do to
-- the object that the mouse is over, its group, its card and its stack: several
-- of these hung the engine or ended it. (0.2.9 for Linux)

-- What was told since the last time: the message without its "mouse", and the object
local sTold

-- What a handler of sMessage does the first time that it comes
local sMessage, sWhat

-- Settings that are not the stack's
local sSettings

-- How many cases there were (a phone takes one in eleven: TestTakesCase)
local sCases

on Told pMessage, pId
   if there is a control id pId of card 1 of stack "Mouse Messages" then
      put pMessage && the short name of control id pId of card 1 of stack "Mouse Messages" & "; " after sTold
   else
      put pMessage && "card; " after sTold
   end if
   if pMessage is sMessage and sWhat is not empty then
      local tWhat
      put sWhat into tWhat
      put empty into sWhat
      put the short id of button "a" of card 1 of stack "Mouse Messages" into sMessage
      if there is a control id pId of card 1 of stack "Mouse Messages" then
         put pId into sMessage
      end if
      set the defaultStack to "Mouse Messages"
      replace "$" with "control id" && sMessage in tWhat
      do tWhat
   end if
end Told

-- A handler that says who got the message
private function _Handler pMessage
   return "on mouse" & pMessage & return & \
         "send" && quote & "Told" && pMessage & "," & quote && "& the short id of the target to" && the long id of me & return & \
         "end mouse" & pMessage & return
end _Handler

-- The buttons a, b and over (which is over a part of b), the group g with the buttons
-- g1 and g2, and the group n with the button n3 and the group m, which has n1 and n2
private command _Make
   local tScript, tMessage
   _Unmake
   set the selectGroupedControls to true
   set the relayerGroupedControls to false
   create stack "Mouse Messages"
   set the defaultStack to "Mouse Messages"
   set the rect of stack "Mouse Messages" to 100,100,500,400
   _Button "a", 10, 10
   _Button "b", 70, 10
   _Button "over", 100, 10
   _Button "g1", 200, 100
   _Button "g2", 200, 130
   group button "g1" and button "g2"
   set the name of it to "g"
   _Button "n1", 300, 100
   _Button "n2", 300, 130
   group button "n1" and button "n2"
   set the name of it to "m"
   _Button "n3", 300, 160
   group group "m" and button "n3"
   set the name of it to "n"
   create card
   _Button "d", 10, 10
   go card 1
   select empty
   repeat for each item tMessage in "enter,move,leave,down,up,release"
      put _Handler(tMessage) after tScript
   end repeat
   set the script of stack "Mouse Messages" to tScript
   choose browse tool
   set the grid to false
   put empty into sTold
   put empty into sMessage
end _Make

private command _Button pName, pLeft, pTop
   set the defaultStack to "Mouse Messages"
   create button pName
   set the rect of button pName to pLeft, pTop, pLeft + 40, pTop + 20
end _Button

private command _Unmake
   put empty into sWhat
   if there is a stack "Mouse Messages" then
      delete stack "Mouse Messages"
   end if
end _Unmake

-- The mouse goes to each of these places, and its button is pressed there
private command _Click pPlaces
   local tPlace
   repeat for each line tPlace in pPlaces
      if there is a stack "Mouse Messages" then
         if the mode of stack "Mouse Messages" is not 0 then
            set the defaultStack to "Mouse Messages"
            drag from tPlace to tPlace
         end if
      end if
   end repeat
end _Click

private function _Place pName
   switch pName
      case "a"
         return "20,20"
      case "b"
         return "80,20"
      case "over"
         return "120,20"
      case "g1"
         return "210,110"
      case "g2"
         return "210,140"
      case "g"
         return "210,125"
      case "n1"
         return "310,110"
      case "n3"
         return "310,170"
      case "card"
         return "390,290"
   end switch
end _Place

private function _Places pNames
   local tName, tPlaces
   repeat for each item tName in pNames
      put _Place(tName) & return after tPlaces
   end repeat
   return line 1 to -1 of tPlaces
end _Places

private command _Check pDescription, pExpected
   TestAssertIs pDescription, char 1 to -3 of sTold, pExpected
   put empty into sTold
end _Check

on TestSetup
   choose browse tool
   put the grid & comma & the selectGroupedControls & comma & the dragSpeed & comma & the relayerGroupedControls into sSettings
end TestSetup

on TestTeardown
   _Unmake
   choose browse tool
   set the grid to item 1 of sSettings
   set the selectGroupedControls to item 2 of sSettings
   set the dragSpeed to item 3 of sSettings
   set the relayerGroupedControls to item 4 of sSettings
end TestTeardown

------------------------------------------------------------------------------

on TestFromOneToTheNext
   _Make
   _Click _Places("a")
   _Check "a button", "enter a; move a; down a; move a; up a"
   _Click _Places("b")
   _Check "the next one, when the first has been left", "leave a; enter b; move b; down b; move b; up b"
   _Click _Places("over")
   _Check "one that is over it", "leave b; enter over; move over; down over; move over; up over"
   _Click _Places("card")
   _Check "the card", "leave over; move card; down card; move card; up card"
   _Click _Places("g1")
   _Check "one in a group", "enter g1; move g1; down g1; move g1; up g1"
   _Click _Places("g2")
   _Check "the next one in the group", "leave g1; enter g2; move g2; down g2; move g2; up g2"
   _Click _Places("n1")
   _Check "one in a group in another group", "leave g2; enter n1; move n1; down n1; move n1; up n1"
   _Click _Places("n3")
   _Check "one in that other group", "leave n1; enter n3; move n3; down n3; move n3; up n3"
   _Click _Places("g")
   _Check "between the controls of a group", "leave n3; move card; down card; move card; up card"
end TestFromOneToTheNext

-- With the pointer tool what is under the mouse hears of it before it is entered, and
-- its groups too
on TestFromOneToTheNextWithThePointerTool
   _Make
   choose pointer tool
   _Click _Places("a")
   _Check "a button", "move a; enter a; move a; down a; move a; up a"
   _Click _Places("b")
   _Check "the next one, before the first is left", "move b; leave a; enter b; move b; down b; move b; up b"
   _Click _Places("over")
   _Check "one that is over it", "move over; leave b; enter over; move over; down over; move over; up over"
   _Click _Places("card")
   _Check "the card", "leave over; move card; down card; move card; up card"
   _Click _Places("g1")
   _Check "one in a group", "move g; move g1; enter g1; move g1; down g1; move g1; up g1"
   _Click _Places("g2")
   _Check "the next one in the group", "move g; move g2; leave g1; enter g2; move g2; down g2; move g2; up g2"
   _Click _Places("n1")
   _Check "one in a group in another group", "leave g2; move n; move m; move n1; enter n1; move n1; down n1; move n1; up n1"
   _Click _Places("n3")
   _Check "one in that other group", "move n; move n3; leave n1; enter n3; move n3; down n3; move n3; up n3"
   _Click _Places("g")
   _Check "between the controls of a group", "leave n3; move card; down card; move card; up card"
end TestFromOneToTheNextWithThePointerTool

------------------------------------------------------------------------------

private function _Handled
   return "delete $" & return & \
         "do 'delete' && the long id of the owner of $" & return & \
         "delete group 'n'" & return & \
         "repeat while the number of controls > 0|delete control 1|end repeat" & return & \
         "delete card 1" & return & \
         "delete stack 'Mouse Messages'" & return & \
         "go card 2" & return & \
         "go card 2|go card 1" & return & \
         "close stack 'Mouse Messages'" & return & \
         "close stack 'Mouse Messages'|go stack 'Mouse Messages'" & return & \
         "hide $" & return & \
         "disable $" & return & \
         "set the topLeft of $ to 250,250" & return & \
         "group $ and button 'over'" & return & \
         "ungroup group 'g'" & return & \
         "set the layer of $ to top" & return & \
         "set the layer of $ to bottom" & return & \
         "relayer $ before button 'g2'" & return & \
         "relayer $ to front of card 1" & return & \
         "cut $|go card 2|paste" & return & \
         "create button 'more'|set the rect of button 'more' to the rect of $" & return & \
         "choose pointer tool" & return & \
         "choose browse tool" & return & \
         "start editing group 'g'" & return & \
         "start editing group 'g'|stop editing" & return & \
         "grab $" & return & \
         "drag from 390,290 to 390,290"
end _Handled

private function _Script pText
   replace "|" with return in pText
   replace "'" with quote in pText
   return pText
end _Script

-- The mouse goes through pPlaces, with a handler of pMessage. With pWaits what it
-- deletes leaves the memory at once
private command _Do pTool, pMessage, pHandled, pPlaces, pWaits
   _Make
   lock the clipboard
   set the relayerGroupedControls to true
   if pTool is "pointer" then
      choose pointer tool
   end if
   put pMessage into sMessage
   put _Script(pHandled) into sWhat
   if pWaits then
      put return & "wait 0 with messages" after sWhat
   end if
   try
      _Click _Places(pPlaces)
   end try
   unlock the clipboard
   put empty into sWhat
end _Do

-- The mouse goes on as before: a new button gets its messages
private command _CheckTheMouse pDescription
   if there is a stack "Mouse Messages" then
      set the defaultStack to "Mouse Messages"
      lock messages
      stop editing
      go stack "Mouse Messages"
      go card 1
      choose browse tool
      if there is no button "a" of card 1 then
         create button "a"
      end if
      set the rect of button "a" to 400,300,440,320
      show button "a"
      enable button "a"
      set the layer of button "a" to top
      unlock messages
      put empty into sTold
      _Click "410,310"
      TestAssert pDescription, sTold ends with "enter a; move a; down a; move a; up a; "
   else
      TestAssert pDescription, true
   end if
end _CheckTheMouse

private command _CheckHandlers pTool, pMessage
   local tHandled, tPlaces, tWaits
   repeat for each line tHandled in _Handled()
      repeat for each line tPlaces in "a,b" & return & "g1,g2" & return & "g1,card" & return & "n1,n3"
         repeat for each item tWaits in "false,true"
            add 1 to sCases
            if TestTakesCase(sCases, 11) then
               _Do pTool, pMessage, tHandled, tPlaces, tWaits
               _CheckTheMouse tHandled & ", when the mouse goes to" && tPlaces
            end if
         end repeat
      end repeat
   end repeat
end _CheckHandlers

on TestHandlersOfMouseEnter
   TestSkipIfNot "wait"
   _CheckHandlers "browse", "enter"
   _CheckHandlers "pointer", "enter"
end TestHandlersOfMouseEnter

on TestHandlersOfMouseMove
   TestSkipIfNot "wait"
   _CheckHandlers "browse", "move"
end TestHandlersOfMouseMove

on TestHandlersOfMouseMoveWithThePointerTool
   TestSkipIfNot "wait"
   _CheckHandlers "pointer", "move"
end TestHandlersOfMouseMoveWithThePointerTool

on TestHandlersOfMouseLeave
   TestSkipIfNot "wait"
   _CheckHandlers "browse", "leave"
   _CheckHandlers "pointer", "leave"
end TestHandlersOfMouseLeave

on TestHandlersOfMouseDown
   TestSkipIfNot "wait"
   _CheckHandlers "browse", "down"
   _CheckHandlers "pointer", "down"
end TestHandlersOfMouseDown

on TestHandlersOfMouseUp
   TestSkipIfNot "wait"
   _CheckHandlers "browse", "up"
   _CheckHandlers "pointer", "up"
end TestHandlersOfMouseUp
