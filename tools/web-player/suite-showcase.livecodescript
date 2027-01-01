script "SuiteShowcaseBuilder"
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

-- Builds stacks/xTalk Suite Showcase.oxtstack: every extension of the
-- xTalk Suite that has a web build, each with a demo to play with and the
-- lines of xTalk behind it, in one stack laid out for a phone, a tablet
-- and a desktop with the Mobile Web library
-- (extensions/script-libraries/mobileweb). The stack is never edited by
-- hand: change this script and suite-showcase-stack.livecodescript, and
-- build it again, with any OXT-Beyond engine (the IDE's, or the
-- development engine of a build):
--
--    <engine> -ui tools/web-player/suite-showcase.livecodescript
--
-- OXT_SUITE_SHOWCASE names another file to write. It prints "BUILT <file>"
-- or "FAILED <why>". The engine that builds it needs none of the
-- extensions: nothing of the stack's script runs here but its look
-- (ssTheme) and its layout (ssAfterLayout).
--
-- What goes in: one card. The list of the extensions (group "List", a
-- row each: "Row <demo>"), the sidebar behind it on a tablet and a
-- desktop (group "Nav"), the bar at the top (group "Top Bar") and the
-- demo's pane (group "Demo": the words about it, an input, the stage, four
-- buttons, what it says and its code). The list, the sidebar, the bar and
-- the pane are placed by rules (their mwLayout custom properties, set
-- here); what is in the pane is placed by the stack's script
-- (ssLayoutPane), and what is on the stage is made by each demo as it
-- opens. The stack is saved laid out for a desktop.

