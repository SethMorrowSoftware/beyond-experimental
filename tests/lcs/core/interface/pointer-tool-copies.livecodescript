script "CoreInterfacePointerToolCopies"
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

-- The copies that the pointer tool makes when objects are dragged with the Control key
-- (Option on a Mac): what they are, where they go, which messages they get, and what
-- undo takes back.

constant kStack = "Pointer tool copies"
constant kObjects = "Button,Field,Graphic,Group,Scrollbar,Image"

global gCopiesLog, gCopiesOriginals

local sLook

on TestSetup
   local tMessage, tScript, tName
   TestSkipIfNot "desktop"
   TestSkipIfNot "ui"
   put the lookAndFeel into sLook
   create stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 60,60,560,460
   create button "Button"
   set the rect of button "Button" to 40,40,120,80
   create field "Field"
   set the rect of field "Field" to 160,40,260,120
   create graphic "Graphic"
   set the style of graphic "Graphic" to "rectangle"
   set the opaque of graphic "Graphic" to true
   set the rect of graphic "Graphic" to 40,160,100,230
   create button "One"
   set the rect of button "One" to 200,200,240,230
   create button "Two"
   set the rect of button "Two" to 260,250,300,290
   group button "One" and button "Two"
   set the name of last group to "Group"
   create scrollbar "Scrollbar"
   set the rect of scrollbar "Scrollbar" to 300,40,320,140
   create image "Image"
   set the rect of image "Image" to 340,40,400,100

   -- The messages that come of a drag are kept with the name of who gets them, and
   -- with "copy of" for one that was not there before
   put empty into gCopiesOriginals
   repeat for each item tName in kObjects & ",One,Two"
      put the id of control tName & comma after gCopiesOriginals
   end repeat
   put "global gCopiesLog, gCopiesOriginals" & return & \
         "command keep pMessage, pId, pName" & return & \
         "   if pId is not among the items of gCopiesOriginals then put " & quote & "copy of " & quote & " before pName" & return & \
         "   put pMessage && pName & comma after gCopiesLog" & return & \
         "end keep" & return into tScript
   repeat for each item tMessage in "mouseDown,mouseUp,mouseRelease,moveControl,resizeControl,selectedObjectChanged,newButton,newField,newGraphic,newScrollbar,newImage,newGroup"
      put format("on %s\n   keep \"%s\", the short id of the target, the short name of the target\n   pass %s\nend %s\n", \
            tMessage, tMessage, tMessage, tMessage) after tScript
   end repeat
   set the script of stack kStack to tScript
   choose pointer tool
   set the grid to false
   select empty
end TestSetup

on TestTeardown
   set the dragSpeed to 0
   choose browse tool
   set the grid to true
   set the gridSize to 8
   set the selectGroupedControls to false
   if sLook is not empty then set the lookAndFeel to sLook
   if there is a stack kStack then delete stack kStack
end TestTeardown

-- With this key the pointer drags copies
private function _CopyKey
   if the platform is "MacOS" then return "optionKey"
   return "controlKey"
end _CopyKey

private function _Rects
   local tRects, tName
   repeat for each item tName in kObjects
      put the rect of control tName into tRects[tName]
   end repeat
   return tRects
end _Rects

-- The objects of the list are where they were. (Each of these is the first with its name: a
-- copy lies in front of it)
private command _CheckRects pWhat, pRects
   local tName
   repeat for each item tName in kObjects
      TestAssertIs pWhat & ":" && tName, the rect of control tName, pRects[tName]
   end repeat
end _CheckRects

private function _Moved pRect, pX, pY
   return item 1 of pRect + pX, item 2 of pRect + pY, item 3 of pRect + pX, item 4 of pRect + pY
end _Moved

-- A place in an object that is on none of its handles
private function _In pName
   return the left of control pName + 14, the top of control pName + 14
end _In

-- The first of the list with a click, the others with the shift key
private command _Select pNames
   local tName
   select empty
   repeat for each item tName in pNames
      if tName is item 1 of pNames then click at _In(tName)
      else click at _In(tName) with shiftKey
   end repeat
   TestAssertIs pNames && "selected", _Selected(), pNames
end _Select

private command _Drag pName, pX, pY, pKeys
   local tFrom, tTo
   put _In(pName) into tFrom
   put (item 1 of tFrom + pX) & comma & (item 2 of tFrom + pY) into tTo
   put empty into gCopiesLog
   if pKeys is empty then drag from tFrom to tTo
   else do "drag from tFrom to tTo with" && pKeys
end _Drag

