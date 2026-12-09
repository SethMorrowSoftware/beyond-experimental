script "CoreFilesTextLineEndings"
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
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

The textLineEndings, "default" unless a script sets it, is the line ending
that text written to a file (put into a "file:" URL, write to a file opened
for text) or to a process opened for text ends each line with. "default" is
what it always was: CR on macOS, CR LF on Windows, LF on Linux. "lf", "cr"
and "crlf" are that ending on every platform. Binary writes and reading
text are as they were.
*/

local sFile

on TestSetup
   put specialFolderPath("temporary") & "/oxt-text-line-endings-" & \
         the milliseconds & ".txt" into sFile
end TestSetup

on TestTeardown
   set the textLineEndings to "default"
   if there is a file sFile then
      delete file sFile
   end if
end TestTeardown

-- The bytes the platform has always written for a line break in text
private function _LegacyEnding
   switch the platform
      case "MacOS"
         return numToChar(13)
      case "Win32"
         return numToChar(13) & numToChar(10)
      default
         return numToChar(10)
   end switch
end _LegacyEnding

private function _Bytes
   return url ("binfile:" & sFile)
end _Bytes

private command _PutText pText
   put pText into url ("file:" & sFile)
end _PutText

private command _WriteText pText
   open file sFile for text write
   write pText to file sFile
   close file sFile
end _WriteText

on TestTextLineEndingsProperty
   TestAssert "the textLineEndings is default unless set", \
         the textLineEndings is "default"
   repeat for each item tValue in "lf,cr,crlf,default"
      set the textLineEndings to tValue
      TestAssert "it can be set to" && tValue, the textLineEndings is tValue
   end repeat

   local tError
   set the textLineEndings to "lf"
   try
      set the textLineEndings to "sometimes"
   catch tError
   end try
   TestAssert "a value it does not know is refused", tError is not empty
   TestAssert "and the property is as it was", the textLineEndings is "lf"
end TestTextLineEndingsProperty

on TestDefaultWritesAsBefore
   TestSkipIfNot "write"
   _PutText "a" & return & "b" & return
   TestAssert "put into a file: URL writes the platform's legacy ending", \
         _Bytes() is "a" & _LegacyEnding() & "b" & _LegacyEnding()
   _WriteText "c" & return & "d"
   TestAssert "write to a file opened for text writes it too", \
         _Bytes() is "c" & _LegacyEnding() & "d"
end TestDefaultWritesAsBefore

on TestLFWritesLF
   TestSkipIfNot "write"
   set the textLineEndings to "lf"
   _PutText "a" & return & "b" & return
   TestAssert "put into a file: URL writes LF", \
         _Bytes() is "a" & numToChar(10) & "b" & numToChar(10)
   _WriteText "c" & return & "d"
   TestAssert "write to a file opened for text writes LF", \
         _Bytes() is "c" & numToChar(10) & "d"
end TestLFWritesLF

on TestCRLFWritesCRLF
   TestSkipIfNot "write"
   set the textLineEndings to "crlf"
   _PutText "a" & return & "b"
   TestAssert "put into a file: URL writes CR LF", \
         _Bytes() is "a" & numToChar(13) & numToChar(10) & "b"
   _WriteText "c" & return & "d"
   TestAssert "write to a file opened for text writes CR LF", \
         _Bytes() is "c" & numToChar(13) & numToChar(10) & "d"
end TestCRLFWritesCRLF

on TestCRWritesCR
   TestSkipIfNot "write"
   set the textLineEndings to "cr"
   _PutText "a" & return & "b"
   TestAssert "put into a file: URL writes CR", \
         _Bytes() is "a" & numToChar(13) & "b"
end TestCRWritesCR

on TestBinaryAndReadingAsBefore
   TestSkipIfNot "write"
   set the textLineEndings to "crlf"
   put "a" & numToChar(10) & "b" into url ("binfile:" & sFile)
   TestAssert "binfile: writes the bytes it is given", \
         _Bytes() is "a" & numToChar(10) & "b"

   -- Reading text takes any of the three endings, whatever the property
   put "a" & numToChar(13) & numToChar(10) & "b" & numToChar(13) & "c" & \
         numToChar(10) & "d" into url ("binfile:" & sFile)
   set the textLineEndings to "lf"
   TestAssert "reading text is as it was", \
         url ("file:" & sFile) is "a" & return & "b" & return & "c" & return & "d"
end TestBinaryAndReadingAsBefore

-- Text written to a process opened for text takes it too
on TestProcessWritesChosenEnding
   TestSkipIfNot "platform", "MacOS,Linux"
   local tProcess
   put "/bin/sh -c" && quote & "cat > '" & sFile & "'" & quote into tProcess
   set the textLineEndings to "lf"
   open process tProcess for text write
   write "a" & return & "b" & return to process tProcess
   close process tProcess
   local tWaited
   repeat with tWaited = 1 to 50
      if _Bytes() is not empty then exit repeat
      wait 100 milliseconds with messages
   end repeat
   TestAssert "a process opened for text gets LF", \
         _Bytes() is "a" & numToChar(10) & "b" & numToChar(10)
end TestProcessWritesChosenEnding

-- The name is no keyword: a custom property, a variable and a handler of
-- that name are as they were
on TestTextLineEndingsNameAsBefore
   local tButton
   create button "OXTTextLineEndingsProbe"
   put it into tButton
   set the textLineEndings of tButton to "mine"
   TestAssert "the textLineEndings of an object is its custom property", \
         the textLineEndings of tButton is "mine"
   TestAssert "and the global one is apart from it", \
         the textLineEndings is "default"
   delete tButton

   local textLineEndings
   put 1 into textLineEndings
   add 1 to textLineEndings
   TestAssert "a variable of that name is a variable", textLineEndings is 2
end TestTextLineEndingsNameAsBefore
