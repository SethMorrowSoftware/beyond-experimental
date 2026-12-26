script "CoreFilesStackObjects"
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

-- Every property of every kind of object comes back from a stack file, in each
-- format that the engine writes, or is on the list of what that format does not
-- keep, which says what comes back in its place. The stack and the list are those
-- of lcs-input-files/stack-with-everything.livecodescript. (stack-formats has
-- the custom properties and the compact text of old files.)

local sFiles

on TestSetup
   start using stack TestGetInputFile("stack-with-everything.livecodescript")
end TestSetup

on TestTearDown
   local tFile
   if there is a stack "Everything" then
      delete stack "Everything"
   end if
   repeat for each element tFile in sFiles
      if there is a file tFile then
         delete file tFile
      end if
   end repeat
   put empty into sFiles
   stop using stack "StackWithEverything"
end TestTearDown

-- A file to save a stack in, deleted after the test
private function _TempFile
   local tFile
   put the tempName into tFile
   put tFile into sFiles[the number of elements of sFiles + 1]
   return tFile
end _TempFile

-- What the stack in the file pFile has. With another file, pSaveAs, the stack is
-- saved there again in the format of pFormat. Nothing when it cannot be read.
private function _Read pFile, pSaveAs, pFormat
   local tName, tHas, tError
   lock messages
   try
      put the short name of stack pFile into tName
      put WhatAStackHas(tName) into tHas
      if pSaveAs is not empty then
         save stack tName as pSaveAs with format pFormat
      end if
      delete stack tName
   catch tError
      TestDiagnostic "reading it:" && line 1 of tError
   end try
   unlock messages
   return tHas
end _Read

private function _Bytes pFile
   return URL ("binfile:" & pFile)
end _Bytes

private command _Diagnose pLines
   local tLine
   repeat for each line tLine in line 1 to 40 of pLines
      TestDiagnostic tLine
   end repeat
end _Diagnose

-- Says pWhat of a list of differences, which has to be empty
private command _NoneOf pWhat, pLines
   _Diagnose pLines
   TestAssert pWhat, pLines is empty
end _NoneOf

private command _TestFormat pFormat
   local tMade, tChanged, tRead, tAgain, tFirst, tSecond, tThird
   local tNotKept, tNothing, tKind, tProperty, tBack, tKept
   get MakeStackWithEverything("Everything", TestGetInputFilesFolder())
   put WhatAStackHas("Everything") into tMade
   put _TempFile() into tFirst
   save stack "Everything" as tFirst with format pFormat
   TestAssertIs "a stack with everything is saved in the format of" && pFormat, the result, empty
   put WhatDiffers("8.1", tMade, WhatAStackHas("Everything"), tNothing) into tChanged
   if pFormat is "2.4" then
      _Diagnose tChanged
      TestAssertBroken "it is as it was before", tChanged is empty, "saving in this format changes the ink of cards"
   else
      _NoneOf "it is as it was before", tChanged
   end if
   delete stack "Everything"

   put _TempFile() into tSecond
   put _Read(tFirst, tSecond, pFormat) into tRead
   put WhatAFileDoesNotKeep(pFormat) into tNotKept
   _NoneOf "it comes back from the file, but for what the format does not keep", \
         WhatDiffers(pFormat, tMade, tRead, tNotKept)
   repeat for each key tKind in tNotKept
      repeat for each key tProperty in tNotKept[tKind]
         repeat for each key tBack in tNotKept[tKind][tProperty]
            if tNotKept[tKind][tProperty][tBack] then
               put "no" && tKind && "came back with the" && tProperty && tBack & return after tKept
            end if
         end repeat
      end repeat
   end repeat
   _NoneOf "all that is said not to be kept is not", tKept

   -- What came from a file is saved as it was read, and then to the same bytes.
   put _TempFile() into tThird
   put _Read(tSecond, tThird, pFormat) into tAgain
   if pFormat is "5.5" then
      TestAssertBroken "saved again, it can be read", tAgain is an array, "text with metadata damages the file"
      exit _TestFormat
   end if
   TestAssert "saved again, it can be read", tAgain is an array
   _NoneOf "and comes back the same", WhatDiffers("8.1", tRead, tAgain, tNothing)
   TestAssert "saved a third time, the file is the same", _Bytes(tThird) is _Bytes(tSecond)
end _TestFormat

on TestEverythingIsThere
   -- (an image and the one with everything have a file that isn't there)
   local tLine
   put "filename=no such picture.png of image: could not open image" & return into tLine
   TestAssertIs "all that the stack is to have is there", \
         MakeStackWithEverything("Everything", TestGetInputFilesFolder()), tLine & tLine
end TestEverythingIsThere

on TestFormat2_4
   _TestFormat "2.4"
end TestFormat2_4

on TestFormat2_7
   _TestFormat "2.7"
end TestFormat2_7

on TestFormat5_5
   _TestFormat "5.5"
end TestFormat5_5

on TestFormat7_0
   _TestFormat "7.0"
end TestFormat7_0

on TestFormat8_0
   _TestFormat "8.0"
end TestFormat8_0

on TestFormat8_1
   _TestFormat "8.1"
end TestFormat8_1
