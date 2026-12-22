script "CoreFilesSpecialFolderPathDownloads"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- OXT-Beyond: specialFolderPath("downloads") is the user's downloads
-- folder on Windows, macOS and Linux, as it was on the web (openxtalk.org
-- p=27731). It was empty there. The names it had are as they were.

-- (the server engines' folders are their own: not changed)
private function __Desktop
   return the platform is among the items of "MacOS,Win32,Linux" and \
         the environment is not "server"
end __Desktop

on TestDownloadsFolder
   local tPath
   if not __Desktop() then
      TestSkip "downloads folder", "not a desktop platform:" && the platform
      exit TestDownloadsFolder
   end if
   put specialFolderPath("downloads") into tPath
   TestDiagnostic "downloads:" && tPath
   TestAssert "specialFolderPath(downloads) is not empty", tPath is not empty
   TestAssert "its name ends with no slash", the last char of tPath is not slash
   TestAssert "the name is not case sensitive", \
         specialFolderPath("Downloads") is tPath and specialFolderPath("DOWNLOADS") is tPath
end TestDownloadsFolder

on TestDownloadsFolderLinux
   local tPath, tExpected, tConfig, tLine
   if the platform is not "Linux" or not __Desktop() then
      TestSkip "Linux downloads folder", "not Linux"
      exit TestDownloadsFolderLinux
   end if
   put specialFolderPath("downloads") into tPath
   -- the XDG user-dirs.dirs file names it when it is there; otherwise it
   -- is ~/Downloads
   put specialFolderPath("home") & "/Downloads" into tExpected
   put $XDG_CONFIG_HOME into tConfig
   if tConfig is empty then put specialFolderPath("home") & "/.config" into tConfig
   if there is a file (tConfig & "/user-dirs.dirs") then
      repeat for each line tLine in URL ("file:" & tConfig & "/user-dirs.dirs")
         if tLine begins with "XDG_DOWNLOAD_DIR=" then
            put char 19 to -2 of tLine into tExpected
            replace "$HOME" with specialFolderPath("home") in tExpected
         end if
      end repeat
   end if
   TestDiagnostic "downloads:" && tPath && "expected:" && tExpected
   TestAssert "the downloads folder is the user's", tPath is tExpected
end TestDownloadsFolderLinux

on TestOtherFoldersAsBefore
   if not __Desktop() then
      TestSkip "other folders", "not a desktop platform:" && the platform
      exit TestOtherFoldersAsBefore
   end if
   TestAssert "the desktop folder is still there", specialFolderPath("desktop") is not empty
   TestAssert "the documents folder is still there", specialFolderPath("documents") is not empty
   TestAssert "an unknown name is still empty", specialFolderPath("oxtnosuchfolder") is empty
   TestAssert "downloads is not the desktop", \
         specialFolderPath("downloads") is not specialFolderPath("desktop")
end TestOtherFoldersAsBefore
