script "PropertyInspectorAppearance"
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

-- OXT-Beyond: the Property Inspector in the light and the dark appearance.
-- Its editors take their colours and pictures when they are made: the tree
-- of the Custom properties was white in the dark one on Linux, and the
-- Geometry page showed a light window with dark menus in it. An Inspector
-- that is open when the desktop switches makes them again.

constant kStack = "TestInspectorAppearance"

local sDark

on TestSetup
   create stack kStack
   set the rect of stack kStack to 60,60,360,260
   set the defaultStack to kStack
   create button "Push"
   set the rect of button "Push" to 140,20,240,50
   set the uOne of button "Push" to "first"
   create field "Words"
   set the rect of field "Words" to 20,60,240,120
end TestSetup

on TestTeardown
   __Dark false
   __CloseInspectors
   choose browse tool
   if kStack is among the lines of the mainStacks then
      revIDESetUnedited kStack
      delete stack kStack
   end if
end TestTeardown

private command __CloseInspectors
   local tStack
   repeat for each line tStack in the openStacks
      if tStack begins with "revPropertyPopup " then
         close stack tStack
      else if tStack begins with "revPropertyInspector" then
         set the cLocked of stack tStack to false
         close stack tStack
      end if
   end repeat
end __CloseInspectors

-- the dark appearance is stood in for (_darkdesktop.livecodescript)
private command __Dark pDark
   local tFile
   if sDark is not empty then remove the script of sDark from back
   put empty into sDark
   if pDark then
      set the itemDelimiter to slash
      put item 1 to -3 of the filename of this me & "/_darkdesktop.livecodescript" into tFile
      put the long id of stack tFile into sDark
      insert the script of sDark into back
   end if
end __Dark

private function __ButtonID
   return the long id of button "Push" of card 1 of stack kStack
end __ButtonID

-- The Inspector open at pSection on the object pObject, or on the button
-- when none is given; or empty
private function __Inspector pSection, pObject
   local tStack
   __CloseInspectors
   go stack kStack
   choose pointer tool
   if pObject is empty then put __ButtonID() into pObject
   if word 1 of pObject is not "stack" then revIDESelectObjects pObject
   wait 200 milliseconds with messages
   TestSendWaitingMessages
   revIDEInspectObjects pObject
   wait 500 milliseconds with messages
   TestSendWaitingMessages
   repeat for each line tStack in the openStacks
      if tStack begins with "revPropertyInspector" then
         dispatch "inspectorSectionChanged" to stack tStack with pSection
         wait 500 milliseconds with messages
         TestSendWaitingMessages
         return tStack
      end if
   end repeat
   return empty
end __Inspector

-- The editor of pProperty in the Inspector pInspector, or empty
private function __Editor pInspector, pProperty
   local i, tName
   repeat with i = 1 to the number of groups of stack pInspector
      put empty into tName
      try
         put the editorProperty["property_name"] of group i of stack pInspector into tName
      end try
      if tName is pProperty then return the long id of group i of stack pInspector
   end repeat
   return empty
end __Editor

private function __Section pInspector
   dispatch function "inspectorSectionGetName" to stack pInspector
   return the result
end __Section

-- The control pControl ("field", say, or "button") called pName anywhere in
-- the Inspector, or empty
private function __Control pInspector, pKind, pName
   local i, tID
   repeat with i = 1 to the number of controls of stack pInspector
      put the long id of control i of stack pInspector into tID
      if word 1 of tID is pKind and the short name of control i of stack pInspector is pName then return tID
   end repeat
   return empty
end __Control

on TestTheTreeInDark
   local tInspector, tEditor
   repeat for each item tDark in "false,true"
      __Dark tDark
      put __Inspector("Custom") into tInspector
      if tInspector is empty then
         TestAssert "the Inspector opens", false
         exit TestTheTreeInDark
      end if
      put __Editor(tInspector, "customProperties") into tEditor
      if tDark then
         TestAssert "dark: the tree is dark", the backgroundColor of widget 1 of tEditor is "30,30,30"
         TestAssert "dark: with light words", the foregroundColor of widget 1 of tEditor is "220,220,220"
      else
         TestAssert "light: the tree has the widget's own colours", \
               the backgroundColor of widget 1 of tEditor is not "30,30,30"
      end if
   end repeat
