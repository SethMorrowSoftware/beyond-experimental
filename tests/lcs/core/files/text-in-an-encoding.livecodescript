script "CoreFilesTextInAnEncoding"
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
Text files that are opened with an encoding, and read a line, a word or a letter at a time.
(Files that are read as they are, are in file-reading, and the line endings of text that is
read as a whole in text-line-endings.)
*/

local sFolder

constant kEncodings = "UTF-8,UTF-16,UTF-16LE,UTF-16BE,UTF-32,UTF-32LE,UTF-32BE"

on TestSetup
   TestSkipIfNot "write"
   put TestMakeFolder() into sFolder
end TestSetup

on TestTeardown
   if sFolder is not empty then TestRemoveFolder sFolder
end TestTeardown

-- pText with a / for each return, and the number of what is not ASCII: <1F600>
private function __Spelled pText
   local tPoint, tSpelled
   repeat for each codepoint tPoint in pText
      if tPoint is return then
         put "/" after tSpelled
      else if codepointToNum(tPoint) < 32 or codepointToNum(tPoint) > 126 then
         put "<" & baseConvert(codepointToNum(tPoint), 10, 16) & ">" after tSpelled
      else
         put tPoint after tSpelled
      end if
   end repeat
   return tSpelled
end __Spelled

-- What "read from file ... pHow" gives, pTimes times one after the other, when the file
-- has pBytes and is opened for pEncoding: each in brackets, with the result after it
private function __ReadBytes pBytes, pEncoding, pHow, pTimes
   local tFile, tResult, tSaid
   put sFolder & "/text.txt" into tFile
   put pBytes into url ("binfile:" & tFile)
   open file tFile for pEncoding text read
   repeat pTimes times
      do "read from file tFile" && pHow & return & "put the result into tResult"
      put "[" & __Spelled(it) & "]" & tResult after tSaid
   end repeat
   close file tFile
   return tSaid
end __ReadBytes

private function __Read pText, pEncoding, pHow, pTimes
   return __ReadBytes(textEncode(pText, pEncoding), pEncoding, pHow, pTimes)
end __Read

--------------------------------------------------------------------------------
-- Lines

-- (The constant cr is a line feed, as return is)
private function __CR
   return numToChar(13)
end __CR

-- A line, two lines, up to a return, and all of it
private function __Lines pText, pEncoding
   return __Read(pText, pEncoding, "for 1 line", 4) && \
         __Read(pText, pEncoding, "for 2 lines", 3) && \
         __Read(pText, pEncoding, "until return", 4) && \
         __Read(pText, pEncoding, "until eof", 2)
end __Lines

on TestLinesInEachEncoding
   local tEncoding, tExpected
   put "[one/][two/][three]eof[]eof [one/two/][three]eof[]eof" && \
         "[one/][two/][three]eof[]eof [one/two/three]eof[]eof" into tExpected
   repeat for each item tEncoding in kEncodings
      TestAssertIs tEncoding & ", lines that end in LF", \
            __Lines("one" & lf & "two" & lf & "three", tEncoding), tExpected
      TestAssertIs tEncoding & ", in CR", \
            __Lines("one" & __CR() & "two" & __CR() & "three", tEncoding), tExpected
      -- (Only the first byte of what follows a CR was read, in every encoding: in UTF-16
      -- and UTF-32 the rest of the text then was other letters)
      TestAssertIs tEncoding & ", in CR LF", \
            __Lines("one" & crlf & "two" & crlf & "three", tEncoding), tExpected
   end repeat
end TestLinesInEachEncoding

on TestLineEndsAtTheEnd
   local tEncoding
   repeat for each item tEncoding in kEncodings
      TestAssertIs tEncoding & ", LF CR, CR LF and no line after it", \
            __Read("one" & lf & __CR() & "two" & crlf, tEncoding, "for 1 line", 4), "[one/][/][two/][]eof"
      TestAssertIs tEncoding & ", a CR at the end", \
            __Read("one" & __CR(), tEncoding, "for 1 line", 2), "[one/][]eof"
      TestAssertIs tEncoding & ", empty lines", \
            __Read(crlf & __CR() & crlf & "x", tEncoding, "for 1 line", 4), "[/][/][/][x]eof"
      TestAssertIs tEncoding & ", an empty file", \
            __Read(empty, tEncoding, "for 1 line", 2), "[]eof[]eof"
   end repeat
