script "DestroyStackHelper"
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

-- Run by destroystack.livecodescript in an engine of its own: a stack that is to be
-- destroyed when it is closed goes when no script runs any more, so each of the steps
-- here begins after the one before it has ended. $2 says which steps, and what they
-- find goes to the file $3.

local sStep

on startup
   put 0 into sStep
   if $2 is "revert" then
      send "revertIt" to me in 0 milliseconds
   else
      send "nextStep" to me in 0 milliseconds
   end if
end startup

on nextStep
   local tError
   add 1 to sStep
   try
      dispatch "step" & sStep to me
      if it is not "handled" then
         note "end"
         quit
      end if
   catch tError
      note "step" && sStep && "error" && line 1 of tError
   end try
   send "nextStep" to me in 0 milliseconds
end nextStep

private command note pText
   put pText & return after URL ("file:" & $3)
end note

private command makeStack pName, pDestroys
   create stack pName
   set the destroyStack of stack pName to pDestroys
   go stack pName
end makeStack

private function thereAre pNames
   local tName, tOut
   repeat for each item tName in pNames
      if there is a stack tName then
         put tName & "," after tOut
      end if
   end repeat
   if tOut is empty then return "none"
   delete the last char of tOut
   return tOut
end thereAre

on step1
   makeStack "Gone", true
   close stack "Gone"
   note "closed, in the same handler:" && thereAre("Gone")
   return "handled"
end step1

on step2
   note "and then:" && thereAre("Gone")
   makeStack "Kept", false
   close stack "Kept"
   return "handled"
end step2

on step3
   note "with destroyStack false:" && thereAre("Kept")
   makeStack "Again", true
   close stack "Again"
   go stack "Again"
   return "handled"
end step3

on step4
   note "opened again:" && thereAre("Again") & ", mode" && the mode of stack "Again"
   close stack "Again"
   go stack "Again"
   close stack "Again"
   return "handled"
end step4

on step5
   note "and closed again:" && thereAre("Again")
   makeStack "First", true
   close stack "First"
   set the destroyStack of stack "First" to false
   makeStack "Late", false
   close stack "Late"
   set the destroyStack of stack "Late" to true
   return "handled"
end step5

on step6
   note "set to false, and set to true, after closing:" && thereAre("First,Late")
   makeStack "Waits", true
   close stack "Waits"
   wait 100 milliseconds with messages
   note "in a wait with messages:" && thereAre("Waits")
   return "handled"
end step6

on step7
   note "and then:" && thereAre("Waits")
   makeStack "Main", true
   create stack "Sub"
   set the mainStack of stack "Sub" to "Main"
   go stack "Sub"
   close stack "Main"
   return "handled"
end step7

on step8
   note "with a substack that is open:" && thereAre("Main,Sub")
   close stack "Sub"
   return "handled"
end step8

on step9
   note "which is closed:" && thereAre("Main,Sub")
   makeStack "Main", true
   create stack "Sub"
   set the mainStack of stack "Sub" to "Main"
   set the destroyStack of stack "Sub" to true
   go stack "Sub"
   close stack "Sub"
   return "handled"
end step9

on step10
   note "only a substack is closed:" && thereAre("Main,Sub")
   delete stack "Main"
   makeStack "Deleted", true
   close stack "Deleted"
   delete stack "Deleted"
   note "deleted by the script:" && thereAre("Deleted")
   return "handled"
end step10

on step11
   note "and then:" && thereAre("Deleted")
   makeStack "Cannot", true
   set the cantDelete of stack "Cannot" to true
   close stack "Cannot"
   return "handled"
end step11

on step12
   note "with cantDelete true:" && thereAre("Cannot")
   makeStack "One", true
   makeStack "Two", true
   makeStack "Three", true
   close stack "Two"
   close stack "One"
   close stack "Three"
   return "handled"
end step12

on step13
   local tMessage, tScript
   note "three of them:" && thereAre("One,Two,Three")
   makeStack "Told", true
   repeat for each item tMessage in "closeStack,destroyStack,deleteStack"
      put "on" && tMessage & return & "send " & quote & "heard " & tMessage & quote & " to stack " & \
            quote & "DestroyStackHelper" & quote & return & "end" && tMessage & return after tScript
   end repeat
   set the script of stack "Told" to tScript
   close stack "Told"
   return "handled"
end step13

on heard pMessage
   note "a message:" && pMessage
end heard

on step14
   note "one that hears its messages:" && thereAre("Told")
   makeStack "Library", true
   start using stack "Library"
   close stack "Library"
   return "handled"
end step14

on step15
   note "in use:" && thereAre("Library") & "," && the number of lines of the stacksInUse
   makeStack "File", true
   save stack "File" as ($3 & ".oxtstack")
   close stack "File"
   return "handled"
end step15

on step16
   note "of a file:" && thereAre("File")
   go stack ($3 & ".oxtstack")
   close stack "File"
   delete stack "File"
   go stack ($3 & ".oxtstack")
   return "handled"
end step16

on step17
   note "deleted and opened again:" && thereAre("File") & ", mode" && the mode of stack "File"
   makeStack "Dialog", true
   close stack "Dialog"
   send "closeDialog" to me in 20 milliseconds
   modal stack "Dialog"
   note "a dialog, in the handler that opened it:" && thereAre("Dialog")
   return "handled"
end step17

on closeDialog
   close stack "Dialog"
end closeDialog

on step18
   note "and then:" && thereAre("Dialog")
   makeStack "Clone", true
   clone stack "Clone"
   note "its copy has" && the destroyStack of it
   close stack "Clone"
   close stack "Copy of Clone"
   return "handled"
end step18

on step19
   note "it and its copy:" && thereAre("Clone,Copy of Clone")
   return "handled"
end step19

-- The stack that was closed is gone at once, and another one from the file is there

on revertIt
   makeStack "File", true
   save stack "File" as ($3 & ".oxtstack")
   close stack "File"
   revert stack "File"
   note "in the same handler:" && thereAre("File") & ", mode" && the mode of stack "File"
   send "afterRevert" to me in 0 milliseconds
end revertIt

on afterRevert
   note "and then:" && thereAre("File") & ", mode" && the mode of stack "File"
   quit
end afterRevert
