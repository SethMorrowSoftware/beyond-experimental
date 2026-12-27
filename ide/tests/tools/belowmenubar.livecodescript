script "ToolsBelowMenubar"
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

-- OXT-Beyond: the Tools palette stays below the menu bar. A title bar as
-- high as GNOME's (37 points) lay over the bar's lower edge at the first
-- start, and on a Mac the palette's hid the words Inspector and Script once
-- "Show the menu bar in a window" was chosen.

local sTools, sBar, sBefore

on TestSetup
   put revIDEPaletteToStackName("tools") into sTools
   put revIDEPaletteToStackName("menubar") into sBar
   lock messages
   put the rect of stack sTools into sBefore["tools"]
   put the visible of stack sTools into sBefore["visible"]
   put the resizable of stack sTools into sBefore["resizable"]
   put the rect of stack sBar into sBefore["bar"]
   put revIDEGetPreference("palette_rect_" & sTools) into sBefore["kept"]
   put the cMakeRevMenuBarStandard of stack "revPreferences" into sBefore["window"]
   put the decorations of stack sBar into sBefore["decorations"]
   show stack sTools
   unlock messages
   revIDEGiveToolsTheirPlaceBack
end TestSetup

on TestTeardown
   revIDEGiveToolsTheirPlaceBack
   lock messages
   set the resizable of stack sTools to sBefore["resizable"]
   set the rect of stack sTools to sBefore["tools"]
   set the visible of stack sTools to sBefore["visible"]
   set the rect of stack sBar to sBefore["bar"]
   if the decorations of stack sBar is not sBefore["decorations"] then
      set the decorations of stack sBar to sBefore["decorations"]
   end if
   set the cMakeRevMenuBarStandard of stack "revPreferences" to sBefore["window"]
   unlock messages
   revIDESetPreference "palette_rect_" & sTools, sBefore["kept"]
end TestTeardown

-- The palette and the bar at these places, with nothing told about it
private command __Place pTools, pBar
   lock messages
   if pTools is not empty then set the rect of stack sTools to pTools
   set the rect of stack sBar to pBar
   unlock messages
end __Place

private function __Top
   return the top of stack sTools
end __Top

on TestTheTopThatTakesATitleBarOffTheBar
   -- the first start: the bar is 75 high, the palette's contents begin at 100
   TestAssert "a title bar of 25 fits", revIDEToolsTopBelowMenubar(100, "13,75,213,900", "0,0,926,75") is 100
   TestAssert "GNOME's, of 37, does not", revIDEToolsTopBelowMenubar(100, "13,63,213,900", "0,0,926,75") is 112
   TestAssert "metacity's, of 39, does not", revIDEToolsTopBelowMenubar(100, "9,61,217,900", "0,0,926,75") is 114
   TestAssert "no title bar", revIDEToolsTopBelowMenubar(100, "13,100,213,900", "0,0,926,75") is 100
   -- the bar in a window on a Mac: its contents come down to 99
   TestAssert "the bar comes down", revIDEToolsTopBelowMenubar(110, "8,91,103,650", "8,24,927,99") is 118
   TestAssert "contents under the bar", revIDEToolsTopBelowMenubar(72, "8,41,103,650", "0,11,919,89") is 120
   -- where the two are apart
   TestAssert "beside the bar", revIDEToolsTopBelowMenubar(40, "926,3,1100,500", "0,0,926,75") is 40
   TestAssert "above the bar", revIDEToolsTopBelowMenubar(40, "13,3,213,300", "0,300,926,375") is 40
   -- what is no frame of the palette's, and no rect
   TestAssert "a frame far above it", revIDEToolsTopBelowMenubar(200, "13,20,213,900", "0,0,926,75") is 200
   TestAssert "a frame that begins below it", revIDEToolsTopBelowMenubar(40, "13,50,213,900", "0,0,926,75") is 40
   TestAssert "no frame", revIDEToolsTopBelowMenubar(40, "", "0,0,926,75") is 40
   TestAssert "no bar", revIDEToolsTopBelowMenubar(40, "13,3,213,300", "") is 40
   TestAssert "no top", revIDEToolsTopBelowMenubar("", "13,3,213,300", "0,0,926,75") is empty
end TestTheTopThatTakesATitleBarOffTheBar

on TestThePaletteGoesBelowABarThatCameDown
   __Place "13,100,109,642", "0,42,926,117"
   revIDEKeepToolsBelowMenubar "0,0,926,75"
   TestAssert "it is below the bar", __Top() is 117
   TestAssert "as high as before, and at the same left", the rect of stack sTools is "13,117,109,659"
   TestAssert "its place is kept", revIDEGetPreference("palette_rect_" & sTools) is "13,117,109,659"
   -- the window manager moves the bar once more
   __Place empty, "0,60,926,135"
   revIDEKeepToolsBelowMenubar "0,0,926,75"
   TestAssert "and again", __Top() is 135
   __Place empty, "0,0,926,75"
   revIDEGiveToolsTheirPlaceBack
   TestAssert "the bar is docked again: the place before", the rect of stack sTools is "13,100,109,642"
   TestAssert "which is kept", revIDEGetPreference("palette_rect_" & sTools) is "13,100,109,642"
