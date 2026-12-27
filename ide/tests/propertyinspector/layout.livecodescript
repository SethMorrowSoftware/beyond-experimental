script "PropertyInspectorLayout"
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

-- OXT-Beyond: what the Property Inspector shows has room in it: nothing of
-- a row is cut off or empty.

constant kStack = "TestInspectorLayout"

on TestSetup
   create stack kStack
   set the rect of stack kStack to 60,60,460,360
   set the defaultStack to kStack
   create button "Push"
   set the rect of button "Push" to 140,20,240,50
   create field "Words"
   set the rect of field "Words" to 20,60,240,120
end TestSetup

on TestTeardown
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

-- A new widget of the kind pKind in the test's stack
private function __Widget pName, pKind
   set the defaultStack to kStack
   create widget pName as pKind
   return the long id of widget pName of card 1 of stack kStack
end __Widget

private function __ID pName
   return the long id of control pName of card 1 of stack kStack
end __ID

-- The Inspector open at pSection on pObjects, one object to a line, or
-- empty
private function __Inspector pSection, pObjects
   local tStack
   __CloseInspectors
   go stack kStack
   choose pointer tool
   revIDESelectObjects pObjects
   wait 200 milliseconds with messages
   revIDEInspectObjects pObjects
   wait 500 milliseconds with messages
   repeat for each line tStack in the openStacks
      if tStack begins with "revPropertyInspector" then
         dispatch "inspectorSectionChanged" to stack tStack with pSection
         wait 500 milliseconds with messages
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

-- A clock's Timezone showed nothing, as if there were no choice to make
on TestTheTimezoneOfAClock
   local tClock, tOther, tInspector, tEditor, tMenu, tEnd
   put __Widget("Clock", "com.livecode.widget.clock") into tClock
   put __Inspector("Basic", tClock) into tInspector
   put __Editor(tInspector, "timeZone") into tEditor
   TestAssert "a clock has its timezone", tEditor is not empty
   if tEditor is empty then exit TestTheTimezoneOfAClock
   put the long id of button "pulldown" of tEditor into tMenu
   TestDiagnostic "timezone" && quote & the timeZone of tClock & quote & ", the menu says" && quote & the label of tMenu & quote
   TestAssert "a new clock is at the local time", the label of tMenu is "Local Time"
   TestAssert "the menu looks like one", the menuMode of tMenu is "option"

   -- another choice, and two clocks that differ
   set the timeZone of tClock to 3600
   put the milliseconds + 15000 into tEnd
   repeat while the label of tMenu is "Local Time" and the milliseconds < tEnd
      wait 20 milliseconds with messages
   end repeat
   TestDiagnostic "then" && quote & the timeZone of tClock & quote & ", the menu says" && quote & the label of tMenu & quote
   TestAssert "the menu follows the clock", the label of tMenu is not "Local Time" and word 1 of the label of tMenu is not empty
   put __Widget("Clock 2", "com.livecode.widget.clock") into tOther
   put __Inspector("Basic", tClock & return & tOther) into tInspector
   put __Editor(tInspector, "timeZone") into tEditor
   TestAssert "two clocks have a timezone", tEditor is not empty
   if tEditor is empty then exit TestTheTimezoneOfAClock
   TestAssert "that says nothing when they differ", word 1 of the label of button "pulldown" of tEditor is empty
end TestTheTimezoneOfAClock

