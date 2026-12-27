script "_quit"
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


/*
Run by quit.livecodescript in an engine of its own. The argument after its
file's name says how it quits, and the one after that with which status. It
writes where it is to stdout.
*/

local sHow, sStatus

on _say pWhat
   write pWhat & return to stdout
end _say

on startUp
   -- $0 is the engine in a standalone engine, and this stack's file in the
   -- development one
   local tIndex
   repeat with tIndex = 0 to $#
      if value("$" & tIndex) ends with "_quit.livecodescript" then
         put value("$" & (tIndex + 1)) into sHow
         put value("$" & (tIndex + 2)) into sStatus
         exit repeat
      end if
   end repeat
   send "_begin" to me in 0 milliseconds
end startUp

on _begin
   local tResult
   -- It is to end, whatever comes of it
   send "_tooLate" to me in 60 seconds
   _say "before"
   switch sHow
      case "call"
         _quit
         break
      case "function"
         put "x" & _quitAndReturn() & "y" into tResult
         break
      case "send"
         send "_quit" to me
         break
      case "dispatch"
         dispatch "_quit" to me
         break
      case "do"
         do "quit 4" & return & "_say" && quote & "after it, in the do" & quote
         break
      case "repeat"
         repeat 3 times
            _quit
            _say "after it, in the loop"
         end repeat
         break
      case "try"
         try
            _quit
            _say "after it, in the try"
         catch tError
            _say "an error:" && tError
         finally
            _say "finally"
         end try
         break
      case "wait"
         send "_quit" to me in 100 milliseconds
         wait 60 seconds with messages
         break
      case "wait until"
         send "_quit" to me in 100 milliseconds
         wait until sHow is empty with messages
         break
      case "wait for messages"
         send "_quit" to me in 100 milliseconds
         wait for messages
         -- (it may have been another one)
         wait 60 seconds with messages
         break
      case "wait in try"
         try
            send "_quit" to me in 100 milliseconds
            wait 60 seconds with messages
            _say "after it, in the try"
         catch tError
            _say "an error"
         finally
            _say "finally"
         end try
         break
      case "wait twice"
         send "_waitToo" to me in 0 milliseconds
         wait 60 seconds with messages
         break
      case "modal"
         create invisible stack "Dialog"
         send "_quit" to me in 500 milliseconds
         modal stack "Dialog"
         _say "after the dialog"
         break
      case "popup"
         create stack "Menus"
         set the defaultStack to "Menus"
         create button "Menu"
         set the style of button "Menu" to "menu"
         set the text of button "Menu" to "One" & return & "Two"
         send "_quit" to me in 500 milliseconds
         popup button "Menu"
         -- (On some systems it waits for the choice, on others it doesn't)
         exit _begin
      case "status"
         quit sStatus
         break
      case "no status"
         quit
         break
      case "not a number"
         try
            quit "not a number"
         catch tError
            _say "an error"
         end try
         _say "went on"
         quit 6
         break
   end switch
   _say "after it"
end _begin

on _quit
   quit 4
   _say "after quit"
end _quit

function _quitAndReturn
   _quit
   _say "after it, in the function"
   return "z"
end _quitAndReturn

on _waitToo
   send "_quit" to me in 100 milliseconds
   wait 60 seconds with messages
   _say "after the second wait"
end _waitToo

on _tooLate
   _say "too late"
   quit 99
end _tooLate
