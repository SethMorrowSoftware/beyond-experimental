script "GraphicMouseCheck"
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

-- The shapes for tools/ci/graphic_mouse_check.py (see there), which runs
--
--    <standalone engine> tools/ci/graphic-mouse-check.livecodescript
--
-- once for each case, named in OXT_GRAPHIC_CASE. It moves and presses the mouse with
-- xdotool, and says what came of it on standard output.

constant kStack = "Graphic mouse check"
constant kPoints = "50,50;150,50;150,150;100,200;50,150"

on startup
   try
      _Run $OXT_GRAPHIC_CASE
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

private function _Lines pPoints
   return replaceText(pPoints, ";", return)
end _Lines

private function _Points
   return replaceText(the points of graphic 1, return, ";")
end _Points

private command _Run pCase
   create invisible stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 100,100,500,500
   create card
   go card 1
   show stack kStack
   wait 60 milliseconds with messages
   if pCase begins with "draw-" then _Draw char 6 to -1 of pCase
   else if pCase begins with "edit-" then _Edit char 6 to -1 of pCase
   else if pCase is "handles" then _Handles
end _Run

-- A point of a polygon whose points are shown is dragged, and a script gives it other
-- points between two moves of the mouse
private command _Edit pHow
   local tFrom
   create graphic
   set the style of graphic 1 to "polygon"
   set the points of graphic 1 to _Lines(kPoints)
   if pHow is "closed" then set the opaque of graphic 1 to true
   set the editMode of graphic 1 to "polygon"
   if pHow is "closed" then put "50,50" into tFrom
   else put "100,200" into tFrom
   _Mouse tFrom
   _Mouse "mousedown"
   _Mouse (item 1 of tFrom + 10) & comma & (item 2 of tFrom + 10)
   if pHow is "fewer" then set the points of graphic 1 to _Lines("60,60;90,60")
   else if pHow is "none" then set the points of graphic 1 to empty
   else if pHow is "break" then set the points of graphic 1 to _Lines("50,50;150,50;150,150;;50,150;90,90")
   _Mouse (item 1 of tFrom + 30) & comma & (item 2 of tFrom + 30)
   _Mouse "mouseup"
   _Say "POINTS" && _Points()
end _Edit

-- A polygon is drawn, and a script takes it away between two clicks
private command _Draw pHow
   reset the templateGraphic
   set the style of the templateGraphic to "polygon"
   choose graphic tool
   _Mouse "100,100"
   _Mouse "mousedown"
   _Mouse "150,140"
   _Mouse "mouseup"
   _Say "POINTER" && shell("python3" && quote & $OXT_GRAPHIC_CHECK & quote && "--pointer")
   if pHow is "deleted" then delete graphic 1
   else if pHow is "left" then go next card
   _Say "POINTER" && shell("python3" && quote & $OXT_GRAPHIC_CHECK & quote && "--pointer")
   if pHow is "ended" then
      _Mouse "200,140"
      _Mouse "click"
      _Mouse "100,100"
      _Mouse "click"
      _Say "POINTER" && shell("python3" && quote & $OXT_GRAPHIC_CHECK & quote && "--pointer")
      _Say "POINTS" && _Points()
   end if
   choose browse tool
end _Draw

-- The handles of a gradient are not drawn any more once the graphic has a color, also
-- the one that is not on the graphic itself
private command _Handles
   local tGradient, tBefore
   set the selectionHandleColor to "255,0,255"
   create graphic
   set the style of graphic 1 to "rectangle"
   set the rect of graphic 1 to 50,50,150,150
   set the opaque of graphic 1 to true
   put "linear" into tGradient["type"]
   put "100,100" into tGradient["from"]
   put "250,250" into tGradient["to"]
   put "60,140" into tGradient["via"]
   set the fillGradient of graphic 1 to tGradient
   _Mouse "250,250"
   put the mouseColor into tBefore
   set the editMode of graphic 1 to "fillGradient"
   wait 100 milliseconds with messages
   _Say "HANDLE" && (the mouseColor is "255,0,255")
   set the backgroundColor of graphic 1 to "200,220,240"
   wait 100 milliseconds with messages
   _Say "HANDLE" && (the mouseColor is not tBefore)
end _Handles