-- What is selected, "Button,Field": all of them are copies, or none is
private function _Selected
   local tSelected, tLine, tNames, tCopies
   put the selectedObjects into tSelected
   if tSelected is empty then return "none"
   repeat for each line tLine in tSelected
      put the short name of tLine & comma after tNames
      if the short id of tLine is not among the items of gCopiesOriginals then add 1 to tCopies
   end repeat
   delete char -1 of tNames
   if tCopies is empty then return tNames
   if tCopies < the number of lines of tSelected then return "a copy and another of" && tNames
   return "copies of" && tNames
end _Selected

on TestACopyOfEachKind
   local tBefore, tName, tCopy, tCount
   set the defaultStack to kStack
   put _Rects() into tBefore
   repeat for each item tName in kObjects
      put the number of controls into tCount
      _Drag tName, 34, 21, _CopyKey()
      put the selectedObjects into tCopy
      TestAssertIs "what is selected then", _Selected(), "copies of" && tName
      TestAssertIs "where the copy is", the rect of tCopy, _Moved(tBefore[tName], 34, 21)
      _CheckRects "the others stay", tBefore
      if tName is "Group" then
         TestAssertIs "how many objects there are more", the number of controls - tCount, 3
         TestAssertIs "where a button of the copied group is", the rect of button "One" of tCopy, "234,221,274,251"
         TestAssertIs "where the one of the other group is", the rect of button "One" of group "Group", "200,200,240,230"
      else
         TestAssertIs "how many objects there are more", the number of controls - tCount, 1
      end if
      TestAssert "it lies in front of all others", the layer of tCopy > the layer of control "Image"
      delete tCopy
      _CheckRects "without it", tBefore
   end repeat
end TestACopyOfEachKind

on TestACopyHasWhatTheOtherHas
   local tCopy
   set the defaultStack to kStack
   set the text of field "Field" to "one" & return & "two"
   set the textStyle of line 2 of field "Field" to "bold"
   set the uCopies of field "Field" to "mine"
   set the script of field "Field" to "on copiesTest" & return & "end copiesTest"
   set the lockText of field "Field" to true
   _Drag "Field", 34, 21, _CopyKey()
   put the selectedObjects into tCopy
   TestAssertIs "its text", the htmlText of tCopy, the htmlText of field "Field"
   TestAssertIs "its custom property", the uCopies of tCopy, "mine"
   TestAssertIs "its script", the script of tCopy, the script of field "Field"
   TestAssertIs "its lockText", the lockText of tCopy, true
end TestACopyHasWhatTheOtherHas

on TestMessagesOfACopy
   local tMessages
   set the defaultStack to kStack
   _Drag "Button", 34, 21, _CopyKey()
   put "mouseDown Button,selectedObjectChanged Button,newButton copy of Button,selectedObjectChanged copy of Button," & \
         "moveControl copy of Button,mouseUp copy of Button," into tMessages
   TestAssertIs "of a button that was not selected", gCopiesLog, tMessages
   select button "Button"
   _Drag "Button", 0, 21, _CopyKey()
   replace "selectedObjectChanged Button," with empty in tMessages
   TestAssertIs "of one that was", gCopiesLog, tMessages
   _Drag "Group", 34, 21, _CopyKey()
   TestAssertIs "of a group", gCopiesLog, "mouseDown Group,selectedObjectChanged Group,newGroup copy of Group," & \
         "selectedObjectChanged copy of Group,moveControl copy of Group,mouseUp copy of Group,"
end TestMessagesOfACopy

on TestCopiesOfSeveral
   local tBefore, tCopies
   set the defaultStack to kStack
   put _Rects() into tBefore
   _Select "Graphic,Group,Button"
   _Drag "Group", -20, 12, _CopyKey()
   put the selectedObjects into tCopies
   TestAssertIs "the copies are selected in the order of their layers", _Selected(), "copies of Button,Graphic,Group"
   TestAssertIs "the button's", the rect of (line 1 of tCopies), _Moved(tBefore["Button"], -20, 12)
   TestAssertIs "the graphic's", the rect of (line 2 of tCopies), _Moved(tBefore["Graphic"], -20, 12)
   TestAssertIs "the group's", the rect of (line 3 of tCopies), _Moved(tBefore["Group"], -20, 12)
   _CheckRects "the others stay", tBefore
   TestAssertIs "the messages", gCopiesLog, "mouseDown Group,newButton copy of Button,newGraphic copy of Graphic,newGroup copy of Group," & \
         "selectedObjectChanged copy of Group,moveControl copy of Group,mouseUp copy of Group,"
   undo
   TestAssertIs "undo moves the button's", the rect of (line 1 of tCopies), tBefore["Button"]
   TestAssertIs "and the graphic's", the rect of (line 2 of tCopies), tBefore["Graphic"]
   TestAssertIs "and the group's", the rect of (line 3 of tCopies), tBefore["Group"]
   undo
   TestAssertIs "undo again", the rect of (line 3 of tCopies), _Moved(tBefore["Group"], -20, 12)
