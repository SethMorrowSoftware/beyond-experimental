script "ScriptEditorPaneRows"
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

-- OXT-Beyond: the rows of the Script Editor's panes, Errors and
-- Breakpoints, can be read in the light and the dark appearance, whether
-- they are chosen or not. In the dark one a breakpoint's row stayed white,
-- on Linux with white words on it, and in the light one the row that was
-- chosen had white words on a light grey.
--
-- Each test takes a copy of the row that the editor copies for its lists,
-- in a stack with the editor's behavior. For the dark appearance
-- _darkdesktop.livecodescript is in the back: the engine that runs these
-- tests (-ui) has no theme.

constant kStack = "TestScriptEditorPaneRows"
constant kDarkPane = "45,50,52"
constant kLightPane = "232,232,231"

local sDark

on TestSetup
   local tMain
   put revScriptEditorMain() into tMain
   lock messages
   create stack kStack
   set the behavior of stack kStack to the long id of stack "revseutilities"
   unlock messages
   set the defaultStack to kStack
   copy group "Error Template" of card "Templates" of stack "revSETemplate" to card 1 of stack kStack
   set the behavior of group "Error Template" of card 1 of stack kStack to \
         the long id of stack revIDEScriptEditorBehavior("error template")
   copy group "Breakpoint Template" of card "Templates" of stack "revSETemplate" to card 1 of stack kStack
   create button "Object"
end TestSetup

on TestTeardown
   __Dark false
   if there is a stack kStack then
      revIDESetUnedited kStack
      delete stack kStack
   end if
end TestTeardown

private command __Dark pDark
   local tFile
   if sDark is not empty then remove the script of sDark from back
   put empty into sDark
   if pDark then
      set the itemDelimiter to slash
      put item 1 to -3 of the filename of this me & "/_darkdesktop.livecodescript" into tFile
      put the long id of stack tFile into sDark
      insert the script of sDark into back
   end if
   if there is a stack kStack then
      set the defaultStack to kStack
      dispatch "sePrefInit" to stack kStack
   end if
end __Dark

-- How well the colour pOne is read on pOther, 1 to 21 (WCAG 2)
private function __Contrast pOne, pOther
   local tLight, tDark
   put max(__Luminance(pOne), __Luminance(pOther)) into tLight
   put min(__Luminance(pOne), __Luminance(pOther)) into tDark
   return (tLight + 0.05) / (tDark + 0.05)
end __Contrast

private function __Luminance pColour
   local tSum, tValue, i
   put 0 into tSum
   repeat with i = 1 to 3
      put item i of pColour / 255 into tValue
      if tValue <= 0.03928 then
         put tValue / 12.92 into tValue
      else
         put ((tValue + 0.055) / 1.055) ^ 2.4 into tValue
      end if
      add tValue * item i of "0.2126,0.7152,0.0722" to tSum
   end repeat
   return tSum
end __Luminance

private function __ErrorRow
   return the long id of group "Error Template" of card 1 of stack kStack
end __ErrorRow

private function __BreakpointRow
   return the long id of group "Breakpoint Template" of card 1 of stack kStack
end __BreakpointRow

private function __Error
   return the long id of button "Object" of card 1 of stack kStack & tab & "compilation" & tab & 3 & tab & 5 & \
         tab & "Handler: bad command" & tab & "putt"
end __Error

private function __Breakpoint
   return urlEncode("breakpoint" & return & "active" & return & \
         the long id of button "Object" of card 1 of stack kStack & return & 2 & return & "mouseUp")
end __Breakpoint

-- The words of the field pField can be read on what is behind them: its own
-- colour, or the pane's where it has none
private command __CheckRead pField, pPane, pName
   local tText, tBehind, tContrast
   put the textColor of pField into tText
   put pPane into tBehind
   if the opaque of pField and the backgroundColor of pField is not empty then
      put the backgroundColor of pField into tBehind
   end if
   if tText is empty or the number of items of tBehind is not 3 then
      -- (macOS: the words are the appearance's own)
      TestSkip pName, "the system's colour"
      exit __CheckRead
   end if
   put __Contrast(tText, tBehind) into tContrast
   TestDiagnostic pName & ":" && tText && "on" && tBehind & "," && round(tContrast, 1)
   TestAssert pName, tContrast >= 4.5
end __CheckRead

private command __CheckRows pAppearance, pPane
   local tRow, tField
   put __ErrorRow() into tRow
   put the long id of field 1 of tRow into tField
   dispatch "itemInit" to tRow with __Error()
   dispatch "itemUnhilite" to tRow
   __CheckRead tField, pPane, pAppearance & ": an error can be read"
   dispatch "itemHilite" to tRow
   __CheckRead tField, pPane, pAppearance & ": and the chosen one"
   dispatch "itemUnhilite" to tRow
   __CheckRead tField, pPane, pAppearance & ": and when it is no longer chosen"

   put __BreakpointRow() into tRow
   put the long id of field "Details" of tRow into tField
   dispatch "itemInit" to tRow with __Breakpoint()
   TestAssert pAppearance & ": a breakpoint's row has its words", text of tField contains "line 2"
   __CheckRead tField, pPane, pAppearance & ": a breakpoint can be read"
   dispatch "itemHilite" to tRow
   __CheckRead tField, pPane, pAppearance & ": and the chosen one"
   dispatch "itemUnhilite" to tRow
   __CheckRead tField, pPane, pAppearance & ": and when it is no longer chosen"
end __CheckRows

on TestRowsInLight
   __Dark false
   __CheckRows "light", kLightPane
end TestRowsInLight

on TestRowsInDark
   __Dark true
   __CheckRows "dark", kDarkPane
end TestRowsInDark

-- In the dark appearance a row is the pane's own colour, not a white strip
on TestNoWhiteStripInDark
   local tField
   __Dark true
   dispatch "itemInit" to __BreakpointRow() with __Breakpoint()
   put the long id of field "Details" of __BreakpointRow() into tField
   TestAssert "dark: nothing is behind a breakpoint's words", not the opaque of tField
   TestAssert "dark: nor behind its row", the backgroundColor of __BreakpointRow() is empty
   dispatch "itemHilite" to __BreakpointRow()
   TestAssert "dark: the chosen one's colour is seen", the opaque of tField
end TestNoWhiteStripInDark

-- "No errors occurred" is said on the pane, not on a white strip, and an
-- error that comes after it has its own again
on TestNoErrorsHasNoStrip
   local tField
   __Dark false
   put the long id of field 1 of __ErrorRow() into tField
   dispatch "itemInit" to __ErrorRow() with tab & "noerror"
   TestAssert "it says that there are none", text of tField is "No errors occurred"
   TestAssert "with nothing behind it", not the opaque of tField
   dispatch "itemUnhilite" to __ErrorRow()
   TestAssert "nor after a click elsewhere", not the opaque of tField
   dispatch "itemInit" to __ErrorRow() with __Error()
   TestAssert "an error's row has a colour of its own", the opaque of tField
end TestNoErrorsHasNoStrip
