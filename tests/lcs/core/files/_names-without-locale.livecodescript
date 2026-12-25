script "_namesWithoutLocale"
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

-- Run by file-names.livecodescript in an engine of its own with the locale
-- "C": what is in the folder $OXT_NAMES_TEST_FOLDER, where there are one
-- file and one folder whose names are not ASCII, goes to stdout as UTF-8.

on startup
   local tFolder, tFile, tFolders, tNew, tText
   put $OXT_NAMES_TEST_FOLDER into tFolder
   put files(tFolder) into tFile
   put folders(tFolder) into tFolders
   sort lines of tFolders
   replace return with space in tFolders
   put "files:" && tFile & return & "folders:" && tFolders & return into tText
   put "read:" && url ("binfile:" & tFolder & slash & tFile) & return after tText
   put char 1 to -5 of tFile & ".new" into tNew
   put "y" into url ("binfile:" & tFolder & slash & tNew)
   if there is a file (tFolder & slash & tNew) then
      delete file (tFolder & slash & tFile)
      put "made:" && files(tFolder) & return after tText
      put "x" into url ("binfile:" & tFolder & slash & tFile)
      delete file (tFolder & slash & tNew)
   end if
   write textEncode(tText, "UTF-8") to stdout
   quit 0
end startup
