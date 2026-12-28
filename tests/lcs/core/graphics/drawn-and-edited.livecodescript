script "CoreGraphicsDrawnAndEdited"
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

-- Shapes that are drawn with the graphic tool, and gradients whose handles are
-- dragged (the editMode), when a script changes the shape meanwhile: in the
-- mouseMove that it gets for each step. What the mouse then did went to memory that
-- was not the shape's any more. (The points that editMode "polygon" shows are
-- dragged without a message: tools/ci/graphic_mouse_check.py)

constant kStack = "Drawn and edited"

global gGraphicAct, gGraphicTarget

on TestSetup
   TestSkipIfNot "desktop"
   TestSkipIfNot "ui"
   put empty into gGraphicAct
   put empty into gGraphicTarget
   create stack kStack
   set the rect of stack kStack to 60,60,660,660
   set the script of stack kStack to \
         "global gGraphicAct, gGraphicTarget" & return & \
         "on newGraphic" & return & \
         "   put the long id of the target into gGraphicTarget" & return & \
         "end newGraphic" & return & \
         "on mouseMove" & return & \
         "   if word 1 of the target is not " & quote & "graphic" & quote & " then exit mouseMove" & return & \
         "   put the long id of the target into gGraphicTarget" & return & \
         "   act" & return & \
         "end mouseMove" & return & \
         "-- (once: what it does can send such a message again)" & return & \
         "command act" & return & \
         "   local tAct" & return & \
         "   put gGraphicAct into tAct" & return & \
         "   put empty into gGraphicAct" & return & \
         "   do tAct" & return & \
         "end act" & return
end TestSetup

on TestTeardown
   set the dragSpeed to 0
   if there is a stack kStack then
      set the script of stack kStack to empty
      set the defaultStack to kStack
      choose browse tool
      delete stack kStack
   end if
   reset the templateGraphic
end TestTeardown

-- Draws from 100,100 to 150,140 with the mouse, while what is in pAct happens at the
-- first step. A polygon goes on: see _Go
private command _Draw pStyle, pAct
   set the defaultStack to kStack
   repeat while there is a graphic 1
      delete graphic 1
   end repeat
   reset the templateGraphic
   set the style of the templateGraphic to pStyle
   set the opaque of the templateGraphic to false
   choose graphic tool
   put pAct into gGraphicAct
   set the dragSpeed to 400
   drag from 100,100 to 150,140
end _Draw

-- One more point of a polygon: where the mouse is pressed
private command _Go pWhere
   set the dragSpeed to 0
   drag from pWhere to pWhere
end _Go

-- Presses the mouse on the polygon's first point, which ends it
private command _Close
   _Go line 1 of the points of graphic 1
   choose browse tool
end _Close

-- "100,100 150,140"
private function _Points
   if there is no graphic 1 then return "no graphic"
   return replaceText(the points of graphic 1, return, space)
end _Points

private function _FirstAndLast pCount
   local tPoints
   put _Points() into tPoints
   return word 1 to pCount of tPoints && word -1 of tPoints
end _FirstAndLast

on TestDrawing
   _Draw "line"
   TestAssertIs "a line that is drawn", _Points(), "100,100 152,140"
   _Draw "curve"
   TestAssertIs "a curve that is drawn", _FirstAndLast(1), "100,100 150,140"
   TestAssert "a curve gets a point for each step", the number of lines of the points of graphic 1 > 3
   _Draw "polygon"
   _Go "200,140"
   _Go "200,240"
   _Close
   TestAssertIs "a polygon that is drawn", _Points(), "100,100 200,140 200,240 100,100"
end TestDrawing

on TestPointsGivenWhileDrawing
   local tGive
   put "set the points of gGraphicTarget to " & quote & "60,60" & quote & " & return & " & quote & "90,60" & quote into tGive

   _Draw "line", tGive
   TestAssertIs "a line that is given points while it is drawn", _Points(), "60,60 152,140"
   _Draw "curve", tGive
   TestAssertIs "a curve that is given points while it is drawn", _FirstAndLast(2), "60,60 90,60 150,140"
   _Draw "polygon", tGive
   _Go "200,140"
   _Go "200,240"
   _Close
   TestAssertIs "a polygon that is given points while it is drawn", _Points(), "60,60 200,140 200,240 60,60"

   -- With none, it begins anew
   put "set the points of gGraphicTarget to empty" into tGive
   _Draw "line", tGive
   TestAssertIs "the last point of a line whose points are taken away", word -1 of _Points(), "152,140"
   _Draw "curve", tGive
   TestAssertIs "the last point of a curve whose points are taken away", word -1 of _Points(), "150,140"
   _Draw "polygon", tGive
   _Go "200,140"
   _Go "200,240"
   TestAssertIs "a polygon whose points are taken away", word 2 to 4 of _Points(), "200,140 200,240 200,240"
end TestPointsGivenWhileDrawing

-- The points as they were before the first change of the size were used for the
-- second one too
on TestSizeGivenWhileDrawing
   local tBefore, tAfter, tPoint
   _Draw "polygon"
   set the width of graphic 1 to the width of graphic 1 + 40
   _Go "300,140"
   _Go "300,240"
   put the points of graphic 1 into tBefore
   set the height of graphic 1 to the height of graphic 1 + 100
   put the points of graphic 1 into tAfter
   TestAssertIs "the number of points of a polygon that gets another height while it is drawn", the number of lines of tAfter, 4
   repeat with tPoint = 1 to 4
      TestAssertIs "its point" && tPoint && "goes up or down only", item 1 of line tPoint of tAfter, item 1 of line tPoint of tBefore
   end repeat
end TestSizeGivenWhileDrawing

