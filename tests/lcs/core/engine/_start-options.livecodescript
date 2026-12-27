script "_start-options"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/*
Run by start-options.livecodescript in an engine of its own. The words after the
stack say what it does and what it says, one after the other.
*/

private command _Say pText
   write pText & return to stdout
end _Say

private function _MayReadAFile
   open file (the effective filename of me) for text read
   if the result is not empty then
      return "no," && the result
   end if
   close file (the effective filename of me)
   return "yes"
end _MayReadAFile

-- What comes of the URLs of a file: what is read, and the results
private function _Urls pPath
   local tScheme, tList
   repeat for each item tScheme in "file:,binfile:,resfile:"
      get url (tScheme & pPath)
      put tScheme && "read [" & it & "]" && the result & return after tList
      put "new" into url (tScheme & pPath)
      put tScheme && "write" && the result & return after tList
   end repeat
   delete last char of tList
   return tList
end _Urls

-- What comes of the commands that change what is on the disk
private function _Changes pFolder
   local tCommand, tName, tError, tList
   repeat for each line tCommand in "rename file (pFolder & `/file`) to (pFolder & `/file 2`)" & return & \
         "rename folder (pFolder & `/folder`) to (pFolder & `/folder 2`)" & return & \
         "rename (pFolder & `/file 2`) to (pFolder & `/file 3`)" & return & \
         "create folder (pFolder & `/folder 3`)" & return & \
         "delete folder (pFolder & `/folder 2`)" & return & \
         "delete file (pFolder & `/file 3`)"
      replace "`" with quote in tCommand
      put char 1 to (offset(" (", tCommand) - 1) of tCommand into tName
      try
         do tCommand
         put tName & ":" && the result & return after tList
      catch tError
         put tName & ": not allowed" & return after tList
      end try
   end repeat
   delete last char of tList
   return tList
end _Changes

private function _MayStartAProgram
   if shell("echo hello") begins with "hello" then
      return "yes"
   end if
   return "no," && the result
end _MayStartAProgram

private function _Permissions
   local tPermissions
   put the securityPermissions into tPermissions
   sort items of tPermissions
   return tPermissions
end _Permissions

on startup
   local tNumber, tError
   -- (The engine of the IDE has no commandArguments)
   repeat with tNumber = 0 to $# - 1
      switch value("$" & tNumber)
         case "secure"
            set the secureMode to true
            break
         case "insecure"
            set the secureMode to false
            break
         case "some"
            set the securityPermissions to "disk,network,extension"
            break
         case "network"
            set the securityPermissions to "network"
            break
         case "none"
            set the securityPermissions to empty
            break
         case "all"
            set the securityPermissions to the securityCategories
            break
         case "environment"
            _Say the environment
            break
         case "permissions"
            _Say "secureMode:" && the secureMode
            _Say "securityPermissions:" && _Permissions()
            try
               _Say "a file:" && _MayReadAFile()
            catch tError
               _Say "a file: not allowed"
            end try
            try
               _Say "a program:" && _MayStartAProgram()
            catch tError
               _Say "a program: not allowed"
            end try
            break
         case "urls"
            add 1 to tNumber
            _Say _Urls(value("$" & tNumber))
            break
         case "changes"
            add 1 to tNumber
            _Say _Changes(value("$" & tNumber))
            break
         case "read"
            add 1 to tNumber
            get url ("binfile:" & value("$" & tNumber))
            _Say the number of lines of it && base64Encode(sha1Digest(it)) && \
                  word 1 to 2 of line -1 of it
            break
         case "stacks"
            -- (The others are opened after this handler has run)
            send "sayStacks" to me in 200 milliseconds
            exit startup
      end switch
   end repeat
   quit 0
end startup

on sayStacks
   _Say the mainStacks
   quit 0
end sayStacks