end TestCopiesOfSeveral

-- They are made in the group, and are dragged there as copies on the card are
on TestCopiesInAGroup
   local tOne, tTwo, tBefore, tCopies, tMessages
   set the defaultStack to kStack
   set the selectGroupedControls to true
   put _Rects() into tBefore
   put the rect of button "One" into tOne
   put the rect of button "Two" into tTwo
   _Drag "One", 24, 36, _CopyKey()
   put the selectedObjects into tCopies
   TestAssertIs "the copy is selected", _Selected(), "copies of One"
   TestAssertIs "it is in the group", the short name of the owner of tCopies, "Group"
   TestAssertIs "it is where the pointer went", the rect of tCopies, _Moved(tOne, 24, 36)
   TestAssertIs "the other stays", the rect of button "One" of group "Group", tOne
   _CheckRects "the others stay", tBefore
   put "mouseDown One,selectedObjectChanged One,newButton copy of One,selectedObjectChanged copy of One," & \
         "moveControl copy of One,mouseUp copy of One," into tMessages
   TestAssertIs "the messages are those of a copy on the card", gCopiesLog, tMessages
   undo
   TestAssertIs "undo moves it to the other", the rect of tCopies, tOne

   -- (In more than one step)
   set the dragSpeed to 400
   _Drag "Two", 20, -30, _CopyKey()
   set the dragSpeed to 0
   put the selectedObjects into tCopies
   TestAssertIs "another is selected", _Selected(), "copies of Two"
   TestAssertIs "it follows the pointer to the end", the rect of tCopies, _Moved(tTwo, 20, -30)
   replace "One" with "Two" in tMessages
   TestAssertIs "with the same messages", gCopiesLog, tMessages

   select button "One" and button "Two"
   _Drag "Two", 10, 20, _CopyKey()
   put the selectedObjects into tCopies
   TestAssertIs "copies of both", _Selected(), "copies of One,Two"
   TestAssertIs "the first one's", the rect of (line 1 of tCopies), _Moved(tOne, 10, 20)
   TestAssertIs "the second one's", the rect of (line 2 of tCopies), _Moved(tTwo, 10, 20)
   TestAssertIs "both in the group", the short name of the owner of (line 2 of tCopies), "Group"
end TestCopiesInAGroup

on TestCopiesInAGroupOfAGroup
   local tOne, tCopy
   set the defaultStack to kStack
   group button "Button" and group "Group"
   set the name of last group to "Outer"
   select empty
   set the selectGroupedControls to true
   put the rect of button "One" into tOne
   _Drag "One", 30, 20, _CopyKey()
   put the selectedObject into tCopy
   TestAssertIs "the copy is selected", _Selected(), "copies of One"
   TestAssertIs "it is in the outer group", the short name of the owner of tCopy, "Outer"
   TestAssertIs "it is where the pointer went", the rect of tCopy, _Moved(tOne, 30, 20)
   TestAssertIs "the messages", gCopiesLog, "mouseDown One,selectedObjectChanged One,newButton copy of One," & \
         "selectedObjectChanged copy of One,moveControl copy of One,mouseUp copy of One,"
   undo
   TestAssertIs "undo moves it to the other", the rect of tCopy, tOne
end TestCopiesInAGroupOfAGroup

on TestACopyOfACopy
   local tBefore
   set the defaultStack to kStack
   put _Rects() into tBefore
   _Drag "Button", 100, 100, _CopyKey()
   put empty into gCopiesLog
   do "drag from 154,154 to 164,174 with" && _CopyKey()
   TestAssertIs "how many buttons there are", the number of buttons of card 1, 5
   TestAssertIs "where the last one is", the rect of the selectedObjects, _Moved(tBefore["Button"], 110, 120)
   _CheckRects "the others stay", tBefore
end TestACopyOfACopy

