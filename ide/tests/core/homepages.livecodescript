script "CoreHomePages"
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

-- OXT-Beyond: Home's own six pages (revWebHome), in its own window and in
-- OXT-Beyond Home, which has the sidebar with the five places.
--
-- In a window 1024 points wide, as large as a small screen allows, the
-- pages reached from the sidebar to the window's edge: the sidebar is
-- narrower there. The words beside a dot or an icon, and in an input, stood
-- some five points too high. A card's caption was cut in its second line.

constant kHome = "revWebHome"
constant kHub = "TestHomePagesHub"
constant kPictures = "TestHomePagesPictures"
constant kPages = "home,speak,move,draw,web,app"

-- A label of one line, and what it is beside or in
constant kOnLine = "heroTermTitle:graphic heroDot1,spkCodeTitle:graphic spkDot1,spkLiveLabel:graphic spkLive,spkStageTitle:graphic spkDot1,spkWhy:image spkWhyIcon,spkInput:graphic spkInputBg,spkTryLabel:group spkChip1,mvFps:group mvMode_bounce,webSay:graphic webSayBg,webQRText:graphic webQRTextBg,webTabText:image webTabIcon,apBadgeNum1:graphic apBadge1,apBadgeNum4:graphic apBadge4,startup_label:graphic startTrack"

local sLoaded, sWords

on TestSetup
   local tStack
   put the mainStacks into sLoaded
   put the long id of stack (item 1 to -3 of the filename of this me & "/_windowwords.livecodescript") into sWords
   insert the script of sWords into back
   create invisible stack kPictures
   get the number of cards of stack (revEnvironmentToolsetPath() & "/palettes/web home/revwebhome.livecodescript")
end TestSetup

on TestTeardown
   local tStack
   if sWords is not empty then remove the script of sWords from back
   if kHub is among the lines of the openStacks then
      dispatch "revHubDetach" to stack kHub
      close stack kHub
   end if
   if kHome is among the lines of the openStacks then close stack kHome
   repeat for each item tStack in kHub & comma & kHome & comma & kPictures
      if tStack is among the lines of the mainStacks and tStack is not among the lines of sLoaded then delete stack tStack
   end repeat
end TestTeardown

-- Every page of the window pStack, one after the other: a page is built
-- when it is first shown
private command __AllPages pStack
   local tPage
   repeat for each item tPage in kPages
      dispatch "revHubNavigate" to stack pStack with "home", tPage
   end repeat
end __AllPages

-- OXT-Beyond Home's window with this place in it, pWide by pHigh, without
-- the other places
private command __Hub pWide, pHigh
   lock messages
   create invisible stack kHub
   set the cHubPlaces of stack kHub to "home|Home|house" & return & "academy|Academy|graduation-cap" & return & "howto|How-to|lightbulb" & return & \
         "guides|Guides|book-open-text" & return & "examples|Examples|layers"
   set the behavior of stack kHub to the long id of stack kHome
   set the rect of stack kHub to 0, 0, pWide, pHigh
   open stack kHub
   unlock messages
   dispatch "revHubAttach" to stack kHub with "home", "home"
   dispatch "revHubStart" to stack kHub with "home", "home"
end __Hub

private command __Resize pWide, pHigh
   lock messages
   set the rect of stack kHub to 0, 0, pWide, pHigh
   unlock messages
   dispatch "resizeStack" to stack kHub with pWide, pHigh
end __Resize

on TestTheWordsAreOnTheirLine
   local tLine, tField, tBeside, tText, tRows, tOff
   modeless stack kHome
   __AllPages kHome
   repeat for each item tLine in kOnLine
      set the itemDelimiter to ":"
      put the long id of field (item 1 of tLine) of stack kHome into tField
      put item 2 of tLine into tBeside
      do "put the long id of" && word 1 of tBeside && quote & word 2 of tBeside & quote && "of stack kHome into tBeside"
      put the text of tField into tText
      -- (letters without a tail: from the top of a "d" to the line they are on)
      set the text of tField to "dark"
      set the itemDelimiter to comma
      put rowsWithWords(tField, kPictures) into tRows
      set the text of tField to tText
      put (item 1 of tRows + item 2 of tRows) / 2 - (the top of tBeside + the bottom of tBeside) / 2 into tOff
      set the itemDelimiter to ":"
      TestDiagnostic item 1 of tLine & ": the middle of the words is" && tOff && "from that of" && item 2 of tLine
      TestAssert "the words are on their line:" && item 1 of tLine, abs(tOff) <= 2
      set the itemDelimiter to comma
   end repeat
   -- (an input is not higher than its box)
   repeat for each item tLine in "spkInput,webSay,webQRText"
      TestAssert "it ends in its box:" && tLine, the bottom of field tLine of stack kHome < the bottom of graphic (tLine & "Bg") of stack kHome
   end repeat
end TestTheWordsAreOnTheirLine

