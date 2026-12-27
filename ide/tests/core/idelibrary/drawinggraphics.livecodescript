script "CoreIDELibraryDrawingGraphics"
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

-- OXT-Beyond: Convert to Graphics, which makes polygons from the shapes of
-- an SVG (revIDEConvertDrawingToGraphics). A graphic's points are whole
-- pixels, so a circle can only be a polygon, and it is one whose corners do
-- not show: its points are where the circle passes closest to a pixel. They
-- were at even distances and rounded: a circle of 100 points had 23 sides,
-- which strayed 0.7 of a pixel from it and turned by up to 18 degrees.

constant kStack = "TestDrawingGraphicsStack"

local sLibrary

on TestSetup
   local tLibrary, tSVG, tError
   -- (the IDE has the drawing library, an extension; where it has not been
   -- built, from its source)
   try
      get drawingSvgCompile("<svg/>")
   catch tError
      TestLoadExternal "revxml"
      put TestGetEngineRepositoryPath() & "/extensions/script-libraries/drawing/drawing.livecodescript" into tLibrary
      start using stack tLibrary
      put the long id of stack tLibrary into sLibrary
      send "extensionInitialize" to sLibrary
   end try
   create invisible stack kStack
   set the rect of stack kStack to 0, 0, 900, 700
   set the defaultStack to kStack
   create image "drawing"
end TestSetup

on TestTeardown
   if there is a stack kStack then delete stack kStack
   if sLibrary is not empty then stop using sLibrary
end TestTeardown

-- The points of the graphic made from the one shape pShape (SVG, with ' for
-- the quotes) of a drawing 200 by 200 that is shown pSize across, less the
-- place of the image: line n is a point, an empty line parts two runs
private function __Points pShape, pSize
   local tSVG, tGroup, tPoints, tLine, tResult
   put "<svg xmlns='http://www.w3.org/2000/svg' width='200' height='200'>" & pShape & "</svg>" into tSVG
   replace "'" with quote in tSVG
   set the defaultStack to kStack
   set the text of image "drawing" of stack kStack to drawingSvgCompile(tSVG)
   set the lockLoc of image "drawing" of stack kStack to true
   set the rect of image "drawing" of stack kStack to 20, 20, 20 + pSize, 20 + pSize
   dispatch function "revIDEConvertDrawingToGraphics" with the long id of image "drawing" of stack kStack
   put the result into tGroup
   if there is not a tGroup then return "no group"
   put the points of graphic 1 of tGroup into tPoints
   delete tGroup
   repeat for each line tLine in tPoints
      if tLine is not empty then
         put item 1 of tLine - 20 & comma & item 2 of tLine - 20 into tLine
      end if
      put tLine & return after tResult
   end repeat
   delete the last char of tResult
   return tResult
end __Points

-- The most that the polygon pPoints strays from the circle about pX,pY of the
-- radius pR, along its sides, and the most that it turns by at a corner, in
-- degrees
private function __Strays pPoints, pX, pY, pR
   local tCount, tIndex, tPart, tX1, tY1, tX2, tY2, tMost, tTurn, tAngle, tLast
   put 0 into tMost
   put 0 into tTurn
   repeat with tIndex = the number of lines of pPoints down to 2
      if line tIndex of pPoints is line tIndex - 1 of pPoints then delete line tIndex of pPoints
   end repeat
   put the number of lines of pPoints into tCount
   put atan2(item 2 of line tCount of pPoints - item 2 of line tCount - 1 of pPoints, \
         item 1 of line tCount of pPoints - item 1 of line tCount - 1 of pPoints) into tLast
   repeat with tIndex = 1 to tCount - 1
      put item 1 of line tIndex of pPoints into tX1
      put item 2 of line tIndex of pPoints into tY1
      put item 1 of line tIndex + 1 of pPoints into tX2
      put item 2 of line tIndex + 1 of pPoints into tY2
      repeat with tPart = 0 to 4
         put max(tMost, abs(pR - sqrt((tX1 + (tX2 - tX1) * tPart / 4 - pX) ^ 2 + (tY1 + (tY2 - tY1) * tPart / 4 - pY) ^ 2))) into tMost
      end repeat
      put atan2(tY2 - tY1, tX2 - tX1) into tAngle
      put max(tTurn, abs((tAngle - tLast + 3 * pi) mod (2 * pi) - pi)) into tTurn
      put tAngle into tLast
   end repeat
   return round(tMost, 3) & comma & round(tTurn * 180 / pi, 1)
end __Strays

on TestACircleIsRound
   local tCase, tSize, tR, tPoints, tStrays
   -- (the image's size, the radius that the circle has then, the most it may
   -- turn by at a corner, and its most points)
   repeat for each line tCase in "200,50,15,60" & return & "600,150,9,100" & return & "48,12,32,30"
      put item 1 of tCase into tSize
      put item 2 of tCase into tR
      put __Points("<circle cx='100' cy='100' r='50' fill='#2e8b57'/>", tSize) into tPoints
      put __Strays(tPoints, tSize / 2, tSize / 2, tR) into tStrays
      TestDiagnostic "a circle" && 2 * tR && "across has" && the number of lines of tPoints - 1 && "sides, strays" && \
            item 1 of tStrays && "and turns by" && item 2 of tStrays
      TestAssert "its sides stray by little more than a third of a pixel:" && 2 * tR, item 1 of tStrays < 0.4
      TestAssert "it turns by little at each point:" && 2 * tR, item 2 of tStrays < item 3 of tCase
      TestAssert "it has no more points than that takes:" && 2 * tR, the number of lines of tPoints <= item 4 of tCase
      TestAssert "it is closed:" && 2 * tR, line 1 of tPoints is line -1 of tPoints
   end repeat
   -- its middle between two pixels: no whole pixel is nearer to its left,
   -- right, top and bottom than half a pixel
   put __Points("<circle cx='100.5' cy='100.5' r='50' fill='#2e8b57'/>", 200) into tPoints
   put __Strays(tPoints, 100.5, 100.5, 50) into tStrays
   TestDiagnostic "with its middle between two pixels it strays" && item 1 of tStrays && "and turns by" && item 2 of tStrays
   TestAssert "a circle between the pixels strays by half of one at the most", item 1 of tStrays <= 0.5
