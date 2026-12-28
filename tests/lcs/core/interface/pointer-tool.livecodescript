script "CoreInterfacePointerTool"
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

-- What the mouse does to objects with the pointer tool, as in the IDE: it selects
-- them, moves all that are selected, sizes one by its handles, and undo takes that
-- back. LiveCode 9.6.3 gives the same.

constant kStack = "Pointer tool"
constant kObjects = "Button,Field,Graphic,Group,Scrollbar"

global gPointerToolLog

on TestSetup
   local tMessage, tScript
   TestSkipIfNot "desktop"
   TestSkipIfNot "ui"
   put empty into gPointerToolLog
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
   create scrollbar "Scrollbar"
   set the rect of scrollbar "Scrollbar" to 300,40,320,140
   create button "One"
   set the rect of button "One" to 200,200,240,230
   create button "Two"
   set the rect of button "Two" to 260,250,300,290
   group button "One" and button "Two"
   set the name of last group to "Group"
   repeat for each item tMessage in "moveControl,resizeControl"
      put format("on %s\n   put \"%s\" && the short name of the target & comma after gPointerToolLog\nend %s\n", \
            tMessage, tMessage, tMessage) after tScript
   end repeat
   set the script of stack kStack to "global gPointerToolLog" & return & tScript
   choose pointer tool
   set the grid to false
   select empty
end TestSetup

on TestTeardown
   choose browse tool
   set the grid to true
   set the gridSize to 8
   set the centered to false
   if there is a stack kStack then delete stack kStack
end TestTeardown

private function _Rects
   local tRects, tName
   repeat for each item tName in kObjects
      put the rect of control tName into tRects[tName]
   end repeat
   return tRects
end _Rects

-- pRects with the objects of a list moved
private function _Moved pRects, pNames, pX, pY
   local tName
   repeat for each item tName in pNames
      add pX to item 1 of pRects[tName]
      add pY to item 2 of pRects[tName]
      add pX to item 3 of pRects[tName]
      add pY to item 4 of pRects[tName]
   end repeat
   return pRects
end _Moved

private command _CheckRects pWhat, pRects
   local tName
   repeat for each item tName in kObjects
      TestAssertIs pWhat & ":" && tName, the rect of control tName, pRects[tName]
   end repeat
end _CheckRects

-- A place in an object that is on none of its handles
private function _In pName
   return (the left of control pName + 14, the top of control pName + 14)
end _In

private function _HowManySelected
   local tSelected
   put the selectedObjects into tSelected
   return the number of lines of tSelected
end _HowManySelected

-- The first of the list with a click, the others with the shift key
private command _Select pNames
   local tName
   select empty
   repeat for each item tName in pNames
      if tName is item 1 of pNames then click at _In(tName)
      else click at _In(tName) with shiftKey
   end repeat
   TestAssertIs pNames && "selected", _HowManySelected(), the number of items of pNames
end _Select

private command _Drag pFrom, pX, pY, pKey
   local tTo
   put (item 1 of pFrom + pX) & comma & (item 2 of pFrom + pY) into tTo
   put empty into gPointerToolLog
   if pKey is empty then drag from pFrom to tTo
   else do "drag from pFrom to tTo with" && pKey
end _Drag

on TestPointerSelects
   set the defaultStack to kStack
   _Select "Button"
   TestAssertIs "a click selects", the selectedObjects, the long id of button "Button"
   click at _In("Field")
   TestAssertIs "the next one instead", the selectedObjects, the long id of field "Field"
   click at _In("Button") with shiftKey
   TestAssertIs "with the shift key both", _HowManySelected(), 2
   click at _In("Field") with shiftKey
   TestAssertIs "with the shift key again it is not selected any more", the selectedObjects, the long id of button "Button"
   click at 400,350
   TestAssertIs "a click beside them selects none", the selectedObjects, empty
end TestPointerSelects

on TestPointerMoves
   local tBefore, tNames
   set the defaultStack to kStack
   put _Rects() into tBefore
   repeat for each line tNames in "Button" & return & "Group,Field" & return & "Graphic,Scrollbar,Button"
      _Select tNames
      _Drag _In(item 1 of tNames), 33, -7
      _CheckRects tNames && "moved", _Moved(tBefore, tNames, 33, -7)
      TestAssertIs "one moveControl is sent", gPointerToolLog, "moveControl" && item 1 of tNames & comma
      undo
      _CheckRects "undo", tBefore
      undo
      _CheckRects "undo again", _Moved(tBefore, tNames, 33, -7)
      undo
   end repeat
