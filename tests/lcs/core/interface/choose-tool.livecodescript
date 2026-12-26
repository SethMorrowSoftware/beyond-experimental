script "CoreInterfaceChooseTool"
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
Which tool is chosen, and what choosing one ends: the help tool, which is there
for one click, what is selected with the pointer tool, and the insertion point.
What each tool draws in an image is in image-editing.
*/

constant kStack = "ChooseToolTest"

local sDragSpeed, sStarted

on TestSetup
   put the dragSpeed into sDragSpeed
   put the milliseconds into sStarted
end TestSetup

private command _Prepare
   create stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 50,50,350,250
   create button "one"
   set the rect of button "one" to 20,20,120,60
   create field "two"
   set the rect of field "two" to 20,80,120,120
   create image "three"
   set the rect of image "three" to 150,20,250,60
   create graphic "four"
   set the style of graphic "four" to "rectangle"
   set the filled of graphic "four" to true
   set the rect of graphic "four" to 150,80,250,120
   create scrollbar "five"
   set the rect of scrollbar "five" to 20,140,120,160
   -- (each of them was selected as it was made)
   choose browse tool
   set the script of this card to "on help" & return & \
         "set the uHelp of me to the uHelp of me & the short name of the target & comma & the tool & slash" & return & "end help"
end _Prepare

on TestTeardown
   choose browse tool
   set the dragSpeed to sDragSpeed
   if there is a stack kStack then
      delete stack kStack
   end if
end TestTeardown

private command _DragIn pName
   local tX, tY
   put item 1 of the loc of control pName into tX
   put item 2 of the loc of control pName into tY
   drag from tX, tY to tX + 1, tY + 1
end _DragIn

on TestHelpToolIsForOneClick
   local tTool, tName
   _Prepare
   repeat for each item tTool in "browse,pointer,pencil,select,button"
      repeat for each item tName in "one,two,three,four,five"
         set the uHelp of this card to empty
         do "choose" && tTool && "tool"
         choose help tool
         TestAssertIs "the help tool can be chosen after" && tTool, the tool, "help tool"
         _DragIn tName
         TestAssertIs "   and a click asks" && tName && "for help", the uHelp of this card, tName & ",help tool/"
         TestAssertIs "   and then the tool is the one before", the tool, tTool && "tool"
         TestAssertIs "   with as many objects as there were", the number of controls, 5
      end repeat
   end repeat

   choose browse tool
   choose help tool
   drag from 280,180 to 281,181
   TestAssertIs "the card is asked for help too", the tool, "browse tool"
end TestHelpToolIsForOneClick

on TestHelpToolAfterAnotherChoose
   local tError
   _Prepare
   -- What it goes back to is what the tool was at the last "choose", whatever came of that
   choose pointer tool
   choose help tool
   choose help tool
   _DragIn "one"
   TestAssertIs "the help tool that was chosen twice stays", the tool, "help tool"

   choose pointer tool
   choose help tool
   try
      choose hand tool
   catch tError
   end try
   TestAssert "there is no hand tool", TestErrorMatches(tError, "EE_CHOOSE_BADTOOL")
   _DragIn "one"
   TestAssertIs "   and the help tool stays after it", the tool, "help tool"

   choose pencil tool
   choose oval tool
   flip image "three" horizontal
   choose help tool
   _DragIn "one"
   TestAssertIs "it goes back to the tool that was chosen last", the tool, "oval tool"
end TestHelpToolAfterAnotherChoose

on TestToolByItsFirstLetters
   local tName, tError
   _Prepare
   repeat for each item tName in "bro,pointer tool,help,pencils,recx,reg,rou"
      do "choose" && quote & tName & quote && "tool"
      TestAssertIs "a tool can be chosen by three letters:" && tName, \
            toLower(char 1 to 3 of the tool), toLower(char 1 to 3 of tName)
   end repeat
   repeat for each item tName in "br,b,,xyz,oxt,Browse,HELP"
      put empty into tError
      try
         do "choose" && quote & tName & quote && "tool"
      catch tError
      end try
      TestAssert "   and not by" && quote & tName & quote, TestErrorMatches(tError, "EE_CHOOSE_BADTOOL")
      TestAssertIs "   which leaves the tool", the tool, "rounded rectangle tool"
   end repeat
   repeat for each item tName in "browse,pointer,help"
      set the tool to tName
      TestAssertIs "the tool can be set to" && tName, the tool, tName && "tool"
   end repeat
end TestToolByItsFirstLetters

on TestChosenToolEndsTheSelection
   _Prepare
   choose pointer tool
   select button "one"
   choose pointer tool
   TestAssertIs "the same tool leaves what is selected", the selObjs, the long id of button "one"
   choose browse tool
   TestAssertIs "another ends it", the selObjs, empty
   select button "one"
   TestAssertIs "with the browse tool something can be selected too", the selObjs, the long id of button "one"
   choose pointer tool
   TestAssertIs "   and the pointer tool leaves that", the selObjs, the long id of button "one"
   choose pencil tool
   TestAssertIs "   and a paint tool ends it", the selObjs, empty
end TestChosenToolEndsTheSelection

on TestChosenToolEndsTheInsertionPoint
   local tHasKeyboard
   TestSkipIfNot "ui"
   _Prepare
   wait until the focusedObject is not empty or the milliseconds > sStarted + 5000 with messages
   put the focusedObject is not empty into tHasKeyboard
   put "alpha" into field "two"
   select after char 2 of field "two"
   TestAssertIs "the insertion point is in a field", the selectedChunk, "char 3 to 2 of field 1"
   choose browse tool
   TestAssertIs "   and stays with the same tool", the selectedChunk, "char 3 to 2 of field 1"
   choose pointer tool
   -- (Only a stack that has the keyboard lets it go, and without a window manager
   -- none may get it)
   if tHasKeyboard then
      TestAssertIs "   and not with another", the selectedChunk, empty
   else
      TestSkip "   and not with another", "no stack has the keyboard"
   end if

   choose browse tool
   select char 2 to 3 of field "two"
   choose pointer tool
   TestAssertIs "text that is selected stays so", the selectedChunk, "char 2 to 3 of field 1"
end TestChosenToolEndsTheInsertionPoint

-- The handles around what is selected
on TestSlowDragHidesTheHandles
   local tSpeed
   _Prepare
   set the script of this card to "on mouseMove" & return & \
         "send" && quote & "_KeepPicture" & quote && "to me" & return & "pass mouseMove" & return & "end mouseMove" & return & \
         "command _KeepPicture" & return & "local tPicture" & return & \
         "export snapshot from rect" && quote & "0,0,300,200" & quote && "of me to tPicture as PNG" & return & \
         "set the uPicture of me to tPicture" & return & "end _KeepPicture"
   send "_KeepPicture" to this card
   local tPlain, tSelected
   put the uPicture of this card into tPlain
   select button "one"
   send "_KeepPicture" to this card
   put the uPicture of this card into tSelected
   TestAssert "what is selected has handles", tSelected is not tPlain

   set the uPicture of this card to empty
   set the dragSpeed to 0
   drag from 250,150 to 270,170
   TestAssert "   and has them while the mouse jumps", the uPicture of this card is tSelected

   set the uPicture of this card to empty
   set the dragSpeed to 200
   drag from 250,150 to 270,170
   TestAssert "   but not while it is on its way", the uPicture of this card is tPlain
   send "_KeepPicture" to this card
   TestAssert "   and has them again after that", the uPicture of this card is tSelected
end TestSlowDragHidesTheHandles
