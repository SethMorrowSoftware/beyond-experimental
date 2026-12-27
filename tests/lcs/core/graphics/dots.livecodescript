script "CoreGraphicsDots"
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

/*
What the engine fills with dots, every second pixel of it, as the trough of a scrollbar
in the Windows look, which a web page always has. They are counted from the corner of
the whole of it. When only a part is drawn again, the dots there go on where those
around it end.
*/

local sLook

on TestSetup
   put the lookAndFeel into sLook
end TestSetup

on TestTeardown
   set the lookAndFeel to sLook
   if there is a stack "Dots" then delete stack "Dots"
   if there is a stack "DotsPictures" then delete stack "DotsPictures"
end TestTeardown

private command _MakeScrollbar pLeft
   create invisible stack "DotsPictures"
   create invisible stack "Dots"
   set the defaultStack to "Dots"
   set the rect of stack "Dots" to 100, 100, 220, 320
   set the backgroundColor of stack "Dots" to "white"
   create scrollbar "Bar"
   set the rect of scrollbar "Bar" to pLeft, 20, pLeft + 17, 200
end _MakeScrollbar

-- What the screen shows of the window
private function _Shown
   local tRect, tPicture
   put globalLoc("0,0") & comma & globalLoc("120,220") into tRect
   wait 0 milliseconds with messages
   set the defaultStack to "DotsPictures"
   import snapshot from rect tRect
   put the imageData of it into tPicture
   delete it
   set the defaultStack to "Dots"
   return tPicture
end _Shown

-- How many dots there are in the middle of the trough of a scrollbar at this place, at
-- the pixels whose x and y add up to an even number, and to an odd one
private function _Dots pLeft
   local tData, tTop, tWidth, tPixel, tDots, tX, tY
   _MakeScrollbar pLeft
   put the top of scrollbar "Bar" into tTop
   put the width of scrollbar "Bar" into tWidth
   import snapshot from rect (the rect of scrollbar "Bar") of card 1 of stack "Dots"
   put the imageData of it into tData
   delete stack "Dots"
   delete stack "DotsPictures"

   repeat with tY = 100 to 119
      repeat with tX = pLeft + 4 to pLeft + 11
         put ((tY - tTop) * tWidth + tX - pLeft) * 4 into tPixel
         -- (the gray of the dots; between them is what is behind the scrollbar)
         if byte tPixel + 2 of tData is numToByte(128) then add 1 to tDots[(tX + tY) mod 2]
      end repeat
   end repeat
   return tDots[0] + 0 & comma & tDots[1] + 0
end _Dots

on TestDotsOfATrough
   set the lookAndFeel to "Windows 95"
   TestAssertIs "every second pixel is a dot", _Dots(40), "0,80"
   TestAssertIs "they go with the scrollbar", _Dots(41), "80,0"
end TestDotsOfATrough

on TestDotsWhereAPartIsDrawnAgain
   TestSkipIfNot "ui"
   local tShown, tWrong
   set the lookAndFeel to "Windows 95"
   _MakeScrollbar 40
   create graphic "Cover"
   set the style of graphic "Cover" to "rectangle"
   set the opaque of graphic "Cover" to true
   set the backgroundColor of graphic "Cover" to "black"
   set the visible of graphic "Cover" to false
   show stack "Dots"
   wait 100 milliseconds with messages
   put _Shown() into tShown

   repeat with tX = 42 to 45
      repeat with tY = 80 to 83
         set the rect of graphic "Cover" to tX, tY, tX + 7, tY + 9
         set the visible of graphic "Cover" to true
         wait 0 milliseconds with messages
         set the visible of graphic "Cover" to false
         if _Shown() is not tShown then put tX & comma & tY & space after tWrong
      end repeat
   end repeat
   TestAssertIs "places where the dots do not go on", tWrong, empty
end TestDotsWhereAPartIsDrawnAgain
