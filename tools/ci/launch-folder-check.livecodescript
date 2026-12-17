script "OXTLaunchFolderCheck"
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

-- Run by tools/ci/launch_folder_check.sh in a standalone engine: a
-- `launch document` (or `launch url`, $OXT_LAUNCH_HOW is "url") of each
-- line of $OXT_LAUNCH_TARGET, four seconds apart, then it waits
-- $OXT_LAUNCH_WAIT seconds, while the shell script reads which windows
-- opened, and quits. Each line goes to $OXT_LAUNCH_LOG:
--
--   LAUNCHED <how> result=[<the result>] defaultFolder=<the defaultFolder>
--   (one a launch)
--   DONE

on logLine pText
   put pText & return after URL ("binfile:" & $OXT_LAUNCH_LOG)
end logLine

on openStack
   send "runCheck" to me in 0 milliseconds
end openStack

on runCheck
   local tTarget, tWait, tCount
   put 0 into tCount
   repeat for each line tTarget in $OXT_LAUNCH_TARGET
      add 1 to tCount
      if tCount > 1 then wait 4 seconds with messages
      if $OXT_LAUNCH_HOW is "url" then
         launch url tTarget
      else
         launch document tTarget
      end if
      logLine "LAUNCHED" && $OXT_LAUNCH_HOW && "result=[" & the result & "] defaultFolder=" & the defaultFolder
   end repeat
   put $OXT_LAUNCH_WAIT into tWait
   if tWait is not an integer then put 6 into tWait
   wait tWait seconds with messages
   logLine "DONE"
   quit
end runCheck
