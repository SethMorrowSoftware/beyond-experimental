script "TestExternalEditorEdits"
-- OXT-Beyond: editing a script in an external editor (Preferences > Script
-- Editor > external editor), the OXT Lite plugin's half
-- (ide/Extensions/community.openxtalk.plugin.oxtlite/OXTLiteFunctions.livecodescript).
-- bwmilby (openxtalk.org p=27821) answered Done and the file's copy came
-- back over the edits he had made in the Script Editor since, without a
-- word, and there was no way to end an edit without applying the copy.
-- Now the script as it was written out is kept, a change made in the IDE
-- since is asked about before it is overwritten, and Discard ends an edit
-- leaving the script as it is.

local sLib, sField, sFolder, sTarget

on TestSetup
   put the short name of stack (TestGetIDERepositoryPath() & "/Extensions/community.openxtalk.plugin.oxtlite/OXTLiteFunctions.livecodescript") into sLib
   if there is not a fld "pendingEdits" of cd 1 of stack sLib then
      create fld "pendingEdits" in cd 1 of stack sLib
   end if
   put the long id of fld "pendingEdits" of cd 1 of stack sLib into sField
   put the tempname into sFolder
   create folder sFolder
   create stack "TestExternalEditorTarget"
   create button "Target" in cd 1 of stack "TestExternalEditorTarget"
   put the long id of button "Target" of cd 1 of stack "TestExternalEditorTarget" into sTarget
end TestSetup

on TestTeardown
   repeat for each line tFile in files(sFolder)
      delete file (sFolder & slash & tFile)
   end repeat
   delete folder sFolder
   delete stack "TestExternalEditorTarget"
end TestTeardown

-- as revIDEEditScriptOfObject leaves an edit: the script written to the
-- file, and the field's record of it
private command __Begin pScript, pWithCopy
   set the script of sTarget to pScript
   put pScript into url ("binfile:" & sFolder & slash & "Target.livecodescript")
   set the cFolderpath of sField to sFolder
   set the cEditingNow of sField to "Target.livecodescript"
   set the cEditTarget of sField to sTarget
   if pWithCopy then
      -- the script as the engine gives it back, as revIDEEditScriptOfObject
      -- reads it
      set the cExportedScript of sField to the script of sTarget
   else
      set the customKeys of sField to __Without(the customKeys of sField)
   end if
end __Begin

-- a script as the engine keeps it (it ends it with a return)
private function __AsKept pScript
   local tOld, tKept
   put the script of sTarget into tOld
   set the script of sTarget to pScript
   put the script of sTarget into tKept
   set the script of sTarget to tOld
   return tKept
end __AsKept

private function __Without pKeys
   filter lines of pKeys without "cExportedScript"
   return pKeys
end __Without

private function __Changed
   dispatch function "oxtExternalEditChangedInIDE" to stack sLib
   return the result
end __Changed

private function __FileThere
   return there is a file (sFolder & slash & "Target.livecodescript")
end __FileThere

on TestUnchangedInIDE
   __Begin "on mouseUp" & return & "end mouseUp", true
   TestAssert "no change in the IDE reads as unchanged", __Changed() is false
   put "on mouseUp" & return & "beep" & return & "end mouseUp" into url ("binfile:" & sFolder & slash & "Target.livecodescript")
   TestAssert "a change in the external editor alone reads as unchanged", __Changed() is false
end TestUnchangedInIDE

on TestChangedInIDE
   __Begin "on mouseUp" & return & "end mouseUp", true
   set the script of sTarget to "on mouseUp" & return & "answer 1" & return & "end mouseUp"
   TestAssert "a change in the Script Editor since the file was written is seen", __Changed() is true
   __Begin "on mouseUp" & return & "put " & quote & "CustomerID" & quote & " into x" & return & "end mouseUp", true
   set the script of sTarget to "on mouseUp" & return & "put " & quote & "customerId" & quote & " into x" & return & "end mouseUp"
   TestAssert "a change of case alone is seen", __Changed() is true
end TestChangedInIDE

on TestOldEditHasNoCopy
   -- an edit begun by an IDE without this change has nothing to compare
   -- with, and Done applies the file as it always did
   __Begin "on mouseUp" & return & "end mouseUp", false
   set the script of sTarget to "on mouseUp" & return & "answer 1" & return & "end mouseUp"
   TestAssert "an edit with no copy of the script reads as unchanged", __Changed() is false
end TestOldEditHasNoCopy

on TestApply
   local tNew
   __Begin "on mouseUp" & return & "end mouseUp", true
   put "on mouseUp" & return & "beep" & return & "end mouseUp" into tNew
   put tNew into url ("binfile:" & sFolder & slash & "Target.livecodescript")
   dispatch "oxtExternalEditApply" to stack sLib
   TestAssert "Done sets the script to the external editor's copy", the script of sTarget is __AsKept(tNew)
   TestAssert "Done deletes the file", not __FileThere()
   TestAssert "Done forgets the copy", "cExportedScript" is not among the lines of the customKeys of sField
end TestApply

on TestDiscard
   local tIDE
   __Begin "on mouseUp" & return & "end mouseUp", true
   put "on mouseUp" & return & "answer 1" & return & "end mouseUp" into tIDE
   set the script of sTarget to tIDE
   put the script of sTarget into tIDE
   put "on mouseUp" & return & "beep" & return & "end mouseUp" into url ("binfile:" & sFolder & slash & "Target.livecodescript")
   dispatch "oxtExternalEditDiscard" to stack sLib
   TestAssert "Discard leaves the script as it is in the IDE", the script of sTarget is tIDE
   TestAssert "Discard deletes the file", not __FileThere()
   TestAssert "Discard forgets the copy", "cExportedScript" is not among the lines of the customKeys of sField
   TestAssert "Discard stops the check asking again", the tResumedStack of stack sLib is empty
end TestDiscard