end TestLineEndsAtTheEnd

-- What follows a CR is given back, whatever its bytes are
private function __Accented
   return numToCodepoint(0xE9)
end __Accented

on TestLinesThatBeginWithOtherLetters
   local tEncoding
   repeat for each item tEncoding in "native," & kEncodings
      TestAssertIs tEncoding & ", an accented letter after a CR", \
            __Read("one" & __CR() & __Accented() & "t" & __CR() & "z", tEncoding, "for 1 line", 4), \
            "[one/][<E9>t/][z]eof[]eof"
      TestAssertIs tEncoding & ", the last letter of all", \
            __Read("one" & __CR() & __Accented(), tEncoding, "for 1 line", 3), "[one/][<E9>]eof[]eof"
      if tEncoding is not "native" then
         TestAssertIs tEncoding & ", an emoji after a CR", \
               __Read("one" & __CR() & __Emoji() & "t" & __CR() & "z", tEncoding, "for 1 line", 4), \
               "[one/][<1F600>t/][z]eof[]eof"
      end if
   end repeat
end TestLinesThatBeginWithOtherLetters

-- Where a line ends in CR, what follows it has been read as well, and is given back: it is
-- not in what is read at another place, and what is written goes to where the next line
-- starts
on TestAnotherPlaceAfterALine
   local tFile, tEncoding, tSaid
   put sFolder & "/lines.txt" into tFile
   repeat for each item tEncoding in "native," & kEncodings
      put textEncode("one" & __CR() & "two" & __CR() & "three", tEncoding) into url ("binfile:" & tFile)
      open file tFile for tEncoding text update
      read from file tFile for 1 line
      put "[" & __Spelled(it) & "]" into tSaid
      read from file tFile at 1 for 1 line
      put "[" & __Spelled(it) & "]" after tSaid
      read from file tFile for 1 line
      put "[" & __Spelled(it) & "]" after tSaid
      write "X" to file tFile
      read from file tFile for 1 line
      put "[" & __Spelled(it) & "]" after tSaid
      close file tFile
      TestAssertIs tEncoding & ", what is read", tSaid, "[one/][one/][two/][hree]"
      TestAssertIs tEncoding & ", what is written", url ("binfile:" & tFile), \
            textEncode("one" & __CR() & "two" & __CR() & "Xhree", tEncoding)
   end repeat
end TestAnotherPlaceAfterALine

--------------------------------------------------------------------------------
-- Letters: one, two, three and four bytes in UTF-8, and two units in UTF-16

private function __Emoji
   return numToCodepoint(0x1F600)
end __Emoji

on TestCodepointsInEachEncoding
   local tText, tEncoding
   put "a" & numToCodepoint(0xE9) & numToCodepoint(0x4E2D) & __Emoji() & "z" into tText
   repeat for each item tEncoding in kEncodings
      TestAssertIs tEncoding & ", one at a time", __Read(tText, tEncoding, "for 1 codepoint", 6), \
            "[a][<E9>][<4E2D>][<1F600>][z][]eof"
      TestAssertIs tEncoding & ", two at a time", __Read(tText, tEncoding, "for 2 codepoints", 4), \
            "[a<E9>][<4E2D><1F600>][z]eof[]eof"
      TestAssertIs tEncoding & ", all of them", __Read(tText, tEncoding, "until eof", 2), \
            "[a<E9><4E2D><1F600>z]eof[]eof"
   end repeat
end TestCodepointsInEachEncoding

-- A line that began with an emoji crashed the engine, and a word with one was read for ever
private command __AssertEmojiReads pWhere, pText, pLines, pWords, pUntil
   local tEncoding
   repeat for each item tEncoding in kEncodings
      TestAssertIs tEncoding & ", an emoji" && pWhere & ": lines", \
            __Read(pText, tEncoding, "for 1 line", 3), pLines
      TestAssertIs tEncoding & ", an emoji" && pWhere & ": words", \
            __Read(pText, tEncoding, "for 1 word", 3), pWords
      TestAssertIs tEncoding & ", an emoji" && pWhere & ": until a letter", \
            __Read(pText, tEncoding, "until" && quote & "e" & quote, 3), pUntil
   end repeat
