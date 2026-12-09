script "OXTWindowSizeLimitsCheck"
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

-- The stacks for tools/ci/window_size_limits_check.py (see there), which
-- runs
--
--    <standalone engine> tools/ci/window-size-limits-check.livecodescript
--
-- on Linux under Xvfb and a window manager, and measures from outside.
-- Environment:
--    OXT_WSL_DIR   a folder: the script appends its lines (READY name
--                  windowId rect, RECT name rect, ERROR ..., DONE) to
--                  log.txt and goes on from a case once go-<name> exists

command logLine pText
   put pText & return after URL ("binfile:" & $OXT_WSL_DIR & "/log.txt")
end logLine

command waitGo pName
   repeat 1200 times
      if there is a file ($OXT_WSL_DIR & "/go-" & pName) then exit waitGo
      wait 100 milliseconds with messages
   end repeat
   logLine "ERROR no go-" & pName
end waitGo

on startup
   try
      runCheck
   catch tError
      logLine "ERROR " & line 1 of tError
   end try
   logLine "DONE"
   quit
end startup

-- One stack that is not resizable, its size outside its own limits, as
-- the Property Inspector's effect popup is (its height the maxHeight the
-- inspector gave its rows, plus the OK button), opened in the mode given:
-- the check measures the engine while it is open, then the script says
-- where the stack is
command showCase pName, pMode, pRect, pLimit, pValue
   create stack pName
   set the resizable of stack pName to false
   set the rect of stack pName to pRect
   set the pLimit of stack pName to pValue
   set the defaultStack to pName
   create button "OK"
   set the rect of button "OK" of stack pName to 10,10,90,32
   switch pMode
      case "modeless"
         modeless stack pName
         break
      case "palette"
         palette stack pName
         break
      default
         go stack pName
   end switch
   -- what the window manager does with the window arrives as events
   wait 500 milliseconds with messages
   logLine "READY" && pName && the windowId of stack pName && the rect of stack pName
   waitGo pName
   logLine "RECT" && pName && the rect of stack pName
   close stack pName
   delete stack pName
end showCase

command runCheck
   logLine "INFO platform=" & the platform & " version=" & the version
   -- the effect popup's case: taller than its maxHeight, modeless
   showCase "WSLTaller", "modeless", "100,100,408,340", "maxHeight", 220
   -- narrower than its minWidth, a plain stack
   showCase "WSLNarrower", "toplevel", "100,100,300,300", "minWidth", 320
   -- wider than its maxWidth, a palette
   showCase "WSLWider", "palette", "100,100,400,250", "maxWidth", 250
end runCheck
