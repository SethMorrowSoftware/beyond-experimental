script "CoreInterfacePointerToolHandlers"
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

-- Handlers of the messages that come while the pointer tool moves, sizes or copies
-- objects, or a tool makes a new one, and that delete, cut, group or ungroup what is
-- dragged, select something else, or leave the card. LiveCode 9.6.3 gives the same in the
-- tests that it does not stop in, but for the undo of several objects that were deleted.

constant kStack = "Pointer tool handlers"
constant kObjects = "Button,Field,Graphic,Group,One,Two"
constant kPlaces = "40,40,120,80;160,40,260,120;40,160,100,230;196,196,304,294;200,200,240,230;260,250,300,290"

-- What the handler does, and at which message: the first one of this name after the
-- button went down. gPointerDone is how often it did
global gPointerMessage, gPointerAct, gPointerIsDown, gPointerDone

-- The ids of the objects, in the order of kObjects; the name and the owner of each id; the
-- place of each name
local sIds, sNames, sOwners, sPlaces

on TestSetup
   TestSkipIfNot "desktop"
   TestSkipIfNot "ui"
end TestSetup

on TestTeardown
   set the dragSpeed to 0
   choose browse tool
   set the grid to true
   set the selectGroupedControls to false
   _Unmake
end TestTeardown

-- (LiveCode 9.6.3 stops when the defaultStack is deleted and something waits after it)
private command _Unmake
   put empty into gPointerMessage
   set the defaultStack to the short name of me
   if there is a stack kStack then delete stack kStack
end _Unmake

private command _Make
   local tScript, tMessage, tName, tId, i
   _Unmake
   create stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 60,60,560,460
   create button "Button"
   create field "Field"
   create graphic "Graphic"
   set the style of graphic "Graphic" to "rectangle"
   set the opaque of graphic "Graphic" to true
   create button "One"
   create button "Two"
   set the itemDelimiter to ";"
   repeat with i = 1 to 6
      if i is not 4 then set the rect of control (item i of "Button;Field;Graphic;Group;One;Two") to item i of kPlaces
   end repeat
   group button "One" and button "Two"
   set the name of last group to "Group"
   create card "Other"
   create field "Other"
   go card 1
   set the itemDelimiter to comma
   put empty into sIds
   put empty into sNames
   put empty into sOwners
   repeat for each item tName in kObjects
      put the short id of control tName into tId
      put tId & comma after sIds
      put tName into sNames[tId]
      put the short id of the owner of control tName into sOwners[tId]
      put the rect of control tName into sPlaces[tName]
   end repeat
   put "global gPointerMessage, gPointerAct, gPointerIsDown, gPointerDone" & return & \
         "command keep pMessage" & return & \
         "   if pMessage is " & quote & "mouseDown" & quote & " then put true into gPointerIsDown" & return & \
         "   if pMessage is not gPointerMessage or gPointerIsDown is not true then exit keep" & return & \
         "   put empty into gPointerMessage" & return & \
         "   add 1 to gPointerDone" & return & \
         "   do gPointerAct" & return & \
         "end keep" & return into tScript
   repeat for each item tMessage in "mouseDown,mouseMove,mouseUp,moveControl,resizeControl,selectedObjectChanged,undoChanged,newButton,newGroup"
      put format("on %s\n   keep \"%s\"\n   pass %s\nend %s\n", tMessage, tMessage, tMessage, tMessage) after tScript
   end repeat
   set the script of stack kStack to tScript
   choose pointer tool
   set the grid to false
   set the selectGroupedControls to false
   select empty
end _Make

-- What has changed since the stack was made: what is gone, has moved ("by 36,40") or has
-- another size, what is new, and what is selected. What happened to a whole group is not
-- said again of the objects in it
private function _Changes
   local tChanges, tIds, tId, tNames, tRects, tOwners, tTexts, tSelected, tLine, i
   set the defaultStack to kStack
   if the number of cards is 1 then return "the card gone"
   put sIds into tIds
   put sNames into tNames
   put sOwners into tOwners
   repeat with i = 1 to the number of controls of card 1
      put the short id of control i of card 1 into tId
      put the rect of control i of card 1 into tRects[tId]
      if tId is among the items of tIds then next repeat
      put tId & comma after tIds
      put the short name of control i of card 1 into tNames[tId]
      put the short id of the owner of control i of card 1 into tOwners[tId]
   end repeat
   repeat for each item tId in tIds
      put _Moved(tRects[tId], sPlaces[tNames[tId]]) into tTexts[tId]
      if tId is among the items of sIds and tTexts[tId] is "by 0,0" then next repeat
      if tTexts[tId] is tTexts[tOwners[tId]] then next repeat
      if tNames[tId] is "Group" and tTexts[tId] is "gone" and tRects[item 5 of sIds] & tRects[item 6 of sIds] is not empty then
         put "ungrouped" into tTexts[tId]
      end if
      put _Name(tId, tNames[tId]) && tTexts[tId] & "; " after tChanges
   end repeat
   if the number of this card is not 1 then put "card" && the number of this card & "; " before tChanges
   put the selectedObjects into tSelected
   if tSelected is empty then return tChanges & "none selected"
   repeat for each line tLine in tSelected
      if word 1 of tLine is among the items of "card,stack" then put "the" && word 1 of tLine & comma after tChanges
      else if there is a tLine then put _Name(the short id of tLine, the short name of tLine) & comma after tChanges
      else put "something that is gone," after tChanges
   end repeat
   return char 1 to -2 of tChanges && "selected"
end _Changes

private function _Name pId, pName
   if pId is among the items of sIds then return pName
   if pName is among the items of kObjects then return "copy of" && pName
   return "new" && word 1 of pName
end _Name

private function _Moved pRect, pPlace
   local tX, tY
   if pRect is empty then return "gone"
   if pPlace is empty then return "at" && pRect
   put item 1 of pRect - item 1 of pPlace into tX
   put item 2 of pRect - item 2 of pPlace into tY
   if item 3 of pRect - item 3 of pPlace is tX and item 4 of pRect - item 4 of pPlace is tY then return "by" && tX & comma & tY
   return "is" && pRect
end _Moved

-- With this key the pointer drags copies
private function _CopyKey
   if the platform is "MacOS" then return "optionKey"
   return "controlKey"
end _CopyKey