-- The button Clear beside a colour can only be used when there is one to
-- clear: of several objects with different colours, all from their owners
-- or the desktop's, none has one
on TestClearForSeveralObjects
   local tBoth, tInspector, tEditor
   set the backgroundColor of card 1 of stack kStack to "200,220,240"
   put __ID("Push") & return & __ID("Words") into tBoth
   -- (values that differ, neither object's own)
   group button "Push" of card 1 of stack kStack
   set the backgroundColor of the last group of card 1 of stack kStack to "250,200,200"
   put the long id of button "Push" of card 1 of stack kStack into line 1 of tBoth
   TestAssert "the two differ", \
         the effective backgroundColor of button "Push" of card 1 of stack kStack is not \
         the effective backgroundColor of field "Words" of card 1 of stack kStack

   put __Inspector("Colors", tBoth) into tInspector
   put __Editor(tInspector, "backgroundColor") into tEditor
   TestAssert "they have a background", tEditor is not empty
   if tEditor is empty then exit TestClearForSeveralObjects
   TestAssert "as different values", the editorConflicted of tEditor is true
   TestAssert "none has its own: nothing to clear", not the enabled of button "clearColour" of tEditor

   set the backgroundColor of field "Words" of card 1 of stack kStack to "1,2,3"
   put __Inspector("Colors", tBoth) into tInspector
   put __Editor(tInspector, "backgroundColor") into tEditor
   TestAssert "one has its own: it can be cleared", the enabled of button "clearColour" of tEditor
end TestClearForSeveralObjects

-- The four check boxes of the Geometry page are as high as their words
on TestTheCheckBoxesOfGeometry
   local tInspector, tName, tBox
   put __Inspector("Geometry Manager", __ID("Words")) into tInspector
   repeat for each item tName in "Prevent object clipping text,Horizontal Scrollbar,Vertical Scrollbar,limitsize"
      put __Control(tInspector, "button", tName) into tBox
      TestAssert tName && "is there", tBox is not empty
      if tBox is empty then next repeat
      TestDiagnostic tName && "is" && the height of tBox && "high, its words" && \
            the formattedHeight of tBox - the topMargin of tBox - the bottomMargin of tBox
      TestAssert tName && "has room for its words", \
            the height of tBox >= the formattedHeight of tBox - the topMargin of tBox - the bottomMargin of tBox + 2
   end repeat
end TestTheCheckBoxesOfGeometry

-- A widget's kind can only be read: its row asks for the room that all of
-- it needs. (Whether the window had it before depended on the other rows.)
on TestTheKindOfAWidget
   local tInspector, tEditor, tField
   put __Inspector("Basic", __Widget("Clock", "com.livecode.widget.clock")) into tInspector
   put __Editor(tInspector, "kind") into tEditor
   TestAssert "a widget has its kind", tEditor is not empty
   if tEditor is empty then exit TestTheKindOfAWidget
   put the long id of field 1 of tEditor into tField
   TestDiagnostic text of tField && "needs" && the formattedWidth of tField & ", asks for" && \
         the editorMinWidth of tEditor && "and has" && the width of tField
   TestAssert "the kind is shown", text of tField is "com.livecode.widget.clock"
   TestAssert "its row asks for the room", the editorMinWidth of tEditor >= the formattedWidth of tField
   TestAssert "and has it", the width of tField >= the formattedWidth of tField

   -- a name can be as long as one likes: it does not make the window wider
   set the name of widget "Clock" of card 1 of stack kStack to \
         "a name that is a good deal longer than the Inspector's window is wide, and goes on"
   put __Inspector("Basic", the long id of widget 1 of card 1 of stack kStack) into tInspector
   put __Editor(tInspector, "name") into tEditor
   put the long id of field 1 of tEditor into tField
   TestAssert "a long name is shown", the number of chars of text of tField > 60
   TestAssert "and asks for no more room than a short one", the editorMinWidth of tEditor is 25
end TestTheKindOfAWidget

-- A list of colours, each with its button Clear: a line graph's
on TestAListOfColours
   local tInspector, tEditor, tLast
   put __Inspector("Colors", __Widget("Graph", "com.livecode.widget.linegraph")) into tInspector
   put __Editor(tInspector, "graphColors") into tEditor
   TestAssert "a line graph has its colours", tEditor is not empty
   if tEditor is empty then exit TestAListOfColours
   put the long id of the last group of tEditor into tLast
   TestDiagnostic the number of groups of tEditor && "groups, the last one from" && the left of tLast && "to" && \
         the right of tLast & ", the window is" && the width of stack tInspector && "wide"
   TestAssert "there are several", the number of groups of tEditor >= 3
   TestAssert "the last has its button", there is a button "clearColour" of tLast
   TestAssert "all of it is in the window", \
         the right of button "clearColour" of tLast <= the width of stack tInspector
   TestAssert "and in its row", the right of button "clearColour" of tLast <= the right of the owner of tEditor
end TestAListOfColours

-- The longest row of a section that scrolls: the scrollbar takes its room
-- beside it, not from it
on TestALongRowBesideTheScrollbar
   local tInspector, tEditor, tBox
   put __Inspector("Basic", __Widget("Tree", "com.livecode.widget.treeview")) into tInspector
   put __Editor(tInspector, "autoFoldStateReset") into tEditor
   if tEditor is empty then
      TestAssert "a tree view has its longest row", false
      exit TestALongRowBesideTheScrollbar
   end if
   put the long id of button "checkbox" of tEditor into tBox
   TestDiagnostic "scrollbar" && the vScrollbar of group "inspector" of stack tInspector & ", the row needs" && \
         the formattedWidth of tBox && "and has" && the width of tBox
   TestAssert "the section scrolls", the vScrollbar of group "inspector" of stack tInspector
   TestAssert "the row has room for its words", the width of tBox >= the formattedWidth of tBox
   TestAssert "in front of the scrollbar", the right of tBox <= \
         the right of group "inspector" of stack tInspector - the scrollbarWidth of group "inspector" of stack tInspector
end TestALongRowBesideTheScrollbar

-- A text of one line has no scrollbar; one that is higher than its field
-- does
on TestTheScrollbarOfATooltip
   local tInspector, tField, tText
   put __Inspector("Basic", __ID("Push")) into tInspector
   put the long id of field 1 of __Editor(tInspector, "tooltip") into tField
   TestAssert "an empty tooltip: no scrollbar", not the vScrollbar of tField
   repeat 40 times
      put "one more line" & return after tText
   end repeat
   set the tooltip of button "Push" of card 1 of stack kStack to tText
   put __Inspector("Basic", __ID("Push")) into tInspector
   put the long id of field 1 of __Editor(tInspector, "tooltip") into tField
   TestDiagnostic "a tooltip of 40 lines:" && the formattedHeight of tField && "in" && the height of tField
   TestAssert "a long one has a scrollbar", the vScrollbar of tField
   TestAssert "as it is higher than its field", the formattedHeight of tField > the height of tField

   -- typed, line after line
   set the tooltip of button "Push" of card 1 of stack kStack to empty
   put __Inspector("Basic", __ID("Push")) into tInspector
   put the long id of field 1 of __Editor(tInspector, "tooltip") into tField
   set the defaultStack to tInspector
   select text of tField
   type "first"
   TestAssert "one typed line: no scrollbar", not the vScrollbar of tField
   type return & "second" & return & "third"
   TestDiagnostic "typed" && the number of lines of text of tField && "lines:" && the formattedHeight of tField && "in" && the height of tField
   TestAssert "three typed lines: a scrollbar", the vScrollbar of tField
   TestAssert "and all three are there", text of tField is "first" & return & "second" & return & "third"
end TestTheScrollbarOfATooltip

-- An object's name with the buttons Edit Script and Inspect object under
-- it: the second's words are the shorter ones where the longer do not fit
on TestInspectObjectInANarrowRow
   local tInspector, tEditor, tButton, tWidth, tShown
   put __Inspector("Advanced", __ID("Push")) into tInspector
   put __Editor(tInspector, "behavior") into tEditor
   TestAssert "a button has its behavior", tEditor is not empty
   if tEditor is empty then exit TestInspectObjectInANarrowRow
   put the long id of button "Inspect object" of tEditor into tButton
   repeat for each item tWidth in "300,150"
      lock messages
      set the lockLoc of tEditor to true
      set the width of tEditor to tWidth
      unlock messages
      dispatch "editorResize" to tEditor
      put the label of tButton into tShown
      if tShown is empty then put the short name of tButton into tShown
      TestDiagnostic tWidth && "wide: the button says" && tShown & "," && the formattedWidth of tButton && "in" && the width of tButton
      TestAssert "a row of" && tWidth & ": the button's words fit", the formattedWidth of tButton <= the width of tButton
      TestAssert "a row of" && tWidth & ": it says what it does", tShown is item (3 - (tWidth div 150)) of "Inspect object,Inspect"
      TestAssert "a row of" && tWidth & ": and does it", the short name of tButton is "Inspect object"
      TestAssert "a row of" && tWidth & ": the buttons are as high as a Mac's", \
            the height of tButton is 24 and the height of button "Edit script" of tEditor is 24
      TestAssert "a row of" && tWidth & ": and in the row", the bottom of tButton <= the bottom of tEditor
   end repeat
end TestInspectObjectInANarrowRow

-- The buttons and menus of the Inspector's rows, as they are in the files:
-- lower than these a Mac's are cut off. (The menu of the custom property
-- sets gets its height when the page is laid out.)
on TestTheButtonsAreAsHighAsAMacs
   local tFolder, tFile, tStack, tCard, tWords, tLow, tCount, tLoaded
   set the itemDelimiter to slash
   put the long id of stack (item 1 to -3 of the filename of this me & "/_windowwords.livecodescript") into tWords
   put revEnvironmentToolsetPath() & "/palettes/inspector/editors" into tFolder
   put files(tFolder) into tLoaded
   filter tLoaded with "*.livecode"
   put 0 into tCount
   insert the script of tWords into back
   try
      repeat for each line tFile in tLoaded
         lock messages
         put the short name of stack (tFolder & slash & tFile) into tStack
         unlock messages
         if tStack is "com.livecode.pi.customprops" then next repeat
         repeat with tCard = 1 to the number of cards of stack tStack
            put buttonsTooLow(tStack, tCard) into tLow
            add 1 to tCount
            if tLow is not empty then
               TestDiagnostic tStack & ":" && tLow
               TestAssert "the buttons of" && tStack && "are high enough", false
            end if
         end repeat
      end repeat
      TestAssert "the buttons of" && tCount && "cards are high enough", tCount > 30
   catch tError
      TestAssert "no error:" && tError, false
   end try
   remove the script of tWords from back
end TestTheButtonsAreAsHighAsAMacs