end __AssertEmojiReads

on TestEmojiFirst
   __AssertEmojiReads "first", __Emoji() & "one two" & lf & "three" & lf & "four", \
         "[<1F600>one two/][three/][four]eof", "[<1F600>one ][two/][three/]", \
         "[<1F600>one][ two/thre][e]"
end TestEmojiFirst

on TestEmojiBetween
   __AssertEmojiReads "between words", "one" && __Emoji() && "two" & lf & "three" & lf & "four", \
         "[one <1F600> two/][three/][four]eof", "[one ][<1F600> ][two/]", \
         "[one][ <1F600> two/thre][e]"
end TestEmojiBetween

on TestEmojiLast
   __AssertEmojiReads "at the end of a line", "one two" & __Emoji() & lf & "three" & lf & "four", \
         "[one two<1F600>/][three/][four]eof", "[one ][two<1F600>/][three/]", \
         "[one][ two<1F600>/thre][e]"
end TestEmojiLast

-- A char can be more than one codepoint, so the one after it is read to see where the char
-- ends. It is given back: each read lost it.
on TestCharsInEachEncoding
   local tEncoding, tText
   put "abcde" & numToCodepoint(0x301) & "f" into tText
   repeat for each item tEncoding in kEncodings
      TestAssertIs tEncoding & ", the first three", __Read(tText, tEncoding, "for 3 chars", 1), "[abc]"
      TestAssertIs tEncoding & ", one at a time", \
            __Read(tText, tEncoding, "for 1 char", 7), "[a][b][c][d][e<301>][f][]eof"
      TestAssertIs tEncoding & ", two at a time", \
            __Read(tText, tEncoding, "for 2 chars", 4), "[ab][cd][e<301>f][]eof"
      TestAssertIs tEncoding & ", more than there are", \
            __Read(tText, tEncoding, "for 9 chars", 2), "[abcde<301>f]eof[]eof"
      TestAssertIs tEncoding & ", the only one", __Read("x", tEncoding, "for 1 char", 2), "[x][]eof"
   end repeat
end TestCharsInEachEncoding

-- (In UTF-16 the colour of the skin was a char of its own, of which a half was lost)
on TestCharsOfSeveralCodepoints
   local tEncoding, tText
   put "a" & __Emoji() & numToCodepoint(0x1F44D) & numToCodepoint(0x1F3FD) & \
         numToCodepoint(0x4E2D) & "z" into tText
   repeat for each item tEncoding in kEncodings
      TestAssertIs tEncoding & ", one at a time", __Read(tText, tEncoding, "for 1 char", 7), \
            "[a][<1F600>][<1F44D><1F3FD>][<4E2D>][z][]eof[]eof"
      TestAssertIs tEncoding & ", two at a time", __Read(tText, tEncoding, "for 2 chars", 4), \
            "[a<1F600>][<1F44D><1F3FD><4E2D>][z]eof[]eof"
   end repeat
end TestCharsOfSeveralCodepoints

-- Some letters, and then the rest of the line: the letter between them was missing
on TestOtherReadsAfterChars
   local tFile, tEncoding, tSaid, tHow
   put sFolder & "/letters.txt" into tFile
   repeat for each item tEncoding in kEncodings
      put textEncode("id" & __Emoji() & "name one" & lf & "two", tEncoding) into url ("binfile:" & tFile)
      repeat for each item tHow in "for 1 line,for 1 word,until return,for 1 codepoint,until eof"
         open file tFile for tEncoding text read
         read from file tFile for 2 chars
         put "[" & __Spelled(it) & "]" into tSaid
         do "read from file tFile" && tHow
         put "[" & __Spelled(it) & "]" after tSaid
         close file tFile
         switch tHow
            case "for 1 word"
               TestAssertIs tEncoding & "," && tHow, tSaid, "[id][<1F600>name ]"
               break
            case "for 1 codepoint"
               TestAssertIs tEncoding & "," && tHow, tSaid, "[id][<1F600>]"
               break
            case "until eof"
               TestAssertIs tEncoding & "," && tHow, tSaid, "[id][<1F600>name one/two]"
               break
            default
               TestAssertIs tEncoding & "," && tHow, tSaid, "[id][<1F600>name one/]"
         end switch
      end repeat
   end repeat
end TestOtherReadsAfterChars