end TestACircleIsRound

-- A circle too small to be round is there all the same
on TestATinyCircle
   local tPoints
   put __Points("<circle cx='100' cy='100' r='3' fill='#2e8b57'/>", 200) into tPoints
   TestAssert "a circle 6 across is" && replaceText(tPoints, return, " "), the number of lines of tPoints >= 8 and \
         item 1 of __Strays(tPoints, 100, 100, 3) < 0.5
   put __Points("<circle cx='100' cy='100' r='3' fill='#2e8b57'/>", 20) into tPoints
   TestAssert "one smaller than a pixel has its place" && replaceText(tPoints, return, " "), \
         line 1 of tPoints is "10,10" and the number of lines of tPoints >= 2
end TestATinyCircle

-- Shapes of straight lines have the points that they had: the pixel nearest
-- to each of their corners
on TestStraightLinesKeepTheirCorners
   TestAssert "a rectangle", __Points("<rect x='20' y='30' width='100' height='50' fill='#2e8b57'/>", 200) is \
         "20,30" & return & "120,30" & return & "120,80" & return & "20,80" & return & "20,30"
   TestAssert "a rectangle between the pixels, twice its size", __Points("<rect x='20.2' y='30.4' width='100' height='50' fill='#2e8b57'/>", 400) is \
         "40,61" & return & "240,61" & return & "240,161" & return & "40,161" & return & "40,61"
   TestAssert "a triangle", __Points("<polygon points='10,190 100,10 190,190' fill='#2e8b57'/>", 200) is \
         "10,190" & return & "100,10" & return & "190,190" & return & "10,190"
   -- (which the engine gives back as there and back again)
   TestAssert "a line", __Points("<line x1='10' y1='20' x2='150' y2='47' stroke='#2e8b57'/>", 200) is \
         "10,20" & return & "150,47" & return & "10,20"
   TestAssert "an open run of lines", __Points("<polyline points='10,20 60,90 150,47' fill='none' stroke='#2e8b57'/>", 200) is \
         "10,20" & return & "60,90" & return & "150,47"
end TestStraightLinesKeepTheirCorners

-- The four straight sides of a rectangle with round corners are a line each,
-- from where one corner ends to where the next begins
on TestARoundedRectangle
   local tPoints, tIndex, tLong, tX, tY
   put __Points("<rect x='20' y='30' width='150' height='100' rx='20' fill='#2e8b57'/>", 200) into tPoints
   repeat with tIndex = 1 to the number of lines of tPoints - 1
      put abs(item 1 of line tIndex of tPoints - item 1 of line tIndex + 1 of tPoints) into tX
      put abs(item 2 of line tIndex of tPoints - item 2 of line tIndex + 1 of tPoints) into tY
      if tX > 100 or tY > 50 then
         add 1 to tLong
         TestAssert "side" && tLong && "is straight:" && line tIndex of tPoints && line tIndex + 1 of tPoints, tX is 0 or tY is 0
      end if
   end repeat
   TestAssert "it has four long sides:" && replaceText(tPoints, return, " "), tLong is 4
   TestAssert "and its corners are round", the number of lines of tPoints >= 4 * 5
end TestARoundedRectangle

-- A path's curves: its ends and its corners stay where they are, and it
-- turns by little on the way. Two runs are parted by an empty line
on TestAPathOfCurves
   local tPoints, tIndex, tAngle, tLast, tMost, tAtCorner
   put __Points("<path d='M20 180 C20 100 180 100 180 180 Z' fill='#8b4513'/>", 200) into tPoints
   TestAssert "a leaf begins and ends at its first corner", line 1 of tPoints is "20,180" and line -1 of tPoints is "20,180"
   TestAssert "and has its second one", "180,180" is among the lines of tPoints
   put 0 into tMost
   repeat with tIndex = 1 to lineOffset("180,180", tPoints) - 1
      put atan2(item 2 of line tIndex + 1 of tPoints - item 2 of line tIndex of tPoints, \
            item 1 of line tIndex + 1 of tPoints - item 1 of line tIndex of tPoints) into tAngle
      if tLast is not empty then put max(tMost, abs(tAngle - tLast)) into tMost
      put tAngle into tLast
   end repeat
   TestDiagnostic "a leaf 160 across has" && the number of lines of tPoints && "points and turns by" && round(tMost * 180 / pi, 1)
   TestAssert "between them it turns by little at each point", tMost * 180 / pi < 15
   put __Points("<path d='M20 100 Q100 20 180 100' fill='none' stroke='#8b4513'/>", 200) into tPoints
   TestAssert "an open curve keeps both its ends", line 1 of tPoints is "20,100" and line -1 of tPoints is "180,100"
   put __Points("<path fill-rule='evenodd' d='M20 20 H180 V180 H20 Z M60 60 H140 V140 H60 Z' fill='#8b4513'/>", 200) into tPoints
   TestAssert "a frame is two runs with an empty line between them", tPoints is \
         "20,20" & return & "180,20" & return & "180,180" & return & "20,180" & return & "20,20" & return & return & \
         "60,60" & return & "140,60" & return & "140,140" & return & "60,140" & return & "60,60"
end TestAPathOfCurves
