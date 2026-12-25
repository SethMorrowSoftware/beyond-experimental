script "CoreFilesFileNames"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- What scripts get for files with names that are more than plain letters:
-- accents (written as one character or as two), other scripts, emoji,
-- spaces and signs, and names that differ only in case. These tests write
-- down what the engine does, odd answers too, so that a change to its file
-- code that would alter one shows up here.

local sFolder

on TestSetup
   TestSkipIfNot "write"
   put TestMakeFolder() into sFolder
end TestSetup

on TestTeardown
   TestRemoveFolder sFolder
end TestTeardown

-- What is in a URL, or the result when it is not empty: "(why)"
private function __Get pURL
   local tData, tResult
   put url pURL into tData
   put the result into tResult
   if tResult is not empty then
      return "(" & tResult & ")" & tData
   end if
   return tData
end __Get

-- Names, one on a line. The accents are one character each (NFC)
private function __Names
   local tNames
   put "caf" & numToCodepoint(0xE9) & ".txt" into tNames                       -- in the native characters
   put return & numToCodepoint(0x15B) & "wi" & numToCodepoint(0x119) & "ty.txt" after tNames  -- not in them
   put return & numToCodepoint(0x3A9) & numToCodepoint(0x3BB) & ".txt" after tNames   -- Greek
   put return & numToCodepoint(0x65E5) & numToCodepoint(0x672C) & ".txt" after tNames -- Japanese
   put return & numToCodepoint(0x5E9) & numToCodepoint(0x5DC) & ".txt" after tNames   -- Hebrew
   put return & "smile" & numToCodepoint(0x1F600) & ".txt" after tNames               -- two UTF-16 units
   put return & "two words.txt" after tNames
   put return & " space first.txt" after tNames
   put return & "a%20b+c&d=e.txt" after tNames
   put return & "it's (one) [two] {three}.txt" after tNames
   put return & "semi;colon,comma!@$^`~.txt" after tNames
   put return & ".begins with a dot" after tNames
   put return & "no-extension" after tNames
   put return & "many.dots.in.it.txt" after tNames
   put return & "-dash.txt" after tNames
   return tNames
end __Names

private function __NFC pText
   return normalizeText(pText, "NFC")
end __NFC

private function __NFD pText
   return normalizeText(pText, "NFD")
end __NFD

private function __EncodeUTF8 pText
   return urlEncode(textEncode(pText, "UTF-8"))
end __EncodeUTF8

private function __Accented
   return "r" & numToCodepoint(0xE9) & "sum" & numToCodepoint(0xE9) & ".txt"
end __Accented

--------------------------------------------------------------------------------

on TestNamesRoundTrip
   local tName, tCount, tPath, tLabel
   repeat for each line tName in __Names()
      add 1 to tCount
      put "name" && tCount into tLabel
      TestDiagnostic tLabel & ":" && tName
      put sFolder & slash & tName into tPath
      put tCount into url ("binfile:" & tPath)
      TestAssertIs tLabel && "written", the result, empty
      TestAssert tLabel && "is there", there is a file tPath
      TestAssertIs tLabel && "read", __Get("binfile:" & tPath), tCount
      TestAssertIs tLabel && "listed", files(sFolder), tName
      rename file tPath to (tPath & "x")
      TestAssertIs tLabel && "renamed", the result, empty
      TestAssertIs tLabel && "listed again", files(sFolder), tName & "x"
      delete file (tPath & "x")
      TestAssertIs tLabel && "deleted", the result, empty
      TestAssertIs tLabel && "gone", files(sFolder), empty
      create folder tPath
      TestAssertIs tLabel && "a folder made", the result, empty
      TestAssertIs tLabel && "a folder listed", folders(sFolder), ".." & return & tName
      set the defaultFolder to tPath
      if the platform is "android" and the number of bytes in textEncode(tName, "UTF-8") > the number of codepoints in tName then
         TestAssertBroken tLabel && "the defaultFolder", the defaultFolder is tPath, "Android's engine reads the UTF-8 of the folder it is in as native characters"
         put "in" into url "binfile:in.txt"
         TestAssertBroken tLabel && "a file in the folder", __Get("binfile:" & tPath & "/in.txt") is "in", "so a relative path in it is wrong too"
      else
         TestAssertIs tLabel && "the defaultFolder", the defaultFolder, tPath
         put "in" into url "binfile:in.txt"
         TestAssertIs tLabel && "a file in the folder", __Get("binfile:" & tPath & "/in.txt"), "in"
      end if
      delete file (tPath & "/in.txt")
      set the defaultFolder to sFolder
      delete folder tPath
      TestAssertIs tLabel && "the folder deleted", the result, empty
   end repeat
