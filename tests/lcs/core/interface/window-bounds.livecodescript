script "CoreInterfaceWindowBounds"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */


/*
The windowBoundingRect: the part of the screen in which a stack's window opens.
*/

local sBounds, sFile

on TestSetup
   put the windowBoundingRect into sBounds
end TestSetup

on TestTeardown
   set the windowBoundingRect to sBounds
   if there is a stack "Bounds" then
      delete stack "Bounds"
   end if
   if sFile is not empty and there is a file sFile then
      delete file sFile
   end if
   put empty into sFile
end TestTeardown

on TestWindowBoundingRectAtTheStart
   if the environment is "server" or the environment is "command line" or \
         the platform is among the items of "HTML5,android,iphone" then
      TestAssertIs "without a screen, in a web page and on a phone it is empty", sBounds, "0,0,0,0"
   else
      TestAssert "with one it is a part of it", item 3 of sBounds > item 1 of sBounds and \
            item 4 of sBounds > item 2 of sBounds and \
            item 1 to 2 of sBounds is within the screenRect
   end if
end TestWindowBoundingRectAtTheStart

on TestWindowBoundingRectIsSet
   set the windowBoundingRect to "10,20,310,420"
   TestAssertIs "it is what it is set to", the windowBoundingRect, "10,20,310,420"
   set the windowBoundingRect to "-30,-40,0,0"
   TestAssertIs "outside of the screen too", the windowBoundingRect, "-30,-40,0,0"
   try
      set the windowBoundingRect to "a,b"
   catch tError
   end try
   TestAssert "not a rectangle: an error", tError is not empty
   TestAssertIs "and it is as it was", the windowBoundingRect, "-30,-40,0,0"
end TestWindowBoundingRectIsSet

-- Opens a stack that was saved with this rect, and returns where it is then. (One that a
-- script moved is not moved)
private function _Opened pRect
   local tRect
   lock messages
   create invisible stack "Bounds"
   set the rect of stack "Bounds" to pRect
   save stack "Bounds" as sFile with newest format
   delete stack "Bounds"
   go stack sFile
   unlock messages
   wait 200 milliseconds with messages
   put the rect of stack "Bounds" into tRect
   delete stack "Bounds"
   TestDiagnostic pRect & ":" && tRect
   return tRect
end _Opened

private function _SizeOf pRect
   return item 3 of pRect - item 1 of pRect & "," & item 4 of pRect - item 2 of pRect
end _SizeOf

on TestWindowsOpenWithinIt
   local tRect
   TestSkipIfNot "ui"
   TestSkipIfNot "write"
   TestSkipIf "platform", "HTML5"
   TestSkipIf "platform", "android"
   put the tempName into sFile
   set the windowBoundingRect to "100,120,500,520"

   put _Opened("0,0,200,150") into tRect
   TestAssert "left and above: it is moved into it", item 1 of tRect >= 100 and item 2 of tRect >= 120
   TestAssertIs "and keeps its size", _SizeOf(tRect), "200,150"
   put _Opened("450,480,650,630") into tRect
   TestAssert "right and below: it is moved into it", item 3 of tRect <= 500 and item 4 of tRect <= 520
   TestAssertIs "and keeps its size", _SizeOf(tRect), "200,150"
   TestAssertIs "within it, it stays where it is", _Opened("200,220,400,370"), "200,220,400,370"

   set the windowBoundingRect to sBounds
   TestAssertIs "with that of the start too", _Opened("40,60,240,210"), "40,60,240,210"
end TestWindowsOpenWithinIt
