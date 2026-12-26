script "StackWindowsPopup"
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

-- Run by stack-windows.livecodescript in an engine of its own, with windows: a
-- stack opens another one as a popup at a place of its own, while the mouse is
-- over neither of them. The file $2 gets where it is.

on startup
   local tReport, tError, tScript
   try
      create stack "Opener"
      set the rect of stack "Opener" to 200,150,500,350
      create stack "Popup"
      set the rect of stack "Popup" to 0,0,120,80
      close stack "Popup"
      put "on openPopup" & return & "popup stack" && quote & "Popup" & quote && "at 40,30" & return & \
            "end openPopup" into tScript
      set the script of stack "Opener" to tScript
      set the screenMouseLoc to 900,600
      wait 200 milliseconds with messages
      put "mouseStack" && quote & the mouseStack & quote into tReport
      dispatch "openPopup" to stack "Opener"
      wait 200 milliseconds with messages
      put ", mode" && the mode of stack "Popup" & ", at" && the topLeft of stack "Popup" after tReport
   catch tError
      put "error" && tError after tReport
   end try
   put tReport into URL ("file:" & $2)
   quit 0
end startup