on TestAnotherPlaceAfterChars
   local tFile, tEncoding, tSaid
   put sFolder & "/letters.txt" into tFile
   repeat for each item tEncoding in kEncodings
      put textEncode("abcdef", tEncoding) into url ("binfile:" & tFile)
      open file tFile for tEncoding text update
      read from file tFile for 2 chars
      put "[" & __Spelled(it) & "]" into tSaid
      read from file tFile at 1 for 3 chars
      put "[" & __Spelled(it) & "]" after tSaid
      write "X" to file tFile
      read from file tFile for 2 chars
      put "[" & __Spelled(it) & "]" after tSaid
      close file tFile
      TestAssertIs tEncoding & ", what is read", tSaid, "[ab][abc][ef]"
      TestAssertIs tEncoding & ", what is written", url ("binfile:" & tFile), \
            textEncode("abcXef", tEncoding)
   end repeat
end TestAnotherPlaceAfterChars

--------------------------------------------------------------------------------
-- Bytes that are no UTF-8. (What the engine makes of them is written down here, and not
-- because it would be right.)

private function __Bytes pHex
   local tBytes, i
   repeat with i = 1 to length(pHex) - 1 step 2
      put numToByte(baseConvert(char i to i + 1 of pHex, 16, 10)) after tBytes
   end repeat
   return tBytes
end __Bytes

-- pReads: what one codepoint at a time, one line, and all of it give
private command __AssertBytesRead pWhat, pHex, pReads
   TestAssertIs pWhat & ":" && pHex, \
         __ReadBytes(__Bytes(pHex), "UTF-8", "for 1 codepoint", 3) && \
         __ReadBytes(__Bytes(pHex), "UTF-8", "for 1 line", 1) && \
         __ReadBytes(__Bytes(pHex), "UTF-8", "until eof", 1), pReads
end __AssertBytesRead

on TestBytesThatAreNoUtf8
   __AssertBytesRead "a letter of two bytes with an A for the second", "C341", \
         "[A][]eof[]eof [A]eof [A]eof"
   __AssertBytesRead "a first byte twice", "C3C3A9", \
         "[<FFFD>][<E9>][]eof [<FFFD><E9>]eof [<E9>]eof"
   __AssertBytesRead "of three bytes, and only two", "E4B8", \
         "[<FFFD>]eof[]eof[]eof [<FFFD>]eof []eof"
   __AssertBytesRead "of three bytes with an A for the third", "E4B841", \
         "[A][]eof[]eof [A]eof [A]eof"
   __AssertBytesRead "second bytes alone", "A9A941", "[A][]eof[]eof [A]eof [A]eof"
   __AssertBytesRead "FF, which nothing has", "FF41", "[A][]eof[]eof [A]eof [A]eof"
   __AssertBytesRead "FE, the same", "FE41", "[A][]eof[]eof [A]eof [A]eof"
   __AssertBytesRead "of five bytes", "F88888888041", "[A][]eof[]eof [A]eof [A]eof"
   __AssertBytesRead "of six bytes", "FC848484848041", "[A][]eof[]eof [A]eof [A]eof"
   __AssertBytesRead "two bytes for what needs one", "C0AF", "[/][]eof[]eof [/]eof [/]eof"
   __AssertBytesRead "of four bytes, and only three", "F09F98", \
         "[<FFFD>]eof[]eof[]eof [<FFFD>]eof []eof"
   __AssertBytesRead "a first byte at the end", "41C3", \
         "[A][<FFFD>]eof[]eof [A<FFFD>]eof [A]eof"
end TestBytesThatAreNoUtf8

-- What is read to see where a char ends goes back as the bytes that it was. (It went back
-- as the sign that it was read as, which has three. What had been read before then came
-- again, and a script that read such a file a char at a time never came to its end.)
private command __AssertCharsRead pWhat, pEncoding, pHex, pReads
   local tTimes
   set the itemDelimiter to "["
   put the number of items of pReads - 1 into tTimes
   TestAssertIs pEncoding & "," && pWhat & ":" && pHex, \
         __ReadBytes(__Bytes(pHex), pEncoding, "for 1 char", tTimes), pReads
end __AssertCharsRead

