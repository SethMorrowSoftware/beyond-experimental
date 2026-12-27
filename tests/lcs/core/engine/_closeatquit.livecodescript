script "_closeAtQuit"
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
Run by closeatquit.livecodescript in an engine of its own, with -ui and the
path of a file to write. Its startup handler sets some properties, opens a
stack and then fails, which ends an engine that has no windows: the stack is
closed as the engine quits, and its closeStack handler still runs. That
handler reads the properties back, sets some again, and writes what it read.
*/

on startup
   set the iconMenu to "Icon" & return & "menu"
   set the statusIconMenu to "Status" & return & "menu"
   set the statusIconToolTip to "Status" && "tooltip"
   set the backdrop to "salmon"
   set the penColor to "navy"
   set the brushColor to "gold"
   set the accentColor to "orchid"
   set the hiliteColor to "tan"
   set the selectionHandleColor to "plum"
   set the scriptTextFont to "Script" && "font"
   set the vcPlayer to "Video" && "player"
   set the ftpProxy to "ftp.example.com:21"

   create stack "OXTCloseAtQuit"
   set the script of stack "OXTCloseAtQuit" to \
         "on closeStack" & return & \
         "send" && quote & "readAtQuit" & quote && "to stack" && quote & "_closeAtQuit" & quote & return & \
         "end closeStack"
   open stack "OXTCloseAtQuit"

   throw "the engine quits"
end startup

on readAtQuit
   -- Texts of many lengths take the memory of any that were freed
   local tTaken, tCount
   repeat with tCount = 1 to 2000
      put "taken" & tCount into tTaken[tCount]
   end repeat

   local tRead
   repeat with tCount = 1 to 2
      put the iconMenu & "/" & the statusIconMenu & "/" & the statusIconToolTip & "/" & \
            the backdrop & "/" & the penColor & "/" & the brushColor & "/" & \
            the accentColor & "/" & the hiliteColor & "/" & the selectionHandleColor & "/" & \
            the scriptTextFont & "/" & the vcPlayer & "/" & the ftpProxy into tRead[tCount]
      replace return with "," in tRead[tCount]
      set the iconMenu to "Second"
      set the statusIconMenu to "Second"
      set the statusIconToolTip to "Second"
      set the backdrop to "none"
      set the penColor to "red"
      set the vcPlayer to "Second"
   end repeat

   local tFile
   repeat for each element tFile in the commandArguments
      if tFile ends with ".txt" then
         put tRead[1] & return & tRead[2] & return into url ("file:" & tFile)
      end if
   end repeat
end readAtQuit