end TestTheTreeInDark

-- A navigation bar's items: the editor is a navigation bar itself, which
-- goes by the systemAppearance, and on Linux that is light on a dark desktop
-- too. There the editor asks it for its dark sheet
on TestTheItemsOfANavigationBar
   local tInspector, tEditor, tDark
   set the defaultStack to kStack
   create widget "Bar" as "com.livecode.widget.navbar"
   repeat for each item tDark in "false,true"
      __Dark tDark
      put __Inspector("Basic", the long id of widget "Bar" of card 1 of stack kStack) into tInspector
      if tInspector is not empty then put __Editor(tInspector, "itemArray") into tEditor
      TestAssert "dark" && tDark & ": the Inspector shows the items", tEditor is not empty
      if tEditor is empty then exit repeat
      TestAssert "dark" && tDark & ": the sheet", \
            the editModeDark of widget 1 of tEditor is (tDark and the platform is "Linux")
      TestAssert "dark" && tDark & ": and the blue of its highlighted icons", \
            (the hiliteColor of widget 1 of tEditor is "90,160,255") is (tDark and the platform is "Linux")
   end repeat
end TestTheItemsOfANavigationBar

-- The Geometry page: a picture of a window, with the names of its four
-- sides, four menus and the selected object in it
on TestTheGeometryPage
   local tInspector, tWindow, tPicture, tField, tButton
   repeat for each item tDark in "false,true"
      __Dark tDark
      put __Inspector("Geometry Manager") into tInspector
      if tInspector is empty then
         TestAssert "the Inspector opens", false
         exit TestTheGeometryPage
      end if
      put __Control(tInspector, "button", "Window") into tWindow
      put __Control(tInspector, "field", "Top object") into tField
      put __Control(tInspector, "button", "New Button") into tButton
      TestAssert "the page has its picture", tWindow is not empty
      TestAssert "and what is in it", tField is not empty and tButton is not empty
      if tWindow is empty or tField is empty or tButton is empty then exit repeat
      put the icon of tWindow into tPicture
      TestDiagnostic "dark" && tDark & ": picture" && tPicture & ", a side's name" && the foregroundColor of tField
      if tDark then
         TestAssert "dark: the window is the dark one", tPicture is among the items of "1210116,1210117,1210118"
         TestAssert "dark: the names of its sides are light", item 1 of the foregroundColor of tField > 180
         TestAssert "dark: the selected object is not as light as its words", item 1 of the backgroundColor of tButton < 100
      else
         TestAssert "light: the window is the light one", tPicture is among the items of "210116,210117,210118"
         TestAssert "light: the selected object has no colour of its own", the backgroundColor of tButton is empty
      end if
   end repeat
end TestTheGeometryPage

-- The lines of two lists, as light on a dark field as on a white one: the
-- one between the columns of a stack's Stack files, and those of the grid
-- in a field's Contents
on TestTheLinesOfLists
   local tInspector, tField, tColour
   repeat for each item tDark in "false,true"
      __Dark tDark
      put __Inspector("Stack files", the long id of stack kStack) into tInspector
      put __Control(tInspector, "field", "stackFilesField") into tField
      TestAssert "a stack has its files", tField is not empty
      if tField is not empty then
         put the borderColor of tField into tColour
         TestDiagnostic "dark" && tDark & ": Stack files' line" && tColour
         TestAssert "dark" && tDark & ": the line of Stack files", (tColour is "90,90,90") is tDark
      end if
      put __Inspector("Contents", the long id of field "Words" of card 1 of stack kStack) into tInspector
      put __Control(tInspector, "field", "htmltext") into tField
      TestAssert "a field has its contents", tField is not empty
      if tField is not empty then
         put the borderColor of tField into tColour
         TestDiagnostic "dark" && tDark & ": the grid's lines" && tColour
         TestAssert "dark" && tDark & ": the lines of Contents", (tColour is "90,90,90") is tDark
      end if
   end repeat
