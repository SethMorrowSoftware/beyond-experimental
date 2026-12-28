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
