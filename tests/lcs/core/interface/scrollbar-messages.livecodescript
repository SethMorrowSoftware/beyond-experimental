script "CoreInterfaceScrollbarMessages"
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

-- What a scrollbar says when the mouse button goes down on its arrows, beside its thumb
-- and on its thumb, and what a handler of these messages can do to it: one that deleted
-- the scrollbar ended the engine. (0.2.9 for Linux)

-- What was told since the last time: the message, and its parameter
local sTold

-- What a handler of sMessage does the first time that it comes
local sMessage, sWhat

local sSettings

on Told pMessage, pParameter
   put pMessage after sTold
   if the paramCount > 1 then
      put "(" & pParameter & ")" after sTold
   end if
   put "; " after sTold
   if pMessage is sMessage and sWhat is not empty then
      local tWhat
      put sWhat into tWhat
      put empty into sWhat
      set the defaultStack to "Scrollbar Messages"
      do tWhat
   end if
end Told

private function _Handler pMessage
   return "on" && pMessage && "pWhat" & return & \
         "send" && quote & "Told" && pMessage & ", pWhat" & quote && "to" && the long id of me & return & \
         "pass" && pMessage & return & "end" && pMessage & return
end _Handler

-- The scrollbars k and other, with the value 50 of 0 to 100, in a look that has arrows on
-- every platform
private command _Make
   local tScript, tMessage
   _Unmake
   create stack "Scrollbar Messages"
   set the defaultStack to "Scrollbar Messages"
   set the rect of stack "Scrollbar Messages" to 100,100,500,400
   _Scrollbar "k", 200
   _Scrollbar "other", 300
   create button "b"
   set the rect of button "b" to 20,20,100,40
   create card
   go card 1
   _DrawScrollbar "k"
   _DrawScrollbar "other"
   repeat for each item tMessage in "mouseDown,mouseUp,mouseRelease,scrollbarLineDec,scrollbarLineInc,scrollbarPageDec,scrollbarPageInc,scrollbarBeginning,scrollbarEnd,scrollbarDrag"
      put _Handler(tMessage) after tScript
   end repeat
   set the script of stack "Scrollbar Messages" to tScript
   choose browse tool
   put empty into sTold
   put empty into sMessage
end _Make

private command _Scrollbar pName, pLeft
   create scrollbar pName
   set the style of scrollbar pName to "scrollbar"
   set the rect of scrollbar pName to pLeft, 100, pLeft + 16, 260
   set the startValue of scrollbar pName to 0
   set the endValue of scrollbar pName to 100
   set the thumbSize of scrollbar pName to 10
   set the lineInc of scrollbar pName to 1
   set the pageInc of scrollbar pName to 10
   set the thumbPosition of scrollbar pName to 50
end _Scrollbar

-- (A scrollbar finds out as it is drawn that it is higher than wide)
private command _DrawScrollbar pName
   local tPicture
   export snapshot from scrollbar pName to tPicture as PNG
end _DrawScrollbar

private command _Unmake
   put empty into sWhat
   if there is a stack "Scrollbar Messages" then
      delete stack "Scrollbar Messages"
   end if
end _Unmake

-- The mouse button is pressed at a part of the scrollbar pName, and goes up at another
private command _Drag pName, pFrom, pTo
   local tLeft
   if there is a stack "Scrollbar Messages" then
      if the mode of stack "Scrollbar Messages" is not 0 then
         set the defaultStack to "Scrollbar Messages"
         put 208 into tLeft
         if pName is "other" then
            put 308 into tLeft
         end if
         drag from tLeft, _Top(pFrom) to tLeft, _Top(pTo)
      end if
   end if
end _Drag

private function _Top pPart
   switch pPart
      case "up arrow"
         return 106
      case "above"
         return 122
      case "thumb"
         return 185
      case "lower"
         return 195
      case "below"
         return 238
      case "down arrow"
         return 254
   end switch
end _Top

private command _Check pDescription, pExpected
   TestAssertIs pDescription, char 1 to -3 of sTold, pExpected
   put empty into sTold
end _Check

on TestSetup
   choose browse tool
   put the lookAndFeel & comma & the dragSpeed into sSettings
   set the lookAndFeel to "Windows 95"
   set the dragSpeed to 1000
end TestSetup

on TestTeardown
   _Unmake
   choose browse tool
   set the lookAndFeel to item 1 of sSettings
   set the dragSpeed to item 2 of sSettings
end TestTeardown

------------------------------------------------------------------------------