end TestTheLinesOfLists

-- The desktop switches: what the IDE sends its windows then
private command __Switch
   ideMessageSend "ideSystemAppearanceChanged"
   wait 300 milliseconds with messages
   TestSendWaitingMessages
end __Switch

on TestTheTreeIsMadeAgain
   local tInspector, tEditor, tTree, tRect, tValues
   put __Inspector("Custom") into tInspector
   TestAssert "the Inspector opens", tInspector is not empty
   if tInspector is empty then exit TestTheTreeIsMadeAgain
   put __Editor(tInspector, "customProperties") into tEditor
   TestAssert "at its custom properties", tEditor is not empty
   if tEditor is empty then exit TestTheTreeIsMadeAgain
   put the rect of stack tInspector into tRect
   -- (a colour of neither appearance)
   put the long id of widget 1 of tEditor into tTree
   set the backgroundColor of tTree to "1,2,3"
   __Switch
   put __Editor(tInspector, "customProperties") into tEditor
   TestAssert "the custom properties are there still", tEditor is not empty
   TestAssert "in the colours of the appearance", the backgroundColor of widget 1 of tEditor is not "1,2,3"
   put the arrayData of widget 1 of tEditor into tValues
   TestAssert "with their values", "uOne" is among the keys of tValues
   TestAssert "in the same section", __Section(tInspector) is "Custom"
   TestDiagnostic "the window was" && tRect && "and is" && the rect of stack tInspector
   TestAssert "the window is where it was", the rect of stack tInspector is tRect
end TestTheTreeIsMadeAgain

-- A name that is being typed is set, as when one clicks elsewhere
on TestWhatIsTypedCounts
   local tInspector, tEditor, tField, i
   put __Inspector("Basic") into tInspector
   if tInspector is empty then
      TestAssert "the Inspector opens", false
      exit TestWhatIsTypedCounts
   end if
   put __Editor(tInspector, "name") into tEditor
   repeat with i = 1 to the number of fields of tEditor
      if not the lockText of field i of tEditor then put the long id of field i of tEditor into tField
   end repeat
   TestAssert "the name has a field", tField is not empty
   if tField is empty then exit TestWhatIsTypedCounts
   set the defaultStack to tInspector
   select text of tField
   type "Pull"
   TestDiagnostic "typed" && text of tField & ", the focus is in" && the focusedObject
   __Switch
   TestAssert "what was typed is the button's name", there is a button "Pull" of card 1 of stack kStack
   TestAssert "and the Inspector shows it", the editorValue of __Editor(tInspector, "name") is "Pull"
end TestWhatIsTypedCounts

-- A popup that belongs to an editor stays open
on TestAnOpenPopupStays
   local tInspector, tEditor
   put __Inspector("Custom") into tInspector
   if tInspector is empty then
      TestAssert "the Inspector opens", false
      exit TestAnOpenPopupStays
   end if
   create stack "revPropertyPopup test"
   go stack "revPropertyPopup test"
   put __Editor(tInspector, "customProperties") into tEditor
   set the backgroundColor of widget 1 of tEditor to "1,2,3"
   __Switch
   TestAssert "the popup is open still", "revPropertyPopup test" is among the lines of the openStacks
   TestAssert "and its editor is there", exists(tEditor) and the backgroundColor of widget 1 of tEditor is "1,2,3"
   delete stack "revPropertyPopup test"
end TestAnOpenPopupStays

-- One that was closed is told nothing
on TestAClosedInspectorIsLeft
   local tInspector, tError
   put __Inspector("Custom") into tInspector
   __CloseInspectors
   try
      __Switch
   catch tError
   end try
   TestAssert "no error after it was closed", tError is empty
   TestAssert "and it stays closed", tInspector is not among the lines of the openStacks
end TestAClosedInspectorIsLeft
