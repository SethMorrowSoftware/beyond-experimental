script "CoreLearnKit"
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

-- OXT-Beyond: parts of Learn's kit, which draws Home's places, the
-- Academy, Components, xTalk Chat and other newer windows.
--
-- A notice is a pill at the foot of the window with a word on what just
-- happened (lkToastBox, lkToastLine). Its words stood five points above its
-- middle, beside a tick that was in the middle; and it had the colour of a
-- code panel and, in the dark appearance, that of the page.
--
-- Two buttons side by side in a side bar are each half as wide as the bar
-- (lkButton's pMaxWidth). In Components "Extensions" was wider than its
-- half, and ended at the bar's edge.
--
-- A window that opens in the middle of the screen has its title bar below
-- a Mac's menu bar (lkMiddleTop). Share Stack's was behind it on a screen
-- 768 points high, and half of Release Notes' and Community Stacks'.

constant kKit = "revLearnKit"
constant kStack = "TestLearnKitStack"
constant kPictures = "TestLearnKitPictures"

local sLoaded, sWords

on TestSetup
   put the mainStacks into sLoaded
   put the long id of stack (item 1 to -3 of the filename of this me & "/_windowwords.livecodescript") into sWords
   insert the script of sWords into back
   get the number of cards of stack (revEnvironmentToolsetPath() & "/palettes/learn/revlearnkit.livecodescript")
   create invisible stack kPictures
   create invisible stack kStack
   set the behavior of stack kStack to the long id of stack kKit
end TestSetup

on TestTeardown
   local tStack
   if sWords is not empty then remove the script of sWords from back
   repeat for each item tStack in kStack & comma & kPictures & comma & kKit
      if tStack is among the lines of the mainStacks and tStack is not among the lines of sLoaded then delete stack tStack
   end repeat
end TestTeardown

-- What the kit's function pName answers, as it does in a window of its own
private function __Kit pName, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13
   set the defaultStack to kStack
   dispatch function pName to stack kStack with p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13
   return the result
end __Kit

-- A notice of 220 points, as the windows make and place it
private command __Make pDark
   local tObj
   set the defaultStack to kStack
   if there is a group "toast" of stack kStack then delete group "toast" of stack kStack
   dispatch "lkSetDark" to stack kStack with pDark
   create group "toast"
   put __Kit("lkToastBox", "toast_bg", "toast") into tObj
   put __Kit("lkLabel", "toast_label", "42,11,390,29", empty, 13) into tObj
   set the rect of group "toast" of stack kStack to 100, 200, 320, 240
   set the rect of graphic "toast_bg" of stack kStack to 100, 200, 320, 240
   set the dontWrap of field "toast_label" of stack kStack to true
   set the textColor of field "toast_label" of stack kStack to "255,255,255"
   set the rect of field "toast_label" of stack kStack to __Kit("lkToastLine", 100, 200, 220)
end __Make

on TestTheWordsAreInTheMiddle
   local tField, tRows
   __Make false
   put the long id of field "toast_label" of stack kStack into tField
   -- (letters without a tail: from the top of a "d" to the line they are on)
   put "The text is dark" into field "toast_label" of stack kStack
   put rowsWithWords(tField, kPictures) into tRows
   TestDiagnostic "the words are from" && item 1 of tRows && "to" && item 2 of tRows & ", the middle of the pill is 220"
   TestAssert "the words are in the middle of the pill", abs((item 1 of tRows + item 2 of tRows) / 2 - 220) <= 1.5
   -- (and with them a "g" or a "p" is whole)
   put "gypq" into field "toast_label" of stack kStack
   TestAssert "there is room for a letter's tail", item 2 of rowsWithWords(tField, kPictures) < the bottom of tField
   TestAssert "the words end before the pill does", the right of tField <= 310
end TestTheWordsAreInTheMiddle

-- How far two colours are apart, as WCAG has it: 1 (the same) to 21
private function __Contrast pOne, pOther
   local tColor, tLight, tPart, i
   repeat for each item tColor in "pOne,pOther"
      put 0 into tLight[tColor]
      repeat with i = 1 to 3
         put item i of value(tColor) / 255 into tPart
         if tPart <= 0.03928 then
            put tPart / 12.92 into tPart
         else
            put ((tPart + 0.055) / 1.055) ^ 2.4 into tPart
         end if
         add tPart * item i of "0.2126,0.7152,0.0722" to tLight[tColor]
      end repeat
   end repeat
   return (max(tLight["pOne"], tLight["pOther"]) + 0.05) / (min(tLight["pOne"], tLight["pOther"]) + 0.05)
end __Contrast

-- The pill, or its edge, against the page, a card on it and a code panel;
-- and what is drawn on it: the words, and the three colours of its picture
on TestThePillStandsOut
   local tDark, tPill, tEdge, tOn, tGround, tFar, tColor, tLook
   repeat for each item tDark in "false,true"
      __Make tDark
      put "in light" into tLook
      if tDark then put "in dark" into tLook
      put the backgroundColor of graphic "toast_bg" of stack kStack into tPill
      put tPill into tEdge
      if the lineSize of graphic "toast_bg" of stack kStack > 0 then
         put the foregroundColor of graphic "toast_bg" of stack kStack into tEdge
      end if
      repeat for each item tOn in "bg,panel,code"
         put __Kit("lkColor", tOn) into tGround
         put max(__Contrast(tPill, tGround), __Contrast(tEdge, tGround)) into tFar
         TestDiagnostic tLook & "," && tPill && "with the edge" && tEdge && "on" && tOn && tGround & ":" && round(tFar, 2)
         TestAssert "the pill can be told from" && tOn && tLook, tFar >= 2.5
      end repeat
      TestAssert "white words can be read on it" && tLook, __Contrast(tPill, "255,255,255") >= 7
      repeat for each item tColor in "emerald,amber,rose"
         TestAssert "its picture can be seen in" && tColor && tLook, __Contrast(tPill, __Kit("lkColor", tColor)) >= 3
      end repeat
   end repeat
end TestThePillStandsOut

on TestTheLightPillIsAsItWas
   __Make false
   TestAssert "the sidebar's dark colour", the backgroundColor of graphic "toast_bg" of stack kStack is __Kit("lkColor", "side")
end TestTheLightPillIsAsItWas

-- The width of a button named "try" of the kit, and the room between its
-- ends and what is in it: "width,before,behind"
private function __Button pLabel, pIcon, pMinWidth, pMaxWidth
   local tLabel, tRight
   set the defaultStack to kStack
   if there is a group "try" of stack kStack then delete group "try" of stack kStack
   get __Kit("lkButton", "try", 14, 80, 30, pLabel, pIcon, "dark", "124,58,237", empty, "nothing", pMinWidth, empty, pMaxWidth)
   put the long id of field "try_label" of stack kStack into tLabel
   put the left of tLabel + the formattedWidth of tLabel into tRight
   return the width of group "try" of stack kStack & comma & \
         (the left of image "try_icon" of stack kStack - the left of group "try" of stack kStack) & comma & \
         (the right of group "try" of stack kStack - tRight)
end __Button

on TestAButtonOfHalfTheSideBar
   local tLabel, tFree, tHalf
   repeat for each item tLabel in "Runtimes,Extensions,Select All,Clear"
      put __Button(tLabel, "puzzle", 114) into tFree
      put __Button(tLabel, "puzzle", 114, 114) into tHalf
      TestDiagnostic tLabel & ":" && tFree && "and as half the side bar" && tHalf
      TestAssert "it is half the side bar wide:" && tLabel, item 1 of tHalf is 114
      TestAssert "its picture and its words have their room:" && tLabel, item 2 of tHalf >= 7 and item 3 of tHalf >= 7
      TestAssert "in its middle:" && tLabel, abs(item 2 of tHalf - item 3 of tHalf) <= 2
   end repeat
   -- (a longer word is whole, wider than its half)
   put __Button("Extensions and more", "puzzle", 114, 114) into tHalf
   TestAssert "no word is cut", item 2 of tHalf >= 7 and item 3 of tHalf >= 7
end TestAButtonOfHalfTheSideBar

on TestAButtonIsAsWideAsItWas
   local tWidth
   put __Button("Extensions", "puzzle", 0) into tWidth
   TestAssert "sixteen points at both ends", item 2 of tWidth is 16 and abs(item 3 of tWidth - 16) <= 1
   put __Button("Clear", "x", 200) into tWidth
   TestAssert "and at least as wide as it is told", item 1 of tWidth is 200
end TestAButtonIsAsWideAsItWas

-- The title bar of a window in the middle of the screen: 31 points above
-- the top that lkMiddleTop gives it, and all of it in the part of the
-- screen that is for windows
on TestAWindowsTitleBarIsNotBehindTheMenuBar
   local tMac, tMacWork, tHeight, tTop
   put "0,0,1024,768" into tMac
   put "0,24,1024,698" into tMacWork
   -- Share Stack, Release Notes and Community Stacks, Components, About
   repeat for each item tHeight in "666,640,600,500"
      put __Kit("lkMiddleTop", tHeight, 20, tMac, tMacWork) into tTop
      TestDiagnostic "a window" && tHeight && "high on a Mac's screen of 768:" && tTop
      TestAssert "its title bar is below the menu bar:" && tHeight, tTop - 31 >= item 2 of tMacWork
      TestAssert "and it is on the screen:" && tHeight, tTop + tHeight <= item 4 of tMac
   end repeat
   -- (the foot of Share Stack, its last 20 points, has nothing in it: the
   -- buttons above it are clear of the Dock)
   TestAssert "Share Stack's buttons are above the Dock", __Kit("lkMiddleTop", 666, 30, tMac, tMacWork) + 666 - 20 <= 704
   -- where there is room, a window is where it was: a little above the
   -- middle; and on a screen with nothing at its top the title bar is at
   -- its edge at the highest, as before
   TestAssert "in the middle of a larger screen", __Kit("lkMiddleTop", 640, 20, "0,0,1920,1080", "0,0,1920,1040") is 540 - 20 - 320
   TestAssert "and of a Mac's", __Kit("lkMiddleTop", 666, 30, "0,0,1440,900", "0,25,1440,830") is 450 - 30 - 333
   TestAssert "at the top of a low screen", __Kit("lkMiddleTop", 700, 20, "0,0,1024,768", "0,0,1024,728") is 31
   TestAssert "on the second screen of two", __Kit("lkMiddleTop", 700, 20, "0,-768,1024,0", "0,-744,1024,0") is -713
end TestAWindowsTitleBarIsNotBehindTheMenuBar