on TestCharsOfDamagedUtf8
   __AssertCharsRead "a first byte twice", "UTF-8", "61C3C3A962", "[a][<FFFD>][<E9>][b][]eof"
   __AssertCharsRead "only first bytes", "UTF-8", "C3C3C3", "[<FFFD>][<FFFD>][<FFFD>][]eof"
   __AssertCharsRead "five bytes of six", "UTF-8", "61FC84848484C3A962", \
         "[a][<FFFD>][<E9>][b][]eof"
   __AssertCharsRead "it ends in a letter", "UTF-8", "61E282", "[a][<FFFD>][]eof"
   __AssertCharsRead "two bytes for what needs one", "UTF-8", "61C08062", "[a][<0>][b][]eof"
   __AssertCharsRead "the first half of a pair", "UTF-8", "61EDA0BD62", "[a][<D83D>][b][]eof"
   __AssertCharsRead "a pair as two letters", "UTF-8", "61EDA0BDEDB88062", \
         "[a][<1F600>][b][]eof"
   __AssertCharsRead "a number that is too high", "UTF-8", "61F490808062", \
         "[a][<DC00><DC00>][b][]eof"
end TestCharsOfDamagedUtf8

on TestCharsOfDamagedUtf16And32
   __AssertCharsRead "the first half of a pair", "UTF-16LE", "61003DD862006300", \
         "[a][<D83D>][b][c][]eof"
   __AssertCharsRead "the first half of a pair", "UTF-16BE", "0061D83D00620063", \
         "[a][<D83D>][b][c][]eof"
   __AssertCharsRead "the second half", "UTF-16LE", "610000DE6200", "[a][<DE00>][b][]eof"
   __AssertCharsRead "the first half of a pair", "UTF-32LE", "610000003DD8000062000000", \
         "[a][<D83D>][b][]eof"
   __AssertCharsRead "the first half of a pair", "UTF-32BE", "000000610000D83D00000062", \
         "[a][<D83D>][b][]eof"
   __AssertCharsRead "a number that is too high", "UTF-32LE", "61000000FFFFFFFF62000000", \
         "[a][<D7BF><DFFF>][b][]eof"
   -- (The bytes that are missing are zeros)
   __AssertCharsRead "it ends in a letter", "UTF-16LE", "6100620063", "[a][b][c][]eof"
   __AssertCharsRead "it ends in a letter", "UTF-32LE", "61000000620000006300", "[a][b][c][]eof"
end TestCharsOfDamagedUtf16And32

on TestSeveralCharsOfDamagedText
   TestAssertIs "two at a time", __ReadBytes(__Bytes("61C3C3A962"), "UTF-8", "for 2 chars", 3), \
         "[a<FFFD>][<E9>b][]eof"
   TestAssertIs "more than there are", \
         __ReadBytes(__Bytes("61C3C3A962"), "UTF-8", "for 9 chars", 2), "[a<FFFD><E9>b]eof[]eof"
end TestSeveralCharsOfDamagedText

-- A char, and then the rest in another way: that began with a char that had been read
on TestOtherReadsAfterDamagedText
   local tFile, tHow, tRead, tResult, tSaid
   put sFolder & "/damaged.txt" into tFile
   put __Bytes("61C3C3A962") into url ("binfile:" & tFile)
   repeat for each item tHow in "for 1 line,for 1 word,for 1 codepoint,until eof"
      open file tFile for "UTF-8" text read
      read from file tFile for 1 char
      put it into tRead
      do "read from file tFile" && tHow & return & "put the result into tResult"
      put tHow & ": [" & __Spelled(tRead) & "][" & __Spelled(it) & "]" & tResult & return after tSaid
      close file tFile
   end repeat
   TestAssertIs "a char and then", tSaid, \
         "for 1 line: [a][<FFFD><E9>b]eof" & return & "for 1 word: [a][<FFFD><E9>b]eof" & return & \
         "for 1 codepoint: [a][<FFFD>]" & return & "until eof: [a][<E9>b]eof" & return
end TestOtherReadsAfterDamagedText

-- What is written goes behind the last char that was read. (It went over the first one.)
on TestWritingAfterDamagedText
   local tFile, tHex
   put sFolder & "/damaged.txt" into tFile
   put __Bytes("6162C3C3A96263") into url ("binfile:" & tFile)
   open file tFile for "UTF-8" text update
   read from file tFile for 1 char
   read from file tFile for 1 char
   write "X" to file tFile
   close file tFile
   get binaryDecode("H*", url ("binfile:" & tFile), tHex)
   TestAssertIs "the bytes of the file", toUpper(tHex), "616258C3A96263"
