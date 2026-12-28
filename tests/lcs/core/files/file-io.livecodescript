script "CoreFileIO"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2016 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

on TestReadForFixedEof
   local tFile
   put tempName() into tFile
   put "hello world" into url ("binfile:" & tFile)
   
   local tResult
   open file tFile for binary read
   read from file tFile for 16284 bytes
   put the result into tResult
   close file tFile

   TestAssert "reading past end of file returns eof", tResult is "eof"
end TestReadForFixedEof

on TestImportEPS
   local tStackPath
   
   put the filename of this stack into tStackPath
   
   set the itemDel to "/"
   
   put item 1 to -2 of tStackPath into tStackPath
   
   set the defaultFolder to tStackPath
   
   import eps from file "icon_android.eps"
   
   TestAssert "eps object created", there is an eps 1
 end TestImportEPS 

-- Open, read, write, export, encrypt, decrypt and go empty the result before they
-- work out their parameters. Scripts put it into a variable first, or get nothing
on TestTheResultIsEmptyInAParameter
   local tFile, tResult, tWritten
   put tempName() into tFile
   open file tFile for write
   _Return "x"
   write "<" & the result & ">" to file tFile
   put the result into tResult
   close file tFile
   put url ("file:" & tFile) into tWritten
   TestAssertIs "write", tWritten, "<>"
   TestAssertIs "the result of write", tResult, empty

   open file tFile for read
   _Return tFile
   read from file (the result) until eof
   put the result into tResult
   close file tFile
   delete file tFile
   TestAssertIs "read", tResult, "file is not open for read"
end TestTheResultIsEmptyInAParameter

private command _Return pWhat
   return pWhat
end _Return

-- An emoji is two units of a text, and so are a letter and an accent that stands alone in
-- it. In the encoding of the system each such pair is one character, or a question mark.
-- A write took as many as there are units, so bytes of the engine's memory that were
-- behind the text went into the file
on TestWriteOfCharactersOfSeveralUnits
   local tFile, tText, tWanted, tBytes
   repeat 40
      put "a" & numToCodepoint(0x1F600) & "e" & numToCodepoint(0x0301) after tText
      put "a?" & textEncode(numToCodepoint(0xE9), "native") after tWanted
   end repeat
   put tempName() into tFile

   open file tFile for text write
   write tText to file tFile
   close file tFile
   put url ("binfile:" & tFile) into tBytes["text"]

   open file tFile for write
   write tText to file tFile
   close file tFile
   put url ("binfile:" & tFile) into tBytes["no encoding"]

   open file tFile for binary write
   write tText to file tFile
   write "end" to file tFile
   close file tFile
   put url ("binfile:" & tFile) into tBytes["binary"]

   open file tFile for text update
   write tText to file tFile at eof
   close file tFile
   put url ("binfile:" & tFile) into tBytes["at eof"]

   open file tFile for "UTF-8" text write
   write tText to file tFile
   close file tFile
   put url ("binfile:" & tFile) into tBytes["UTF-8"]
   delete file tFile

   TestAssert "text", tBytes["text"] is tWanted
   TestAssert "no encoding named", tBytes["no encoding"] is tWanted
   TestAssert "binary", tBytes["binary"] is tWanted & "end"
   TestAssert "at eof", tBytes["at eof"] is tWanted & "end" & tWanted
   TestAssert "UTF-8", tBytes["UTF-8"] is textEncode(tText, "UTF-8")
end TestWriteOfCharactersOfSeveralUnits

