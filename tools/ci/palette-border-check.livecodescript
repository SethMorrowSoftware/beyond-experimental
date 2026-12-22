script "OXTPaletteBorderCheck"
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

-- The windows for tools/ci/palette_border_check.py (see there), which runs
--
--    <standalone engine> tools/ci/palette-border-check.livecodescript
--
-- on Linux under Xvfb. Each window is opened, its _MOTIF_WM_HINTS read
-- with xprop, and the decorations it asks the window manager for written
-- to $OXT_PBC_DIR/log.txt as "HINTS <case> <decorations>"; then ERROR
-- lines, if any, and DONE.

local sDir

on startup
   put $OXT_PBC_DIR into sDir
   try
      -- the Property Inspector's case: a palette, resizable, decorations
      -- left to the engine
      pbcCase "resizable-palette", "palette", true, "default"
      pbcCase "fixed-palette", "palette", false, "default"
      pbcCase "resizable-toplevel", "toplevel", true, "default"
      pbcCase "scripted-palette", "palette", true, "title,close"
   catch tError
      pbcLine "ERROR" && line 1 of tError
   end try
   pbcLine "DONE"
   quit
end startup

command pbcLine pText
   put pText & return after URL ("binfile:" & sDir & "/log.txt")
end pbcLine

command pbcCase pCase, pMode, pResizable, pDecorations
   local tStack, tHints
   put "OXTPaletteBorder" into tStack
   if there is a stack tStack then delete stack tStack
   create invisible stack tStack
   set the width of stack tStack to 400
   set the height of stack tStack to 300
   set the resizable of stack tStack to pResizable
   set the decorations of stack tStack to pDecorations
   if pMode is "palette" then
      palette stack tStack
   else
      go stack tStack
   end if
   wait 300 milliseconds with messages
   put shell("xprop -id" && the windowID of stack tStack && "_MOTIF_WM_HINTS") into tHints
   close stack tStack
   delete stack tStack
   -- _MOTIF_WM_HINTS(_MOTIF_WM_HINTS) = 0x3, 0x24, 0x2c, 0x0, 0x0
   set the itemDelimiter to "="
   put item 2 of line 1 of tHints into tHints
   set the itemDelimiter to comma
   pbcLine "HINTS" && pCase && baseConvert(char 3 to -1 of word 1 of item 3 of tHints, 16, 10)
end pbcCase
