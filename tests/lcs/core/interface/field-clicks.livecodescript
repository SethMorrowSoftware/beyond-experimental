script "CoreInterfaceFieldClicks"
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

-- What a click into a field does, and what a handler of the messages can do to the
-- field meanwhile: a click on a link, a click that puts the insertion point into the
-- field, and one into the field of a combo box. Several of these hung the engine or
-- ended it. (0.2.9 for Linux)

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
      set the defaultStack to "Field Clicks"
      do tWhat
   end if
end Told

private function _Handler pMessage, pParameter
   get "on" && pMessage && "pWhat" & return & "send" && quote & "Told" && pMessage
   if pParameter then
      put ", pWhat" after it
   end if
   return it & quote && "to" && the long id of me & return & "end" && pMessage & return
end _Handler

-- The field k, the field links with two links, the combo box c and the field other. On
-- the card 2 there is another field.
private command _Make
   local tScript, tMessage
   _Unmake
   create stack "Field Clicks"
   set the defaultStack to "Field Clicks"
   set the rect of stack "Field Clicks" to 100,100,500,400
   create field "k"
   set the rect of field "k" to 10,10,110,90
   set the text of field "k" to "one two three" & return & "four five"
   create field "links"
   set the rect of field "links" to 120,10,280,90
   set the text of field "links" to "one two three" & return & "four five" & return & "six"
   set the lockText of field "links" to true
   set the textStyle of word 1 of line 1 of field "links" to "link"
   set the textStyle of line 2 of field "links" to "link"
   set the linkText of line 2 of field "links" to "the second"
   create button "c"
   set the style of button "c" to "menu"
   set the menuMode of button "c" to "comboBox"
   set the text of button "c" to "red" & return & "green" & return & "blue"
   set the rect of button "c" to 10,110,110,135
   create field "other"
   set the rect of field "other" to 120,110,280,135
   set the text of field "other" to "other"
   create card
   create field "far"
   go card 1
   repeat for each item tMessage in "openField,closeField,exitField,focusIn,focusOut,selectionChanged,textChanged,enterInField,returnInField,tabKey"
      put _Handler(tMessage) after tScript
   end repeat
   repeat for each item tMessage in "mouseDown,mouseUp,mouseRelease,mouseDoubleDown,mouseDoubleUp,linkClicked"
      put _Handler(tMessage, true) after tScript
   end repeat
   put _Handler("keyDown", true) & _Handler("keyUp", true) into it
   replace return & "end keyDown" with return & "pass keyDown" & return & "end keyDown" in it
   set the script of stack "Field Clicks" to tScript & it
   choose browse tool
   put empty into sTold
   put empty into sMessage
end _Make

private command _Unmake
   put empty into sWhat
   if there is a stack "Field Clicks" then
      delete stack "Field Clicks"
   end if
end _Unmake

-- Where the text of the fields is, and the card
private function _Place pName
   switch pName
      case "k"
         return "22,20"
      case "links"
         return "132,20"
      case "second link"
         return "132,36"
      case "plain"
         return "170,20"
      case "c"
         return "22,122"
      case "other"
         return "132,122"
      case "card"
         return "390,290"
   end switch
end _Place

-- The mouse button is pressed at the first place, and goes up at the other
private command _Drag pFrom, pTo
   if there is a stack "Field Clicks" then
      if the mode of stack "Field Clicks" is not 0 then
         set the defaultStack to "Field Clicks"
         drag from _Place(pFrom) to _Place(pTo)
      end if
   end if
end _Drag

private command _Check pDescription, pExpected
   TestAssertIs pDescription, char 1 to -3 of sTold, pExpected
   put empty into sTold
end _Check

private function _Script pText
   replace "|" with return in pText
   replace "'" with quote in pText
   return pText
end _Script

on TestSetup
   choose browse tool
   put the grid & comma & the dragSpeed into sSettings
end TestSetup

on TestTeardown
   _Unmake
   choose browse tool
   set the grid to item 1 of sSettings
   set the dragSpeed to item 2 of sSettings
end TestTeardown

------------------------------------------------------------------------------

on TestALinkIsClicked
   _Make
   _Drag "links", "links"
   _Check "a link", "mouseDown(1); linkClicked(one)"
   TestAssert "it has been visited", the visited of word 1 of field "links"
   TestAssert "the other one has not", not the visited of line 2 of field "links"
   _Drag "second link", "second link"
   _Check "a link with a linkText", "mouseDown(1); linkClicked(the second)"
   TestAssert "it has been visited", the visited of line 2 of field "links"
   _Drag "links", "card"
   _Check "the mouse goes out of the field", "mouseDown(1); mouseRelease(1)"
   _Drag "links", "plain"
   _Check "the mouse goes to other text", "mouseDown(1); mouseUp(1)"
   _Drag "links", "second link"
   _Check "the mouse goes to another link", "mouseDown(1); mouseUp(1)"
