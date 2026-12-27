script "TestXTalkAssistantGuide"
-- OXT-Beyond: tests of the xTalk Assistant's guide
-- (ide/Extensions/org.openxtalk.plugin.xtalkassistant/xtalk-guide.md), the
-- text every request starts with. A model follows what it is told, so what
-- the guide says must be true: its examples compile, the statements it
-- writes inline compile, and what part 4 says about this engine holds here.
-- What it says only of OpenXTalk (curly quotes, 1.4) and what needs a
-- window or a second card (5.3, 5.6) is not run here.

-- Calls counted by guideCounted (engine note 2.5)
local sGuideCalls

on TestSetup
   start using stack (TestGetIDERepositoryPath() & "/Extensions/org.openxtalk.plugin.xtalkassistant/xtalkassistant-core.livecodescript")
end TestSetup

on TestTeardown
   if there is a stack "xtaGuideProbe" then
      delete stack "xtaGuideProbe"
   end if
   xtaCheckCleanup
end TestTeardown

private function guidePath
   return TestGetIDERepositoryPath() & "/Extensions/org.openxtalk.plugin.xtalkassistant/xtalk-guide.md"
end guidePath

private function guideText
   return xtaReadGuide(guidePath())
end guideText

-- The part of the guide from the heading that begins with pHeading to the
-- next heading of its level
private function guidePart pHeading
   local tText, tPart, tIn, tLine
   put guideText() into tText
   put false into tIn
   repeat for each line tLine in tText
      if tLine begins with "## " then
         if tIn then
            exit repeat
         end if
         put tLine begins with pHeading into tIn
      end if
      if tIn then
         put tLine & return after tPart
      end if
   end repeat
   return tPart
end guidePart

--------------------------------------------------------------------------------
-- The file

on TestGuideReads
   local tData, tByte, tHigh, tHeadings, tLine, tIndex
   TestAssert "the guide is in the plugin's folder", there is a file guidePath()
   TestAssert "and reads", guideText() begins with "# The xTalk Assistant's guide"
   -- Plain ASCII, as the scripts it teaches: nothing a provider or a
   -- copy and paste could change. Its line endings are the checkout's
   -- (.gitattributes: *.md text), CRLF on Windows.
   put url ("binfile:" & guidePath()) into tData
   put 0 into tHigh
   repeat for each byte tByte in tData
      if byteToNum(tByte) > 126 or (byteToNum(tByte) < 32 and byteToNum(tByte) is not 10 and byteToNum(tByte) is not 13) then
         add 1 to tHigh
      end if
   end repeat
   TestAssert "plain ASCII, with no tabs", tHigh is 0
   TestAssert "read with one kind of line ending", not (guideText() contains numToChar(13))
   repeat for each line tLine in guideText()
      if tLine begins with "## " then
         put tLine & return after tHeadings
      end if
   end repeat
   TestDiagnostic tHeadings
   TestAssert "seven parts", the number of lines of tHeadings is 7
   repeat with tIndex = 1 to 7
      TestAssert "part" && tIndex && "in its place", word 2 of line tIndex of tHeadings is (tIndex & ".")
   end repeat
   TestAssert "the language, objects and this engine", \
         line 2 of tHeadings is "## 2. The language" and line 3 of tHeadings is "## 3. Objects" and \
         line 4 of tHeadings is "## 4. This engine"
end TestGuideReads

on TestGuideIsNotTooLong
   -- Sent with every request (from the cache after the first), so it is
   -- kept to what a model needs
   TestDiagnostic the number of chars of guideText()
   TestAssert "under 32 KB", the number of chars of guideText() < 32768
end TestGuideIsNotTooLong

--------------------------------------------------------------------------------
-- The examples compile

-- The guide's indented code: each run of indented lines (4 spaces or
-- more) between blank lines is an example. Fenced ones keep only what is
-- inside a livecodescript fence. Returns an array of examples, each with
-- "code", and "kind": "check" (compile it), "fragment" (has "..."),
-- "listing" (first lines of handlers, one per line) or "other" (another
-- language).
private function guideExamples
   local tText, tExamples, tCount, tLine, tCode
   put guideText() & return & return into tText
   put 0 into tCount
   repeat for each line tLine in tText
      if char 1 to 4 of tLine is "    " then
         put tLine & return after tCode
         next repeat
      end if
      if tCode is not empty then
         add 1 to tCount
         put guideExample(tCode) into tExamples[tCount]
         put empty into tCode
      end if
   end repeat
   return tExamples
end guideExamples

private function guideExample pCode
   local tExample, tLine, tFirst, tStarts, tLines, tInner
   put pCode into tExample["code"]
   put word 1 to -1 of line 1 of pCode into tFirst
   if tFirst begins with "```" then
      if tFirst is not "```livecodescript" then
         put "other" into tExample["kind"]
         return tExample
      end if
      put line 2 to -2 of pCode into tInner
      if word 1 to -1 of the last line of tInner is "```" then
         delete the last line of tInner
      end if
      put tInner into pCode
      put pCode into tExample["code"]
   end if
   if pCode contains "..." then
      put "fragment" into tExample["kind"]
      return tExample
   end if
   put 0 into tStarts
   put 0 into tLines
   repeat for each line tLine in pCode
      if word 1 to -1 of tLine is empty then
         next repeat
      end if
      add 1 to tLines
      if word 1 of tLine is among the items of "on,command,function,getProp,setProp,private" then
         add 1 to tStarts
      end if
   end repeat
   if tStarts is tLines then
      put "listing" into tExample["kind"]
   else
      put "check" into tExample["kind"]
   end if
   return tExample
end guideExample

on TestGuideExamplesCompile
   local tExamples, tIndex, tCheck, tKinds, tChecked
   put guideExamples() into tExamples
   put 0 into tChecked
   repeat with tIndex = 1 to the number of elements of tExamples
      add 1 to tKinds[tExamples[tIndex]["kind"]]
      if tExamples[tIndex]["kind"] is not "check" then
         next repeat
      end if
      add 1 to tChecked
      put xtaCheckScript(tExamples[tIndex]["code"], empty) into tCheck
      if tCheck["ok"] is not true then
         TestDiagnostic tExamples[tIndex]["code"] & return & tCheck["issues"]
      end if
      TestAssert "example" && tIndex && "compiles (" & word 1 to -1 of line 1 of tExamples[tIndex]["code"] & ")", tCheck["ok"] is true
   end repeat
   TestDiagnostic "checked" && tKinds["check"] & ", fragments" && tKinds["fragment"] & ", listings" && tKinds["listing"] & ", other" && tKinds["other"]
   -- A reader that found nothing would pass whatever the guide says
   TestAssert "the examples were found", tChecked >= 4 and tKinds["fragment"] >= 1 and tKinds["listing"] is 1 and tKinds["other"] is 1
end TestGuideExamplesCompile

