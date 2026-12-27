script "PointerToolMouseCheck"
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

-- The drags for tools/ci/pointer_tool_mouse_check.py (see there), which runs
--
--    <standalone engine> tools/ci/pointer-tool-mouse-check.livecodescript
--
-- once for each case, named in OXT_POINTER_CASE: what is done with the mouse, the message whose
-- handler comes between, and what that does. It moves and presses the mouse with xdotool, and
-- says what came of it on standard output.

constant kStack = "Pointer tool mouse check"
constant kDialog = "Pointer tool mouse check dialog"
constant kMenu = "Pointer tool mouse check menu"

-- The message whose handler comes between, and what that does; whether the drag has begun; and
-- the messages that came
local sMessage, sAct, sHasBegun, sMessages

on startup
   insert the script of me into back
   try
      _Run $OXT_POINTER_CASE
      _Say "DONE"
   catch tError
      _Say "ERROR" && replaceText(tError, return, " / ")
   end try
   quit
end startup

private command _Say pText
   write pText & return to stdout
end _Say

private command _Mouse pWhat
   local tWhat
   if pWhat is a point then
      put globalLoc(pWhat) into tWhat
      put "mousemove" && item 1 of tWhat && item 2 of tWhat into tWhat
   else
      put pWhat && 1 into tWhat
   end if
   get shell("xdotool" && tWhat)
   wait 60 milliseconds with messages
end _Mouse

private command _MakeObjects
   create stack kDialog
   set the destroyStack of stack kDialog to false
   set the rect of stack kDialog to 600,500,700,600
   close stack kDialog
   create invisible stack kMenu
   set the rect of stack kMenu to 0,0,120,90
   set the defaultStack to kMenu
   set the name of this card to "Menu card"
   create button "Menu"
   set the style of button "Menu" to "menu"
   set the menuMode of button "Menu" to "popup"
   put "Red" & return & "Green" & return & "Blue" into button "Menu"
   set the visible of button "Menu" to false
   create invisible stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 100,100,500,500
   create card
   go card 1
   set the grid to false
   create button "Button"
   set the rect of button "Button" to 40,40,120,80
   create button "One"
   set the rect of button "One" to 200,200,240,230
   create button "Two"
   set the rect of button "Two" to 260,250,300,290
   group button "One" and button "Two"
   set the name of last group to "Group"
   select empty
   set the name of card 1 to "Card"
   set the name of the templateButton to "New"
   set the name of the templateGroup to "New group"
   show stack kStack
   wait 60 milliseconds with messages
end _MakeObjects

-- Each object and where it is, in a line
private function _Objects
   local tObjects, i
   repeat with i = 1 to the number of controls of card 1 of stack kStack
      put the short name of control i of card 1 of stack kStack && \
            the rect of control i of card 1 of stack kStack & return after tObjects
   end repeat
   return tObjects
end _Objects

-- The lines that are new
private function _Changes pBefore, pAfter
   local tLine, tChanges
   repeat for each line tLine in pAfter
      if tLine is not among the lines of pBefore then put tLine & ";" after tChanges
   end repeat
   return char 1 to -2 of tChanges
end _Changes

private function _Selected
   local tSelected, tObject, tNames
   put the selectedObjects into tSelected
   repeat for each line tObject in tSelected
      put the short name of tObject & "," after tNames
   end repeat
   return char 1 to -2 of tNames
end _Selected

private command _Run pCase
   local tBefore, tAfter, tPlace
   _MakeObjects
   choose pointer tool
   put word 2 of pCase into sMessage
   put word 3 of pCase into sAct
   put _Objects() into tBefore
   _Drag word 1 of pCase
   put _Objects() into tAfter
   _Say "MESSAGES" && char 1 to -2 of sMessages
   _Say "CHANGED" && _Changes(tBefore, tAfter)
   _Say "SELECTED" && _Selected()

   -- The button is up, and nothing goes with the pointer any more
   repeat for each word tPlace in "130,70 100,75 215,212 232,222 300,350 60,60"
      _Mouse tPlace
   end repeat
   _Say "THEN" && _Changes(tAfter, _Objects())
end _Run

private command _Drag pHow
   local tPlaces
   switch pHow
      case "move"
      case "copy"
         put "54,54 64,64 84,84" into tPlaces
         break
      case "size"
         select button "Button"
         put "118,78 128,88 138,98" into tPlaces
         break
      case "copy-in-group"
         set the selectGroupedControls to true
         put "220,215 225,220 230,225" into tPlaces
         break
      case "new"
         choose button tool
         put "340,60 370,80 390,100" into tPlaces
         break
      case "frame"
         put "10,10 100,60 150,90" into tPlaces
         break
   end switch
   _Mouse word 1 of tPlaces
   if pHow begins with "copy" then get shell("xdotool keydown Control_L")
   _Mouse "mousedown"
   _Mouse word 2 of tPlaces
   _Mouse word 3 of tPlaces
   _Mouse "mouseup"
   if pHow begins with "copy" then get shell("xdotool keyup Control_L")
   -- (Closes a menu that is still open)
   get shell("xdotool key Escape")
   wait 60 milliseconds with messages
end _Drag

-- What comes between, once
private command _Come
   local tAct
   put sAct into tAct
   put empty into sAct
   switch tAct
      case "released"
         -- The button comes up while the handler waits
         get shell("xdotool mouseup 1")
         wait 200 milliseconds with messages
         break
      case "moved"
         -- The pointer goes on meanwhile
         get shell("xdotool mousemove_relative 30 30")
         wait 200 milliseconds with messages
         break
      case "moved-released"
         -- And the button comes up there
         get shell("xdotool mousemove_relative 30 30 mouseup 1")
         wait 200 milliseconds with messages
         break
      case "dialog"
         -- The button comes up while a dialog is open
         send "closeDialog" to me in 200 milliseconds
         modal stack kDialog
         break
      case "right-click"
         -- As a hand can do at any time. It is told when the handler is through
         get shell("xdotool click 3")
         break
      case "menu"
         -- The menu gets the button's release, when the handler is through
         popup button "Menu" of stack kMenu
         break
      case "stack-menu"
         popup stack kMenu
         break
      case "visits"
         go card 2
         go card 1
         break
      case "groups"
         group button "Button"
         break
      case "ungroups"
         ungroup group "Group"
         break
      case "chooses"
         choose browse tool
         break
      case "clicks"
         click at 300,350
         break
   end switch
end _Come

on closeDialog
   get shell("xdotool mouseup 1")
   wait 100 milliseconds with messages
   close stack kDialog
end closeDialog

private command _Hear pMessage, pObject
   if pMessage is "mouseDown" then put true into sHasBegun
   if sHasBegun is not true then exit _Hear
   if pMessage is not "mouseMove" then put pMessage && the short name of pObject & "," after sMessages
   if pMessage is sMessage then _Come
end _Hear

on mouseDown
   _Hear "mouseDown", the target
   pass mouseDown
end mouseDown

on selectedObjectChanged
   _Hear "selectedObjectChanged", the target
   pass selectedObjectChanged
end selectedObjectChanged

on mouseMove
   _Hear "mouseMove", the target
   pass mouseMove
end mouseMove

on newButton
   _Hear "newButton", the target
   pass newButton
end newButton

on moveControl
   _Hear "moveControl", the target
   pass moveControl
end moveControl

on resizeControl
   _Hear "resizeControl", the target
   pass resizeControl
end resizeControl

on mouseUp
   _Hear "mouseUp", the target
   pass mouseUp
end mouseUp
