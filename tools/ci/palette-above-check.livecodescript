script "OXTPaletteAboveCheck"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- The windows for tools/ci/palette_above_check.py (see there), which runs
--
--    <standalone engine> tools/ci/palette-above-check.livecodescript
--
-- on Linux under Xvfb. It opens two stacks and a palette, writes their
-- windows to $OXT_PAC_DIR/log.txt ("WINDOWS <A> <B> <palette>"), then does
-- what the file $OXT_PAC_DIR/do says ("change B", "hidden stack", "backdrop",
-- "open A again", "raise off", "quit") and
-- removes that file when it is done.
--
-- Each time one of the two stacks gets the keyboard, its resumeStack gives the
-- palette another title: the check sees by that what the palette belonged to
-- by then.

local sDir

on startup
   put $OXT_PAC_DIR into sDir
   try
      pacStack "OXTPaletteAboveA"
      go stack "OXTPaletteAboveA"
      pacStack "OXTPaletteAboveB"
      go stack "OXTPaletteAboveB"
      pacStack "OXTPaletteAboveP"
      palette stack "OXTPaletteAboveP"
      pacTitleOnResume "OXTPaletteAboveA"
      pacTitleOnResume "OXTPaletteAboveB"
      wait 300 milliseconds with messages
      put "WINDOWS" && the windowID of stack "OXTPaletteAboveA" && \
            the windowID of stack "OXTPaletteAboveB" && \
            the windowID of stack "OXTPaletteAboveP" & return into URL ("binfile:" & sDir & "/log.txt")
   catch tError
      put "ERROR" && line 1 of tError & return into URL ("binfile:" & sDir & "/log.txt")
      quit
   end try
   send "pacPoll" to me in 50 milliseconds
end startup

command pacStack pName
   create invisible stack pName
   set the rect of stack pName to 100,100,500,400
   set the visible of stack pName to true
end pacStack

command pacTitleOnResume pName
   set the script of stack pName to "on resumeStack" & return & \
         "set the title of stack" && quote & "OXTPaletteAboveP" & quote && "to the milliseconds" & return & \
         "end resumeStack"
end pacTitleOnResume

on pacPoll
   local tDo
   if there is a file (sDir & "/do") then
      put word 1 to -1 of URL ("file:" & sDir & "/do") into tDo
      if tDo is "quit" then quit
      if tDo is "raise off" then set the raisePalettes to false
      if tDo is "backdrop" then
         set the backdrop to "gray"
         wait 200 milliseconds with messages
         set the backdrop to none
         wait 200 milliseconds with messages
      end if
      if tDo is "hidden stack" then create invisible stack "OXTPaletteAboveHidden"
      if tDo is "open A again" then
         -- (its window is there still, from before the backdrop)
         close stack "OXTPaletteAboveA"
         set the backdrop to "gray"
         wait 200 milliseconds with messages
         go stack "OXTPaletteAboveA"
         wait 200 milliseconds with messages
      end if
      if tDo is "change B" then set the minWidth of stack "OXTPaletteAboveB" to 90
      delete file (sDir & "/do")
   end if
   send "pacPoll" to me in 50 milliseconds
end pacPoll