on TestNothingIsCutOnTheCards
   local i, tField
   modeless stack kHome
   __AllPages kHome
   repeat with i = 1 to 6
      put the long id of field ("webCard" & i & "_tag") of stack kHome into tField
      -- (the code font: this engine does not have the IDE's own, and this
      -- one is as wide)
      set the textFont of tField to "DejaVu Sans Mono"
      TestDiagnostic the text of tField & ":" && the formattedWidth of tField && "wide," && the number of lines of the formattedText of tField && "line(s)"
      TestAssert "the caption has one line:" && the text of tField, the number of lines of the formattedText of tField is 1
      put the long id of field ("webCard" & i & "_text") of stack kHome into tField
      TestAssert "the words below it are whole:" && i, the number of lines of the formattedText of tField * the effective textHeight of tField <= the height of tField
   end repeat
   put the long id of field "webSay" of stack kHome into tField
   TestAssert "what is said at first is whole", the formattedWidth of tField <= the width of tField
end TestNothingIsCutOnTheCards

-- What the window shows right of its sidebar, from its left to its right:
-- the page's own controls, without what a group cuts off. (A tile and a
-- button that lifts has more room in its group than is drawn: its box.)
private function __Extent pPage
   local tGroup, tLeft, tRight, i, tControl
   put the long id of group ("pg_" & pPage) of stack kHub into tGroup
   put 99999 into tLeft
   put 0 into tRight
   repeat with i = 1 to the number of controls of tGroup
      put the long id of control i of tGroup into tControl
      if not the visible of tControl or word 1 of the owner of tControl is "group" and the long id of the owner of tControl is not tGroup then next repeat
      if word 1 of tControl is "field" then next repeat
      if there is a graphic (the short name of tControl & "_bg") of stack kHub then
         put the long id of graphic (the short name of tControl & "_bg") of stack kHub into tControl
      end if
      put min(tLeft, the left of tControl) into tLeft
      put max(tRight, the right of tControl) into tRight
   end repeat
   return tLeft & comma & tRight
end __Extent

on TestThePagesHaveMargins
   local tWide, tPage, tExtent, tSide
   __Hub 1024, 640
   __AllPages kHub
   repeat for each item tWide in "1024,1047,1048,1280,1024,1400"
      __Resize tWide, 640
      put the right of graphic "sideBg" of stack kHub into tSide
      repeat for each item tPage in kPages
         put __Extent(tPage) into tExtent
         TestDiagnostic tWide & "," && tPage & ": the sidebar ends at" && tSide & ", the page is from" && item 1 of tExtent && "to" && item 2 of tExtent
         TestAssert "room beside the sidebar:" && tWide && tPage, item 1 of tExtent - tSide >= 12
         TestAssert "and before the window's edge:" && tWide && tPage, tWide - item 2 of tExtent >= 12
         TestAssert "the same on both sides:" && tWide && tPage, abs((item 1 of tExtent - tSide) - (tWide - item 2 of tExtent)) <= 1
      end repeat
   end repeat
end TestThePagesHaveMargins

on TestTheSidebarInBothWidths
   local tSize, tSide, tWanted, tCount, i, tControl, tFoot
   __Hub 1280, 800
   dispatch "revHubNavigate" to stack kHub with "home", "move"
   put the number of controls of card 1 of stack kHub into tCount
   put 800 - the bottom of group "back" of stack kHub into tFoot
   TestAssert "as wide as in the other places", the right of graphic "sideBg" of stack kHub is 248
   repeat for each item tSize in "1024 640,1300 700,1024 768,1030 640"
      __Resize word 1 of tSize, word 2 of tSize
      put the right of graphic "sideBg" of stack kHub into tSide
      TestDiagnostic tSize & ": the sidebar is" && tSide && "wide"
      put 248 into tWanted
      if word 1 of tSize < 1048 then put 224 into tWanted
      TestAssert "narrower in a narrow window:" && tSize, tSide is tWanted
      TestAssert "as high as the window:" && tSize, the height of graphic "sideBg" of stack kHub is word 2 of tSize
      TestAssert "nothing is there twice, or gone:" && tSize, the number of controls of card 1 of stack kHub is tCount
      repeat with i = 1 to the number of controls of card 1 of stack kHub
         put the long id of control i of card 1 of stack kHub into tControl
         if the left of tControl >= tSide or the short name of tControl is among the items of "sideBg,sideTitle,sideSub,navCount,navKeys" then next repeat
         if word 1 of the owner of tControl is "group" or the short name of tControl begins with "pg_" or the short name of tControl is "hdr" then next repeat
         if the right of tControl > tSide - 10 then TestDiagnostic "too wide:" && the short name of tControl && the rect of tControl
         TestAssert "it ends in the sidebar:" && tSize && the short name of tControl, the right of tControl <= tSide - 10
      end repeat
      TestAssert "Back and Next are apart:" && tSize, the left of group "next" of stack kHub - the right of group "back" of stack kHub >= 6
      TestAssert "and as far from the window's foot:" && tSize, word 2 of tSize - the bottom of group "back" of stack kHub is tFoot
      TestAssert "the page in front is still the third:" && tSize, field "navCount" of stack kHub is "Page 3 of 6"
      TestAssert "and its line is lit:" && tSize, the textColor of field "nav_move_label" of stack kHub is "255,255,255"
      TestAssert "the highlight is on Home:" && tSize, the top of graphic "navHi" of stack kHub is the top of group "hub_home" of stack kHub
   end repeat
end TestTheSidebarInBothWidths