-- The shape goes away, or into a group, while it is drawn
on TestTakenAwayWhileDrawing
   local tStyle, tWhat, tCases
   put "delete gGraphicTarget" & return & \
         "delete gGraphicTarget; wait 50 milliseconds with messages" & return & \
         "go next card; wait 50 milliseconds with messages; go previous card" & return & \
         "group gGraphicTarget" & return into tCases
   set the defaultStack to kStack
   create card
   go to card 1 of stack kStack
   repeat for each item tStyle in "line,curve,polygon"
      repeat for each line tWhat in tCases
         _Draw tStyle, tWhat
         if tStyle is "polygon" then _Go "200,140"
         choose browse tool
         wait 10 milliseconds with messages
         TestAssert tStyle & ":" && tWhat, true
         if there is a group 1 then delete group 1
      end repeat
   end repeat
end TestTakenAwayWhileDrawing

-- Another shape, which has no points of its own
on TestAnotherStyleWhileDrawing
   local tStyle
   repeat for each item tStyle in "line,curve,polygon"
      _Draw tStyle, "set the style of gGraphicTarget to" && quote & "rectangle" & quote
      choose browse tool
      TestAssertIs "a" && tStyle && "that becomes a rectangle while it is drawn", the style of graphic 1, "rectangle"
   end repeat
end TestAnotherStyleWhileDrawing

private function _Gradient pFrom, pTo, pVia
   local tGradient
   put "linear" into tGradient["type"]
   put pFrom into tGradient["from"]
   put pTo into tGradient["to"]
   put pVia into tGradient["via"]
   return tGradient
end _Gradient

private command _SetGradient pKind, pGradient
   if pKind is "fillGradient" then set the fillGradient of graphic 1 to pGradient
   else set the strokeGradient of graphic 1 to pGradient
end _SetGradient

private function _GradientOf pKind
   if pKind is "fillGradient" then return the fillGradient of graphic 1
   return the strokeGradient of graphic 1
end _GradientOf

-- A rectangle with a gradient whose handles are shown. The one at pTo is dragged
-- to pWhere, while what is in pAct happens at the first step
private command _DragTheEnd pKind, pFrom, pTo, pVia, pWhere, pAct
   set the defaultStack to kStack
   repeat while there is a graphic 1
      delete graphic 1
   end repeat
   choose browse tool
   create graphic
   set the style of graphic 1 to "rectangle"
   set the rect of graphic 1 to 50,50,350,350
   set the lineSize of graphic 1 to 10
   set the opaque of graphic 1 to true
   _SetGradient pKind, _Gradient(pFrom, pTo, pVia)
   set the editMode of graphic 1 to pKind
   put pAct into gGraphicAct
   set the dragSpeed to 400
   drag from pTo to pWhere
end _DragTheEnd

on TestGradientEdited
   local tKind, tGradient
   repeat for each item tKind in "fillGradient,strokeGradient"
      _DragTheEnd tKind, "100,100", "200,100", "100,200", "100,200"
      put _GradientOf(tKind) into tGradient
      TestAssertIs tKind & ": the handle that is dragged", tGradient["to"], "100,200"
      TestAssertIs tKind & ": the third one turns with it", tGradient["via"], "0,100"
      TestAssertIs tKind & ": the first one stays", tGradient["from"], "100,100"
   end repeat
end TestGradientEdited

-- The third handle was put to a place that had nothing to do with it
on TestLongGradientEdited
   local tGradient
   _DragTheEnd "fillGradient", "-1900,100", "200,100", "-1900,2200", "200,300"
   put the fillGradient of graphic 1 into tGradient
   TestAssertIs "the handle that is dragged", tGradient["to"], "200,300"
   TestAssertIs "the third one", tGradient["via"], "-2100,2200"
end TestLongGradientEdited

on TestGradientTakenAwayWhileEdited
   local tKind, tColor, tGradient
   repeat for each item tKind in "fillGradient,strokeGradient"
      if tKind is "fillGradient" then put "backgroundColor" into tColor
      else put "foregroundColor" into tColor

      _DragTheEnd tKind, "100,100", "200,100", "100,200", "260,160", "set the" && tKind && "of gGraphicTarget to empty"
      TestAssert tKind && "that is taken away stays away", _GradientOf(tKind) is empty
      TestAssertIs tKind && "that is taken away: the editMode", the editMode of graphic 1, toLower(tKind)

      _DragTheEnd tKind, "100,100", "200,100", "100,200", "260,160", "set the" && tColor && "of gGraphicTarget to" && quote & "red" & quote
      TestAssert tKind && "when a color takes its place", _GradientOf(tKind) is empty

      -- The handles are the new one's from then on
      put _Gradient("150,150", "300,150", "150,300") into tGradient
      _SetGradient tKind, tGradient
      drag from 300,150 to 310,160
      put _GradientOf(tKind) into tGradient
      TestAssertIs tKind && "that is given later: its handle", tGradient["to"], "310,160"
   end repeat
end TestGradientTakenAwayWhileEdited

on TestDeletedWhileEdited
   _DragTheEnd "fillGradient", "100,100", "200,100", "100,200", "260,160", "delete gGraphicTarget"
   TestAssert "a graphic that is deleted while its gradient is edited", there is no graphic 1
   _DragTheEnd "fillGradient", "100,100", "200,100", "100,200", "260,160", \
         "delete gGraphicTarget; wait 50 milliseconds with messages"
   TestAssert "and with a wait after it", there is no graphic 1
   _DragTheEnd "fillGradient", "100,100", "200,100", "100,200", "260,160", "set the editMode of gGraphicTarget to" && quote & "none" & quote
   TestAssertIs "the editMode that is taken away while its gradient is edited", the editMode of graphic 1, "none"
end TestDeletedWhileEdited