end TestNamesRoundTrip

-- The first item of the detailed files is the name, URL encoded as native
-- characters: a character that is not one of them is a question mark. In
-- the detailed-utf8 files it is encoded as UTF-8, and no name is lost.
on TestNamesInDetailedFiles
   local tName, tCount, tPath, tLabel
   repeat for each line tName in __Names()
      add 1 to tCount
      put "name" && tCount into tLabel
      put sFolder & slash & tName into tPath
      put tCount into url ("binfile:" & tPath)
      TestAssertIs tLabel && "in the detailed files", item 1 of files(sFolder, "detailed"), urlEncode(tName)
      TestAssertIs tLabel && "in the detailed-utf8 files", item 1 of files(sFolder, "detailed-utf8"), __EncodeUTF8(tName)
      TestAssertIs tLabel && "and back", textDecode(urlDecode(item 1 of files(sFolder, "detailed-utf8")), "UTF-8"), tName
      delete file tPath
   end repeat
end TestNamesInDetailedFiles

--------------------------------------------------------------------------------
-- An accented letter as one character (NFC) or as two (NFD)

on TestAccentsWrittenAsTwoCharacters
   local tName, tPath, tListed
   put __NFD(__Accented()) into tName
   put sFolder & slash & tName into tPath
   put "nfd" into url ("binfile:" & tPath)
   TestAssertIs "written", the result, empty
   TestAssertIs "read", __Get("binfile:" & tPath), "nfd"
   put files(sFolder) into tListed
   TestAssertIs "listed as it was written", tListed, tName
   TestAssertIs "the listed name opens it", __Get("binfile:" & sFolder & slash & tListed), "nfd"
   -- (the detailed files give the name as one character each)
   TestAssertIs "in the detailed files", item 1 of files(sFolder, "detailed"), urlEncode(__NFC(tName))
   TestAssertIs "in the detailed-utf8 files", item 1 of files(sFolder, "detailed-utf8"), __EncodeUTF8(__NFC(tName))
   delete file tPath
   TestAssertIs "deleted", files(sFolder), empty
end TestAccentsWrittenAsTwoCharacters

-- To macOS the two ways are one name; to Windows and Linux they are two
on TestBothWaysToWriteAnAccent
   local tNFC, tNFD
   put sFolder & slash & __NFC(__Accented()) into tNFC
   put sFolder & slash & __NFD(__Accented()) into tNFD
   put "nfc" into url ("binfile:" & tNFC)
   switch the platform
      case "MacOS"
         TestAssert "the other way is there too", there is a file tNFD
         TestAssertIs "and is the same file", __Get("binfile:" & tNFD), "nfc"
         put "nfd" into url ("binfile:" & tNFD)
         TestAssertIs "written the other way", __Get("binfile:" & tNFC), "nfd"
         TestAssertIs "there is one file", the number of lines of files(sFolder), 1
         break
      case "Win32"
      case "Linux"
         TestAssert "the other way is not there", there is no file tNFD
         put "nfd" into url ("binfile:" & tNFD)
         TestAssertIs "there are two files", the number of lines of files(sFolder), 2
         TestAssertIs "the first", __Get("binfile:" & tNFC), "nfc"
         TestAssertIs "the second", __Get("binfile:" & tNFD), "nfd"
         break
      default
         TestSkip "both ways to write an accent", the platform
   end switch
end TestBothWaysToWriteAnAccent

--------------------------------------------------------------------------------
-- Case

on TestNamesThatDifferInCase
   local tSame
   TestSkipIfNot "desktop"
   put "lower" into url ("binfile:" & sFolder & "/case.txt")
   -- the disk has the say, not the platform: a Mac's may be case sensitive
   if the platform is "Win32" then
      put true into tSame
   else
      put word 1 of shell("test -e '" & sFolder & "/CASE.TXT' && echo yes") is "yes" into tSame
   end if
   if tSame then
      TestAssert "the name in capitals is there too", there is a file (sFolder & "/CASE.TXT")
      put "upper" into url ("binfile:" & sFolder & "/CASE.TXT")
      TestAssertIs "and is the same file", __Get("binfile:" & sFolder & "/case.txt"), "upper"
      TestAssertIs "which keeps its name", files(sFolder), "case.txt"
   else
      TestAssert "the name in capitals is not there", there is no file (sFolder & "/CASE.TXT")
      put "upper" into url ("binfile:" & sFolder & "/CASE.TXT")
      TestAssertIs "there are two files", the number of lines of files(sFolder), 2
      TestAssertIs "each with its own text", __Get("binfile:" & sFolder & "/case.txt"), "lower"
   end if