-- The statements the guide writes inline, in backquotes, beginning with a
-- command: every one compiles as written, with its variables declared as
-- the guide says to. Spans of one or two words name a command rather than
-- write a statement, and spans with "..." are fragments; repeat, exit and
-- pass need more than a line.
on TestGuideInlineStatementsCompile
   local tProse, tLine, tItem, tSpan, tIndex, tCheck, tChecked, tCommands
   put "put set get delete replace filter sort split combine create clone go open close read write" && \
         "send dispatch start answer ask post load accept rename add palette modal wait lock throw cancel" into tCommands
   -- Code blocks are the other test's; the rest is joined into one line,
   -- since a span can break over two
   repeat for each line tLine in guideText()
      if char 1 to 4 of tLine is not "    " then
         put tLine & space after tProse
      end if
   end repeat
   set the itemDelimiter to "`"
   put 0 into tChecked
   put 0 into tIndex
   repeat for each item tItem in tProse
      -- Every second item is inside backquotes
      add 1 to tIndex
      if tIndex mod 2 is 1 then
         next repeat
      end if
      put word 1 to -1 of tItem into tSpan
      if word 1 of tSpan is not among the words of tCommands then
         next repeat
      end if
      if the number of words of tSpan < 3 or tSpan contains "..." then
         next repeat
      end if
      add 1 to tChecked
      put xtaCheckScript(guideDeclared(tSpan) & tSpan, empty) into tCheck
      if tCheck["ok"] is not true then
         TestDiagnostic tSpan & return & tCheck["issues"]
      end if
      TestAssert "compiles:" && tSpan, tCheck["ok"] is true
   end repeat
   TestDiagnostic tChecked && "statements"
   TestAssert "the statements were found", tChecked >= 40
end TestGuideInlineStatementsCompile

-- A local line for the variables of pStatement (t or s and a capital), or
-- empty when it has none
private function guideDeclared pStatement
   local tWord, tNames, tChar
   repeat for each char tChar in "[](),&" & quote
      replace tChar with space in pStatement
   end repeat
   repeat for each word tWord in pStatement
      if matchText(tWord, "^[ts][A-Z][A-Za-z0-9]*$") and tWord is not among the items of tNames then
         put tWord & comma after tNames
      end if
   end repeat
   if tNames is empty then
      return empty
   end if
   return "local" && char 1 to -2 of tNames & return
end guideDeclared

--------------------------------------------------------------------------------
-- Part 4 holds on this engine

-- What part 4 says does not compile, does not; and the safe form it gives
-- does
on TestGuideWhatDoesNotCompile
   TestAssert "a part of the guide", guidePart("## 4.") contains "does not compile"
   guideCompiles false, "two declarations of one name (1.6)", "local sA" & return & "local sA" & return & "on a" & return & "end a"
   guideCompiles true, "one", "local sA" & return & "on a" & return & "end a"
   guideCompiles true, "the number of elements", "get the number of elements of tA"
   guideCompiles true, "the number of lines of the keys", "get the number of lines of the keys of tA"
   guideCompiles false, "a command called with brackets (3.3)", "refreshList()"
   guideCompiles true, "a command by its name alone", "refreshList"
   guideCompiles true, "a function with brackets", "get listCount()"
   guideCompiles false, "a chunk of a smaller chunk", "get word 1 of char 2 to 9 of tText"
   guideCompiles true, "a chunk of a larger chunk", "get char 2 of word 3 of tText"
   guideCompiles true, "bitAnd as an operator (1.9)", "get 6 bitAnd 3"
   guideCompiles false, "split on a name never declared or put into", "split tText by return"
   guideCompiles true, "split on a declared variable", "local tText" & return & "split tText by return"
   guideCompiles true, "or one put into first", "put field 1 into tText" & return & "split tText by return"
   guideCompiles false, "combine on a name never declared", "combine tA using return"
   guideCompiles false, "delete variable on a name never declared", "delete variable tA[" & quote & "x" & quote & "]"
   guideCompiles true, "delete variable on a declared one", "local tA" & return & "delete variable tA[" & quote & "x" & quote & "]"
end TestGuideWhatDoesNotCompile

private command guideCompiles pExpected, pLabel, pCode
   local tCheck
   put xtaCheckScript(pCode, empty) into tCheck
   if tCheck["ok"] is not pExpected then
      TestDiagnostic pCode & return & tCheck["issues"]
   end if
   if pExpected then
      TestAssert "compiles:" && pLabel, tCheck["ok"] is true
   else
      TestAssert "does not compile:" && pLabel, tCheck["ok"] is false
   end if
end guideCompiles

on TestGuideValuesAndText
   local tA, tText, tList, tBig, tThird
   TestAssert "a trailing delimiter is not counted (2.2)", the number of items of "a,b," is 2
   put 9007199254740992 into tBig
   TestAssert "whole numbers are exact to 2^53 (2.4)", (tBig - 1) - tBig is -1
   TestAssert "and rounded past it", (tBig + 1) - tBig is 0
   put 1 / 3 into tThird
   TestAssert "six decimals by default", ("s" & tThird) is "s0.333333"
   put "a" & return & "b" into tText
   TestAssert "a chunk count takes the nearest value (2.6)", ("s" & the number of lines of tText & "x") is "s2x"
   put 1 into tA["Name"]
   put 2 into tA["name"]
   TestAssert "array keys ignore case (2.7)", the number of elements of tA is 1 and tA["NAME"] is 2
   TestAssert "is compares number-like text as numbers (2.11)", "1e2" is "100" and "01" is "1" and "0x10" is "16"
   TestAssert "but not with a letter before both", ("s" & "01") is not ("s" & "1")
   TestAssert "is an integer (2.12)", "12" is an integer and "12.5" is not an integer
   TestAssert "offset counts after the skipped part", offset("b", "abcb", 2) is 2
   put "a,b" into tList
   put "d" into item 4 of tList
   TestAssert "putting past the end adds delimiters", tList is "a,b,,d"
end TestGuideValuesAndText

on TestGuideNumberOfKeys
   local tA, tThrew
   put 1 into tA["x"]
   put false into tThrew
   try
      get the number of keys of tA
   catch tError
      put true into tThrew
   end try
   TestAssert "the number of keys stops with an error (1.7)", tThrew
   TestAssert "the number of lines of the keys does not", the number of lines of the keys of tA is 1
end TestGuideNumberOfKeys

on TestGuideTextDecodeDoesNotThrow
   local tText, tThrew
   put false into tThrew
   try
      put textDecode(numToByte(255) & "a", "UTF-8") into tText
   catch tError
      put true into tThrew
   end try
   TestAssert "bad UTF-8 does not throw (2.8)", not tThrew
   TestAssert "the rest is kept", tText ends with "a"
end TestGuideTextDecodeDoesNotThrow

on TestGuideItemDelimiterIsPerHandler
   set the itemDelimiter to ";"
   TestAssert "a handler called starts with a comma (2.3)", guideItemDelimiter() is comma
   TestAssert "and the caller keeps its own", the itemDelimiter is ";"
end TestGuideItemDelimiterIsPerHandler

private function guideItemDelimiter
   return the itemDelimiter
end guideItemDelimiter

on TestGuideAndOrStopEarly
   local tValue
   put 0 into sGuideCalls
   put false and guideCounted() into tValue
   TestAssert "and stops at false (2.5)", sGuideCalls is 0 and tValue is false
   put true or guideCounted() into tValue
   TestAssert "or stops at true", sGuideCalls is 0 and tValue is true
   put true and guideCounted() into tValue
   TestAssert "and goes on at true", sGuideCalls is 1
end TestGuideAndOrStopEarly

private function guideCounted
   add 1 to sGuideCalls
   return true
end guideCounted

on TestGuideRepeatStep
   local tSeen, i
   repeat with i = 1 to 9 step 2
      put i & comma after tSeen
   end repeat
   TestAssert "repeat honours step (3.1)", tSeen is "1,3,5,7,9,"
end TestGuideRepeatStep

on TestGuideThrowInCatch
   local tCaught, tError
   try
      guideThrowFromCatch
   catch tError
      put tError into tCaught
   end try
   TestDiagnostic tCaught
   TestAssert "a throw in a catch reaches the caller (3.2)", tCaught contains "again"
end TestGuideThrowInCatch

private command guideThrowFromCatch
   try
      throw "first"
   catch tError
      throw "again"
   end try
end guideThrowFromCatch