-- Drags something in a new stack, and a handler of the message does the act then
private command _Drag pWay, pMessage, pAct
   _Make
   switch pWay
      case "move both"
      case "copy both"
         select button "Button" and field "Field"
         break
      case "size"
         select button "Button"
         break
      case "size group"
         select group "Group"
         break
      case "move in group"
      case "size in group"
      case "copy in group"
         set the selectGroupedControls to true
         if pWay is "size in group" then select button "One"
         break
      case "new"
         choose button tool
         break
   end switch
   put false into gPointerIsDown
   put 0 into gPointerDone
   put pAct into gPointerAct
   put pMessage into gPointerMessage
   switch pWay
      case "move"
      case "move both"
         drag from 54,54 to 90,94
         break
      case "size"
         drag from 118,78 to 150,110
         break
      case "copy"
      case "copy both"
         do "drag from 54,54 to 90,94 with" && _CopyKey()
         break
      case "move group"
         drag from 220,215 to 200,235
         break
      case "size group"
         drag from 302,292 to 324,314
         break
      case "copy group"
         do "drag from 220,215 to 200,235 with" && _CopyKey()
         break
      case "move in group"
         drag from 220,215 to 230,225
         break
      case "size in group"
         drag from 238,228 to 250,240
         break
      case "copy in group"
         do "drag from 220,215 to 230,225 with" && _CopyKey()
         break
      case "new"
         drag from 350,200 to 420,240
         break
   end switch
   put empty into gPointerMessage
   choose pointer tool
   set the selectGroupedControls to false
end _Drag

private function _Rects
   local tRects, i
   repeat with i = 1 to the number of controls of card 1
      put the rect of control i of card 1 & ";" after tRects
   end repeat
   return tRects
end _Rects

-- What goes with the pointer after the button came up. It comes over each object
private function _Follows
   local tRects, tLoc, i
   put _Rects() into tRects
   repeat with i = 1 to the number of controls of this card
      put the loc of control i of this card into tLoc
      drag from tLoc to tLoc
      if _Rects() is not tRects then return "something comes to" && the short name of control i of this card
   end repeat
   return "nothing"
end _Follows

