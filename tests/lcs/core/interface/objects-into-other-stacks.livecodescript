script "CoreInterfaceObjectsIntoOtherStacks"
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
"copy" and "cut" of objects to a card, a group or a stack, and "save" in the
formats that a stack's file can have.
*/

local sFolder

on TestSetup
   put empty into sFolder
   create stack "IntoOther"
   create stack "IntoSource"
   set the defaultStack to "IntoSource"
   create button "A"
   create card
   create group "G"
   go to card 1
end TestSetup

on TestTearDown
   repeat for each item tName in "IntoSource,IntoOther"
      if there is a stack tName then
         delete stack tName
      end if
   end repeat
   if sFolder is not empty then
      TestRemoveFolder sFolder
   end if
end TestTearDown

on TestCopyIntoACardAGroupAndAStack
   local tNew
   set the defaultStack to "IntoSource"
   copy button "A" to card 2
   put it into tNew
   TestAssertIs "to a card", the number of buttons of card 2, 1
   TestAssertIs "it names the new one", the short name of tNew & "," & the number of the owner of tNew, "A,2"
   copy button "A" to group "G" of card 2
   put it into tNew
   TestAssertIs "to a group", the short name of the owner of tNew, "G"
   copy button "A" to stack "IntoOther"
   TestAssertIs "to a stack: on its card", the number of buttons of card 1 of stack "IntoOther", 1
   copy card 2 to stack "IntoOther"
   TestAssertIs "a card to a stack", the number of cards of stack "IntoOther", 2
   TestAssertIs "with what is on it", the number of buttons of card 2 of stack "IntoOther", 2
   TestAssertIs "the first one is still there", the number of buttons of card 1, 1
end TestCopyIntoACardAGroupAndAStack

on TestCutIntoAStack
   -- (sounds and films go to the other stack. The engine does nothing with
   -- anything else, and the dictionary knows no "cut ... to")
   local tFile, tSound
   set the defaultStack to "IntoSource"
   put TestMakeFolder() into sFolder
   put sFolder & "/click.wav" into tFile
   put "RIFF" & binaryEncode("i", 44) & "WAVEfmt " & binaryEncode("issiiss", 16, 1, 1, 8000, 8000, 1, 8) & \
         "data" & binaryEncode("i", 8) into tSound
   repeat 8 times
      put numToByte(128) after tSound
   end repeat
   put tSound into url ("binfile:" & tFile)
   import audioClip from file tFile
   TestAssertIs "it is here", the number of audioClips of stack "IntoSource", 1
   cut audioClip 1 of stack "IntoSource" to stack "IntoOther"
   TestAssertIs "it is gone here", the number of audioClips of stack "IntoSource", 0
   TestAssertIs "it is there", the number of audioClips of stack "IntoOther", 1

   cut button "A" to stack "IntoOther"
   TestAssertIs "a button stays", the number of buttons of card 1 of stack "IntoSource" & "," & \
         the number of buttons of card 1 of stack "IntoOther", "1,0"
end TestCutIntoAStack

on TestCopyWhereItCannotGo
   local tError
   set the defaultStack to "IntoSource"
   try
      copy card 1 to card 2
   catch tError
   end try
   TestAssert "a card on a card", TestErrorMatches(tError, "EE_CLIPBOARD_BADDEST")
   put empty into tError
   try
      copy button "A" to button "A"
   catch tError
   end try
   TestAssert "a button on a button", TestErrorMatches(tError, "EE_CLIPBOARD_BADDEST")
end TestCopyWhereItCannotGo

private function __BeginningOfFile pFile
   return char 1 to 8 of url ("binfile:" & pFile)
end __BeginningOfFile

on TestSaveInAFormat
   local tFile
   put TestMakeFolder() into sFolder
   put sFolder & "/saved.oxtstack" into tFile
   save stack "IntoSource" as tFile with newest format
   TestAssert "the newest", __BeginningOfFile(tFile) begins with "REVO"
   repeat for each item tFormat in "7.0,5.5,2.7"
      save stack "IntoSource" as tFile with format tFormat
      TestAssertIs "format" && tFormat, __BeginningOfFile(tFile), "REVO" & replaceText(tFormat, "\.", empty) & "00"
   end repeat
end TestSaveInAFormat