-- Declarations by position (1.2), dispatch and private handlers (3.5),
-- and the menuHistory of an option menu (5.14), on a stack of their own
on TestGuideScriptsAndMessages
   local tScript, tExplicit, tStack, tResult
   put "command guideAbove" & return & "   return sLater" & return & "end guideAbove" & return & \
         "local sLater = 5" & return & \
         "command guideBelow" & return & "   return sLater" & return & "end guideBelow" & return & \
         "private command guidePrivate" & return & "   return 1" & return & "end guidePrivate" & return & \
         "command guidePasses" & return & "   pass guidePasses" & return & "end guidePasses" into tScript
   create invisible stack "xtaGuideProbe"
   put the long id of stack "xtaGuideProbe" into tStack
   put the explicitVariables into tExplicit
   set the explicitVariables to false
   set the script of tStack to tScript
   put the result into tResult
   set the explicitVariables to tExplicit
   TestDiagnostic tResult
   TestAssert "the probe's script compiles", tResult is empty

   send "guideAbove" to tStack
   TestAssert "above its declaration a local is undeclared (1.2, 2.1)", the result is "sLater"
   send "guideBelow" to tStack
   TestAssert "below it, declared", the result is 5

   dispatch "guideBelow" to tStack
   TestAssert "dispatch sets it to handled", it is "handled"
   dispatch "guidePrivate" to tStack
   TestAssert "a private handler is not reached (3.5)", it is "unhandled"
   dispatch "guideNowhere" to tStack
   TestAssert "nor a handler that is not there", it is "unhandled"
   dispatch "guidePasses" to tStack
   TestAssert "and passed when it passes", it is "passed"

   -- 5.14
   set the defaultStack to "xtaGuideProbe"
   create button "Choice"
   set the style of it to "menu"
   set the menuMode of it to "option"
   set the text of it to "One" & return & "Two" & return & "Three"
   set the script of it to "on menuPick pItem" & return & "   set the cPicked of me to pItem" & return & "end menuPick"
   set the menuHistory of button "Choice" to 2
   TestAssert "setting the menuHistory sends menuPick (5.14)", the cPicked of button "Choice" is "Two"
   lock messages
   set the menuHistory of button "Choice" to 3
   unlock messages
   TestAssert "not under lock messages", the cPicked of button "Choice" is "Two"
end TestGuideScriptsAndMessages

on TestGuideOpenForWriteEmpties
   local tPath, tText
   put specialFolderPath("temporary") & "/xta-guide-" & the milliseconds & ".txt" into tPath
   put "abcdef" into url ("file:" & tPath)
   open file tPath for write
   write "x" to file tPath
   close file tPath
   put url ("file:" & tPath) into tText
   delete file tPath
   TestAssert "open for write empties the file (6.14)", tText is "x"
end TestGuideOpenForWriteEmpties

--------------------------------------------------------------------------------
-- What the guide was corrected to say. Each test runs the engine and reads
-- the guide's words for it, so that neither can change without the other.

-- A part of the guide as one line, however its lines are broken
private function guideFlat pText
   replace return with space in pText
   repeat while pText contains "  "
      replace "  " with space in pText
   end repeat
   return pText
end guideFlat

on TestGuideRepeatStepPastTheEnd
   local tSeen, i
   repeat with i = 1 to 6 step 2
      put i & comma after tSeen
   end repeat
   TestAssert "a step that does not land on the end runs once more, past it (3.1)", tSeen is "1,3,5,7,"
   put empty into tSeen
   repeat with i = 1 to 5 step 2
      put i & comma after tSeen
   end repeat
   TestAssert "one that lands on it stops there", tSeen is "1,3,5,"
   put empty into tSeen
   repeat with i = 10 down to 1 step -4
      put i & comma after tSeen
   end repeat
   TestAssert "and so going down", tSeen is "10,6,2,-2,"
   put empty into tSeen
   put 1 into i
   repeat while i <= 6
      put i & comma after tSeen
      add 2 to i
   end repeat
   TestAssert "repeat while stops where it says", tSeen is "1,3,5,"
   TestAssert "the guide says so", guideFlat(guidePart("## 4.")) contains "runs with i as 1, 3, 5 and then 7" \
         and guideFlat(guidePart("## 4.")) contains "`1 to 5 step 2`"
   TestAssert "and no longer that the step is ignored", not (guideText() contains "ignored the step")
   TestAssert "the short guide too", xtaSystemPrompt() contains "1, 3, 5 and then 7"
end TestGuideRepeatStepPastTheEnd

on TestGuideAGuardCanShareAnIf
   local tValue, tThrew, tTaken
   put "abc" into tValue
   put false into tThrew
   put false into tTaken
   try
      if tValue is a number and tValue + 1 > 0 then
         put true into tTaken
      end if
   catch tError
      put true into tThrew
   end try
   TestAssert "the right side of and is not worked out when the left is false (2.5)", not tThrew and not tTaken
   put false into tThrew
   try
      if tValue is not a number or tValue + 1 > 0 then
         put true into tTaken
      end if
   catch tError
      put true into tThrew
   end try
   TestAssert "nor that of or when the left is true", not tThrew and tTaken
   TestAssert "the guide says so", guideFlat(guidePart("## 4.")) contains "`and` and `or` stop early" \
         and guideFlat(guidePart("## 4.")) contains "a guard can share an `if`"
   TestAssert "and no longer the opposite", not (guideText() contains "evaluated both") \
         and not (xtaSystemPrompt() contains "in its own if")
end TestGuideAGuardCanShareAnIf

-- A constant's one bare word is text (1.3), on a stack of its own
on TestGuideConstantOfOneWord
   local tScript, tStack, tResult
   put "constant kSep = tab" & return & "constant kMax = 50" & return & "constant kNote = " & quote & "a b" & quote & return & \
         "function guideConstants" & return & "   return kSep & comma & kMax & comma & kNote" & return & "end guideConstants" into tScript
   create invisible stack "xtaGuideProbe"
   put the long id of stack "xtaGuideProbe" into tStack
   set the script of tStack to tScript
   put the result into tResult
   TestDiagnostic tResult
   TestAssert "the constants compile", tResult is empty
   dispatch function "guideConstants" to tStack
   put the result into tResult
   TestDiagnostic tResult
   TestAssert "one bare word is that word, a number and a quoted text are themselves", tResult is "tab,50,a b"
   TestAssert "the guide says so", guideFlat(guidePart("## 4.")) contains ("`constant kSep = tab` is the text " & quote & "tab" & quote) \
         and xtaSystemPrompt() contains "one bare word there is that word"
end TestGuideConstantOfOneWord

on TestGuideWhatTryCatches
   local tThrew, tResult, tCaught
   put false into tThrew
   try
      open file (specialFolderPath("temporary") & "/xta-guide-no-such-folder/none.txt") for read
      put the result into tResult
   catch tError
      put true into tThrew
   end try
   TestAssert "open file does not throw", not tThrew
   TestAssert "it says so in the result", tResult is not empty
   try
      get "abc" + 1
   catch tError
      put tError into tCaught
   end try
   TestDiagnostic tCaught
   TestAssert "an engine error is caught as lines of numbers", item 1 of line 1 of tCaught is an integer and item 2 of line 1 of tCaught is an integer
   try
      throw "my own words"
   catch tError
      put tError into tCaught
   end try
   TestAssert "a throw of text is caught as that text", tCaught is "my own words"
   try
      xtaGuideNoSuchHandler
   catch tError
      put tError into tCaught
   end try
   TestDiagnostic tCaught
   TestAssert "a call of a handler that is not there is caught as numbers and its name", \
         item 1 of line 1 of tCaught is 573 and item 2 of line 1 of tCaught is an integer and \
         item 3 of line 1 of tCaught is an integer and item 4 of line 1 of tCaught is "xtaGuideNoSuchHandler"
   TestAssert "the guide's example has that shape", guideFlat(guidePart("## 2.")) contains (quote & "573,12,1,saveAll" & quote)
   TestAssert "the guide says so", guideFlat(guidePart("## 2.")) contains "What `try` catches from the engine is lines of numbers"
   TestAssert "and its try example no longer waits for open file to throw", not (guidePart("## 2.") contains "Could not open the file")
