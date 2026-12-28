script "TopStacks"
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

-- What open-stacks.livecodescript runs in an engine of its own, where no other stack is
-- open. It says after each step which stacks are open, from the front to the back, and
-- which is the top stack

private command _Say pWhat
   local tName, tOrder
   repeat for each line tName in the openStacks
      put tName after tOrder
   end repeat
   write pWhat & ":" & tOrder && char -2 of the topStack & return to stdout
end _Say

on startup
   local tName, tScript
   repeat for each item tName in "A,P,Q,M"
      create stack tName
      close stack tName
   end repeat
   if $2 is "sheet" then
      put "on openStack" & return & "send" && quote & "shut" & quote && \
            "to me in 10 milliseconds" & return & "end openStack" & return into tScript
      put "on shut" & return & "close me" & return & "end shut" after tScript
      set the script of stack "A" to tScript
      sheet stack "A"
      _Say "it has closed"
      quit
   end if

   if $2 is "palettes" then
      palette stack "P"
      palette stack "Q"
      set the raisePalettes to false
      set the raisePalettes to true
      _Say "raised"
      quit
   end if

   palette stack "P"
   _Say "a palette"
   modeless stack "M"
   _Say "a modeless stack too"
   topLevel stack "A"
   _Say "a toplevel stack too"
   palette stack "Q"
   modeless stack "M"
   _Say "others in front of it"
   close stack "A"
   _Say "it closes"
   close stack "M"
   _Say "the modeless stack closes"
   close stack "Q"
   close stack "P"
   _Say "nothing is open"
   quit
end startup