on TestNoCopyWithoutAMove
   local tCount, tBefore
   set the defaultStack to kStack
   put _Rects() into tBefore
   put the number of controls into tCount
   _Drag "Button", 0, 0, _CopyKey()
   TestAssertIs "a click with the key", _Selected() && the number of controls, "Button" && tCount
   TestAssertIs "its messages", gCopiesLog, "mouseDown Button,selectedObjectChanged Button,mouseUp Button,"
   set the gridSize to 20
   set the grid to true
   _Drag "Button", 6, 6, _CopyKey()
   TestAssertIs "less than the grid", _Selected() && the number of controls, "Button" && tCount
   _CheckRects "all stay", tBefore
   _Drag "Button", 33, 26, _CopyKey()
   TestAssertIs "more than the grid", _Selected() && the number of controls, "copies of Button" && tCount + 1
   TestAssertIs "the copy snaps to it", the rect of the selectedObjects, _Moved(tBefore["Button"], 40, 20)
end TestNoCopyWithoutAMove

on TestOtherKeysMakeNoCopy
   local tCount, tKeys, tOther, tRect
   set the defaultStack to kStack
   put the number of controls into tCount
   if _CopyKey() is "optionKey" then put "controlKey" into tOther
   else put "optionKey" into tOther
   repeat for each line tKeys in "shiftKey" & return & tOther & return & \
         _CopyKey() & comma & "shiftKey" & return & _CopyKey() & comma & tOther
      select empty
      put the rect of button "Button" into tRect
      _Drag "Button", 5, 8, tKeys
      TestAssertIs "how many objects there are after a drag with" && tKeys, the number of controls, tCount
      TestAssertIs "where the button is", the rect of button "Button", _Moved(tRect, 5, 8)
   end repeat
end TestOtherKeysMakeNoCopy

-- The key is the one of the look
on TestTheKeyOfTheLook
   local tCount
   set the defaultStack to kStack
   set the lookAndFeel to "Macintosh"
   put the number of controls into tCount
   _Drag "Button", 5, 8, "controlKey"
   TestAssertIs "Control in the look of a Mac", _Selected() && the number of controls, "Button" && tCount
   _Drag "Button", 5, 8, "optionKey"
   TestAssertIs "Option", _Selected() && the number of controls, "copies of Button" && tCount + 1
end TestTheKeyOfTheLook

-- A locked one can be copied though it cannot be moved, and the copy that the pointer
-- drags is not locked
on TestCopiesOfLockedOnes
   local tBefore, tCopies
   set the defaultStack to kStack
   put _Rects() into tBefore
   set the lockLoc of button "Button" to true
   set the lockLoc of field "Field" to true
   _Drag "Button", 34, 21, _CopyKey()
   put the selectedObjects into tCopies
   TestAssertIs "where the copy is", _Selected() && the rect of tCopies, "copies of Button" && _Moved(tBefore["Button"], 34, 21)
   TestAssertIs "whether they are locked", the lockLoc of button "Button" && the lockLoc of tCopies, "true false"
   delete tCopies

   _Select "Field,Graphic"
   _Drag "Graphic", 34, 21, _CopyKey()
   put the selectedObjects into tCopies
   TestAssertIs "both are copied", _Selected(), "copies of Field,Graphic"
   TestAssertIs "the one that the pointer drags is moved", the rect of (line 2 of tCopies), _Moved(tBefore["Graphic"], 34, 21)
   TestAssertIs "the copy of a locked one beside it is locked too, and stays", \
         the lockLoc of (line 1 of tCopies) && the rect of (line 1 of tCopies), true && tBefore["Field"]
   _CheckRects "the others stay", tBefore
end TestCopiesOfLockedOnes

on TestUndoACopy
   local tBefore, tCopy
   set the defaultStack to kStack
   put _Rects() into tBefore
   _Drag "Graphic", 34, 21, _CopyKey()
   put the selectedObjects into tCopy
   undo
   TestAssertIs "it is where the other one is", _Selected() && the rect of tCopy, "copies of Graphic" && tBefore["Graphic"]
   undo
   TestAssertIs "undo again", the rect of tCopy, _Moved(tBefore["Graphic"], 34, 21)
   _CheckRects "the others stay", tBefore
end TestUndoACopy

-- The handles size, also with the key
on TestTheKeyAtAHandle
   local tCount
   set the defaultStack to kStack
   put the number of controls into tCount
   select field "Field"
   put empty into gCopiesLog
   do "drag from 258,118 to 278,128 with" && _CopyKey()
   TestAssertIs "how many objects there are", the number of controls, tCount
   TestAssertIs "the size of the field", the rect of field "Field", "160,40,280,130"
   TestAssertIs "the messages", gCopiesLog, "mouseDown Field,resizeControl Field,mouseUp Field,"
end TestTheKeyAtAHandle