end TestWritingAfterDamagedText

-- What comes after the first half of a pair is read to see if it is the second. When the
-- first half was all that was looked for, that letter was lost.
on TestUntilHalfOfAPair
   local tFile, tHalf, tWhat, tSaid
   put sFolder & "/damaged.txt" into tFile
   put numToCodepoint(0xD83D) into tHalf
   repeat for each item tWhat in "UTF-8 61EDA0BD6263,UTF-16LE 61003DD862006300," & \
         "UTF-16BE 0061D83D00620063,UTF-32LE 610000003DD800006200000063000000"
      put __Bytes(word 2 of tWhat) into url ("binfile:" & tFile)
      open file tFile for (word 1 of tWhat) text read
      read from file tFile until tHalf
      put "[" & __Spelled(it) & "]" into tSaid
      read from file tFile until eof
      put "[" & __Spelled(it) & "]" after tSaid
      close file tFile
      TestAssertIs tWhat, tSaid, "[a<D83D>][bc]"
   end repeat
end TestUntilHalfOfAPair

-- The mark at the start of a file is a letter of its own when the file is opened as UTF-8
on TestMarkAtTheStart
   __AssertBytesRead "with a mark", "EFBBBF41", "[<FEFF>][A][]eof [<FEFF>A]eof [<FEFF>A]eof"
end TestMarkAtTheStart

--------------------------------------------------------------------------------
-- A program that writes in an encoding. (What was read of it too far has to be given back:
-- there is no going back in a pipe.)

on TestLinesOfAProgram
   TestSkipIfNot "platform", "MacOS,Linux"
   local tFile, tProgram, tEncoding, tSaid, tResult
   put sFolder & "/sent.txt" into tFile
   put "/bin/cat" && tFile into tProgram
   repeat for each item tEncoding in kEncodings
      put textEncode("one" & __CR() & __Accented() & "two" & crlf & __Emoji() & "three", tEncoding) \
            into url ("binfile:" & tFile)
      put empty into tSaid
      open process tProgram for tEncoding text read
      repeat 3 times
         read from process tProgram for 1 line in 20 seconds
         put the result into tResult
         put "[" & __Spelled(it) & "]" & tResult after tSaid
      end repeat
      close process tProgram
      TestAssertIs tEncoding, tSaid, "[one/][<E9>two/][<1F600>three]eof"
   end repeat
end TestLinesOfAProgram

on TestCharsOfAProgram
   TestSkipIfNot "platform", "MacOS,Linux"
   local tFile, tProgram, tEncoding, tSaid
   put sFolder & "/sent.txt" into tFile
   put "/bin/cat" && tFile into tProgram
   repeat for each item tEncoding in kEncodings
      put textEncode("a" & __Emoji() & "bc", tEncoding) into url ("binfile:" & tFile)
      put empty into tSaid
      open process tProgram for tEncoding text read
      repeat 4 times
         read from process tProgram for 1 char in 20 seconds
         put "[" & __Spelled(it) & "]" after tSaid
      end repeat
      close process tProgram
      TestAssertIs tEncoding, tSaid, "[a][<1F600>][b][c]"
   end repeat
end TestCharsOfAProgram

on TestDamagedCharsOfAProgram
   TestSkipIfNot "platform", "MacOS,Linux"
   local tFile, tProgram, tWhat, tSaid
   put sFolder & "/sent.txt" into tFile
   put "/bin/cat" && tFile into tProgram
   repeat for each item tWhat in "UTF-8 61C3C3A962,UTF-16LE 6100FDFFE9006200"
      put __Bytes(word 2 of tWhat) into url ("binfile:" & tFile)
      put empty into tSaid
      open process tProgram for (word 1 of tWhat) text read
      repeat 4 times
         read from process tProgram for 1 char in 20 seconds
         put "[" & __Spelled(it) & "]" after tSaid
      end repeat
      close process tProgram
      TestAssertIs tWhat, tSaid, "[a][<FFFD>][<E9>][b]"
   end repeat
end TestDamagedCharsOfAProgram
