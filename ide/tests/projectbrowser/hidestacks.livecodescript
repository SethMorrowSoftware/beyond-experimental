script "ProjectBrowserHideStacks"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- OXT-Beyond: two choices of the Project Browser's Preferences menu that
-- LittleNemo asked for (openxtalk.org p=27532), both off until chosen.
-- "Hide stacks" leaves the stacks picked under it out of the list (the
-- preference pb_hiddenStacks, one name a line); "Open when OXT-Beyond
-- starts" (pb_openAtStartup) opens it once the IDE has started
-- (home.livecodescript, revInternal__OpenProjectBrowserAtStart). With
-- neither chosen the Project Browser lists and opens as before.

local sHidden, sOpen, sShowPref

on TestSetup
   put revIDEGetPreference("pb_hiddenStacks") into sHidden
   put revIDEGetPreference("pb_openAtStartup") into sOpen
   put revIDEGetPreference("cShowRevolutionStacks") into sShowPref
   revIDESetPreference "cShowRevolutionStacks", false
   revIDESetPreference "pb_hiddenStacks", empty
   revIDESetPreference "pb_openAtStartup", empty
   create stack "OXT PB Hide One"
   create stack "OXT PB Hide Two"
end TestSetup

on TestTeardown
   local tStack
   put revIDEPaletteToStackName("project browser") into tStack
   if tStack is not empty and there is a stack tStack then close stack tStack
   revIDESetPreference "pb_hiddenStacks", sHidden
   revIDESetPreference "pb_openAtStartup", sOpen
   revIDESetPreference "cShowRevolutionStacks", sShowPref
   repeat for each item tName in "OXT PB Hide One,OXT PB Hide Two"
      if there is a stack tName then delete stack tName
   end repeat
end TestTeardown

private function ListedStacks
   local tData, tNames
   put revIDEStacksForDataView(1) into tData
   repeat for each element tElement in tData
      if tElement["type"] is "stack" then put tElement["name"] & return after tNames
   end repeat
   return tNames
end ListedStacks

private function ProjectBrowser
   local tStack
   put revIDEPaletteToStackName("project browser") into tStack
   revIDEOpenPalette "project browser"
   wait 500 milliseconds with messages
   return tStack
end ProjectBrowser

on TestNothingHiddenUntilChosen
   local tListed
   put ListedStacks() into tListed
   TestAssert "no choice: the first stack is listed", "OXT PB Hide One" is among the lines of tListed
   TestAssert "no choice: the second stack is listed", "OXT PB Hide Two" is among the lines of tListed
end TestNothingHiddenUntilChosen

on TestHiddenStackIsLeftOut
   local tListed
   revIDESetPreference "pb_hiddenStacks", "OXT PB Hide One"
   put ListedStacks() into tListed
   TestAssert "a hidden stack is not listed", "OXT PB Hide One" is not among the lines of tListed
   TestAssert "the other stack still is", "OXT PB Hide Two" is among the lines of tListed
   TestAssert "the hidden stack is still in memory", there is a stack "OXT PB Hide One"
end TestHiddenStackIsLeftOut

on TestHideStacksMenuToggles
   local tStack, tChoices
   put ProjectBrowser() into tStack
   TestAssert "the Project Browser is open", tStack is not empty and there is a stack tStack
   dispatch function "pbHideStacksChoices" to stack tStack
   put the result into tChoices
   TestAssert "Hide stacks offers the first stack", "OXT PB Hide One" is among the items of tChoices
   TestAssert "Hide stacks offers the second stack", "OXT PB Hide Two" is among the items of tChoices
   dispatch "preferenceChanged" to stack tStack with "pb_hiddenStacks", "OXT PB Hide Two"
   TestAssert "picked: the stack is hidden", revIDEGetPreference("pb_hiddenStacks") is "OXT PB Hide Two"
   TestAssert "picked: it is not listed", "OXT PB Hide Two" is not among the lines of ListedStacks()
   dispatch function "pbHideStacksChoices" to stack tStack
   TestAssert "a hidden stack stays among the choices, to be shown again", \
         "OXT PB Hide Two" is among the items of the result
   dispatch "preferenceChanged" to stack tStack with "pb_hiddenStacks", "OXT PB Hide Two"
   TestAssert "picked again: shown again", revIDEGetPreference("pb_hiddenStacks") is empty
   TestAssert "picked again: listed again", "OXT PB Hide Two" is among the lines of ListedStacks()
end TestHideStacksMenuToggles

on TestToggledLine
   local tStack
   put ProjectBrowser() into tStack
   dispatch function "pbToggledLine" to stack tStack with empty, "A"
   TestAssert "added to an empty list", the result is "A"
   dispatch function "pbToggledLine" to stack tStack with "A" & return & "B", "C"
   TestAssert "added at the end", the result is "A" & return & "B" & return & "C"
   dispatch function "pbToggledLine" to stack tStack with "A" & return & "B" & return & "C", "B"
   TestAssert "taken out", the result is "A" & return & "C"
   dispatch function "pbToggledLine" to stack tStack with "A", empty
   TestAssert "an empty name changes nothing", the result is "A"
end TestToggledLine

on TestShowInProjectBrowserShowsAHiddenStack
   local tStack
   put ProjectBrowser() into tStack
   revIDESetPreference "pb_hiddenStacks", "OXT PB Hide One" & return & "OXT PB Hide Two"
   dispatch "ideShowInProjectBrowser" to stack tStack with the long id of card 1 of stack "OXT PB Hide One"
   TestAssert "the object's stack is shown again", revIDEGetPreference("pb_hiddenStacks") is "OXT PB Hide Two"
   TestAssert "and listed", "OXT PB Hide One" is among the lines of ListedStacks()
end TestShowInProjectBrowserShowsAHiddenStack

on TestOpenAtStartOnlyWhenChosen
   local tStack
   put revIDEPaletteToStackName("project browser") into tStack
   if there is not a stack "home" then
      TestSkip "open at the start", "no home stack"
      exit TestOpenAtStartOnlyWhenChosen
   end if
   if tStack is not empty and there is a stack tStack then close stack tStack
   revIDESetPreference "pb_openAtStartup", empty
   send "revInternal__OpenProjectBrowserAtStart" to stack "home"
   wait 300 milliseconds with messages
   TestAssert "not chosen: the Project Browser stays closed, as before", \
         revIDEPaletteIsVisible("project browser") is not true
   revIDESetPreference "pb_openAtStartup", true
   send "revInternal__OpenProjectBrowserAtStart" to stack "home"
   wait 500 milliseconds with messages
   TestAssert "chosen: the Project Browser opens", revIDEPaletteIsVisible("project browser") is true
end TestOpenAtStartOnlyWhenChosen
