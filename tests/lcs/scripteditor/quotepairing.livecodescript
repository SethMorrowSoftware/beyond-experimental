script "TestScriptEditorQuotePairing"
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

-- The script editor's bracket completion (__BracketCompletion, in
-- ide/Toolset/palettes/script editor/behaviors/revsecommoneditorbehavior.livecodescript)
-- and the three quotes of multi-line text. A quote typed is paired, and a
-- quote typed in front of a quote steps over it, so typing """ gave four
-- quotes: the third was paired too. The third of exactly three now goes in
-- alone. Every other case (a single quote, brackets, wrapping a selection,
-- stepping over a closing quote, four quotes in a row, the preference
-- turned off) gives what it gave before; those tests passed against the
-- editor before the change.
--
-- The editor's behavior has syntax that compiles only in the IDE
-- (_internal), so its handlers are compiled on their own, from its file,
-- as the script of a group that holds a field "Script", beside a stand-in
-- for the preference it reads. Each test types into that field as the
-- editor's textReplace does: the completion first, then the replacement.

local sEditor

on TestSetup
   local tText, tStart, tEnd, tStubs, tHandlers
   put textDecode(url ("binfile:" & TestGetIDERepositoryPath() & \
         "/Toolset/palettes/script editor/behaviors/revsecommoneditorbehavior.livecodescript"), "UTF-8") into tText
   -- (a checkout on Windows ends its lines with CR LF)
   replace numToChar(13) & numToChar(10) with return in tText
   put offset(return & "private command __BracketCompletion ", tText) into tStart
   put offset(return & "end __BracketCompletion", tText, tStart) into tEnd
   if tStart is 0 or tEnd is 0 then
      throw "the editor's bracket completion is not there"
   end if
   put char tStart + 1 to tStart + tEnd + length("end __BracketCompletion") of tText into tHandlers
   -- Its helper, when the editor has one (the editor before the change
   -- had none)
   put offset(return & "private function __EndsWithTwoQuotes ", tText) into tStart
   if tStart is not 0 then
      put offset(return & "end __EndsWithTwoQuotes", tText, tStart) into tEnd
      put return & char tStart + 1 to tStart + tEnd + length("end __EndsWithTwoQuotes") of tText after tHandlers
   end if

   -- testType does what textReplace does with a key typed at char pOffset
   -- with pOld selected: the completion, then the replacement. It returns
   -- the completion's kind ("pair", "wrap" or empty).
   put "function __GetPreference pPreference, pDefault" & return & \
         "if the cPrefs[pPreference] of me is not empty then return the cPrefs[pPreference] of me" & return & \
         "return pDefault" & return & "end __GetPreference" & return & \
         "function testType pOffset, pOld, pNew" & return & \
         "local tKind" & return & \
         "__BracketCompletion pOffset, pOld, pNew" & return & \
         "put it into tKind" & return & \
         "put pNew into char pOffset to pOffset + the number of chars of pOld - 1 of field 1 of me" & return & \
         "return tKind" & return & \
         "end testType" & return into tStubs

   create stack "TestQuotePairingStack"
   set the defaultStack to "TestQuotePairingStack"
   create group "editor"
   put the long id of group "editor" into sEditor
   create field "Script" in sEditor
   set the script of sEditor to tStubs & tHandlers
   TestAssert "the editor's handlers compile", the result is empty
end TestSetup

on TestTeardown
   if there is a stack "TestQuotePairingStack" then
      delete stack "TestQuotePairingStack"
   end if
end TestTeardown

--------------------------------------------------------------------------------

-- Types pKeys, one char at a time, into a field holding pBefore & pAfter
-- with the caret between them, and returns its text with "|" at the caret.
-- A key typed with nothing selected leaves the caret after it, as the
-- editor does, whether it was paired or stepped over a quote.
private function __Type pBefore, pAfter, pKeys
   local tCaret
   put pBefore & pAfter into field "Script" of stack "TestQuotePairingStack"
   put the number of chars of pBefore + 1 into tCaret
   repeat for each char tKey in pKeys
      dispatch function "testType" to sEditor with tCaret, empty, tKey
      add 1 to tCaret
   end repeat
   return char 1 to tCaret - 1 of field "Script" of stack "TestQuotePairingStack" & "|" & \
         char tCaret to -1 of field "Script" of stack "TestQuotePairingStack"
end __Type

-- Types pKey with chars pFrom to pTo of pText selected, and returns the
-- field's text
private function __TypeOver pText, pFrom, pTo, pKey
   put pText into field "Script" of stack "TestQuotePairingStack"
   dispatch function "testType" to sEditor with pFrom, char pFrom to pTo of pText, pKey
   return field "Script" of stack "TestQuotePairingStack"
end __TypeOver

on TestThreeQuotes
   -- The opener of a multi-line text, and its closer
   TestAssert "three quotes give three quotes", \
         __Type("put ", empty, quote & quote & quote) is ("put " & quote & quote & quote & "|")
   TestAssert "three quotes at the start of a line give three", \
         __Type("   ", empty, quote & quote & quote) is ("   " & quote & quote & quote & "|")
   TestAssert "three quotes at the start of the script give three", \
         __Type(empty, empty, quote & quote & quote) is (quote & quote & quote & "|")
   TestAssert "a closer typed before the rest of its line", \
         __Type("   ", " into tText", quote & quote & quote) is ("   " & quote & quote & quote & "| into tText")
   TestAssert "the third quote typed after two already there", \
         __Type("put " & quote & quote, empty, quote) is ("put " & quote & quote & quote & "|")
end TestThreeQuotes

on TestOneQuoteAsBefore
   TestAssert "one quote is paired", \
         __Type("put ", empty, quote) is ("put " & quote & "|" & quote)
   TestAssert "two quotes are an empty string", \
         __Type("put ", empty, quote & quote) is ("put " & quote & quote & "|")
   TestAssert "a string typed in full", \
         __Type("put ", empty, quote & "abc" & quote) is ("put " & quote & "abc" & quote & "|")
   TestAssert "a quote after a string's closing quote is paired", \
         __Type("put " & quote & "a" & quote, empty, quote) is ("put " & quote & "a" & quote & quote & "|" & quote)
   TestAssert "a quote typed in front of a quote steps over it", \
         __Type("put " & quote & "a", quote, quote) is ("put " & quote & "a" & quote & "|")
   TestAssert "a quote after three quotes is paired", \
         __Type("put " & quote & quote & quote, empty, quote) is ("put " & quote & quote & quote & quote & "|" & quote)
   TestAssert "a quote after a quote and a letter is paired", \
         __Type("put " & quote & "a", empty, quote) is ("put " & quote & "a" & quote & "|" & quote)
end TestOneQuoteAsBefore

on TestBracketsAsBefore
   TestAssert "a bracket is paired", __Type("put x", empty, "[") is ("put x[|]")
   TestAssert "a parenthesis is paired", __Type("put f", empty, "(") is ("put f(|)")
   TestAssert "a closing bracket steps over its pair", __Type("put x[1", "]", "]") is ("put x[1]|")
end TestBracketsAsBefore

on TestSelectionAsBefore
   -- A quote typed over a selection wraps it, two quotes before it or not
   TestAssert "a selection is wrapped in quotes", \
         __TypeOver("put abc", 5, 7, quote) is ("put " & quote & "abc" & quote)
   TestAssert "a selection after two quotes is wrapped too", \
         __TypeOver("put " & quote & quote & "abc", 7, 9, quote) is ("put " & quote & quote & quote & "abc" & quote)
end TestSelectionAsBefore

on TestPreferenceOff
   set the cPrefs["editor,bracketcompletion"] of sEditor to false
   TestAssert "with completion off, three quotes are three", \
         __Type("put ", empty, quote & quote & quote) is ("put " & quote & quote & quote & "|")
   TestAssert "and one is one", __Type("put ", empty, quote) is ("put " & quote & "|")
end TestPreferenceOff
