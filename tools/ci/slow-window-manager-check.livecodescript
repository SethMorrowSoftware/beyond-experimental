script "OXTSlowWindowManagerCheck"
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

-- The windows for tools/ci/slow_window_manager_check.py (see there), which
-- runs
--
--    <standalone engine> tools/ci/slow-window-manager-check.livecodescript
--
-- on Linux under Xvfb, and is the window manager there. Each stack asks for
-- a size, a place, both or nothing in preOpenStack, and what it saw is
-- written to $OXT_SWM_OUT, then DONE.

local sOut

on startup
   local tMode, tAsked
   try
      repeat for each item tMode in "toplevel,palette,modeless"
         repeat for each item tAsked in "nothing,a size,a place,both"
            openOne tMode, tAsked
         end repeat
      end repeat
      put "DONE" & return after sOut
   catch tError
      put "ERROR" && line 1 of tError & return after sOut
   end try
   put sOut into URL ("binfile:" & $OXT_SWM_OUT)
   lock messages
   quit
end startup

command saw pWhat
   put pWhat & return after sOut
end saw

command openOne pMode, pAsked
   local tName, tScript
   put "oxtSlow" & pMode & pAsked into tName
   -- a stack as it comes from its file: made, but not open yet
   lock messages
   create invisible stack tName
   close stack tName
   set the visible of stack tName to true
   set the rect of stack tName to 200,150,284,450
   -- (what stays of a toplevel stack's window is asked to go there now: the
   -- window manager answers that first, so that it isn't still on its way
   -- when the stack opens)
   wait 500 milliseconds with messages
   put "on preOpenStack" & return into tScript
   if pAsked is among the items of "a size,both" then
      put "set the rect of this stack to 200,150,312,450" & return after tScript
   end if
   if pAsked is among the items of "a place,both" then
      put "set the topLeft of this stack to 300,220" & return after tScript
   end if
   put "end preOpenStack" & return after tScript
   put "on openStack" & return & "tell" && quote & "open" & quote && "&& the rect of this stack" & return & \
         "end openStack" & return after tScript
   put "on resizeStack pW, pH" & return & "tell" && quote & "resize" & quote && "&& pW &" && quote & "x" & quote && "& pH" & return & \
         "end resizeStack" & return after tScript
   put "command tell pWhat" & return & "send" && quote & "saw pWhat" & quote && "to stack" && quote & "OXTSlowWindowManagerCheck" & \
         quote & return & "end tell" & return after tScript
   set the script of stack tName to tScript
   unlock messages
   saw "STACK" && pMode && pAsked
   switch pMode
      case "toplevel"
         toplevel stack tName
         break
      case "palette"
         palette stack tName
         break
      case "modeless"
         modeless stack tName
         break
   end switch
   wait 800 milliseconds with messages
   saw "later" && the rect of stack tName
   lock messages
   delete stack tName
   unlock messages
end openOne