end TestALinkIsClicked

-- What is clicked then is the text that is at its place
on TestTheTextChangesWhileALinkIsClicked
   local tCase, tClicked
   repeat for each line tCase in _Script(_Changes())
      _Make
      put "mouseDown" into sMessage
      put item 1 of tCase into sWhat
      put item 2 of tCase into tClicked
      replace "\" with return in tClicked
      _Drag "links", "links"
      _Check item 1 of tCase, "mouseDown(1); linkClicked(" & tClicked & ")"
      _Drag "second link", "card"
      put empty into sTold
      _Drag "k", "k"
      TestAssert item 1 of tCase & ": the next click", sTold contains "openField; "
   end repeat
end TestTheTextChangesWhileALinkIsClicked

private function _Changes
   return "set the text of field 'links' to 'abc def',abc" & return & \
         "set the text of field 'links' to 'a',a" & return & \
         "set the text of field 'links' to empty," & return & \
         "put 'X' before field 'links',Xon" & return & \
         "put 'X' after char 1 of field 'links',oXn" & return & \
         "set the textStyle of char 2 of field 'links' to 'bold',one" & return & \
         "set the textStyle of word 1 of field 'links' to 'plain',one" & return & \
         "put return after char 2 of field 'links',on\" & return & \
         "put return before field 'links',\on" & return & \
         "delete word 1 of field 'links',two" & return & \
         "delete line 1 of field 'links',fou" & return & \
         "set the htmlText of field 'links' to the htmlText of field 'links',one" & return & \
         "set the styledText of field 'links' to the styledText of field 'links',one"
end _Changes

-- Then the button goes up in no field
on TestTheCardIsLeftWhileALinkIsClicked
   _Make
   put "mouseDown" into sMessage
   put "go card 2" & return & "go card 1" into sWhat
   _Drag "links", "links"
   _Check "the card is left", "mouseDown(1); focusOut; focusOut"
   TestAssert "the link is not marked any more", not _IsMarked()
   _Drag "links", "links"
   _Check "the next click", "mouseDown(1); linkClicked(one)"
end TestTheCardIsLeftWhileALinkIsClicked

-- A return goes between the first and the last part of the link that is clicked
on TestALinkIsParted
   _Make
   set the textStyle of char 2 of field "links" to "link,bold"
   _Drag "links", "links"
   _Check "a link of three parts", "mouseDown(1); linkClicked(one)"
   put "mouseDown" into sMessage
   put "put return after char 1 of field" && quote & "links" & quote into sWhat
   _Drag "links", "links"
   _Check "it is parted while it is clicked", "mouseDown(1); linkClicked(o" & return & "n)"
   _Drag "links", "links"
   _Check "its first part", "mouseDown(1); linkClicked(o)"
   _Drag "second link", "second link"
   _Check "its other part", "mouseDown(1); linkClicked(ne)"
end TestALinkIsParted

-- The link that is clicked has the linkHiliteColor, until the button goes up. Whatever a
-- handler does to the text meanwhile, nothing in the field keeps that color.
on TestTheMarkOfALink
   local tCase
   repeat for each line tCase in _Script("get 1," & return & _Changes()) & return & \
         "put return after char 1 of field" && quote & "links" & quote
      _Make
      set the textStyle of char 2 of field "links" to "link,bold"
      TestAssert item 1 of tCase & ": before", not _IsMarked()
      put "mouseDown" into sMessage
      if item 1 of tCase is "get 1" then
         put "TestAssert" && quote & "while it is clicked" & quote & ", _IsMarked()" into sWhat
      else
         put item 1 of tCase into sWhat
      end if
      _Drag "links", "card"
      _Check item 1 of tCase, "mouseDown(1); mouseRelease(1)"
      TestAssert item 1 of tCase & ": the mouse has gone out of the field", not _IsMarked()
      put "mouseDown" into sMessage
      put item 1 of tCase into sWhat
      _Drag "links", "links"
      TestAssert item 1 of tCase & ": clicked", not _IsMarked()
   end repeat
end TestTheMarkOfALink

-- True if something in the field links has the linkHiliteColor
private function _IsMarked
   local tRed, tGreen
   set the linkHiliteColor of stack "Field Clicks" to "red"
   export snapshot from field "links" of card 1 of stack "Field Clicks" to tRed as PNG
   set the linkHiliteColor of stack "Field Clicks" to "green"
   export snapshot from field "links" of card 1 of stack "Field Clicks" to tGreen as PNG
   return tRed is not tGreen
end _IsMarked

------------------------------------------------------------------------------

