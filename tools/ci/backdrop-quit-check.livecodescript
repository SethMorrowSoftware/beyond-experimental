script "OXTBackdropQuitCheck"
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
-- The stack for tools/ci/backdrop_quit_check.py (see there), which runs
--
--    <standalone engine> tools/ci/backdrop-quit-check.livecodescript
--
-- on a screen of its own on Linux. Environment:
--    OXT_BQ_DIR       a folder: "ready" is made there when the stack is open
--                     (with an error in it if there was one), and the app
--                     quits when "go" is there
--    OXT_BQ_BACKDROP  "shown" (it is there when the app quits), "taken away"
--                     (the script hides it and then quits), or empty

on startup
   local tError
   try
      create stack "BQMain"
      set the rect of stack "BQMain" to 100,100,400,300
      go stack "BQMain"
      if $OXT_BQ_BACKDROP is not empty then set the backdrop to "blue"
      wait 300 milliseconds with messages
   catch tError
   end try
   put line 1 of tError into URL ("binfile:" & $OXT_BQ_DIR & "/ready")
   repeat 600 times
      if there is a file ($OXT_BQ_DIR & "/go") then exit repeat
      wait 50 milliseconds with messages
   end repeat
   if $OXT_BQ_BACKDROP is "taken away" then set the backdrop to "none"
   quit
end startup
