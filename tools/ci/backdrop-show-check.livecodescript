script "OXTBackdropShowCheck"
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

-- The stacks for tools/ci/backdrop_show_check.py (see there), which runs
--
--    <standalone engine> tools/ci/backdrop-show-check.livecodescript
--
-- on Windows and looks at the windows from outside. Environment:
--    OXT_BS_DIR       a folder: the script appends its lines (READY n,
--                     ERROR ..., DONE) to log.txt and goes on from step n
--                     once go-n exists there
--    OXT_BS_BACKDROP  the backdrop to show, or empty for none

command logLine pText
   put pText & return after URL ("binfile:" & $OXT_BS_DIR & "/log.txt")
end logLine

command waitGo pStep
   repeat 600 times
      if there is a file ($OXT_BS_DIR & "/go-" & pStep) then exit waitGo
      wait 100 milliseconds with messages
   end repeat
   logLine "ERROR no go-" & pStep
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

-- One that is closed, as if it were on disk
command makeStack pName, pRect
   lock messages
   create invisible stack pName
   set the title of stack pName to pName
   set the rect of stack pName to pRect
   close stack pName
   set the visible of stack pName to true
   unlock messages
end makeStack

command runCheck
   makeStack "BSOther", "360,260,680,480"
   makeStack "BSShown", "200,150,500,350"
   if $OXT_BS_BACKDROP is not empty then
      set the backdrop to $OXT_BS_BACKDROP
   end if
   go stack "BSOther"

   -- 1: the other one is open, but hidden, as the IDE opens a palette
   hide stack "BSShown"
   topLevel stack "BSShown"
   logLine "READY 1"
   waitGo 1

   -- 2: it is shown
   show stack "BSShown"
   logLine "READY 2"
   waitGo 2
end runCheck