private function _Handled pControl
   get "delete $" & return & \
         "delete card 1" & return & \
         "delete stack 'Field Clicks'" & return & \
         "repeat while the number of controls > 0|delete control 1|end repeat" & return & \
         "go card 2" & return & \
         "go card 2|go card 1" & return & \
         "close stack 'Field Clicks'" & return & \
         "close stack 'Field Clicks'|go stack 'Field Clicks'" & return & \
         "hide $" & return & \
         "disable $" & return & \
         "group $ and field 'links'" & return & \
         "group $|ungroup it" & return & \
         "set the layer of $ to 1" & return & \
         "set the text of $ to 'x'" & return & \
         "set the text of $ to empty" & return & \
         "select text of field 'other'" & return & \
         "select empty" & return & \
         "focus on nothing" & return & \
         "focus on $" & return & \
         "drag from 390,290 to 390,290" & return & \
         "drag from 132,122 to 132,122" & return & \
         "choose pointer tool"
   if pControl begins with "button" then
      put return & "set the style of $ to 'standard'" & return & \
            "set the menuMode of $ to 'option'" & return & \
            "set the menuMode of $ to 'comboBox'" & return & \
            "set the style of $ to 'standard'|set the style of $ to 'menu'" & return & \
            "set the label of $ to 'x'" & return & \
            "set the menuHistory of $ to 2" after it
   else
      put return & "set the lockText of $ to true" & return & \
            "set the traversalOn of $ to false" & return & \
            "set the listBehavior of $ to true" & return & \
            "set the sharedText of $ to true" & return & \
            "select text of $" & return & \
            "select before text of $" after it
   end if
   replace "$" with pControl in it
   return it
end _Handled

-- The mouse goes on as before: a click puts the insertion point into the other field
private command _CheckTheMouse pDescription
   put empty into sWhat
   if there is no stack "Field Clicks" then
      _Make
   end if
   set the defaultStack to "Field Clicks"
   lock messages
   go stack "Field Clicks"
   go card 1
   choose browse tool
   if there is no field "other" of card 1 then
      create field "other"
      set the rect of field "other" to 120,110,280,135
      set the text of field "other" to "other"
   end if
   unlock messages
   _Drag "card", "card"
   put empty into sTold
   _Drag "other", "other"
   TestAssertIs pDescription, char -18 to -1 of sTold & the selectedField, \
         "selectionChanged; field" && the number of field "other"
end _CheckTheMouse

-- With pWaits what a handler deletes leaves the memory at once
private command _CheckHandlers pControl, pMessages, pActs
   local tHandled, tMessage, tWaits, tCase
   repeat for each item tMessage in pMessages
      repeat for each line tHandled in _Handled(pControl)
         repeat for each item tWaits in "false,true"
            add 1 to tCase
            if not TestTakesCase(tCase, 11) then
               next repeat
            end if
            _Make
            put tMessage into sMessage
            put _Script(tHandled) into sWhat
            if tWaits then
               put return & "wait 0 with messages" after sWhat
            end if
            try
               do pActs
            end try
            _CheckTheMouse tMessage & ":" && tHandled
         end repeat
      end repeat
   end repeat
end _CheckHandlers

on TestHandlersOfAClickIntoAField
   TestSkipIfNot "wait"
   _CheckHandlers "field 'k'", "openField,selectionChanged", "_Drag" && quote & "k" & quote & "," & quote & "k" & quote
end TestHandlersOfAClickIntoAField

on TestHandlersOfAClickIntoAComboBox
   TestSkipIfNot "wait"
   _CheckHandlers "button 'c'", "openField,selectionChanged,focusIn,mouseDown,mouseUp", \
         "_Drag" && quote & "c" & quote & "," & quote & "c" & quote
end TestHandlersOfAClickIntoAComboBox

-- A character is typed into the field, which loses the focus then
private function _Typing pControl
   return "_Drag" && quote & pControl & quote & "," & quote & pControl & quote & return & \
         "type" && quote & "x" & quote & return & \
         "_Drag" && quote & "other" & quote & "," & quote & "other" & quote
end _Typing

on TestHandlersOfTypingIntoAField
   TestSkipIfNot "wait"
   _CheckHandlers "field 'k'", "keyDown,keyUp,textChanged,closeField", _Typing("k")
end TestHandlersOfTypingIntoAField

on TestHandlersOfTypingIntoAComboBox
   TestSkipIfNot "wait"
   _CheckHandlers "button 'c'", "keyDown,keyUp,textChanged,closeField,focusOut", _Typing("c")
end TestHandlersOfTypingIntoAComboBox

on TestHandlersWhenAComboBoxIsLeft
   TestSkipIfNot "wait"
   _CheckHandlers "button 'c'", "exitField,focusOut", \
         "_Drag" && quote & "c" & quote & "," & quote & "c" & quote & return & \
         "_Drag" && quote & "other" & quote & "," & quote & "other" & quote
end TestHandlersWhenAComboBoxIsLeft
