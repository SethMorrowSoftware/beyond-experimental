script "CoreEngineCloseAtQuit"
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
The engine closes the open stacks as it quits. When it quits because the
startup handler of an engine without windows failed, their closeStack
handlers run. The engine had freed what the iconMenu, the statusIconMenu and
the statusIconToolTip hold before that: reading them gave other text, and
setting one freed it a second time, which crashed the engine.
*/

on TestCloseStackAtQuitReadsProperties
   TestSkipIfNot "shell"
   TestSkipIf "standalone"
   if the environment is "server" then
      TestSkip "a closeStack handler as the engine quits", "the server engine runs no stacks with -ui"
      exit TestCloseStackAtQuitReadsProperties
   end if

   local tStack, tFile, tOutput
   put the effective filename of me into tStack
   set the itemDelimiter to slash
   put "_closeatquit.livecodescript" into item -1 of tStack
   put specialFolderPath("temporary") & "/oxt-close-at-quit-" & uuid() & ".txt" into tFile

   -- The engine ends with 1, as its startup handler failed, so the result is 1
   TestRunStack "-ui", tStack, quote & tFile & quote
   TestAssertIs "the engine quits as after any startup that failed", the result, 1

   if there is a file tFile then
      put url ("file:" & tFile) into tOutput
      delete file tFile
   end if
   TestDiagnostic "it wrote:" && tOutput

   TestAssertIs "closeStack reads what the properties were set to", line 1 of tOutput, \
         "Icon,menu/Status,menu/Status tooltip/salmon/navy/gold/orchid/tan/plum/Script font/Video player/ftp.example.com:21"
   TestAssertIs "closeStack can set them, and read them again", line 2 of tOutput, \
         "Second/Second/Second/none/red/gold/orchid/tan/plum/Script font/Second/ftp.example.com:21"
end TestCloseStackAtQuitReadsProperties