end TestNamesThatDifferInCase

on TestRenameToAnotherCase
   TestSkipIfNot "desktop"
   put "c" into url ("binfile:" & sFolder & "/case.txt")
   rename file (sFolder & "/case.txt") to (sFolder & "/Case.TXT")
   TestAssertIs "a file: the result", the result, empty
   TestAssertIs "a file has the new name", files(sFolder), "Case.TXT"
   create folder (sFolder & "/folder")
   rename folder (sFolder & "/folder") to (sFolder & "/FOLDER")
   TestAssertIs "a folder: the result", the result, empty
   TestAssertIs "a folder has the new name", folders(sFolder), ".." & return & "FOLDER"
end TestRenameToAnotherCase

--------------------------------------------------------------------------------
-- Characters that are something else in a path

-- A backslash can be in a name on macOS and Linux
on TestBackslashInAName
   local tPath
   TestSkipIfNot "platform", "MacOS,Linux"
   put sFolder & "/back\slash.txt" into tPath
   put "b" into url ("binfile:" & tPath)
   TestAssertIs "written", the result, empty
   TestAssertIs "read", __Get("binfile:" & tPath), "b"
   TestAssertIs "listed", files(sFolder), "back\slash.txt"
end TestBackslashInAName

-- So can a colon, which is what the Finder shows as a slash
on TestColonInAName
   local tPath
   TestSkipIfNot "platform", "MacOS,Linux"
   put sFolder & "/co:lon.txt" into tPath
   put "c" into url ("binfile:" & tPath)
   TestAssertIs "written", the result, empty
   TestAssertIs "read", __Get("binfile:" & tPath), "c"
   TestAssertIs "listed", files(sFolder), "co:lon.txt"
   TestAssertIs "in the detailed files", item 1 of files(sFolder, "detailed"), "co%3Alon.txt"
   -- the shell sees the same name
   TestAssertIs "to the shell", word 1 of shell("ls '" & sFolder & "'"), "co:lon.txt"
   create folder (sFolder & "/fol:der")
   TestAssertIs "a folder listed", folders(sFolder), ".." & return & "fol:der"
end TestColonInAName

-- And a line feed, which makes two lines of it in the files
on TestReturnInAName
   local tPath
   TestSkipIfNot "platform", "MacOS,Linux"
   put sFolder & "/one" & return & "two.txt" into tPath
   put "r" into url ("binfile:" & tPath)
   TestAssertIs "written", the result, empty
   TestAssertIs "read", __Get("binfile:" & tPath), "r"
   TestAssertIs "listed", files(sFolder), "one" & return & "two.txt"
   TestAssertIs "one line in the detailed files", the number of lines of files(sFolder, "detailed"), 1
   TestAssertIs "in the detailed files", item 1 of files(sFolder, "detailed"), "one%0D%0Atwo.txt"
end TestReturnInAName

-- Bytes that are not UTF-8, which only Linux takes in a name: each is the
-- replacement character in the list. (One such name left the list empty.)
on TestNameThatIsNotUTF8
   local tFiles
   TestSkipIfNot "platform", "Linux"
   put "g" into url ("binfile:" & sFolder & "/good.txt")
   TestAssertIs "a file with a good name is listed", files(sFolder), "good.txt"
   get shell("cd '" & sFolder & "' && printf n > $(printf 'bad\351.txt') && ls | wc -l")
   TestAssertIs "the shell sees two files", word 1 of it, 2
   put files(sFolder) into tFiles
   sort lines of tFiles
   TestAssertIs "both are listed", tFiles, "bad" & numToCodepoint(0xFFFD) & ".txt" & return & "good.txt"
   TestAssert "the file with the good name is there", there is a file (sFolder & "/good.txt")
   get shell("cd '" & sFolder & "' && rm good.txt bad* && printf n > $(printf 'caf\303\251-\303x-\360\237\230\200\360\237')")
   TestAssertIs "good and bad in one name", files(sFolder), "caf" & numToCodepoint(0xE9) & "-" & \
         numToCodepoint(0xFFFD) & "x-" & numToCodepoint(0x1F600) & numToCodepoint(0xFFFD) & numToCodepoint(0xFFFD)
end TestNameThatIsNotUTF8

