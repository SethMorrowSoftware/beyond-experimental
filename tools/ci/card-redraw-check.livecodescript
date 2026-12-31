script "oxt_card_redraw_check"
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

-- A card change as the screen shows it, on a stack with the Mac menu bar
-- hack, for tools/ci/card_redraw_check.py (see there). The forum's report
-- of 2026-11-28 (neville, p=27062), a bug inherited from LiveCode: on a
-- Mac, "go to card" did not redraw the bottom of the window, as tall as
-- the menu bar group, which the hack shifts up out of view (the stack's
-- vScroll). OXTStack::dirtyall handed dirtyrect() the visible rect in stack
-- coordinates where it takes card ones (engine/src/stackredraw.cpp).
--
-- It runs as the development engine's home stack (copied to
-- <folder>/Startup.rev with REV_TOOLS_PATH set to <folder>).
--
-- Environment variable OXT_CR_DIR: a folder. The script appends its lines
-- to log.txt there, fields separated by tabs, and after each SHOT line
-- goes on once the file go-<name> is there:
--    INFO    name  value
--    SHOT    name  colour  left,top,right,bottom  vScroll
--            colour is the card's ("black" or "white"), which the whole
--            window must show
--    ERROR   where  text
--    DONE
-- Exit code 0 when it ran to its end, 2 when OXT_CR_DIR is not set, 3 on
-- a script error.

constant kStack = "oxt_card_redraw"
constant kMenu = "oxtCardRedrawMenu"
constant kRect = "200,200,600,500"

local sDir

on startup
   put $OXT_CR_DIR into sDir
   replace "\" with "/" in sDir
   if the last char of sDir is "/" then delete the last char of sDir
   if sDir is empty then
      write "OXT_CR_DIR is not set" & return to stdout
      quit 2
   end if
   try
      runRedrawCheck
      logLine "DONE"
   catch tError
      logLine "ERROR" & tab & "script" & tab & oneLine(tError)
      quit 3
   end try
   quit 0
end startup

on errorDialog pError
   logLine "ERROR" & tab & "errorDialog" & tab & oneLine(pError)
   quit 3
end errorDialog

command runRedrawCheck
   logLine "INFO" & tab & "version" & tab & the version && "build" && the buildNumber
   logLine "INFO" & tab & "platform" & tab & the platform && the systemVersion && the processor
   makeStack
   show stack kStack
   wait 2 seconds with messages
   logLine "INFO" & tab & "vScroll" & tab & the vScroll of stack kStack

   -- 1. As it opened: the whole window black (else the check cannot see
   -- it, or the bottom of it)
   shot "opened", "black"

   -- 2. The report's own: go to the next card
   go card 2 of stack kStack
   wait 1 second with messages
   shot "go", "white"

   -- 3. As the report wrote it
   do "go to cd 3 of stack" && quote & kStack & quote
   wait 1 second with messages
   shot "go-to-cd", "black"

   -- 4. With the screen locked, as most stacks change card
   lock screen
   go card 4 of stack kStack
   unlock screen
   wait 1 second with messages
   shot "locked", "white"

   -- 5. And back, to a card shown before
   go card 1 of stack kStack
   wait 1 second with messages
   shot "back", "black"
   close stack kStack
end runRedrawCheck

-- A stack with the Mac menu bar hack: a menu bar group at the top of a
-- background on every card, the stack's menubar, editMenus false, so that
-- on a Mac the engine shifts the window up by the group's height. Four
-- cards, black and white in turn, each filled by its backgroundColor
-- alone
private command makeStack
   local n
   lock screen
   create invisible stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to kRect
   set the resizable of stack kStack to false
   set the backgroundColor of card 1 of stack kStack to "black"
   create button "File"
   set the style of it to "menu"
   set the menuMode of it to "pulldown"
   set the text of it to "Close"
   set the rect of it to 0,0,60,22
   group button "File"
   set the name of the last group to kMenu
   set the rect of group kMenu to 0,0,400,22
   set the backgroundBehavior of group kMenu to true
   repeat with n = 2 to 4
      create card
      if n mod 2 is 0 then
         set the backgroundColor of it to "white"
      else
         set the backgroundColor of it to "black"
      end if
   end repeat
   set the menubar of stack kStack to kMenu
   set the editMenus of stack kStack to false
   go card 1 of stack kStack
   unlock screen
end makeStack

-- Says where the stack is on the screen and waits until the driver has
-- looked at it (go-<name>), at most two minutes
private command shot pName, pColour
   local tGo
   logLine "SHOT" & tab & pName & tab & pColour & tab & the rect of stack kStack & tab & the vScroll of stack kStack
   put sDir & "/go-" & pName into tGo
   repeat 1200 times
      if there is a file tGo then exit shot
      wait 100 milliseconds with messages
   end repeat
   logLine "ERROR" & tab & pName & tab & "no go-" & pName & " within two minutes"
end shot

private command logLine pText
   put pText & return after url ("binfile:" & sDir & "/log.txt")
end logLine

private function oneLine pText
   replace return with " / " in pText
   return pText
end oneLine