constant kWidth = 1180
constant kHeight = 760
-- (as the stack's script has them)
constant kDemos = "box2d,box3d,render3d,audio,midi,gamepad,datachannel,sodium,coin,barcode,webp,xlsx,spell"

on startup
   local tFile, tError
   put $OXT_SUITE_SHOWCASE into tFile
   if tFile is empty then
      put the effective filename of me into tFile
      set the itemDelimiter to slash
      put "stacks/xTalk Suite Showcase.oxtstack" into the last item of tFile
      set the itemDelimiter to comma
   end if
   try
      buildStack tFile
   catch tError
      write "FAILED" && tError & return to stdout
      quit 1
   end try
   write "BUILT" && tFile & return to stdout
   quit 0
end startup

private command buildStack pFile
   local tName, tLibrary
   put "xTalk Suite Showcase" into tName
   if there is a stack tName then
      delete stack tName
   end if
   -- the library, to lay the stack out once before it is saved
   put the effective filename of me into tLibrary
   set the itemDelimiter to slash
   put "../../extensions/script-libraries/mobileweb/mobileweb.livecodescript" into the last item of tLibrary
   set the itemDelimiter to comma
   start using stack tLibrary

   create invisible stack tName
   set the defaultStack to tName
   set the rect of stack tName to 100, 60, 100 + kWidth, 60 + kHeight
   set the minWidth of stack tName to 320
   set the minHeight of stack tName to 420
   set the resizable of stack tName to true
   set the textFont of stack tName to empty
   set the textSize of stack tName to 15
   set the name of card 1 of stack tName to "Main"
   set the script of stack tName to stackScript()
   if the result is not empty then
      throw "the stack's script does not compile:" && the result
   end if
   -- the handlers a page may call (the checks, and a page that embeds it)
   set the cJavascriptHandlers of stack tName to "ssState" & return & "ssCheckOpen" & return & \
         "ssCheckAct" & return & "ssCheckType" & return & "ssToggleTheme" & return & "ssBack" & return & "ssToggleCode"

   buildNav
   buildList
   buildTopBar
   buildDemo

   -- laid out for its size now, in the dark look, with no demo open
   send "ssTheme" && quote & "dark" & quote to stack tName
   mwApplyLayout tName
   if the result is not empty then
      throw "the rules:" && the result
   end if
   send "ssAfterLayout" to stack tName

   -- (made invisible while it is built; it opens visible)
   set the visible of stack tName to true
   save stack tName as pFile
   if the result is not empty then
      throw "cannot save" && pFile & ":" && the result
   end if
   stop using stack tLibrary
end buildStack

-- A control's rules: pRules is lines of "<key>=<rule>"
private command setRules pObject, pRules
   local tLine, tKey
   set the itemDelimiter to "="
   repeat for each line tLine in pRules
      put item 1 of tLine into tKey
      set the mwLayout[tKey] of pObject to item 2 of tLine
   end repeat
   set the itemDelimiter to comma
end setRules

private function allRule pRule
   return "all=" & pRule
end allRule

private function threeRules pPhone, pTablet, pDesktop
   return "phone=" & pPhone & return & "tablet=" & pTablet & return & "desktop=" & pDesktop
end threeRules

-- A filled shape, its colour by its role (ssTheme)
private command setShape pObject, pStyle, pRole, pRadius
   set the style of pObject to pStyle
   set the opaque of pObject to true
   set the lineSize of pObject to 0
   set the showBorder of pObject to false
   if pRadius is a number then
      set the roundRadius of pObject to pRadius
   end if
   set the uRole of pObject to pRole
end setShape

-- A field that is a label: locked, no frame, no focus
private command setLabel pField, pText, pSize, pRole, pStyle
   set the lockText of pField to true
   set the traversalOn of pField to false
   set the opaque of pField to false
   set the showBorder of pField to false
   set the threeD of pField to false
   set the dontWrap of pField to false
   set the vScrollbar of pField to false
   set the textSize of pField to pSize
   set the textStyle of pField to pStyle
   set the text of pField to pText
   set the uRole of pField to pRole
end setLabel

-- A flat button with rounded corners: pFill the role of its colour
-- (empty for none), pRole its words'
private command setButton pButton, pLabel, pFill, pRole
   set the showBorder of pButton to false
   set the threeD of pButton to false
   set the showFocusBorder of pButton to false
   set the traversalOn of pButton to false
   set the autoHilite of pButton to false
   if pFill is empty then
      set the style of pButton to "transparent"
      set the opaque of pButton to false
   else
      set the style of pButton to "roundrect"
      set the opaque of pButton to true
      set the borderWidth of pButton to 0
      set the uFill of pButton to pFill
   end if
   set the textStyle of pButton to "bold"
   set the label of pButton to pLabel
   set the uRole of pButton to pRole
end setButton

-- A group with no frame, that keeps the rect it is given
private command setPlain pGroup
   set the lockLoc of pGroup to true
   set the showBorder of pGroup to false
   set the margins of pGroup to 0
end setPlain

-- The sidebar behind the list, on a tablet and a desktop: its back, its
-- edge and the app's name
private command buildNav
   local tGroup
   create group "Nav"
   put the long id of group "Nav" into tGroup
   setPlain tGroup
   setRules tGroup, threeRules("left 0, right 0, top 0, bottom 0, bleed", \
         "left 0, top 0, bottom 0, width 236, bleed", \
         "left 0, top 0, bottom 0, width 292, bleed")
   create graphic "Nav Back" in tGroup
   setShape the long id of graphic "Nav Back" of tGroup, "rectangle", "surface"
   setRules the long id of graphic "Nav Back" of tGroup, allRule("within, left 0, top 0, right 0, bottom 0, bleed")
   create graphic "Nav Line" in tGroup
   setShape the long id of graphic "Nav Line" of tGroup, "rectangle", "line"
   setRules the long id of graphic "Nav Line" of tGroup, allRule("within, right 0, top 0, bottom 0, width 1, bleed")
   create field "Brand" in tGroup
   setLabel the long id of field "Brand" of tGroup, "xTalk Suite", 22, "text", "bold"
   set the dontWrap of field "Brand" of tGroup to true
   setRules the long id of field "Brand" of tGroup, threeRules("hidden", \
         "within, left 16, right 8, top 14, height 32", "within, left 22, right 12, top 16, height 34")
   create field "Brand Sub" in tGroup
   setLabel the long id of field "Brand Sub" of tGroup, "Running in your browser", 12, "quiet", "plain"
   set the dontWrap of field "Brand Sub" of tGroup to true
   setRules the long id of field "Brand Sub" of tGroup, threeRules("hidden", \
         "within, left 16, right 8, top 44, height 22", "within, left 22, right 12, top 48, height 22")
end buildNav

-- The list: a row for each extension, with its two letters on its
-- colour, its name and what it is. The whole screen on a phone, in the
-- sidebar on a tablet and a desktop
private command buildList
   local tList, tDemo, tRow, tInfo
   create group "List"
   put the long id of group "List" into tList
   setPlain tList
   setRules tList, threeRules("left 0, right 0, top 60, bottom 0, flow 1, gap 8", \
         "left 0, width 235, top 76, bottom 0, flow 1, gap 4", \
         "left 0, width 291, top 82, bottom 0, flow 1, gap 4")
   repeat for each item tDemo in kDemos
      put the long id of group "List" into tList
      create group ("Row" && tDemo) in tList
      put the long id of group ("Row" && tDemo) of tList into tRow
      setPlain tRow
      set the rect of tRow to 0, 0, 280, 50
      setRules tRow, threeRules("height 72", "height 46", "height 48")
      set the script of tRow to rowScript()
      put demoInfo(tDemo) into tInfo
      set the itemDelimiter to "|"
      create graphic "Row Back" in tRow
      setShape the long id of graphic "Row Back" of tRow, "roundrect", "surface", 14
      setRules the long id of graphic "Row Back" of tRow, allRule("within, left 0, top 0, right 0, bottom 0")
      create graphic "Chip" in tRow
      setShape the long id of graphic "Chip" of tRow, "roundrect", empty, 12
      set the backgroundColor of graphic "Chip" of tRow to item 3 of tInfo
      setRules the long id of graphic "Chip" of tRow, threeRules("within, left 12, top 12, width 48, height 48", \
            "within, left 8, top 7, width 32, height 32", "within, left 10, top 7, width 34, height 34")
      create field "Chip Text" in tRow
      setLabel the long id of field "Chip Text" of tRow, item 4 of tInfo, 15, empty, "bold"
      set the textColor of field "Chip Text" of tRow to "#FFFFFF"
      set the textAlign of field "Chip Text" of tRow to "center"
      set the dontWrap of field "Chip Text" of tRow to true
      set the margins of field "Chip Text" of tRow to 0
      setRules the long id of field "Chip Text" of tRow, threeRules("within, left 12, top 25, width 48, height 24", \
            "within, left 8, top 14, width 32, height 20", "within, left 10, top 15, width 34, height 20") 
      create field "Name" in tRow
      setLabel the long id of field "Name" of tRow, item 1 of tInfo, 16, "text", "bold"
      set the dontWrap of field "Name" of tRow to true
      setRules the long id of field "Name" of tRow, threeRules("within, left 72, right 8, top 10, height 26", \
            "within, left 48, right 4, top 10, height 26", "within, left 54, right 6, top 4, height 24")
      create field "What" in tRow
      setLabel the long id of field "What" of tRow, item 2 of tInfo, 13, "quiet", "plain"
      set the dontWrap of field "What" of tRow to true
      setRules the long id of field "What" of tRow, threeRules("within, left 72, right 8, top 36, height 24", \
            "hidden", "within, left 54, right 6, top 25, height 20")
      set the itemDelimiter to comma
   end repeat
end buildList

private function rowScript
   return "on mouseDown" & return & "   ssRowDown the long id of me" & return & "end mouseDown" & return & \
         "on mouseUp" & return & "   ssRowUp the long id of me" & return & "end mouseUp" & return & \
         "on mouseEnter" & return & "   ssRowHover the long id of me, true" & return & "end mouseEnter" & return & \
         "on mouseLeave" & return & "   ssRowHover the long id of me, false" & return & "end mouseLeave"
end rowScript

-- The bar at the top: Back (a phone, with a demo open), the demo's name
-- and its library's version, Code (a phone and a tablet) and the look
private command buildTopBar
   local tGroup
   create group "Top Bar"
   put the long id of group "Top Bar" into tGroup
   setPlain tGroup
   setRules tGroup, threeRules("left 0, right 0, top 0, height 60, bleed", \
         "left 236, right 0, top 0, height 60, bleed", \
         "left 292, right 0, top 0, height 64, bleed")
   create graphic "Top Back" in tGroup
   setShape the long id of graphic "Top Back" of tGroup, "rectangle", "page"
   setRules the long id of graphic "Top Back" of tGroup, allRule("within, left 0, top 0, right 0, bottom 0, bleed")
   create graphic "Top Line" in tGroup
   setShape the long id of graphic "Top Line" of tGroup, "rectangle", "line"
   setRules the long id of graphic "Top Line" of tGroup, allRule("within, left 0, right 0, bottom 0, height 1, bleed")
   create button "Back" in tGroup
   setButton the long id of button "Back" of tGroup, "Back", "accentSoft", "accent"
   set the textSize of button "Back" of tGroup to 13
   set the script of button "Back" of tGroup to "on mouseUp" & return & "   ssBack" & return & "end mouseUp"
   setRules the long id of button "Back" of tGroup, allRule("within, left 10, top 12, width 60, height 36")
   create field "Title" in tGroup
   setLabel the long id of field "Title" of tGroup, "xTalk Suite", 20, "text", "bold"
   set the dontWrap of field "Title" of tGroup to true
   set the margins of field "Title" of tGroup to "4,2,4,0"
   setRules the long id of field "Title" of tGroup, threeRules("within, left 12, right 132, top 6, height 28", \
         "within, left 16, right 140, top 6, height 28", "within, left 20, right 90, top 8, height 30")
   create field "Sub" in tGroup
   setLabel the long id of field "Sub" of tGroup, empty, 12, "quiet", "plain"
   set the dontWrap of field "Sub" of tGroup to true
   set the margins of field "Sub" of tGroup to "4,2,4,0"
   setRules the long id of field "Sub" of tGroup, threeRules("within, left 12, right 132, top 33, height 20", \
         "within, left 16, right 140, top 33, height 20", "within, left 20, right 90, top 37, height 20")
   create button "Code Button" in tGroup
   setButton the long id of button "Code Button" of tGroup, "Code", "accentSoft", "accent"
   set the textSize of button "Code Button" of tGroup to 13
   set the script of button "Code Button" of tGroup to "on mouseUp" & return & "   ssToggleCode" & return & "end mouseUp"
   setRules the long id of button "Code Button" of tGroup, allRule("within, right 72, top 12, width 58, height 36")
   create button "Theme" in tGroup
   setButton the long id of button "Theme" of tGroup, "Light", "surface", "text"
   set the textSize of button "Theme" of tGroup to 13
   set the script of button "Theme" of tGroup to "on mouseUp" & return & "   ssToggleTheme" & return & "end mouseUp"
   setRules the long id of button "Theme" of tGroup, threeRules("within, right 10, top 12, width 56, height 36", \
         "within, right 12, top 12, width 56, height 36", "within, right 18, top 14, width 62, height 36")
end buildTopBar

-- The demo's pane. Its own place is a rule; what is in it is placed by
-- the stack's script (ssLayoutPane), since it changes with the demo
private command buildDemo
   local tGroup, tBox, tStage, i
   create group "Demo"
   put the long id of group "Demo" into tGroup
   setPlain tGroup
   setRules tGroup, threeRules("left 0, right 0, top 60, bottom 0", \
         "left 236, right 0, top 60, bottom 0", "left 292, right 0, top 64, bottom 0")
   create field "Blurb" in tGroup
   setLabel the long id of field "Blurb" of tGroup, empty, 15, "quiet", "plain"

   -- the input: a rounded box, the hint in it while it is empty, and the
   -- field over them
   create group "Input Box" in tGroup
   put the long id of group "Input Box" of tGroup into tBox
   setPlain tBox
   create graphic "Input Back" in tBox
   setShape the long id of graphic "Input Back" of tBox, "roundrect", "surface", 12
   set the lineSize of graphic "Input Back" of tBox to 1
   set the uEdge of graphic "Input Back" of tBox to "line"
   create field "Input Hint" in tBox
   setLabel the long id of field "Input Hint" of tBox, empty, 15, "quiet", "plain"
   set the dontWrap of field "Input Hint" of tBox to true
   set the margins of field "Input Hint" of tBox to "8,9,8,0"
   create field "Input" in tBox
   set the lockText of field "Input" of tBox to false
   set the opaque of field "Input" of tBox to false
   set the showBorder of field "Input" of tBox to false
   set the threeD of field "Input" of tBox to false
   set the showFocusBorder of field "Input" of tBox to false
   set the dontWrap of field "Input" of tBox to true
   set the vScrollbar of field "Input" of tBox to false
   set the textSize of field "Input" of tBox to 15
   set the margins of field "Input" of tBox to "8,9,8,0"
   set the uRole of field "Input" of tBox to "text"
   set the script of field "Input" of tBox to "on textChanged" & return & "   ssTyped" & return & \
         "   pass textChanged" & return & "end textChanged" & return & \
         "on returnInField" & return & "   ssTyped" & return & "end returnInField"

   -- the stage: its back, and what each demo makes on it
   create group "Stage" in tGroup
   put the long id of group "Stage" of tGroup into tStage
   setPlain tStage
   create graphic "Stage Back" in tStage
   setShape the long id of graphic "Stage Back" of tStage, "rectangle", "stage"

   repeat with i = 1 to 4
      create button ("Act" && i) in tGroup
      setButton the long id of button ("Act" && i) of tGroup, empty, "fill", "onFill"
      set the textSize of button ("Act" && i) of tGroup to 14
      set the script of button ("Act" && i) of tGroup to "on mouseUp" & return & "   ssAct" && i & return & "end mouseUp"
   end repeat

   create field "Out" in tGroup
   setLabel the long id of field "Out" of tGroup, empty, 13, "text", "plain"
   set the opaque of field "Out" of tGroup to true
   set the showBorder of field "Out" of tGroup to true
   set the borderWidth of field "Out" of tGroup to 1
   set the margins of field "Out" of tGroup to 10
   set the uFill of field "Out" of tGroup to "surface"

   create field "Code" in tGroup
   setLabel the long id of field "Code" of tGroup, empty, 13, "text", "plain"
   set the dontWrap of field "Code" of tGroup to true
   set the opaque of field "Code" of tGroup to true
   set the showBorder of field "Code" of tGroup to true
   set the borderWidth of field "Code" of tGroup to 1
   set the margins of field "Code" of tGroup to 12
   set the uFill of field "Code" of tGroup to "surface"
end buildDemo

-- name|what it is|colour|two letters, as the stack's script has them
-- (ssInfo): read from it, so that the two cannot differ
private function demoInfo pDemo
   local tScript, tAt, tLine
   put stackScript() into tScript
   put lineOffset("case " & quote & pDemo & quote, tScript) into tAt
   if tAt is 0 then
      throw "the stack's script has no demo" && pDemo
   end if
   put line tAt + 1 of tScript into tLine
   put char (offset(quote, tLine) + 1) to -1 of tLine into tLine
   put char 1 to (offset(quote, tLine) - 1) of tLine into tLine
   return tLine
end demoInfo

-- The stack's script: suite-showcase-stack.livecodescript beside this
-- file, without its first line (a script-only stack's header, there so
-- that editors and checkers read it as xTalk)
private function stackScript
   local tFile, tScript
   put the effective filename of me into tFile
   set the itemDelimiter to slash
   put "suite-showcase-stack.livecodescript" into the last item of tFile
   set the itemDelimiter to comma
   open file tFile for "UTF-8" text read
   if the result is not empty then
      throw "cannot read" && tFile & ":" && the result
   end if
   read from file tFile until end
   put it into tScript
   close file tFile
   delete line 1 of tScript
   return tScript
end stackScript