end TestGuideWhatTryCatches

-- JsonExport and JsonImport of the JSON Library, and the JSON Codec's pair
on TestGuideJson
   local tList, tJson, tThrew, tData, tCodec
   TestSkipIfNot "lcb"
   TestLoadExtension "com.livecode.library.json"
   put "a" into tList[1]
   put "b" into tList[2]
   put JsonExport(tList) into tJson
   TestDiagnostic tJson
   TestAssert "JsonExport writes a list as an object", char 1 of tJson is "{" and tJson contains (quote & "1" & quote)
   put false into tThrew
   try
      put JsonImport("{bad") into tData
   catch tError
      put true into tThrew
   end try
   TestAssert "JsonImport throws on text that is not JSON", tThrew
   put JsonImport("[10,20]") into tData
   TestAssert "and reads a list as an array keyed 1, 2", tData[2] is 20 and the number of elements of tData is 2
   put TestGetEngineRepositoryPath() & "/extensions/script-libraries/jsoncodec/jsoncodec.livecodescript" into tCodec
   start using stack tCodec
   put jsonEncode(tList) into tJson
   TestDiagnostic tJson
   TestAssert "jsonEncode writes it as a list", tJson is ("[" & quote & "a" & quote & comma & quote & "b" & quote & "]")
   put jsonDecode("{" & quote & "list" & quote & ":[10,20]}") into tData
   TestAssert "jsonDecode reads JSON", tData["list"][2] is 20
   stop using stack tCodec
   TestAssert "the guide says so", guideFlat(guidePart("## 2.")) contains "writes every array as an object" \
         and guideFlat(guidePart("## 2.")) contains "throws on text that is not JSON"
   -- (of the JSON Codec, which is OXT-Beyond's, in its own part)
   TestAssert "and what the JSON Codec does, where it says what OXT-Beyond adds", guideFlat(guidePart("## 4.")) contains \
         "the JSON Codec library: `jsonEncode` writes an array keyed 1, 2, 3 as a list, and `jsonDecode` reads JSON." \
         and not (guidePart("## 2.") contains "jsonEncode")
end TestGuideJson

on TestGuideBadBytesLeaveNoError
   local tText
   put textDecode("a" & numToByte(255) & numToByte(128) & "b", "UTF-8") into tText
   TestDiagnostic the number of chars of tText
   TestAssert "bad bytes are left out or replaced, and the good ones kept (2.8)", char 1 of tText is "a" and char -1 of tText is "b" \
         and the number of chars of tText >= 2 and the number of chars of tText <= 4
   TestAssert "the guide says both", guideFlat(guidePart("## 4.")) contains "leaves them out, or puts another character in their place"
end TestGuideBadBytesLeaveNoError

on TestGuideOperatorsAndBrackets
   TestAssert "a part of the guide", guideFlat(guidePart("## 2.")) contains "`word 1 of (char 2 to 9 of tText)`" \
         and guideFlat(guidePart("## 2.")) contains "`bitNot` (before its one)"
   guideCompiles true, "a larger chunk of a smaller one in brackets", "get word 1 of (char 2 to 9 of tText)"
   TestAssert "and it is that chunk", word 1 of (char 3 to 9 of "ab cde fgh") is "cde"
   guideCompiles true, "bitNot before its operand", "get bitNot 5"
   TestAssert "bitNot of 5", bitNot 5 is 4294967290
   TestAssert "bitAnd, bitOr and bitXor between theirs", (6 bitAnd 3) is 2 and (6 bitOr 3) is 7 and (6 bitXor 3) is 5
   TestAssert "they bind more loosely than a comparison", guideBitAndWithoutBrackets() is "threw"
   TestAssert "the guide says to bracket them", guideFlat(guidePart("## 4.")) contains "`(tFlags bitAnd 4) is 4`"
   guideCompiles false, "bitAnd as a call (1.9)", "get bitAnd(6, 3)"
   -- The guide asked for a power to stand in brackets or alone. It need not
   guideCompiles true, "a power inside a larger expression", "get 1 + 2 ^ 3 * 3"
   TestAssert "and its value", 1 + 2 ^ 3 * 3 is 25
   TestAssert "the guide no longer asks for that", not (guideText() contains "put a power")
end TestGuideOperatorsAndBrackets

-- "tFlags bitAnd 4 is 4" is "tFlags bitAnd (4 is 4)", which is an error
private function guideBitAndWithoutBrackets
   local tFlags
   put 6 into tFlags
   try
      if tFlags bitAnd 4 is 4 then
         return "true"
      end if
   catch tError
      return "threw"
   end try
   return "false"
end guideBitAndWithoutBrackets

on TestGuideGoToACard
   TestAssert "a part of the guide", guideFlat(guidePart("## 4.")) contains "after `go` does not compile (5.11)"
   guideCompiles false, "go to a card of me (5.11)", "go to card " & quote & "X" & quote & " of me"
   guideCompiles true, "go to a card", "go to card " & quote & "X" & quote
   guideCompiles true, "go to a card of a stack", "go to card " & quote & "X" & quote & " of stack " & quote & "Main" & quote
end TestGuideGoToACard

--------------------------------------------------------------------------------
-- Which IDE this is, and what OXT-Beyond adds
--
-- The plugin also runs in LiveCode Community 9.6's IDE and in HyperXTalk's
-- (tools/plugins), so the guide's files do not say which IDE they are in:
-- the core library ends what it reads with a line that does, and gives
-- what holds only in OXT-Beyond only there.

-- A stand-in for the compatibility stack of a package of the plugin
-- installed in another IDE (tools/plugins/plugin-compat.livecodescript.in),
-- which is asked for the IDE's name. Empty takes the stand-in away.
private command guideHost pName
   local tDefault
   put the defaultStack into tDefault
   if there is a stack "org.openxtalk.plugin.xtalkassistant-compat" then
      delete stack "org.openxtalk.plugin.xtalkassistant-compat"
   end if
   if pName is not empty then
      create invisible stack "org.openxtalk.plugin.xtalkassistant-compat"
      set the script of stack "org.openxtalk.plugin.xtalkassistant-compat" to \
            "function xtpcHostName" & return & "return " & quote & pName & quote & return & "end xtpcHostName"
   end if
   set the defaultStack to tDefault
end guideHost

-- How many times pPart is in pText
private function guideCount pPart, pText
   local tCount, tAt, tSkip
   put 0 into tCount
   put 0 into tSkip
   repeat forever
      put offset(pPart, pText, tSkip) into tAt
      if tAt is 0 then
         exit repeat
      end if
      add 1 to tCount
      add tAt to tSkip
   end repeat
   return tCount
end guideCount

on TestGuideNamesTheIDE
   local tLine, tText, tShort
   put "This IDE is OXT-Beyond, with engine " & the version & ", on " & xtaPlatformName(the platform) & "." into tLine
   -- The whole sentence is the IDE's name, the engine's version and the
   -- platform, so it has no time or date in it and a provider can keep
   -- the text before a conversation from one request to the next
   TestAssert "the sentence names the IDE, its engine's version and the platform, and nothing else", xtaHostLine() is tLine
   TestAssert "a platform is named as people name it", xtaPlatformName("Win32") is "Windows" and xtaPlatformName("MacOS") is "macOS" \
         and xtaPlatformName("Linux") is "Linux" and xtaPlatformName("HTML5") contains "browser"
   put guideText() into tText
   TestAssert "it is the guide's last line, after an empty one", line -1 of tText is tLine and line -2 of tText is empty
   TestAssert "once", guideCount(tLine, tText) is 1
   TestAssert "the guide says where to find it", guideFlat(tText) contains "The last line of this guide names the IDE"
   TestAssert "and no longer says that it is inside OXT-Beyond", not (tText contains "inside OXT-Beyond")
   TestAssert "the marker lines are not for the model", not (tText contains "<!--")
   TestAssert "what OXT-Beyond adds is given in OXT-Beyond", guidePart("## 4.") contains "**What OXT-Beyond adds.**"
   put xtaSystemPrompt() into tShort
   TestAssert "the short guide ends with the same line", line -1 of tShort is tLine and line -2 of tShort is empty
   TestAssert "and does not say which IDE it is in before that", guideCount("OXT-Beyond", line 1 to -2 of tShort) > 0 \
         and not (tShort contains "inside OXT-Beyond") and tShort contains "the last line says which"
end TestGuideNamesTheIDE

on TestGuideInAnotherIDE
   local tBeyond, tText, tShort, tHostLine, tFile, tLine, tBetween, tIn, tFrom, tTo, tBoth, tOne
   put "<!-- OXT-Beyond only: from here -->" into tFrom
   put "<!-- OXT-Beyond only: to here -->" into tTo
   put guideText() into tBeyond
   guideHost "LiveCode"
   put guideText() into tText
   put xtaSystemPrompt() into tShort
   put xtaHostLine() into tHostLine
   put xtaGuideForHost("a" & return & tFrom & return & "b" & return & tTo & return & "c") into tBoth
   put xtaGuideForHost("a" & return & tFrom & return & "b" & return & "c") into tOne
   guideHost empty
   TestAssert "the last line names that IDE", tHostLine is ("This IDE is LiveCode, with engine " & the version & ", on " & xtaPlatformName(the platform) & ".") \
         and line -1 of tText is tHostLine and line -1 of tShort is tHostLine
   TestAssert "nothing in the guide says it is OXT-Beyond", not (tText contains "This IDE is OXT-Beyond") and not (tShort contains "inside LiveCode")
   TestAssert "what OXT-Beyond adds is left out", not (tText contains "What OXT-Beyond adds") \
         and not (line 1 to -2 of tText contains "BeyondEngine") and not (tText contains "SodiumXT")
   TestAssert "no marker line is given", not (tText contains "<!--")
   -- Nothing else goes: the lines between the two marker lines of the
   -- file, and no other, are what the guide is shorter by
   put 0 into tBetween
   put false into tIn
   put url ("binfile:" & guidePath()) into tFile
   replace crlf with return in tFile
   repeat for each line tLine in tFile
      if tLine is tTo then
         put false into tIn
      end if
      if tIn then
         add 1 to tBetween
      end if
      if tLine is tFrom then
         put true into tIn
      end if
   end repeat
   TestDiagnostic tBetween && "lines are OXT-Beyond's alone"
   TestAssert "the file has the two marker lines around some lines", tBetween > 5
   TestAssert "only those lines are left out", the number of lines of tBeyond - the number of lines of tText is tBetween
   TestAssert "the parts and the notes after them are all there", tText contains (return & "## 4. This engine" & return) and tText contains (return & "## 7. ") \
         and tText contains "- An undeclared variable is not an error"
   TestAssert "lines between the two marker lines go, the others stay", line 1 to 2 of tBoth is ("a" & return & "c")
   TestAssert "a text with one marker line only keeps its other lines", line 1 to 3 of tOne is ("a" & return & "b" & return & "c")
   TestAssert "in OXT-Beyond the lines between stay, without the marker lines", \
         line 1 to 3 of xtaGuideForHost("a" & return & tFrom & return & "b" & return & tTo & return & "c") is ("a" & return & "b" & return & "c")
   TestAssert "a guide that could not be read stays empty", xtaGuideForHost(empty) is empty
end TestGuideInAnotherIDE

-- What the guide says OXT-Beyond adds runs on this engine. Each is run
-- through value or do, so that this file compiles on an engine without
-- them.
on TestGuideWhatBeyondAddsRuns
   local tPart, tValue
   put guideFlat(guidePart("## 4.")) into tPart
   put value("[10, 20, 30]") into tValue
   TestAssert "a literal array of values", tValue is an array and the number of elements of tValue is 3 and tValue[3] is 30
   do "put {" & quote & "name" & quote & ": " & quote & "Ada" & quote & "} into tValue"
   TestAssert "a literal array of keys and values", tValue["name"] is "Ada"
   TestAssert "matches wildcard", value(quote & "notes.txt" & quote && "matches wildcard" && quote & "*.txt" & quote) is true \
         and value(quote & "notes.md" & quote && "matches wildcard" && quote & "*.txt" & quote) is false
   TestAssert "matches regex", value(quote & "abc123" & quote && "matches regex" && quote & "^[a-z]+[0-9]+$" & quote) is true
   put value("the microseconds") into tValue
   TestAssert "the microseconds", tValue is an integer and tValue div 1000000 >= the seconds - 5 and tValue div 1000000 <= the seconds + 5
   put value("the sql date") into tValue
   TestDiagnostic tValue
   TestAssert "the sql date", matchText(tValue, "^[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}$")
   TestAssert "the guide names each", tPart contains "literal arrays (`put [10, 20, 30] into tList`" and tPart contains "matches wildcard" \
         and tPart contains "`matches regex`" and tPart contains "`the microseconds`" and tPart contains "`the sql date`" \
         and tPart contains "`jsonEncode`"
   TestAssert "and the engine's version as this engine gives it", tPart contains ("`the version` as" && quote & the version & quote)
   TestAssert "it says what an entry introduced in 9.7.1 means for a stack that must run elsewhere", \
         tPart contains (quote & "Introduced in 9.7.1" & quote && "is OXT-Beyond's own: LiveCode Community 9 does not have it")
end TestGuideWhatBeyondAddsRuns

--------------------------------------------------------------------------------
-- What a model most often gets wrong. Each sentence the guide gained is run
-- here, with its words, so that it stays true of the engine.

-- When guideTick arrived (TestGuideATimeWithNoUnitIsTicks)
local sGuideTicked

on TestGuideQuotedTextHasNoEscapes
   local tText
   put "a\nb" into tText
   TestAssert "a backslash and an n between quotes are two characters", the number of chars of tText is 4 and the number of lines of tText is 1
   TestAssert "format reads them as a line break", the number of chars of format("a\nb") is 3 and format("a\nb") is ("a" & return & "b")
   TestAssert "and a tab, and a quote", format("a\tb") is ("a" & tab & "b") and format("say \"hi\"") is ("say " & quote & "hi" & quote)
   TestAssert "the guide says so", guideFlat(guidePart("## 4.")) contains ("Quoted text has no escapes: `" & quote & "a\nb" & quote & "` is four characters")
end TestGuideQuotedTextHasNoEscapes

on TestGuideFileUrlsAreNotUtf8
   local tPath, tWord, tData, tRead, tPart
   put specialFolderPath("temporary") & "/xta-guide-utf8-" & the milliseconds & ".txt" into tPath
   -- "cafe" with an acute accent: four characters, five bytes of UTF-8
   put "caf" & numToCodepoint(233) into tWord
   put textEncode(tWord, "UTF-8") into url ("binfile:" & tPath)
   put url ("binfile:" & tPath) into tData
   TestAssert "textEncode and binfile: write UTF-8", the number of bytes of tData is 5
   put url ("file:" & tPath) into tRead
   TestAssert "file: does not read UTF-8", tRead is not tWord and the number of chars of tRead is 5
   TestAssert "binfile: and textDecode do", textDecode(url ("binfile:" & tPath), "UTF-8") is tWord
   put tWord into url ("file:" & tPath)
   put url ("binfile:" & tPath) into tData
   TestAssert "file: does not write UTF-8", the number of bytes of tData is 4
   -- A letter no 8-bit encoding has
   put "x" & numToCodepoint(20013) into url ("file:" & tPath)
   put url ("binfile:" & tPath) into tData
   TestAssert "and writes a question mark for what its encoding lacks", the number of bytes of tData is 2 and byteToNum(byte 2 of tData) is 63
   delete file tPath
   put guideFlat(guidePart("## 2.")) into tPart
   TestAssert "the guide says so, with the way to read and write UTF-8", tPart contains "in the system's own 8-bit encoding, not UTF-8" \
         and tPart contains ("`put textDecode(url (" & quote & "binfile:" & quote & " & tPath), " & quote & "UTF-8" & quote & ") into tText`") \
         and tPart contains ("`put textEncode(tText, " & quote & "UTF-8" & quote & ") into url (" & quote & "binfile:" & quote & " & tPath)`")
end TestGuideFileUrlsAreNotUtf8

on TestGuideWhereFilesGo
   local tPart
   put guideFlat(guidePart("## 2.")) into tPart
   if the platform is among the items of "Linux,MacOS,Win32" then
      TestAssert "the documents folder is given on every desktop", specialFolderPath("documents") is not empty and specialFolderPath("home") is not empty
   end if
   if the platform is "Linux" then
      TestAssert "Linux has no support folder", specialFolderPath("support") is empty
   else if the platform is "MacOS" or the platform is "Win32" then
      TestAssert "Windows and macOS have a support folder", specialFolderPath("support") is not empty
   end if
   -- (LiveCode 9.6.3's engine for Linux gives nothing for "documents")
   TestAssert "the guide says so", tPart contains ("settings under `specialFolderPath(" & quote & "support" & quote & ")`, not beside the application.") \
         and tPart contains ("(On Linux " & quote & "support" & quote & " is empty, and in LiveCode " & quote & "documents" & quote & \
         " too: use a folder under " & quote & "home" & quote & " there.)")
end TestGuideWhereFilesGo

on TestGuideRepeatForEachReadsACopy
   local tList, tLine, tSeen, tIndex
   put "a" & return & "b" & return & "c" into tList
   repeat for each line tLine in tList
      put toUpper(tLine) into tLine
   end repeat
   -- Compared to the letter: "a" is "A" while the caseSensitive is false
   set the caseSensitive to true
   TestAssert "changing the loop's variable leaves the list as it was", tList is ("a" & return & "b" & return & "c")
   set the caseSensitive to false
   repeat for each line tLine in tList
      put tLine & space after tSeen
      if tLine is "a" then
         delete line 2 of tList
         put return & "z" after tList
      end if
   end repeat
   TestAssert "the loop does not see a change made to the list while it runs", tSeen is "a b c "
   TestAssert "which is made all the same", tList is ("a" & return & "c" & return & "z")
   repeat with tIndex = 1 to the number of lines of tList
      put toUpper(line tIndex of tList) into line tIndex of tList
   end repeat
   set the caseSensitive to true
   TestAssert "repeat with a counter changes the list itself", tList is ("A" & return & "C" & return & "Z")
   set the caseSensitive to false
   TestAssert "the guide says so", guideFlat(guidePart("## 4.")) contains "tLine is a copy: changing it does not change tList, and the loop does not see a change made to tList while it runs"
end TestGuideRepeatForEachReadsACopy

on guideTick
   put the milliseconds into sGuideTicked
end guideTick

on TestGuideATimeWithNoUnitIsTicks
   local tStart, tWaited, tPart
   -- Half a second is what is expected. The bounds only tell ticks from
   -- milliseconds (0.03 seconds) and from seconds (30), so that a busy
   -- machine, which may take much longer than half a second, still passes
   put the milliseconds into tStart
   wait 30
   put the milliseconds - tStart into tWaited
   TestDiagnostic "wait 30 took" && tWaited && "milliseconds"
   TestAssert "wait 30 is half a second: thirty ticks, not seconds or milliseconds", tWaited >= 450 and tWaited < 10000
   put empty into sGuideTicked
   put the milliseconds into tStart
   send "guideTick" to me in 30
   repeat 240 times
      if sGuideTicked is not empty then
         exit repeat
      end if
      wait 50 milliseconds with messages
   end repeat
   TestDiagnostic "send in 30 arrived after" && sGuideTicked - tStart && "milliseconds"
   TestAssert "send in 30 arrives after half a second too", sGuideTicked is not empty and sGuideTicked - tStart >= 450 and sGuideTicked - tStart < 10000
   put guideFlat(guidePart("## 2.")) into tPart
   TestAssert "the guide says so", tPart contains "In `send ... in` and `wait`, a time with no unit is in ticks, sixtieths of a second (`wait 30` is half a second): always name the unit"
end TestGuideATimeWithNoUnitIsTicks

on TestGuideConvertAndDateItems
   local tDate, tItems, tSeconds
   put "2026-03-15" into tDate
   convert tDate to seconds
   TestAssert "convert leaves a date written year-month-day as it is", tDate is "2026-03-15"
   -- 1 January 2026, 00:00 UTC
   put 1767225600 into tSeconds
   put tSeconds into tItems
   convert tItems to dateItems
   add 45 to item 3 of tItems
   TestAssert "adding 45 to the day of 1 January gives a day no month has", item 3 of tItems > 31
   convert tItems to dateItems
   TestAssert "converting again carries what overflows", item 3 of tItems <= 31 and item 2 of tItems is 2
   convert tItems to seconds
   TestAssert "and the date is 45 days on", (tItems - tSeconds) / 86400 is 45
   TestAssert "the guide says so", guideFlat(guidePart("## 2.")) contains ("leaves " & quote & "2026-03-15" & quote & " as it is: do arithmetic on `the seconds`, or on dateItems, where what overflows is carried when you convert again")
end TestGuideConvertAndDateItems

on TestGuideDispatchGivesTheResult
   local tStack, tResult
   create invisible stack "xtaGuideProbe"
   put the long id of stack "xtaGuideProbe" into tStack
   set the script of tStack to "command guideAnswers" & return & "   return " & quote & "the value" & quote & return & "end guideAnswers" & return & \
         "function guideGives" & return & "   return " & quote & "a function's value" & quote & return & "end guideGives"
   dispatch "guideAnswers" to tStack
   put the result into tResult
   TestAssert "after dispatch, it says the handler was there and the result holds what it returned", it is "handled" and tResult is "the value"
   dispatch function "guideGives" to tStack
   put the result into tResult
   TestAssert "a function's value too", it is "handled" and tResult is "a function's value"
   dispatch "guideNotThere" to tStack
   TestAssert "a handler that is not there is no error", it is "unhandled"
   TestAssert "the guide says so", guideFlat(guidePart("## 2.")) contains "use it for a handler that may not be there. What the handler returned is in `the result`."
end TestGuideDispatchGivesTheResult

on TestGuideRegexIsCaseSensitive
   local tPart
   set the caseSensitive to false
   TestAssert "matchText tells capitals from small letters while the caseSensitive is false", not matchText("ABC", "abc") and "ABC" is "abc"
   TestAssert "(?i) ignores case", matchText("ABC", "(?i)abc")
   set the caseSensitive to true
   TestAssert "replaceText too", replaceText("ABC", "b", "x") is "ABC" and replaceText("ABC", "(?i)b", "x") is "AxC"
   TestAssert "replaceText puts the same text for every match: no \1 and no $1", replaceText("abc", "(b)", "[\1]") is "a[\1]c" \
         and replaceText("abc", "(b)", "[$1]") is "a[$1]c"
   set the caseSensitive to false
   put guideFlat(guidePart("## 4.")) into tPart
   TestAssert "the guide says so", tPart contains "are case-sensitive even while `the caseSensitive` is false: begin a pattern with `(?i)`" \
         and tPart contains "it has no `\1` or `$1`"
end TestGuideRegexIsCaseSensitive

on TestGuideDigestsAreBytes
   local tDigest, tHex, tText, tPart
   put "abc" into tText
   put messageDigest(textEncode(tText, "UTF-8"), "sha-256") into tDigest
   TestAssert "a SHA-256 digest is 32 bytes, not text", the number of bytes of tDigest is 32
   get binaryDecode("H*", tDigest, tHex)
   TestAssert "binaryDecode puts its hex form into a variable", tHex is "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
   put "caf" & numToCodepoint(233) into tText
   TestAssert "text given as it is and as UTF-8 bytes have different digests", messageDigest(tText, "sha-256") is not messageDigest(textEncode(tText, "UTF-8"), "sha-256")
   put guideFlat(guidePart("## 4.")) into tPart
   TestAssert "the guide says so", tPart contains ("`put messageDigest(textEncode(tText, " & quote & "UTF-8" & quote & "), " & quote & "sha-256" & quote & ") into tDigest`") \
         and tPart contains ("`get binaryDecode(" & quote & "H*" & quote & ", tDigest, tHex)` puts the hex into tHex")
end TestGuideDigestsAreBytes

on TestGuideUrlEncodeOfUtf8
   local tText, tPart
   -- A letter no 8-bit encoding has
   put numToCodepoint(20013) into tText
   TestAssert "urlEncode alone makes it a question mark", urlEncode(tText) is "%3F"
   TestAssert "as UTF-8 bytes it is kept", urlEncode(textEncode(tText, "UTF-8")) is "%E4%B8%AD"
   TestAssert "and read back", textDecode(urlDecode("%E4%B8%AD"), "UTF-8") is tText
   put guideFlat(guidePart("## 4.")) into tPart
   TestAssert "the guide says so", tPart contains ("into `%3F`: for a web address use `urlEncode(textEncode(tText, " & quote & "UTF-8" & quote & "))`") \
         and tPart contains ("`textDecode(urlDecode(tData), " & quote & "UTF-8" & quote & ")` to read one")
end TestGuideUrlEncodeOfUtf8

on TestGuideScriptOnlyStackKeepsItsScriptAlone
   local tPath, tText, tDefault, tName
   put specialFolderPath("temporary") & "/xta-guide-so-" & the milliseconds & ".livecodescript" into tPath
   put the defaultStack into tDefault
   create invisible stack "xtaGuideProbe"
   set the defaultStack to "xtaGuideProbe"
   create button "Lost"
   set the cNote of stack "xtaGuideProbe" to "lost too"
   set the script of stack "xtaGuideProbe" to "on guideHello" & return & "end guideHello"
   set the scriptOnly of stack "xtaGuideProbe" to true
   set the filename of stack "xtaGuideProbe" to tPath
   save stack "xtaGuideProbe"
   set the defaultStack to tDefault
   delete stack "xtaGuideProbe"
   put textDecode(url ("binfile:" & tPath), "UTF-8") into tText
   replace crlf with return in tText
   TestDiagnostic tText
   TestAssert "the file is text that begins with the word script and the stack's name", \
         tText contains ("script " & quote & "xtaGuideProbe" & quote & return & "on guideHello") and offset("script ", tText) <= 2
   put the short name of stack tPath into tName
   TestAssert "opened again it has its script", the script of stack tName contains "on guideHello"
   TestAssert "and nothing else: no control, no custom property", the number of controls of stack tName is 0 and the cNote of stack tName is empty
   delete stack tName
   delete file tPath
   TestAssert "the guide says so", guideFlat(guidePart("## 4.")) contains ("A script-only stack is a text file that begins `script " & quote & "Name" & quote & "`, then the script. Nothing else is saved")
end TestGuideScriptOnlyStackKeepsItsScriptAlone

on TestGuidePassInACalledCommand
   local tStack, tError, tPart
   create invisible stack "xtaGuideProbe"
   put the long id of stack "xtaGuideProbe" into tStack
   set the script of tStack to "command guideOuter" & return & "   guideInner" & return & "   set the cWentOn of me to true" & return & "end guideOuter" & return & \
         "command guideInner" & return & "   set the cRan of me to true" & return & "   pass guideInner" & return & "end guideInner"
   try
      dispatch "guideOuter" to tStack
   catch tError
   end try
   TestDiagnostic tError
   TestAssert "a command that ends in pass, called by name, runs", the cRan of tStack is true
   TestAssert "and then throws in its caller: no handler further on (3.7)", item 1 of line 1 of tError is 573 and item 4 of line 1 of tError is "guideInner" \
         and the cWentOn of tStack is not true
   -- keyDown: typing into a field whose handler keeps the message
   set the defaultStack to "xtaGuideProbe"
   create field "Plain"
   create field "Kept"
   create field "Passed"
   set the script of field "Kept" to "on keyDown pKey" & return & "end keyDown"
   set the script of field "Passed" to "on keyDown pKey" & return & "   pass keyDown" & return & "end keyDown"
   go invisible stack "xtaGuideProbe"
   select after text of field "Plain"
   type "ab"
   if field "Plain" is "ab" then
      select after text of field "Kept"
      type "ab"
      select after text of field "Passed"
      type "ab"
      TestAssert "a keyDown handler that does not pass stops the typing", field "Kept" is empty
      TestAssert "one that passes does not", field "Passed" is "ab"
   else
      -- Where a hidden stack's field cannot be typed into at all
      TestSkip "a keyDown handler that does not pass stops the typing", "typing reaches no field of a hidden stack here"
   end if
   put guideFlat(guidePart("## 4.")) into tPart
   TestAssert "the guide says so", tPart contains "runs and then throws in its caller when nothing further on handles it (3.7)" \
         and tPart contains "handler that does not `pass` it stops the typing, the closing or the quitting"
end TestGuidePassInACalledCommand

on TestGuideOneLineIfInsideABlock
   guideCompiles false, "a one-line if inside a block if, then else if (3.6)", \
         "if tA is 1 then" & return & "   if tB is 1 then beep" & return & "else if tA is 2 then" & return & "   beep 2" & return & "end if"
   guideCompiles true, "the inner if as a block", \
         "if tA is 1 then" & return & "   if tB is 1 then" & return & "      beep" & return & "   end if" & return & "else if tA is 2 then" & return & "   beep 2" & return & "end if"
   TestAssert "the guide says so", guideFlat(guidePart("## 4.")) contains "followed by `else if` on the next line does not compile (3.6): write the inner `if` as a block"
end TestGuideOneLineIfInsideABlock

-- What made room: the notes on sockets, textFont and opaque, and some of
-- part 3. The guide still fits, with what is added in OXT-Beyond.
on TestGuideStillFits
   TestDiagnostic the number of chars of guideText()
   TestAssert "under 32 KB with the paragraph on OXT-Beyond and the last line", guideText() contains "What OXT-Beyond adds" and the number of chars of guideText() < 32768
   TestAssert "the notes that made room are gone", not (guideText() contains "socketTimeout") and not (guideText() contains "language tag")
end TestGuideStillFits

--------------------------------------------------------------------------------
-- What a second reading of the guide corrected. Each test runs the engine
-- and reads the guide's words for it.

on TestGuideConvertReadsUSDates
   local tDate, tResult
   put "3/15/26" into tDate
   convert tDate to dateItems
   put the result into tResult
   TestAssert "convert reads a date written month first", tResult is empty and item 1 to 3 of tDate is "2026,3,15"
   put "15/3/26" into tDate
   convert tDate to dateItems
   put the result into tResult
   TestAssert "and leaves one written day first as it is", tDate is "15/3/26" and tResult is "invalid date"
   -- The date is the engine's own form, the same on every system while
   -- the useSystemDate is false
   put the date into tDate
   TestAssert "the date is written that way", matchText(tDate, "^[0-9]+/[0-9]+/[0-9]+$")
   convert tDate to dateItems
   put the result into tResult
   TestAssert "and convert reads it", tResult is empty and the number of items of tDate is 7
   TestAssert "the guide says so", guideFlat(guidePart("## 2.")) contains ("`convert` reads dates in the US forms that `the date` writes (" & quote & "3/15/26" & quote & ", not " & quote & "15/3/26" & quote & ") and leaves")
   TestAssert "and no longer that it reads them as the system writes them", not (guideFlat(guideText()) contains "as the system writes them")
end TestGuideConvertReadsUSDates

-- What made room for the sentence on a Core install: the note that open
-- for write empties a file, which part 2 says where it lists the forms
on TestGuideSaysOnceWhatOpenForWriteDoes
   TestAssert "part 2 says that open for write empties the file", guideFlat(guidePart("## 2.")) contains "(or `for write`, which empties the file, or `for append`)"
   TestAssert "and the guide says it once", guideCount("empties the file", guideFlat(guideText())) is 1
end TestGuideSaysOnceWhatOpenForWriteDoes

-- Curly quotes in a comment (1.4) stop no script from compiling on this
-- engine: the note is OpenXTalk's, and both guides say so
on TestShortGuideSaysWhereCurlyQuotesStopACompile
   local tScript, tResult, tExplicit
   put "on guideCurly" & return & "   get 1 -- " & numToCodepoint(8220) & "x" & numToCodepoint(8221) & return & "end guideCurly" into tScript
   create invisible stack "xtaGuideProbe"
   put the explicitVariables into tExplicit
   set the explicitVariables to false
   set the script of stack "xtaGuideProbe" to tScript
   put the result into tResult
   set the explicitVariables to tExplicit
   TestDiagnostic tResult
   TestAssert "a comment with curly quotes compiles on this engine", tResult is empty
   TestAssert "the guide says it of OpenXTalk", guideFlat(guidePart("## 4.")) contains "Curly quotes stop a script from compiling on OpenXTalk, even in a comment (1.4)"
   TestAssert "and so does the short guide", xtaSystemPrompt() contains "curly quotes stop a script from compiling on OpenXTalk, even in a comment (1.4)"
end TestShortGuideSaysWhereCurlyQuotesStopACompile

-- The guide's last line names the platform, and the names differ in
-- length: Windows is two characters longer than Linux, and the web engine
-- twenty-four. The two tests of the guide's length measure it on the
-- platform they run on, so a guide could fit here and not there. This one
-- measures it with the longest name, so that it fails on every platform
-- at once.
on TestGuideFitsOnEveryPlatform
   local tText, tPlatform, tLine, tChars, tMost
   put guideText() into tText
   TestAssert "the last line is this platform's", line -1 of tText is xtaHostLine()
   put 0 into tMost
   repeat for each item tPlatform in "Linux,MacOS,Win32,HTML5,android,iphone"
      put "This IDE is OXT-Beyond, with engine " & the version & ", on " & xtaPlatformName(tPlatform) & "." into tLine
      put the number of chars of tText - the number of chars of xtaHostLine() + the number of chars of tLine into tChars
      if tChars > tMost then
         put tChars into tMost
      end if
   end repeat
   TestDiagnostic tMost
   TestAssert "the longest last line is longer than this one or the same", tMost >= the number of chars of tText
   TestAssert "under 32 KB with the longest of them", tMost < 32768
end TestGuideFitsOnEveryPlatform

-- The JSON Codec is OXT-Beyond's. The guide spoke of its two functions in
-- the part on the internet, which every IDE is given, so a model in
-- LiveCode read of functions that IDE does not have.
on TestGuideInAnotherIDENamesNoJSONCodec
   local tOther
   guideHost "LiveCode"
   put guideText() into tOther
   guideHost empty
   TestAssert "it is a guide for another IDE", tOther contains "This IDE is LiveCode"
   TestAssert "nothing of the JSON Codec", not (tOther contains "jsonEncode") and not (tOther contains "jsonDecode") and not (tOther contains "JSON Codec")
   TestAssert "what JsonExport makes of a list is still said", guideFlat(tOther) contains "so a list keyed 1, 2, 3 comes out as `{"
end TestGuideInAnotherIDENamesNoJSONCodec

-- "2026-03-15" is the form most data has, and convert leaves it as it is
-- unless it is told the form. OXT-Beyond's engine has a name for it.
on TestGuideConvertReadsAnSQLDate
   local tDate, tResult, tOther
   put "2026-03-15" into tDate
   do "convert tDate from sql date to dateItems"
   TestDiagnostic tDate
   TestAssert "convert reads it when it is told that it is an sql date", tDate is "2026,3,15,0,0,0,1"
   put "2026-03-15" into tDate
   convert tDate to dateItems
   put the result into tResult
   TestAssert "and not without that", tDate is "2026-03-15" and tResult is "invalid date"
   TestAssert "the guide says both", guideFlat(guidePart("## 4.")) contains \
         ("`convert tDate from sql date to dateItems`, which reads" && quote & "2026-03-15" & quote) \
         and guideFlat(guidePart("## 2.")) contains ("leaves" && quote & "2026-03-15" & quote && "as it is")
   guideHost "LiveCode"
   put guideText() into tOther
   guideHost empty
   TestAssert "and names the sql date in OXT-Beyond alone", not (tOther contains "sql date")
end TestGuideConvertReadsAnSQLDate

-- What the guide says of run_code. It told of a checkpoint after a run on
-- the stack only, though a run in the sandbox that changes the user's
-- stack is saved first and undone in the same way (build.livecodescript
-- tests it); that return gives nothing back on the stack, though it does;
-- of Control-period alone; and that the user is asked each time, though
-- they can allow runs for the session.
on TestGuideSaysWhatRunCodeDoes
   local tPart, tValue
   create invisible stack "xtaGuideProbe"
   -- (as xtaRunCode runs code on a stack)
   send script "get 2" & return & "return it * 3" to stack "xtaGuideProbe"
   put the result into tValue
   TestAssert "return gives its value to a run on a stack", tValue is 6
   put guideFlat(guidePart("## 7.")) into tPart
   TestAssert "what a run changes can be undone, in the sandbox too", \
         tPart contains "What a run changes in the user's stack can be undone, in the sandbox too." and not (tPart contains "after a checkpoint")
   TestAssert "nothing against return", tPart contains "what they returned" and not (tPart contains "gives nothing back")
   TestAssert "the keys that stop a run, on a Mac too", tPart contains "(Control-period, Command-period on a Mac)"
   TestAssert "the user says yes, not each time", guideFlat(guidePart("## 1.")) contains "run code, after the user says yes in the assistant's window"
end TestGuideSaysWhatRunCodeDoes
