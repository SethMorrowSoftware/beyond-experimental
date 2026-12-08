script "PropertyInspectorReadOnlyEditors"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- OXT-Beyond: a card's width, height, location and edges are its
-- stack's, so the Card Inspector's Size & Position shows them read-only.
-- Only the first field of each editor was disabled: the arrows beside a
-- number still changed the number shown (never the stack), and the
-- location's y could be typed in (xapwing, neville and bwmilby,
-- openxtalk.org p=27364, p=27406, p=27408; LiveCode 9 and 11 do the
-- same). Every field and scrollbar of a read-only editor is disabled
-- now, and the same editors on a button take input as before.

constant kStack = "TestInspectorReadOnly"
constant kGeometry = "width,height,location,left,top,right,bottom"

on TestTeardown
   local tStack
   repeat for each line tStack in the openStacks
      if tStack begins with "revPropertyInspector" then close stack tStack
   end repeat
   if kStack is among the lines of the mainStacks then
      revIDESetUnedited kStack
      delete stack kStack
   end if
end TestTeardown

private function __Inspector
   local tStack
   repeat for each line tStack in the openStacks
      if tStack begins with "revPropertyInspector" then return tStack
   end repeat
   return empty
end __Inspector

-- The Inspector on pObject, showing Size & Position
private function __Position pObject
   local tInspector
   revIDEInspectObjects pObject
   wait 1 second with messages
   put __Inspector() into tInspector
   dispatch "inspectorSectionChanged" to stack tInspector with "position"
   wait 1 second with messages
   return tInspector
end __Position

private function __Editor pInspector, pProperty
   local tCard, tControl, i
   put the long id of this card of stack pInspector into tCard
   repeat with i = 1 to the number of controls of tCard
      put the long id of control i of tCard into tControl
      if word 1 of tControl is not "group" then next repeat
      if the editorProperty["property_name"] of tControl is pProperty then return tControl
   end repeat
   return empty
end __Editor

-- "true" or "false" when every field and scrollbar of the editor is
-- enabled or disabled, else the names of those that differ from the first
private function __Enabled pEditor
   local tState, tMixed, i
   repeat with i = 1 to the number of fields of pEditor
      if tState is empty then put the enabled of field i of pEditor into tState
      if the enabled of field i of pEditor is not tState then
         put " field" && the short name of field i of pEditor after tMixed
      end if
   end repeat
   repeat with i = 1 to the number of scrollbars of pEditor
      if the enabled of scrollbar i of pEditor is not tState then
         put " scrollbar" && the short name of scrollbar i of pEditor after tMixed
      end if
   end repeat
   if tMixed is not empty then return "mixed:" & tMixed
   return tState
end __Enabled

private command __MakeStack
   create stack kStack
   set the defaultStack to kStack
   create button "B1"
   go stack kStack
end __MakeStack

on TestCardGeometryTakesNoInput
   local tInspector, tProperty, tEditor
   __MakeStack
   put __Position(the long id of card 1 of stack kStack) into tInspector
   TestAssert "the Card Inspector opened", tInspector is not empty
   repeat for each item tProperty in kGeometry
      put __Editor(tInspector, tProperty) into tEditor
      TestAssert "the Card Inspector shows the" && tProperty, tEditor is not empty
      if tEditor is empty then next repeat
      TestAssert "every field and arrow of a card's" && tProperty && "is disabled", \
            __Enabled(tEditor) is "false"
   end repeat
end TestCardGeometryTakesNoInput

-- The arrows of a read-only number left the stack alone but changed the
-- number shown; disabled, they take no click
on TestCardArrowsChangeNothing
   local tInspector, tEditor, tWidth, tShown
   __MakeStack
   put the width of stack kStack into tWidth
   put __Position(the long id of card 1 of stack kStack) into tInspector
   put __Editor(tInspector, "width") into tEditor
   put the text of field 1 of tEditor into tShown
   TestAssert "the card's width is shown", tShown is tWidth
   TestAssert "the arrows of the card's width are disabled", \
         the enabled of scrollbar "twiddle" of tEditor is false
   TestAssert "the stack keeps its width", the width of stack kStack is tWidth
end TestCardArrowsChangeNothing

on TestButtonGeometryStillTakesInput
   local tInspector, tProperty, tEditor
   __MakeStack
   put __Position(the long id of button "B1" of card 1 of stack kStack) into tInspector
   repeat for each item tProperty in kGeometry
      put __Editor(tInspector, tProperty) into tEditor
      TestAssert "the Inspector shows a button's" && tProperty, tEditor is not empty
      if tEditor is empty then next repeat
      TestAssert "every field and arrow of a button's" && tProperty && "is enabled", \
            __Enabled(tEditor) is "true"
   end repeat
end TestButtonGeometryStillTakesInput