on TestThePartsOfAScrollbar
   _Make
   _Drag "k", "up arrow", "up arrow"
   _Check "the arrow at its top", "mouseDown(1); scrollbarLineDec(49); scrollbarDrag(49); mouseUp(1)"
   _Drag "k", "down arrow", "down arrow"
   _Check "the arrow at its bottom", "mouseDown(1); scrollbarLineInc(50); scrollbarDrag(50); mouseUp(1)"
   _Drag "k", "above", "above"
   _Check "above its thumb", "mouseDown(1); scrollbarPageDec(41); scrollbarDrag(41); mouseUp(1)"
   _Drag "k", "below", "below"
   _Check "below its thumb", "mouseDown(1); scrollbarPageInc(50); scrollbarDrag(50); mouseUp(1)"
   _Drag "k", "thumb", "thumb"
   _Check "its thumb", "mouseDown(1); mouseUp(1)"
   _Drag "k", "thumb", "lower"
   TestAssert "its thumb is dragged", sTold begins with "mouseDown(1); scrollbarDrag(" and sTold ends with "); mouseUp(1); "
   TestAssert "its thumb is lower then", the thumbPosition of scrollbar "k" > 50
end TestThePartsOfAScrollbar

-- What a handler does to the scrollbar that is clicked, or to what it is on. The parts of
-- a handler are separated by |
private function _Handled
   get "delete $" & return & \
         "delete the target" & return & \
         "delete $|undo" & return & \
         "delete $|drag from 60,30 to 60,30" & return & \
         "group $ and button 'b'" & return & \
         "group $ and button 'b'|delete it" & return & \
         "delete card 1" & return & \
         "go card 2" & return & \
         "go card 2|go card 1" & return & \
         "go card 2|delete card 1" & return & \
         "close this stack" & return & \
         "close this stack|go stack 'Scrollbar Messages'" & return & \
         "hide $" & return & \
         "disable $" & return & \
         "set the thumbPosition of $ to 0" & return & \
         "set the thumbSize of $ to 100" & return & \
         "set the endValue of $ to 0" & return & \
         "set the style of $ to 'progress'" & return & \
         "set the rect of $ to 0,0,160,16" & return & \
         "choose pointer tool"
   replace "$" with "scrollbar 'k'" in it
   return it
end _Handled

private function _Script pHandled
   replace "|" with return in pHandled
   replace "'" with quote in pHandled
   return pHandled
end _Script

-- The mouse goes on as before: the other scrollbar takes a click
private command _CheckTheMouse pDescription
   put empty into sWhat
   if there is no stack "Scrollbar Messages" then
      _Make
   end if
   set the defaultStack to "Scrollbar Messages"
   lock messages
   go stack "Scrollbar Messages"
   go card 1
   choose browse tool
   if there is no scrollbar "other" of card 1 then
      _Scrollbar "other", 300
   end if
   set the thumbPosition of scrollbar "other" to 50
   _DrawScrollbar "other"
   unlock messages
   put empty into sTold
   _Drag "other", "up arrow", "up arrow"
   _Check pDescription, "mouseDown(1); scrollbarLineDec(49); scrollbarDrag(49); mouseUp(1)"
end _CheckTheMouse

-- With tWaits what a handler deletes leaves the memory at once
private command _CheckHandlers pMessages, pFrom, pTo
   local tHandled, tMessage, tWaits, tCase
   repeat for each item tMessage in pMessages
      repeat for each line tHandled in _Handled()
         repeat for each item tWaits in "false,true"
            add 1 to tCase
            if not TestTakesCase(tCase, 7) then
               next repeat
            end if
            _Make
            put tMessage into sMessage
            put _Script(tHandled) into sWhat
            if tWaits then
               put return & "wait 0 with messages" after sWhat
            end if
            _Drag "k", pFrom, pTo
            _CheckTheMouse tMessage & ":" && tHandled
         end repeat
      end repeat
   end repeat
end _CheckHandlers

on TestHandlersOfAClickOnAnArrow
   _CheckHandlers "mouseDown,scrollbarLineDec,scrollbarDrag,mouseUp", "up arrow", "up arrow"
   _CheckHandlers "scrollbarLineInc", "down arrow", "down arrow"
end TestHandlersOfAClickOnAnArrow

on TestHandlersOfAClickBesideTheThumb
   _CheckHandlers "mouseDown,scrollbarPageDec,scrollbarDrag", "above", "above"
   _CheckHandlers "scrollbarPageInc", "below", "below"
end TestHandlersOfAClickBesideTheThumb

on TestHandlersWhenTheThumbIsDragged
   _CheckHandlers "mouseDown,scrollbarDrag,mouseUp", "thumb", "lower"
end TestHandlersWhenTheThumbIsDragged

on TestAnArrowWithTheShiftKey
   _Make
   drag from 208,106 to 208,106 with shiftKey
   _Check "the arrow at its top", "mouseDown(1); scrollbarBeginning(0); scrollbarDrag(0); mouseUp(1)"
   drag from 208,254 to 208,254 with shiftKey
   _Check "the arrow at its bottom", "mouseDown(1); scrollbarEnd(90); scrollbarDrag(90); mouseUp(1)"
end TestAnArrowWithTheShiftKey
