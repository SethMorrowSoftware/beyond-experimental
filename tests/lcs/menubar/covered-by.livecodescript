script "MenubarCoveredBy"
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

-- Whether a stack would cover the IDE's menu bar (mbIsCoveredBy in
-- ide/Toolset/palettes/menubar/revmenubar.livecodescript). Each time the menu
-- bar gets the keyboard it brings the topStack to the front (mbIDEWindows).
-- With a stack that is full screen the menu bar was in front of that for a
-- moment, and then behind it again (forum, davidf, 0.2.10-experimental.4,
-- p28090). A stack that would cover it is left where it is now.
-- tools/ci/palette_keyboard_check.py runs the IDE with such a stack.
--
-- The menu bar's script has syntax that compiles only in the IDE, so the
-- function is compiled on its own, from its file, as the script of a
-- button.

constant kMenubarStack = "revMenubar"
constant kStack = "TestMenubarCoveredByStack"

local sLibrary

on TestSetup
   local tText, tStart, tEnd, tEndText
   if there is a stack kMenubarStack then throw "the IDE's own menu bar is open"
   put textDecode(url ("binfile:" & TestGetIDERepositoryPath() & \
         "/Toolset/palettes/menubar/revmenubar.livecodescript"), "UTF-8") into tText
   -- (a checkout on Windows ends its lines with CR LF)
   replace numToChar(13) & numToChar(10) with return in tText
   put offset(return & "function mbIsCoveredBy", tText) into tStart
   put "end mbIsCoveredBy" into tEndText
   put offset(return & tEndText, tText, tStart) into tEnd
   if tStart is 0 or tEnd is 0 then
      throw "the function is not there"
   end if
   create invisible stack kMenubarStack
   set the rect of stack kMenubarStack to 0, 0, 926, 75
   create invisible stack kStack
   set the defaultStack to kStack
   create button "library"
   put the long id of button "library" into sLibrary
   set the script of sLibrary to char tStart + 1 to tStart + tEnd + length(tEndText) of tText
   TestAssert "the function compiles", the result is empty
end TestSetup

on TestTeardown
   if there is a stack kStack then delete stack kStack
   if there is a stack kMenubarStack then delete stack kMenubarStack
end TestTeardown

private function __CoveredBy pRect
   if pRect is not empty then set the rect of stack kStack to pRect
   dispatch function "mbIsCoveredBy" to sLibrary with kStack
   return the result
end __CoveredBy

-- (On a phone a stack fills the screen, whatever its rect is set to, so there
-- each of them covers the menu bar)
on TestStackElsewhere
   local tFillsScreen
   put the environment is "mobile" into tFillsScreen
   TestAssert "a stack below the menu bar", __CoveredBy("300,200,1000,640") is tFillsScreen
   TestAssert "one that begins where it ends", __CoveredBy("0,75,600,500") is tFillsScreen
   TestAssert "one to the right of it", __CoveredBy("926,0,1300,500") is tFillsScreen
end TestStackElsewhere

on TestStackOverIt
   TestAssert "a stack over a corner of it", __CoveredBy("800,50,1300,500") is true
   TestAssert "one as large as the screen", __CoveredBy("0,0,1600,900") is true
   TestAssert "one within it", __CoveredBy("100,10,300,60") is true
end TestStackOverIt

-- The rect of one with a fullscreenMode need not be the screen's
on TestStackFullScreen
   set the rect of stack kStack to 300, 200, 1000, 640
   set the fullscreenMode of stack kStack to "letterbox"
   set the fullscreen of stack kStack to true
   TestAssert "the stack is full screen", the fullscreen of stack kStack
   TestAssert "a stack that is full screen on the menu bar's screen", __CoveredBy(empty) is true
   set the fullscreen of stack kStack to false
end TestStackFullScreen

on TestTheMenuBarItself
   dispatch function "mbIsCoveredBy" to sLibrary with kMenubarStack
   TestAssert "the menu bar does not cover itself", the result is false
end TestTheMenuBarItself