-- An open file that something else makes shorter: this script, or another program. The
-- engine ended when it read behind the new end (with a bus error, on Linux and on a Mac)
on TestReadFromAFileThatBecameShorter
   -- (Windows does not let a file become shorter that is open for reading)
   TestSkipIfNot "platform", "MacOS,Linux"
   local tFile, tLong, tFrom, tBytes, tResult
   repeat with tLine = 1 to 20000
      put "line" && tLine & return after tLong
   end repeat
   put tempName() into tFile

   put "until eof,for,until,at,at the end" into tFrom
   repeat for each item tHow in tFrom
      put tLong into url ("binfile:" & tFile)
      open file tFile for binary read
      read from file tFile for 1 line
      put it into tBytes["first" && tHow]
      put byte 1 to 12000 of tLong into url ("binfile:" & tFile)
      switch tHow
         case "until eof"
            read from file tFile until eof
            break
         case "for"
            read from file tFile for 100000 bytes
            break
         case "until"
            read from file tFile until "line 19999"
            break
         case "at"
            read from file tFile at 11991 for 100 bytes
            break
         case "at the end"
            -- (the file is as long as it was when it was opened)
            read from file tFile at -20 for 10 bytes
            break
      end switch
      put it into tBytes[tHow]
      put the result into tResult[tHow]
      close file tFile
   end repeat
   delete file tFile

   repeat for each item tHow in tFrom
      TestAssertIs tHow & ": the line before", tBytes["first" && tHow], "line 1" & return
      TestAssertIs tHow & ": the result", tResult[tHow], "eof"
   end repeat
   TestAssert "until eof: what is left", tBytes["until eof"] is byte 8 to 12000 of tLong
   TestAssert "for: what is left", tBytes["for"] is byte 8 to 12000 of tLong
   TestAssert "until: what is left", tBytes["until"] is byte 8 to 12000 of tLong
   TestAssert "at: what is left", tBytes["at"] is byte 11991 to 12000 of tLong
   TestAssertIs "at the end: nothing is left", tBytes["at the end"], empty
end TestReadFromAFileThatBecameShorter

-- An open file is as long as it was when it was opened, and each read finds what is in it
-- at that moment. (Files were mapped into memory on Linux and on a Mac. They are read now,
-- some bytes ahead, and of those none may be left for the next command)
on TestReadFromAFileThatIsWrittenMeanwhile
   -- (Windows lets nobody write a file that is open for reading as a whole)
   TestSkipIfNot "platform", "MacOS,Linux"
   local tFile, tSeen
   put tempName() into tFile
   put "one,two,three," into url ("binfile:" & tFile)
   open file tFile for binary read
   read from file tFile until comma
   put it into tSeen[1]
   put "ONE,TWO,THREE,FOUR," into url ("binfile:" & tFile)
   read from file tFile until comma
   put it into tSeen[2]
   read from file tFile at 1 until comma
   put it into tSeen[3]
   read from file tFile until eof
   put it into tSeen[4]
   close file tFile
   open file tFile for binary read
   read from file tFile until eof
   put it into tSeen[5]
   close file tFile
   delete file tFile

   TestAssertIs "before", tSeen[1], "one,"
   TestAssertIs "the next one", tSeen[2], "TWO,"
   TestAssertIs "the first one again", tSeen[3], "ONE,"
   TestAssertIs "up to its end of then", tSeen[4], "TWO,THREE,"
   TestAssertIs "opened again", tSeen[5], "ONE,TWO,THREE,FOUR,"
end TestReadFromAFileThatIsWrittenMeanwhile

-- Reads of all sizes that follow each other, over the ends of what is read ahead (4096
-- bytes), give what is in the file, one after the other
on TestReadsOfAllSizes
   local tFile, tAll, tJoined, tAt, tSize, tWrong
   repeat with tNumber = 1 to 9000
      put binaryEncode("N", tNumber * 2654435 mod 4294967296) after tAll
   end repeat
   put tempName() into tFile
   put tAll into url ("binfile:" & tFile)
   open file tFile for binary read
   repeat for each item tSize in "1,3,4091,1,1,4095,4096,4097,2,8192,1,5000,40000"
      read from file tFile for tSize bytes
      put it after tJoined
   end repeat
   repeat for each item tAt in "1,4096,4097,8000,20000,35990,36000"
      repeat for each item tSize in "1,2,97,4096,5000"
         read from file tFile at tAt for tSize bytes
         if it is not byte tAt to tAt + tSize - 1 of tAll then put tAt & "/" & tSize & space after tWrong
         read from file tFile for 3 bytes
         if it is not byte tAt + tSize to tAt + tSize + 2 of tAll then put tAt & "/" & tSize & "+ " after tWrong
      end repeat
   end repeat
   close file tFile
   delete file tFile
   TestAssert "one after the other", tJoined is tAll
   TestAssertIs "from a place on", tWrong, empty
end TestReadsOfAllSizes