end TestThePaletteGoesBelowABarThatCameDown

on TestAPaletteThatWasMovedMeanwhileStays
   __Place "13,100,109,642", "0,42,926,117"
   revIDEKeepToolsBelowMenubar "0,0,926,75"
   lock messages
   set the left of stack sTools to 300
   unlock messages
   revIDEGiveToolsTheirPlaceBack
   TestAssert "it is where it was put", the rect of stack sTools is "300,117,396,659"
end TestAPaletteThatWasMovedMeanwhileStays

on TestThePaletteStaysWhereTheUserPutIt
   -- on the bar, beside it, and clear of it
   __Place "13,30,109,572", "0,42,926,117"
   revIDEKeepToolsBelowMenubar "0,0,926,75"
   TestAssert "on the bar", __Top() is 30
   __Place "930,80,1026,622", "0,42,926,117"
   revIDEKeepToolsBelowMenubar "0,0,926,75"
   TestAssert "beside the bar", __Top() is 80
   __Place "13,300,109,842", "0,42,926,117"
   revIDEKeepToolsBelowMenubar "0,0,926,75"
   TestAssert "further down", __Top() is 300
   __Place "13,100,109,642", "0,42,926,117"
   lock messages
   hide stack sTools
   unlock messages
   revIDEKeepToolsBelowMenubar "0,0,926,75"
   TestAssert "hidden", __Top() is 100
   lock messages
   show stack sTools
   unlock messages
   revIDEKeepToolsBelowMenubar
   TestAssert "and shown again: the bar came down meanwhile", __Top() is 117
   -- the bar did not move: a palette that was on it before stays
   __Place "13,100,109,642", "0,42,926,117"
   revIDEKeepToolsBelowMenubar
   TestAssert "on a bar that did not move", __Top() is 100
end TestThePaletteStaysWhereTheUserPutIt

-- Where the palette would end below the screen it is made less tall, as the
-- modern look can be. The classic look, which cannot, stays where it is, as
-- does a palette for which there is no room at all. The screen ends at 900
-- here: a test has none of its own.
on TestAPaletteThatWouldEndBelowTheScreen
   lock messages
   set the resizable of stack sTools to true
   unlock messages
   __Place "13,100,109,890", "0,42,926,117"
   revIDEKeepToolsBelowMenubar "0,0,926,75", 900
   TestAssert "one that can be sized ends with the screen", the rect of stack sTools is "13,117,109,900"
   __Place "13,100,109,883", "0,42,926,117"
   revIDEKeepToolsBelowMenubar "0,0,926,75", 900
   TestAssert "one that ends there anyway stays as high", the rect of stack sTools is "13,117,109,900"
   __Place "13,100,109,890", "0,815,926,890"
   revIDEKeepToolsBelowMenubar "0,0,926,75", 900
   TestAssert "one that has no room stays", the rect of stack sTools is "13,100,109,890"
   lock messages
   set the resizable of stack sTools to false
   unlock messages
   __Place "13,100,109,890", "0,42,926,117"
   revIDEKeepToolsBelowMenubar "0,0,926,75", 900
   TestAssert "one that cannot be sized stays", the rect of stack sTools is "13,100,109,890"
end TestAPaletteThatWouldEndBelowTheScreen

-- "Show the menu bar in a window" itself. No window has a title bar in the
-- tests, so a script stands in for one: a bar that is moved down when it is
-- made a window, as a window manager does.
on TestTheMenubarMadeAWindowTakesThePaletteAlong
   local tEnd
   __Place "13,100,109,642", "0,0,926,75"
   set the cMakeRevMenuBarStandard of stack "revPreferences" to true
   send "mbWindowDecorations" to stack sBar
   -- (Windows and a Mac move the bar themselves)
   if the top of stack sBar is 0 then
      TestAssert "at first the palette has its place", __Top() is 100
      __Place empty, "0,37,926,112"
   end if
   -- (the bar looks again half a second later)
   put the milliseconds + 15000 into tEnd
   repeat while the milliseconds < tEnd and __Top() is not the bottom of stack sBar
      wait 20 milliseconds with messages
   end repeat
   TestAssert "the palette is below the window", __Top() is the bottom of stack sBar
   TestAssert "and was above it", the bottom of stack sBar > 100
   set the cMakeRevMenuBarStandard of stack "revPreferences" to false
   send "mbWindowDecorations" to stack sBar
   TestAssert "and goes back with the bar", __Top() is 100
end TestTheMenubarMadeAWindowTakesThePaletteAlong