-- Drags pWay while a handler of pMessage does pAct (with ' for quotes). pChanges is what has
-- changed then; pAfterUndo is what is left of that after an undo, when it takes something back
private command _Check pWay, pMessage, pAct, pChanges, pAfterUndo
   local tName
   put pWay & "," && pMessage & ":" && pAct into tName
   if pAfterUndo is empty then put pChanges into pAfterUndo
   replace "'" with quote in pAct
   _Drag pWay, pMessage, pAct
   TestAssertIs tName, _Changes(), pChanges
   TestAssertIs tName & ", how often", gPointerDone, 1
   undo
   TestAssertIs tName & ", undone", _Changes(), pAfterUndo
   TestAssertIs tName & ", what follows the pointer then", _Follows(), "nothing"
end _Check

-- The changes that a drag makes by itself
on TestNothingIsDone
   _Check "move", "mouseDown", "get 1", "Button by 36,40; Button selected", "Button selected"
   _Check "move", "selectedObjectChanged", "get 1", "Button by 36,40; Button selected", "Button selected"
   _Check "move", "mouseMove", "get 1", "Button by 36,40; Button selected", "Button selected"
   _Check "move", "undoChanged", "get 1", "Button by 36,40; Button selected", "Button selected"
   _Check "move", "moveControl", "get 1", "Button by 36,40; Button selected", "Button selected"
   _Check "move", "mouseUp", "get 1", "Button by 36,40; Button selected", "Button selected"
   _Check "move both", "moveControl", "get 1", \
         "Button by 36,40; Field by 36,40; Button,Field selected", \
         "Button,Field selected"
   _Check "size", "undoChanged", "get 1", "Button is 40,40,152,112; Button selected", "Button selected"
   _Check "size", "resizeControl", "get 1", "Button is 40,40,152,112; Button selected", "Button selected"
   _Check "size", "mouseUp", "get 1", "Button is 40,40,152,112; Button selected", "Button selected"
   _Check "copy", "newButton", "get 1", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy", "moveControl", "get 1", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy", "mouseUp", "get 1", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy both", "moveControl", "get 1", \
         "copy of Button by 36,40; copy of Field by 36,40; copy of Button,copy of Field selected", \
         "copy of Button by 0,0; copy of Field by 0,0; copy of Button,copy of Field selected"
   _Check "move group", "moveControl", "get 1", "Group by -20,20; Group selected", "Group selected"
   _Check "size group", "resizeControl", "get 1", "Group is 196,196,326,316; Group selected", "Group selected"
   _Check "copy group", "newGroup", "get 1", \
         "copy of Group by -20,20; copy of Group selected", \
         "copy of Group by 0,0; copy of Group selected"
   _Check "copy group", "mouseUp", "get 1", \
         "copy of Group by -20,20; copy of Group selected", \
         "copy of Group by 0,0; copy of Group selected"
   _Check "move in group", "moveControl", "get 1", \
         "Group is 206,206,304,294; One by 10,10; One selected", \
         "One selected"
   _Check "size in group", "resizeControl", "get 1", "One is 200,200,252,242; One selected", "One selected"
   _Check "new", "newButton", "get 1", "new button at 350,200,421,241; new button selected"
   _Check "new", "mouseUp", "get 1", "new button at 350,200,421,241; new button selected"
end TestNothingIsDone

-- What the handler deletes before the drag begins is not dragged
on TestDeletedBeforeTheDrag
   _Check "move", "mouseDown", "delete the target", "Button gone; none selected"
   _Check "move", "selectedObjectChanged", "cut the target", "Button gone; none selected"
   _Check "move both", "mouseDown", "delete the target", "Button gone; Field selected"
   _Check "copy", "mouseDown", "cut the target", "Button gone; none selected"
   _Check "copy", "selectedObjectChanged", "delete the target", "Button gone; none selected"
   _Check "copy both", "mouseDown", "cut the target", "Button gone; Field selected"
   _Check "move group", "mouseDown", "cut the target", "Group gone; none selected"
   _Check "copy group", "mouseDown", "delete the target", "Group gone; none selected"
   _Check "copy group", "selectedObjectChanged", "cut the target", "Group gone; none selected"
   _Check "move in group", "mouseDown", "delete the target", "Group is 256,246,304,294; One gone; none selected"
   _Check "move in group", "selectedObjectChanged", "cut the target", \
         "Group is 256,246,304,294; One gone; none selected"
   _Check "copy in group", "mouseDown", "delete the target", "Group is 256,246,304,294; One gone; none selected"
   _Check "size", "mouseDown", "delete the target", "Button gone; none selected"
   _Check "size group", "mouseDown", "cut the target", "Group gone; none selected"
   _Check "size in group", "mouseDown", "delete the target", "Group is 256,246,304,294; One gone; none selected"
end TestDeletedBeforeTheDrag

-- The others are dragged on. Of what is copied, the target of the first mouseMove is the
-- one the copy was made of
on TestDeletedDuringTheDrag
   _Check "move", "mouseMove", "delete the target", "Button gone; none selected"
   _Check "move", "mouseMove", "cut the target", "Button gone; none selected"
   _Check "move both", "mouseMove", "delete the target", "Button gone; Field by 36,40; Field selected"
   _Check "copy", "mouseMove", "delete the target", \
         "Button gone; copy of Button by 36,40; copy of Button selected", \
         "Button gone; copy of Button by 0,0; copy of Button selected"
   _Check "copy both", "mouseMove", "cut the target", \
         "Button gone; copy of Button by 36,40; copy of Field by 36,40; copy of Button,copy of Field selected", \
         "Button gone; copy of Button by 0,0; copy of Field by 0,0; copy of Button,copy of Field selected"
   _Check "move group", "mouseMove", "delete the target", "Group gone; none selected"
   _Check "copy group", "mouseMove", "cut the target", \
         "Group gone; copy of Group by -20,20; copy of Group selected", \
         "Group gone; copy of Group by 0,0; copy of Group selected"
   _Check "move in group", "mouseMove", "delete the target", "Group is 256,246,304,294; One gone; none selected"
   _Check "size", "mouseMove", "delete the target", "Button gone; none selected"
   _Check "size", "mouseMove", "cut the target", "Button gone; none selected"
   _Check "size in group", "mouseMove", "delete the target", "Group is 256,246,304,294; One gone; none selected"
end TestDeletedDuringTheDrag

on TestDeletedAtTheRelease
   _Check "move", "mouseUp", "delete the target", "Button gone; none selected"
   _Check "move", "mouseUp", "cut the target", "Button gone; none selected"
   _Check "move both", "mouseUp", "delete the target", \
         "Button gone; Field by 36,40; Field selected", \
         "Button gone; Field selected"
   _Check "copy", "mouseUp", "delete the target", "none selected"
   _Check "copy both", "mouseUp", "cut the target", \
         "copy of Field by 36,40; copy of Field selected", \
         "copy of Field by 0,0; copy of Field selected"
   _Check "move group", "mouseUp", "delete the target", "Group gone; none selected"
   _Check "copy group", "mouseUp", "cut the target", "none selected"
   _Check "move in group", "mouseUp", "delete the target", "Group is 256,246,304,294; One gone; none selected"
   _Check "size", "mouseUp", "delete the target", "Button gone; none selected"
   _Check "size group", "mouseUp", "cut the target", "Group gone; none selected"
   _Check "size in group", "mouseUp", "delete the target", "Group is 256,246,304,294; One gone; none selected"
end TestDeletedAtTheRelease

on TestDeletedAtTheEnd
   _Check "move", "moveControl", "delete the target", "Button gone; none selected"
   _Check "move", "moveControl", "cut the target", "Button gone; none selected"
   _Check "move both", "moveControl", "delete the target", \
         "Button gone; Field by 36,40; Field selected", \
         "Button gone; Field selected"
   _Check "copy", "moveControl", "delete the target", "none selected"
   _Check "copy both", "moveControl", "cut the target", \
         "copy of Field by 36,40; copy of Field selected", \
         "copy of Field by 0,0; copy of Field selected"
   _Check "move group", "moveControl", "delete the target", "Group gone; none selected"
   _Check "copy group", "moveControl", "cut the target", "none selected"
   _Check "move in group", "moveControl", "delete the target", "Group is 256,246,304,294; One gone; none selected"
   _Check "size", "resizeControl", "delete the target", "Button gone; none selected"
   _Check "size group", "resizeControl", "cut the target", "Group gone; none selected"
   _Check "size in group", "resizeControl", "delete the target", "Group is 256,246,304,294; One gone; none selected"
end TestDeletedAtTheEnd

on TestACopyIsDeletedAsItIsMade
   _Check "copy", "newButton", "delete the target", "none selected"
   _Check "copy", "newButton", "cut the target", "none selected"
   _Check "copy both", "newButton", "delete the target", "copy of Field by 0,0; copy of Field selected"
   _Check "copy group", "newGroup", "delete the target", "none selected"
   _Check "copy group", "newGroup", "cut the target", "none selected"
   _Check "copy both", "selectedObjectChanged", "cut the target", "copy of Field by 0,0; copy of Field selected"
   _Check "new", "newButton", "delete the target", "none selected"
   _Check "new", "newButton", "cut the target", "none selected"
end TestACopyIsDeletedAsItIsMade

on TestASizedGroupIsDeleted
   _Check "size group", "mouseMove", "delete the target", "Group gone; none selected"
   _Check "size group", "mouseMove", "cut the target", "Group gone; none selected"
   _Check "size group", "mouseMove", "delete", "Group gone; none selected", "Group selected"
   _Check "size group", "mouseMove", "cut", "Group gone; none selected"
end TestASizedGroupIsDeleted

-- delete and cut without a name take what is selected: nothing yet as long as the button only
-- goes down over a control that is not selected
on TestTheSelectedOnesAreDeleted
   _Check "move", "mouseDown", "delete", "Button by 36,40; Button selected", "Button selected"
   _Check "move", "selectedObjectChanged", "delete", "Button gone; none selected", "Button selected"
   _Check "move", "mouseMove", "delete", "Button gone; none selected", "Button by 36,40; Button selected"
   _Check "move", "mouseMove", "cut", "Button gone; none selected"
   _Check "move", "moveControl", "delete", "Button gone; none selected", "Button by 36,40; Button selected"
   _Check "move", "mouseUp", "delete", "Button gone; none selected", "Button by 36,40; Button selected"
   _Check "move", "mouseUp", "cut", "Button gone; none selected"
   _Check "move both", "mouseDown", "cut", "Button gone; Field gone; none selected"
   _Check "move both", "mouseMove", "cut", "Button gone; Field gone; none selected"
   _Check "move both", "mouseUp", "cut", "Button gone; Field gone; none selected"
   _Check "copy", "mouseDown", "delete", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy", "selectedObjectChanged", "delete", "Button gone; none selected", "Button selected"
   _Check "copy", "newButton", "delete", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy", "mouseMove", "cut", "none selected"
   _Check "copy", "mouseUp", "cut", "none selected"
   _Check "copy both", "mouseDown", "cut", "Button gone; Field gone; none selected"
   _Check "copy both", "newButton", "cut", \
         "copy of Button by 36,40; copy of Field by 36,40; copy of Button,copy of Field selected", \
         "copy of Button by 0,0; copy of Field by 0,0; copy of Button,copy of Field selected"
   _Check "copy both", "mouseMove", "cut", "none selected"
   _Check "move group", "mouseDown", "delete", "Group by -20,20; Group selected", "Group selected"
   _Check "move group", "mouseMove", "delete", "Group gone; none selected", "Group by -20,20; Group selected"
   _Check "move group", "moveControl", "delete", "Group gone; none selected", "Group by -20,20; Group selected"
   _Check "copy group", "mouseMove", "cut", "none selected"
   _Check "move in group", "mouseMove", "delete", \
         "Group is 256,246,304,294; One gone; none selected", \
         "Group is 206,206,304,294; One by 10,10; One selected"
   _Check "move in group", "moveControl", "delete", \
         "Group is 256,246,304,294; One gone; none selected", \
         "Group is 206,206,304,294; One by 10,10; One selected"
   _Check "size", "mouseDown", "delete", "Button gone; none selected", "Button selected"
   _Check "size", "mouseMove", "delete", "Button gone; none selected", "Button is 40,40,152,112; Button selected"
   _Check "size", "resizeControl", "delete", "Button gone; none selected", "Button is 40,40,152,112; Button selected"
   _Check "size", "mouseUp", "cut", "Button gone; none selected"
   _Check "size group", "mouseDown", "cut", "Group gone; none selected"
   _Check "size group", "resizeControl", "delete", "Group gone; none selected", "Group selected"
   _Check "size in group", "mouseMove", "delete", \
         "Group is 256,246,304,294; One gone; none selected", \
         "One is 200,200,252,242; One selected"
end TestTheSelectedOnesAreDeleted

on TestSeveralDeletedComeBack
   _Check "move both", "mouseDown", "delete", "Button gone; Field gone; none selected", "Button,Field selected"
   _Check "move both", "mouseMove", "delete", \
         "Button gone; Field gone; none selected", \
         "Button by 36,40; Field by 36,40; Button,Field selected"
   _Check "move both", "moveControl", "delete", \
         "Button gone; Field gone; none selected", \
         "Button by 36,40; Field by 36,40; Button,Field selected"
   _Check "move both", "mouseUp", "delete", \
         "Button gone; Field gone; none selected", \
         "Button by 36,40; Field by 36,40; Button,Field selected"
   _Check "copy", "mouseMove", "delete", "none selected", "copy of Button by 36,40; copy of Button selected"
   _Check "copy", "moveControl", "delete", "none selected", "copy of Button by 36,40; copy of Button selected"
   _Check "copy both", "mouseMove", "delete", \
         "none selected", \
         "copy of Button by 36,40; copy of Field by 36,40; copy of Button,copy of Field selected"
   _Check "copy both", "mouseUp", "delete", \
         "none selected", \
         "copy of Button by 36,40; copy of Field by 36,40; copy of Button,copy of Field selected"
   _Check "copy group", "moveControl", "delete", "none selected", "copy of Group by -20,20; copy of Group selected"
end TestSeveralDeletedComeBack

on TestTheSelectedOnesAreCutAtTheEnd
   _Check "move", "moveControl", "cut", "Button gone; none selected"
   _Check "move both", "moveControl", "cut", "Button gone; Field gone; none selected"
   _Check "copy", "moveControl", "cut", "none selected"
   _Check "copy both", "moveControl", "cut", "none selected"
   _Check "move group", "moveControl", "cut", "Group gone; none selected"
   _Check "move in group", "moveControl", "cut", "Group is 256,246,304,294; One gone; none selected"
   _Check "size", "resizeControl", "cut", "Button gone; none selected"
   _Check "size group", "resizeControl", "cut", "Group gone; none selected"
end TestTheSelectedOnesAreCutAtTheEnd

on TestDeletedWhenItCanBeUndone
   _Check "move", "undoChanged", "delete", "Button gone; none selected", "Button by 36,40; Button selected"
   _Check "move", "undoChanged", "cut", "Button gone; none selected"
   _Check "move both", "undoChanged", "delete", \
         "Button gone; Field gone; none selected", \
         "Button by 36,40; Field by 36,40; Button,Field selected"
   _Check "move both", "undoChanged", "cut", "Button gone; Field gone; none selected"
   _Check "copy", "undoChanged", "delete", "none selected", "copy of Button by 36,40; copy of Button selected"
   _Check "copy", "undoChanged", "cut", "none selected"
   _Check "copy both", "undoChanged", "delete", \
         "none selected", \
         "copy of Button by 36,40; copy of Field by 36,40; copy of Button,copy of Field selected"
   _Check "copy both", "undoChanged", "cut", "none selected"
   _Check "move group", "undoChanged", "delete", "Group gone; none selected", "Group by -20,20; Group selected"
   _Check "move group", "undoChanged", "cut", "Group gone; none selected"
   _Check "copy group", "undoChanged", "delete", "none selected", "copy of Group by -20,20; copy of Group selected"
   _Check "copy group", "undoChanged", "cut", "none selected"
   _Check "move in group", "undoChanged", "delete", \
         "Group is 256,246,304,294; One gone; none selected", \
         "Group is 206,206,304,294; One by 10,10; One selected"
   _Check "move in group", "undoChanged", "cut", "Group is 256,246,304,294; One gone; none selected"
end TestDeletedWhenItCanBeUndone

on TestGrouped
   _Check "move", "mouseDown", "group", "Button by 36,40; Button selected", "Button selected"
   _Check "move", "selectedObjectChanged", "group", \
         "Button by 36,40; new group at 72,76,160,124; new group selected", \
         "new group at 36,36,124,84; new group selected"
   _Check "move", "mouseMove", "group", "Button by 36,40; new group at 72,76,160,124; new group selected"
   _Check "move", "moveControl", "group", \
         "Button by 36,40; new group at 72,76,160,124; new group selected", \
         "new group at 36,36,124,84; new group selected"
   _Check "move", "mouseUp", "group", \
         "Button by 36,40; new group at 72,76,160,124; new group selected", \
         "new group at 36,36,124,84; new group selected"
   _Check "move both", "mouseMove", "group", \
         "Button by 36,40; Field by 36,40; new group at 72,76,300,164; new group selected"
   _Check "move both", "moveControl", "group", \
         "Button by 36,40; Field by 36,40; new group at 72,76,300,164; new group selected", \
         "new group at 36,36,264,124; new group selected"
   _Check "copy", "selectedObjectChanged", "group", \
         "new group at 36,36,124,84; new group at 72,76,160,124; copy of Button by 36,40; new group selected", \
         "new group at 36,36,124,84; new group at 36,36,124,84; copy of Button by 0,0; new group selected"
   _Check "copy", "newButton", "group", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy", "mouseMove", "group", "new group at 72,76,160,124; copy of Button by 36,40; new group selected"
   _Check "copy", "moveControl", "group", \
         "new group at 72,76,160,124; copy of Button by 36,40; new group selected", \
         "new group at 36,36,124,84; copy of Button by 0,0; new group selected"
   _Check "copy both", "mouseMove", "group", \
         "new group at 72,76,300,164; copy of Button by 36,40; copy of Field by 36,40; new group selected"
   _Check "copy both", "mouseUp", "group", \
         "new group at 72,76,300,164; copy of Button by 36,40; copy of Field by 36,40; new group selected", \
         "new group at 36,36,264,124; copy of Button by 0,0; copy of Field by 0,0; new group selected"
   _Check "move group", "mouseMove", "group", "Group by -20,20; new group at 172,212,288,318; new group selected"
   _Check "copy group", "moveControl", "group", \
         "new group at 172,212,288,318; copy of Group by -20,20; new group selected", \
         "new group at 192,192,308,298; copy of Group by 0,0; new group selected"
   _Check "move in group", "moveControl", "group", \
         "Group is 202,202,304,294; One by 10,10; new group at 206,206,254,244; new group selected", \
         "Group is 192,192,304,294; new group at 196,196,244,234; new group selected"
   _Check "size", "mouseMove", "group", \
         "Button is 40,40,152,112; new group at 36,36,156,116; new group selected", \
         "new group at 36,36,124,84; new group selected"
   _Check "size", "resizeControl", "group", \
         "Button is 40,40,152,112; new group at 36,36,156,116; new group selected", \
         "new group at 36,36,124,84; new group selected"
   _Check "size group", "mouseMove", "group", "new group at 192,192,308,298; new group selected"
   _Check "move", "mouseDown", "select the target; group", \
         "Button by 36,40; new group at 72,76,160,124; Button selected", \
         "new group at 36,36,124,84; Button selected"
   _Check "move both", "mouseDown", "group", \
         "Button by 36,40; new group at 72,36,264,124; Button selected", \
         "new group at 36,36,264,124; Button selected"
   _Check "size", "mouseDown", "group", \
         "Button is 40,40,152,112; new group at 36,36,156,116; Button selected", \
         "new group at 36,36,124,84; Button selected"
   _Check "size", "undoChanged", "group", "new group at 36,36,124,84; new group selected"
   _Check "new", "selectedObjectChanged", "group", \
         "new group at 346,196,362,212; new button at 350,200,358,208; new group selected"
   _Check "move in group", "selectedObjectChanged", "group", \
         "Group is 202,202,304,294; One by 10,10; new group at 206,206,254,244; new group selected", \
         "Group is 192,192,304,294; new group at 196,196,244,234; new group selected"
end TestGrouped

on TestUngrouped
   _Check "move group", "selectedObjectChanged", "ungroup group 'Group'", "Group ungrouped; One,Two selected"
   _Check "move group", "mouseMove", "ungroup group 'Group'", \
         "Group ungrouped; One by -20,20; Two by -20,20; One,Two selected"
   _Check "move group", "moveControl", "ungroup group 'Group'", \
         "Group ungrouped; One by -20,20; Two by -20,20; One,Two selected"
   _Check "move group", "mouseUp", "ungroup group 'Group'", \
         "Group ungrouped; One by -20,20; Two by -20,20; One,Two selected"
   _Check "copy group", "selectedObjectChanged", "ungroup group 'Group'", "Group ungrouped; One,Two selected"
   _Check "copy group", "mouseMove", "ungroup group 'Group'", \
         "Group ungrouped; copy of Group by -20,20; One,Two selected"
   _Check "copy group", "moveControl", "ungroup group 'Group'", \
         "Group ungrouped; copy of Group by -20,20; One,Two selected", \
         "Group ungrouped; copy of Group by 0,0; One,Two selected"
   _Check "copy group", "newGroup", "ungroup group 'Group'", \
         "Group ungrouped; One by -20,20; Two by -20,20; copy of Group by -20,20; One,Two,copy of Group selected", \
         "Group ungrouped; copy of Group by 0,0; One,Two,copy of Group selected"
   _Check "copy group", "mouseMove", "ungroup", \
         "copy of One by -20,20; copy of Two by -20,20; copy of One,copy of Two selected"
   _Check "copy group", "mouseUp", "ungroup", \
         "copy of One by -20,20; copy of Two by -20,20; copy of One,copy of Two selected"
   _Check "move in group", "selectedObjectChanged", "ungroup group 'Group'", \
         "Group ungrouped; One by 10,10; Two by 10,10; One,Two selected", \
         "Group ungrouped; One,Two selected"
   _Check "move in group", "mouseMove", "ungroup group 'Group'", "Group ungrouped; One by 10,10; One,Two selected"
   _Check "move in group", "moveControl", "ungroup group 'Group'", \
         "Group ungrouped; One by 10,10; One,Two selected", \
         "Group ungrouped; One,Two selected"
   _Check "move in group", "mouseUp", "ungroup group 'Group'", \
         "Group ungrouped; One by 10,10; One,Two selected", \
         "Group ungrouped; One,Two selected"
   _Check "size group", "mouseMove", "ungroup group 'Group'", "Group ungrouped; One,Two selected"
   _Check "size group", "resizeControl", "ungroup group 'Group'", "Group ungrouped; One,Two selected"
   _Check "size in group", "mouseMove", "ungroup group 'Group'", \
         "Group ungrouped; One is 200,200,252,242; One,Two selected", \
         "Group ungrouped; One,Two selected"
   _Check "move group", "mouseDown", "ungroup group 'Group'", "Group ungrouped; One,Two selected"
   _Check "size group", "mouseDown", "ungroup group 'Group'", "Group ungrouped; One,Two selected"
   _Check "copy group", "mouseDown", "ungroup group 'Group'", "Group ungrouped; One,Two selected"
   _Check "move in group", "mouseDown", "ungroup group 'Group'", \
         "Group ungrouped; One by 10,10; Two by 10,10; One,Two selected", \
         "Group ungrouped; One,Two selected"
   _Check "size in group", "mouseDown", "ungroup group 'Group'", \
         "Group ungrouped; One is 200,200,252,242; One,Two selected", \
         "Group ungrouped; One,Two selected"
end TestUngrouped

on TestSomethingElseIsSelected
   _Check "move", "mouseDown", "select empty", "Button by 36,40; Button selected", "Button selected"
   _Check "move", "selectedObjectChanged", "select empty", "none selected"
   _Check "move", "selectedObjectChanged", "select graphic 'Graphic'", \
         "Graphic by 36,40; Graphic selected", \
         "Graphic selected"
   _Check "move", "mouseMove", "select empty", "Button by 36,40; none selected"
   _Check "move", "mouseMove", "select graphic 'Graphic'", "Button by 36,40; Graphic selected"
   _Check "move", "moveControl", "select empty", "Button by 36,40; none selected", "none selected"
   _Check "move", "mouseUp", "select graphic 'Graphic'", "Button by 36,40; Graphic selected", "Graphic selected"
   _Check "move both", "mouseMove", "select empty", "Button by 36,40; Field by 36,40; none selected"
   _Check "copy", "selectedObjectChanged", "select empty", "none selected"
   _Check "copy", "newButton", "select empty", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy", "newButton", "select graphic 'Graphic'", \
         "Graphic by 36,40; copy of Button by 36,40; Graphic,copy of Button selected", \
         "copy of Button by 0,0; Graphic,copy of Button selected"
   _Check "copy", "mouseMove", "select empty", "copy of Button by 36,40; none selected"
   _Check "copy", "moveControl", "select graphic 'Graphic'", \
         "copy of Button by 36,40; Graphic selected", \
         "copy of Button by 0,0; Graphic selected"
   _Check "copy both", "mouseMove", "select graphic 'Graphic'", \
         "copy of Button by 36,40; copy of Field by 36,40; Graphic selected"
   _Check "move group", "mouseMove", "select empty", "Group by -20,20; none selected"
   _Check "move in group", "mouseMove", "select graphic 'Graphic'", \
         "Group is 206,206,304,294; One by 10,10; Graphic selected"
   _Check "size", "mouseDown", "select empty", "Button is 40,40,152,112; Button selected", "Button selected"
   _Check "size", "mouseMove", "select empty", "Button is 40,40,152,112; none selected", "none selected"
   _Check "size group", "resizeControl", "select graphic 'Graphic'", \
         "Group is 196,196,326,316; Graphic selected", \
         "Graphic selected"

   -- What is selected in the middle of a drag has not come with the pointer from its start
   _Check "move", "selectedObjectChanged", "select empty; put 'mouseMove' into gPointerMessage; put 'select graphic 1' into gPointerAct; put 0 into gPointerDone", \
         "Graphic selected"
end TestSomethingElseIsSelected

-- Neither is dragged, and nothing else is then: LiveCode 9.6.3 ended when it had to move
-- them
on TestTheCardOrTheStackIsSelected
   _Check "move", "selectedObjectChanged", "select this card", "the card selected"
   _Check "move", "selectedObjectChanged", "select this stack", "the stack selected"
   _Check "move", "mouseMove", "select this card", "Button by 36,40; the card selected"
   _Check "move", "moveControl", "select this card", "Button by 36,40; the card selected", "the card selected"
   _Check "move", "selectedObjectChanged", "select graphic 'Graphic' and this card", \
         "Graphic by 36,40; Graphic,the card selected", \
         "Graphic,the card selected"
   _Check "move", "mouseMove", "select graphic 'Graphic' and this card", \
         "Button by 36,40; Graphic,the card selected"
   _Check "move both", "mouseMove", "select this stack", "Button by 36,40; Field by 36,40; the stack selected"
   _Check "copy", "selectedObjectChanged", "select this card", "the card selected"
   _Check "copy", "newButton", "select this card", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy", "mouseMove", "select this stack", "copy of Button by 36,40; the stack selected"
   _Check "copy", "selectedObjectChanged", "select graphic 'Graphic' and this stack", \
         "copy of Graphic by 36,40; copy of Graphic selected", \
         "copy of Graphic by 0,0; copy of Graphic selected"
   _Check "copy both", "selectedObjectChanged", "select this card", \
         "copy of Button by 0,0; copy of Field by 0,0; the card selected"
   _Check "move group", "selectedObjectChanged", "select this stack", "the stack selected"
   _Check "copy group", "selectedObjectChanged", "select this card", "the card selected"
   _Check "move in group", "selectedObjectChanged", "select this card", "the card selected"
   _Check "copy in group", "selectedObjectChanged", "select this card", "the card selected"
   _Check "size", "mouseMove", "select this stack", \
         "Button is 40,40,152,112; the stack selected", \
         "the stack selected"
   _Check "size group", "mouseMove", "select this card", \
         "Group is 196,196,326,316; the card selected", \
         "the card selected"
   _Check "new", "mouseMove", "select this card", "new button at 350,200,351,201; the card selected"
end TestTheCardOrTheStackIsSelected

on TestTheCardIsLeft
   _Check "move", "mouseDown", "go card 2", "card 2; Button selected"
   _Check "move", "selectedObjectChanged", "go card 2", "card 2; none selected"
   _Check "move", "mouseMove", "go card 2", "card 2; Button by 36,40; none selected"
   _Check "move", "moveControl", "go card 2", "card 2; Button by 36,40; none selected", "card 2; none selected"
   _Check "move", "mouseUp", "go card 2", "card 2; Button by 36,40; none selected", "card 2; none selected"
   _Check "move", "mouseMove", "go card 2; go card 1", "Button by 36,40; none selected"
   _Check "move", "moveControl", "go card 2; go card 1", "Button by 36,40; none selected", "none selected"
   _Check "copy", "newButton", "go card 2", "card 2; copy of Button by 36,40; copy of Button selected"
   _Check "copy", "mouseMove", "go card 2", "card 2; copy of Button by 36,40; none selected"
   _Check "copy", "moveControl", "go card 2; go card 1", \
         "copy of Button by 36,40; none selected", \
         "copy of Button by 0,0; none selected"
   _Check "move group", "mouseMove", "go card 2", "card 2; Group by -20,20; none selected"
   _Check "move in group", "mouseUp", "go card 2", \
         "card 2; Group is 206,206,304,294; One by 10,10; none selected", \
         "card 2; none selected"
   _Check "size", "mouseMove", "go card 2", "card 2; Button is 40,40,152,112; none selected", "card 2; none selected"
   _Check "size", "resizeControl", "go card 2; go card 1", "Button is 40,40,152,112; none selected", "none selected"
   _Check "new", "newButton", "go card 2", "card 2; new button at 350,200,421,241; none selected"
end TestTheCardIsLeft

-- Copies of an object in a group are made in the group, and dragged there
on TestCopiesInAGroup
   _Check "copy in group", "mouseDown", "get 1", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "newButton", "get 1", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "mouseMove", "get 1", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "undoChanged", "get 1", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "moveControl", "get 1", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "mouseUp", "get 1", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "newButton", "delete the target", "none selected"
   _Check "copy in group", "mouseMove", "delete the target", "none selected"
   _Check "copy in group", "moveControl", "delete the target", "none selected"
   _Check "copy in group", "mouseUp", "delete the target", "none selected"
   _Check "copy in group", "newButton", "delete group 'Group'", "Group gone; none selected"
   _Check "copy in group", "moveControl", "delete group 'Group'", "Group gone; none selected"
   _Check "copy in group", "selectedObjectChanged", "group", \
         "Group is 192,192,304,294; new group at 196,196,244,234; new group at 206,206,254,244; copy of One by 10,10; new group selected", \
         "Group is 192,192,304,294; new group at 196,196,244,234; new group at 196,196,244,234; copy of One by 0,0; new group selected"
   _Check "copy in group", "newButton", "group", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "moveControl", "group", \
         "new group at 206,206,254,244; copy of One by 10,10; new group selected", \
         "Group is 192,192,304,294; new group at 196,196,244,234; copy of One by 0,0; new group selected"
   _Check "copy in group", "mouseDown", "ungroup group 'Group'", \
         "Group ungrouped; copy of One by 10,10; copy of Two by 10,10; copy of One,copy of Two selected", \
         "Group ungrouped; copy of One by 0,0; copy of Two by 0,0; copy of One,copy of Two selected"
   _Check "copy in group", "newButton", "ungroup group 'Group'", \
         "Group ungrouped; One by 10,10; Two by 10,10; copy of One by 20,20; One,Two,copy of One,copy of One selected", \
         "Group ungrouped; copy of One by 0,0; One,Two,copy of One,copy of One selected"
   _Check "copy in group", "moveControl", "ungroup group 'Group'", \
         "Group ungrouped; copy of One by 10,10; One,Two,copy of One selected", \
         "Group ungrouped; copy of One by 0,0; One,Two,copy of One selected"
   _Check "copy in group", "newButton", "select empty", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "newButton", "select button 'Button'", \
         "Button by 10,10; copy of One by 10,10; Button,copy of One selected", \
         "Button,copy of One selected"
   _Check "copy in group", "newButton", "go card 2; go card 1", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
end TestCopiesInAGroup

-- An object that is put into a group goes on with the pointer there
on TestPutIntoAGroup
   local tAct
   put "relayer the target to front of group 'Group'" into tAct
   _Check "move", "mouseDown", tAct, \
         "Button by 36,40; Group is 72,76,304,294; Button selected", \
         "Group is 36,36,304,294; Button selected"
   _Check "move", "mouseMove", tAct, \
         "Button by 36,40; Group is 72,76,304,294; Button selected", \
         "Group is 36,36,304,294; Button selected"
   _Check "size", "mouseDown", tAct, \
         "Button is 40,40,152,112; Group is 36,36,304,294; Button selected", \
         "Group is 36,36,304,294; Button selected"
   _Check "size", "mouseMove", tAct, \
         "Button is 40,40,152,112; Group is 36,36,304,294; Button selected", \
         "Group is 36,36,304,294; Button selected"
   _Check "copy", "newButton", tAct, \
         "Group is 72,76,304,294; copy of Button by 36,40; copy of Button selected", \
         "Group is 36,36,304,294; copy of Button by 0,0; copy of Button selected"
   _Check "copy", "mouseMove", tAct, \
         "Group is 36,36,304,294; copy of Button by 36,40; copy of Button selected", \
         "Group is 36,36,304,294; copy of Button by 0,0; copy of Button selected"
end TestPutIntoAGroup

-- The tool that a handler chooses is for the next press. This drag goes on, and ends with
-- the button
on TestTheToolIsChanged
   _Check "move", "mouseDown", "choose browse tool", "Button by 36,40; Button selected"
   _Check "size", "mouseDown", "choose browse tool", "Button is 40,40,152,112; Button selected"
   _Check "copy", "mouseDown", "choose browse tool", "copy of Button by 36,40; copy of Button selected"
   _Check "move group", "mouseDown", "choose browse tool", "Group by -20,20; Group selected"
   _Check "size group", "mouseDown", "choose browse tool", "Group is 196,196,326,316; Group selected"
   _Check "copy group", "mouseDown", "choose browse tool", "copy of Group by -20,20; copy of Group selected"
   _Check "move in group", "mouseDown", "choose browse tool", \
         "Group is 206,206,304,294; One by 10,10; One selected"
   _Check "size in group", "mouseDown", "choose browse tool", "One is 200,200,252,242; One selected"
   _Check "copy in group", "mouseDown", "choose browse tool", "copy of One by 10,10; copy of One selected"
   _Check "new", "mouseDown", "choose browse tool", "new button at 350,200,421,241; new button selected"
   _Check "copy", "newButton", "choose browse tool", "copy of Button by 36,40; copy of Button selected"
   _Check "move", "mouseDown", "choose button tool", "Button by 36,40; Button selected"
   _Check "size group", "mouseDown", "choose button tool", "Group is 196,196,326,316; Group selected"
   _Check "copy", "mouseDown", "choose button tool", "copy of Button by 36,40; copy of Button selected"
   _Check "copy", "newButton", "choose button tool", "copy of Button by 36,40; copy of Button selected"
   _Check "new", "mouseDown", "choose pointer tool", "new button at 350,200,421,241; new button selected"
   _Check "new", "mouseDown", "choose graphic tool", "new button at 350,200,421,241; new button selected"
end TestTheToolIsChanged

-- It goes on after a visit to another card too
on TestTheCardIsVisitedAgain
   _Check "move", "mouseDown", "go card 2; go card 1", "Button by 36,40; Button selected", "Button selected"
   _Check "move both", "mouseDown", "go card 2; go card 1", \
         "Button by 36,40; Button selected", \
         "Button selected"
   _Check "size", "mouseDown", "go card 2; go card 1", \
         "Button is 40,40,152,112; Button selected", \
         "Button selected"
   _Check "copy", "mouseDown", "go card 2; go card 1", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "move group", "mouseDown", "go card 2; go card 1", "Group by -20,20; Group selected", "Group selected"
   _Check "size group", "mouseDown", "go card 2; go card 1", \
         "Group is 196,196,326,316; Group selected", \
         "Group selected"
   _Check "copy group", "mouseDown", "go card 2; go card 1", \
         "copy of Group by -20,20; copy of Group selected", \
         "copy of Group by 0,0; copy of Group selected"
   _Check "move in group", "mouseDown", "go card 2; go card 1", \
         "Group is 206,206,304,294; One by 10,10; One selected", \
         "One selected"
   _Check "size in group", "mouseDown", "go card 2; go card 1", \
         "One is 200,200,252,242; One selected", \
         "One selected"
   _Check "copy in group", "mouseDown", "go card 2; go card 1", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "new", "mouseDown", "go card 2; go card 1", "new button at 350,200,421,241; new button selected"
   _Check "copy", "newButton", "go card 2; go card 1", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "move", "selectedObjectChanged", "go card 2; go card 1", "none selected"
end TestTheCardIsVisitedAgain

-- Or after a click on something else
on TestSomethingIsClicked
   _Check "move", "selectedObjectChanged", "click at the loc of field 'Field'", \
         "Button by 51,55; Button selected", \
         "Button selected"
   _Check "copy", "selectedObjectChanged", "click at the loc of field 'Field'", \
         "copy of Button by 51,55; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy", "newButton", "click at the loc of field 'Field'", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy in group", "newButton", "click at the loc of field 'Field'", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "move", "mouseMove", "click at the loc of field 'Field'", \
         "Button by 156,26; Button selected", \
         "Button selected"
   _Check "size", "undoChanged", "click at the loc of field 'Field'", \
         "Button is 40,40,212,82; Button selected", \
         "Button selected"
   _Check "copy group", "newGroup", "click at the loc of field 'Field'", \
         "Field by -10,155; copy of Group by -10,155; Field,copy of Group selected", \
         "copy of Group by 0,0; Field,copy of Group selected"
   _Check "copy group", "newGroup", "drag from 30,130 to 60,150", \
         "copy of Group by -20,20; copy of Group selected", \
         "copy of Group by 0,0; copy of Group selected"
   _Check "copy", "newButton", "drag from 30,130 to 60,150", \
         "copy of Button by 36,40; copy of Button selected", \
         "copy of Button by 0,0; copy of Button selected"
   _Check "copy in group", "newButton", "drag from 30,130 to 60,150", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
end TestSomethingIsClicked

-- An object in a group stays in hand when groups are selected whole from the middle of
-- its drag on
on TestTheGroupsAreSelectedWhole
   _Check "move in group", "mouseDown", "set the selectGroupedControls to false", \
         "Group is 206,206,304,294; One by 10,10; One selected", \
         "One selected"
   _Check "size in group", "mouseDown", "set the selectGroupedControls to false", \
         "One is 200,200,252,242; One selected", \
         "One selected"
   _Check "copy in group", "mouseDown", "set the selectGroupedControls to false", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "copy in group", "newButton", "set the selectGroupedControls to false", \
         "copy of One by 10,10; copy of One selected", \
         "copy of One selected"
   _Check "move in group", "moveControl", "set the selectGroupedControls to false", \
         "Group is 206,206,304,294; One by 10,10; One selected", \
         "One selected"
   _Check "move group", "mouseDown", "set the selectGroupedControls to true", \
         "Group by -20,20; Group selected", \
         "Group selected"
   _Check "copy group", "mouseDown", "set the selectGroupedControls to true", \
         "copy of Group by -20,20; copy of Group selected", \
         "copy of Group by 0,0; copy of Group selected"
end TestTheGroupsAreSelectedWhole

-- A handler of mouseDown does pAct, and pMessage still comes when the button comes up
private command _CheckEnd pWay, pAct, pMessage
   local tAct
   put pAct & "; put 'get 1' into gPointerAct; put '" & pMessage & "' into gPointerMessage" into tAct
   replace "'" with quote in tAct
   _Drag pWay, "mouseDown", tAct
   TestAssertIs pWay & "," && pAct & ", then" && pMessage, gPointerDone, 2
end _CheckEnd

on TestTheEndIsTold
   local tAct
   repeat for each item tAct in "get 1,go card 2; go card 1,select the target; group"
      _CheckEnd "move", tAct, "moveControl"
      _CheckEnd "move", tAct, "mouseUp"
      _CheckEnd "size", tAct, "resizeControl"
      _CheckEnd "size", tAct, "mouseUp"
      _CheckEnd "move in group", tAct, "moveControl"
      _CheckEnd "move in group", tAct, "mouseUp"
      _CheckEnd "copy", tAct, "moveControl"
      _CheckEnd "copy", tAct, "mouseUp"
      _CheckEnd "copy in group", tAct, "moveControl"
      _CheckEnd "copy in group", tAct, "mouseUp"
   end repeat
   _CheckEnd "move", "relayer the target to front of group 'Group'", "moveControl"
   _CheckEnd "size", "relayer the target to front of group 'Group'", "resizeControl"
   _CheckEnd "size", "hide the target", "resizeControl"
   _CheckEnd "new", "hide the target", "newButton"
   _CheckEnd "move", "choose browse tool", "moveControl"
   _CheckEnd "size", "choose browse tool", "resizeControl"
   _CheckEnd "copy", "choose browse tool", "moveControl"
   _CheckEnd "new", "choose browse tool", "newButton"
   _CheckEnd "move in group", "ungroup group 'Group'", "moveControl"
   _CheckEnd "move in group", "ungroup group 'Group'", "mouseUp"
end TestTheEndIsTold

-- And the stack shows the other one
on TestTheCardIsDeleted
   _Check "move", "mouseDown", "delete this card", "the card gone"
   _Check "move", "selectedObjectChanged", "delete this card", "the card gone"
   _Check "move", "mouseMove", "delete this card", "the card gone"
   _Check "move", "undoChanged", "delete this card", "the card gone"
   _Check "move", "moveControl", "delete this card", "the card gone"
   _Check "move", "mouseUp", "delete this card", "the card gone"
   _Check "copy", "newButton", "delete this card", "the card gone"
   _Check "copy", "mouseMove", "delete this card", "the card gone"
   _Check "move group", "mouseMove", "delete this card", "the card gone"
   _Check "copy group", "newGroup", "delete this card", "the card gone"
   _Check "move in group", "mouseMove", "delete this card", "the card gone"
   _Check "size", "mouseMove", "delete this card", "the card gone"
   _Check "size", "resizeControl", "delete this card", "the card gone"
   _Check "size group", "mouseMove", "delete this card", "the card gone"
   _Check "size in group", "mouseMove", "delete this card", "the card gone"
   _Check "new", "mouseDown", "delete this card", "the card gone"
   _Check "new", "mouseMove", "delete this card", "the card gone"
   _Check "new", "newButton", "delete this card", "the card gone"
end TestTheCardIsDeleted

on TestWhenItCanBeUndone
   _Check "move", "undoChanged", "group", \
         "Button by 36,40; new group at 72,76,160,124; new group selected", \
         "new group at 36,36,124,84; new group selected"
   _Check "move", "undoChanged", "select empty", "Button by 36,40; none selected", "none selected"
   _Check "move", "undoChanged", "go card 2", "card 2; Button by 36,40; none selected", "card 2; none selected"
   _Check "move both", "undoChanged", "group", \
         "Button by 36,40; Field by 36,40; new group at 72,76,300,164; new group selected", \
         "new group at 36,36,264,124; new group selected"
   _Check "move both", "undoChanged", "select empty", "Button by 36,40; Field by 36,40; none selected", "none selected"
   _Check "copy", "undoChanged", "group", \
         "new group at 72,76,160,124; copy of Button by 36,40; new group selected", \
         "new group at 36,36,124,84; copy of Button by 0,0; new group selected"
   _Check "copy both", "undoChanged", "go card 2; go card 1", \
         "copy of Button by 36,40; copy of Field by 36,40; none selected", \
         "copy of Button by 0,0; copy of Field by 0,0; none selected"
   _Check "move group", "undoChanged", "ungroup group 'Group'", \
         "Group ungrouped; One by -20,20; Two by -20,20; One,Two selected"
   _Check "copy group", "undoChanged", "ungroup group 'Group'", \
         "Group ungrouped; copy of Group by -20,20; One,Two selected", \
         "Group ungrouped; copy of Group by 0,0; One,Two selected"
   _Check "move in group", "undoChanged", "ungroup group 'Group'", \
         "Group ungrouped; One by 10,10; One,Two selected", \
         "Group ungrouped; One,Two selected"
end TestWhenItCanBeUndone