end TestPointerMoves

on TestPointerMovesOnTheGrid
   local tBefore
   set the defaultStack to kStack
   set the rect of field "Field" to 163,45,263,125
   put _Rects() into tBefore
   set the gridSize to 10
   set the grid to true
   _Select "Button,Field"
   _Drag _In("Button"), 33, 26
   _CheckRects "the first one snaps to the grid, and the other keeps its distance", \
         _Moved(tBefore, "Button,Field", 30, 30)
end TestPointerMovesOnTheGrid

on TestPointerLeavesLockedOnes
   local tBefore
   set the defaultStack to kStack
   set the lockLoc of field "Field" to true
   put _Rects() into tBefore
   _Select "Button,Field,Group"
   _Drag _In("Button"), 12, 20
   _CheckRects "a locked one stays", _Moved(tBefore, "Button,Group", 12, 20)
   undo
   _CheckRects "undo", tBefore

   _Select "Field"
   _Drag (the right of field "Field" - 2) & comma & 80, 30, 0
   _CheckRects "it is not sized", tBefore
end TestPointerLeavesLockedOnes

-- The place of a handle, "t", "l", "br" and so on, and the rect after a drag of it
private function _Handle pName, pHandle
   local tX, tY
   put item 1 of the loc of control pName into tX
   put item 2 of the loc of control pName into tY
   if "l" is in pHandle then put the left of control pName + 1 into tX
   if "r" is in pHandle then put the right of control pName - 2 into tX
   if char 1 of pHandle is "t" then put the top of control pName + 1 into tY
   if char 1 of pHandle is "b" then put the bottom of control pName - 2 into tY
   return tX & comma & tY
end _Handle

private function _Sized pRect, pHandle, pX, pY
   if "l" is in pHandle then add pX to item 1 of pRect
   if "r" is in pHandle then add pX to item 3 of pRect
   if char 1 of pHandle is "t" then add pY to item 2 of pRect
   if char 1 of pHandle is "b" then add pY to item 4 of pRect
   return pRect
end _Sized

on TestPointerSizes
   local tBefore, tAfter, tName, tHandle
   set the defaultStack to kStack
   put _Rects() into tBefore
   repeat for each item tName in "Button,Field,Graphic"
      _Select tName
      repeat for each item tHandle in "tl,t,tr,l,r,bl,b,br"
         _Drag _Handle(tName, tHandle), 17, 11
         put tBefore into tAfter
         put _Sized(tBefore[tName], tHandle, 17, 11) into tAfter[tName]
         _CheckRects tName && "by its handle" && tHandle, tAfter
         TestAssertIs "resizeControl is sent", gPointerToolLog, "resizeControl" && tName & comma
         undo
         _CheckRects "undo", tBefore
      end repeat
   end repeat
end TestPointerSizes

on TestPointerSizesUpToTheOtherSide
   set the defaultStack to kStack
   _Select "Button"
   _Drag _Handle("Button", "r"), -100, 0
   TestAssertIs "the right side goes no further than the left one", the rect of button "Button", "40,40,40,80"
   undo
   _Drag _Handle("Button", "t"), 0, 60
   TestAssertIs "the top goes no further than the bottom", the rect of button "Button", "40,80,120,80"
end TestPointerSizesUpToTheOtherSide

on TestPointerSizesWithKeys
   set the defaultStack to kStack
   -- (80 by 40)
   _Select "Button"
   _Drag _Handle("Button", "br"), 40, 40, "shiftKey"
   TestAssertIs "with the shift key it stays twice as wide as high", the rect of button "Button", "40,40,160,100"
   undo
   _Drag _Handle("Button", "br"), -40, 0, "shiftKey"
   TestAssertIs "smaller too", the rect of button "Button", "40,40,80,60"
   undo

   set the centered to true
   _Drag _Handle("Button", "r"), 10, 0
   TestAssertIs "with the centered both sides move", the rect of button "Button", "30,40,130,80"
end TestPointerSizesWithKeys