-- An engine that is given no locale, as a web server starts its programs:
-- names are UTF-8 there too. (One accent in a name left the list empty, and
-- its file could not be opened.) The names are those of an engine of its own,
-- _names-without-locale
on TestNamesWithoutALocale
   local tChild, tEngine, tOptions, tName, tLocale, tExpected
   TestSkipIfNot "platform", "Linux"
   TestSkipIf "standalone"
   put "caf" & numToCodepoint(0xE9) & "-" & numToCodepoint(0x1F600) into tName
   put "x" into url ("binfile:" & sFolder & slash & tName & ".txt")
   create folder sFolder & slash & tName
   put the effective filename of me into tChild
   set the itemDelimiter to slash
   put "_names-without-locale.livecodescript" into item -1 of tChild
   set the itemDelimiter to ":"
   -- (the address is <host>:<engine path>)
   put item 2 to -1 of the address into tEngine
   if the environment contains "command line" then put "-ui" into tOptions
   put "files:" && tName & ".txt" & return & "folders:" && ".." && tName & return & \
         "read: x" & return & "made:" && tName & ".new" & return into tExpected
   repeat for each item tLocale in "C:POSIX:C.UTF-8"
      get shell(format("LC_ALL=%s OXT_NAMES_TEST_FOLDER='%s' exec \"%s\" %s \"%s\"", \
            tLocale, sFolder, tEngine, tOptions, tChild))
      TestAssertIs "with the locale" && tLocale, textDecode(it, "UTF-8"), tExpected
   end repeat
end TestNamesWithoutALocale

-- Signs that Windows does not take in a name
on TestNamesWindowsDoesNotTake
   local tChar
   TestSkipIfNot "platform", "Win32"
   repeat for each char tChar in "<>|?*" & quote
      TestAssertIs "a file with" && tChar, __Write(sFolder & "/a" & tChar & "b.txt"), "can't open file"
      create folder (sFolder & "/a" & tChar & "b")
      TestAssertIs "a folder with" && tChar, the result, "can't create that directory"
      TestAssert "there is no file with" && tChar, there is no file (sFolder & "/a" & tChar & "b.txt")
   end repeat
   TestAssertIs "nothing was made", files(sFolder), empty
end TestNamesWindowsDoesNotTake

private function __Write pPath
   put "x" into url ("binfile:" & pPath)
   return the result
end __Write

-- Windows drops spaces and dots at the end of a name
on TestSpacesAndDotsAtTheEndOnWindows
   TestSkipIfNot "platform", "Win32"
   TestAssertIs "written with a dot after it", __Write(sFolder & "/dot."), empty
   TestAssertIs "written with a space after it", __Write(sFolder & "/space "), empty
   TestAssertIs "listed", files(sFolder), "dot" & return & "space"
   TestAssert "with the dot it is there", there is a file (sFolder & "/dot.")
   TestAssert "and without it", there is a file (sFolder & "/dot")
end TestSpacesAndDotsAtTheEndOnWindows

on TestSpacesAndDotsAtTheEnd
   TestSkipIfNot "platform", "MacOS,Linux"
   TestAssertIs "written with a dot after it", __Write(sFolder & "/dot."), empty
   TestAssertIs "listed with it", files(sFolder), "dot."
   delete file (sFolder & "/dot.")
   TestAssertIs "written with a space after it", __Write(sFolder & "/space "), empty
   TestAssertIs "listed with the space", files(sFolder), "space "
end TestSpacesAndDotsAtTheEnd

-- "name:stream" is a second stream of a file on Windows (NTFS)
on TestColonIsAStreamOnWindows
   TestSkipIfNot "platform", "Win32"
   TestAssertIs "written", __Write(sFolder & "/file.txt:more"), empty
   TestAssertIs "read", __Get("binfile:" & sFolder & "/file.txt:more"), "x"
   TestAssertIs "the file itself is listed", files(sFolder), "file.txt"
   TestAssertIs "and has nothing in it", __Get("binfile:" & sFolder & "/file.txt"), empty
end TestColonIsAStreamOnWindows

--------------------------------------------------------------------------------
-- url file: does not decode the path

on TestPercentSignsInAURL
   put "p" into url ("binfile:" & sFolder & "/a b.txt")
   TestAssertIs "%20 is not a space", __Get("binfile:" & sFolder & "/a%20b.txt"), "(can't open file)"
   put "q" into url ("binfile:" & sFolder & "/a%20b.txt")
   TestAssertIs "it is itself", files(sFolder) contains "a%20b.txt", true
   TestAssertIs "and the space is a space", __Get("binfile:" & sFolder & "/a b.txt"), "p"
end TestPercentSignsInAURL
